#include "studio.h"
#include "recording_index.h"
#include <QDir>
#include <QSettings>
#include <QSaveFile>
#include <QCryptographicHash>
#include <QStorageInfo>

void Studio::stream(QUrl url) {
    if (!visnexo::localStream(url) || !url.userInfo().isEmpty() || url.hasQuery()) {
        emit notice("Use um IP privado e uma URL sem credenciais ou parâmetros");
        return;
    }
    visnexo::Source input;
    input.streamUrl=url.toString(QUrl::FullyEncoded);
    begin(input);
}

bool Studio::openCameraStream(QString address,QString preset,int channel,bool secondary,QString user,QString password) {
    if(searching || timer.isActive())return false;
    address=address.trimmed();
    if(!preset.isEmpty() && preset!="gateway" && !address.contains("://"))address.prepend("rtsp://");
    const QUrl url=visnexo::cameraStream(QUrl(address,QUrl::StrictMode),preset,channel,secondary,{user,password});
    if(url.isEmpty())return false;
    visnexo::Source input;
    input.streamUrl=url.toString(QUrl::FullyEncoded);
    input.videoGateway=preset=="gateway";
    begin(input);
    return true;
}

QString Studio::aliasName() const {
    return QSettings().value(QString("channel/%1").arg(channel),QString("Canal %1").arg(channel)).toString();
}
QString Studio::channelName() const {
    const auto alias=QSettings().value(QString("channel/%1").arg(channel)).toString();
    return alias.isEmpty() ? (deviceName.isEmpty() ? aliasName():deviceName):alias;
}
void Studio::renameChannel(QString name) {
    auto key=QString("channel/%1").arg(channel);
    name=name.simplified().left(30);
    if (name.isEmpty()) QSettings().remove(key);
    else QSettings().setValue(key,name);
    updateEventSourceName();
    emit channelNameChanged();
}

QVariantMap Studio::recordingSpace(QUrl folder) const {
    if(!folder.isLocalFile() || !folder.host().isEmpty() || !QFileInfo(folder.toLocalFile()).isDir())return {};
    const QStorageInfo volume(folder.toLocalFile());
    const auto free=volume.bytesAvailable(),total=volume.bytesTotal();
    if(!volume.isValid() || !volume.isReady() || free<0 || total<=0)return {};
    constexpr qint64 gib=1024ll*1024*1024;
    const auto warning=std::clamp(total/20,gib,5*gib);
    return {{"free",free},{"total",total},{"low",free<=warning},{"volume",volume.rootPath()}};
}
bool Studio::record(QUrl folder,QVariantMap opts) {
    const auto mode=opts["mode"].toInt();
    if (switching || !timer.isActive() || (mode==1 && !pipeline.motion) || (mode==2 && !aiEnabled)
        || (opts["processed"].toBool() && !pipeline.filters)) return false;
    std::lock_guard guard(lock);
    opts.insert("captureSession",captureSession);
    opts.insert("captureDevice",deviceId);
    return running && recorder.start(folder,channel,opts);
}

QVariantMap Studio::recordingForEvent(int id) {
    const auto metadata=eventMetadata(id);
    const auto session=metadata.value("session").toString();
    if(session.isEmpty() || !metadata.contains("captureMs"))return {{"state","legacy"}};
    return visnexo::indexedRecording(session,metadata.value("captureMs").toLongLong());
}

void Studio::scanRecordingDay(const QString& date,int channel) {
    if(timelineScanner.joinable())return;
    timelineScanner=std::jthread([this,date,channel]{
        const auto result=visnexo::recordingDay(date,channel);
        releaseDatabase();
        QMetaObject::invokeMethod(this,[this,result]{
            timelineScanner.join();
            emit recordingDayListed(result);
        });
    });
}

bool Studio::retryRecordingCopy(QUrl file) {
    if(exportingVideo || !file.isLocalFile() || !file.host().isEmpty() || !QFileInfo(file.toLocalFile()).isFile())
        return false;
    const auto path=file.toLocalFile();
    const auto destination=visnexo::claimRecordingCopy(path);
    if(destination.isEmpty())return false;
    exportingVideo=true;
    exporter=std::jthread([this,file,path,destination]{
        const bool copied=visnexo::copyRecording(path,destination,true);
        visnexo::finishRecordingCopy(path,copied);
        QMetaObject::invokeMethod(this,[this,file,copied]{
            exportingVideo=false;
            emit secondaryCopyFinished(file,copied);
        });
    });
    return true;
}
QUrl Studio::recordingFolder(bool secondary) const {
    return QSettings().value(secondary ? "recording/secondary":"recording/primary").toUrl();
}
bool Studio::saveRecordingFolder(QUrl folder,bool secondary) {
    if(!folder.isEmpty()){
        const QFileInfo info(folder.toLocalFile());
        if(!folder.isLocalFile() || !folder.host().isEmpty() || !info.isDir())return false;
        const auto other=QFileInfo(recordingFolder(!secondary).toLocalFile()).canonicalFilePath();
        if(info.canonicalFilePath().compare(other,Qt::CaseInsensitive)==0)return false;
    }
    QSettings().setValue(secondary ? "recording/secondary":"recording/primary",folder);
    return true;
}
void Studio::scan(QUrl folder) {
    if (scanning || !folder.isLocalFile() || !folder.host().isEmpty()) return;
    scanning=true;
    scanner=std::jthread([this,folder] {
        QVariantList files;
        QDir dir(folder.toLocalFile());
        const auto copies=visnexo::recordingCopies(dir.absolutePath());
        releaseDatabase();
        auto entries=dir.entryInfoList({"Visnexo_C[1-9]_*.avi","Visnexo_C[1-9][0-9]_*.avi",
                                        "Visnexo_C[1-9][0-9][0-9]_*.avi"},QDir::Files|QDir::NoSymLinks,QDir::Time);
        for (auto& item:entries) {
            if (item.fileName().endsWith(".part.avi")) continue;
            files.append(QVariantMap{{"name",item.fileName()},{"url",QUrl::fromLocalFile(item.filePath())},
                {"mb",item.size()/1048576.},{"copyState",copies.value(QDir::cleanPath(item.absoluteFilePath()),0)}});
        }
        bool ok=dir.exists() && dir.isReadable();
        QMetaObject::invokeMethod(this,[this,files,ok] {
            scanning=false;
            if (!ok) emit notice("Pasta de gravações indisponível");
            emit listing(files);
        });
    });
}
void Studio::exportRecording(QUrl url,QUrl folder) {
    if (exportingVideo || !folder.isLocalFile() || !url.isLocalFile() ||
        !folder.host().isEmpty() || !url.host().isEmpty()) {emit notice("Confira o destino ou aguarde a cópia");return;}
    exportingVideo=true;
    exporter=std::jthread([this,url,folder] {
        const bool ok=visnexo::copyRecording(url.toLocalFile(),folder.toLocalFile());
        emit notice(ok ? "Cópia verificada por SHA-256" : "Falha na cópia ou destino já existente");
        QMetaObject::invokeMethod(this,[this]{exportingVideo=false;});
    });
}
