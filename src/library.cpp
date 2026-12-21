#include "studio.h"
#include <QDir>
#include <QSettings>
#include <QSaveFile>
#include <QCryptographicHash>

void Studio::stream(QUrl url) {
    if (!visnexo::localStream(url) || !url.userInfo().isEmpty() || url.hasQuery()) {
        emit notice("Use um IP privado e uma URL sem credenciais ou parâmetros");
        return;
    }
    visnexo::Source input;
    input.streamUrl=url.toString(QUrl::FullyEncoded);
    begin(input);
}

QString Studio::aliasName() const {
    return QSettings().value(QString("channel/%1").arg(channel),QString("Canal %1").arg(channel)).toString();
}
void Studio::renameChannel(QString name) {
    auto key=QString("channel/%1").arg(channel);
    name=name.simplified().left(30);
    if (name.isEmpty()) QSettings().remove(key);
    else QSettings().setValue(key,name);
}
bool Studio::record(QUrl folder,QVariantMap opts) {
    const auto mode=opts["mode"].toInt();
    if (switching || !timer.isActive() || (mode==1 && !pipeline.motion) || (mode==2 && !aiEnabled)
        || (opts["processed"].toBool() && !pipeline.filters)) return false;
    std::lock_guard guard(lock);
    return running && recorder.start(folder,channel,opts);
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
        auto entries=dir.entryInfoList({"Visnexo_C[1-9]_*.avi","Visnexo_C[1-9][0-9]_*.avi"},QDir::Files|QDir::NoSymLinks,QDir::Time);
        for (auto& item:entries) {
            if (item.fileName().endsWith(".part.avi")) continue;
            files.append(QVariantMap{{"name",item.fileName()},{"url",QUrl::fromLocalFile(item.filePath())},
                {"mb",item.size()/1048576.}});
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
