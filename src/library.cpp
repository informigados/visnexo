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
        QFile source(url.toLocalFile());
        auto target=QDir(folder.toLocalFile()).filePath(QFileInfo(source).fileName());
        QFile copy(target);
        bool created=source.open(QIODevice::ReadOnly) && copy.open(QIODevice::WriteOnly|QIODevice::NewOnly);
        bool ok=created;
        QCryptographicHash hash(QCryptographicHash::Sha256);
        while (ok && !source.atEnd()) {
            auto bytes=source.read(1024*1024);
            ok=!bytes.isEmpty() && copy.write(bytes)==bytes.size();
            hash.addData(bytes);
        }
        ok=ok && copy.flush() && copy.size()==source.size();
        copy.close();
        QCryptographicHash check(QCryptographicHash::Sha256);
        ok=ok && copy.open(QIODevice::ReadOnly) && check.addData(&copy) && check.result()==hash.result();
        copy.close();
        if (created && !ok) copy.remove();
        emit notice(ok ? "Cópia verificada por SHA-256" : "Falha na cópia ou destino já existente");
        QMetaObject::invokeMethod(this,[this]{exportingVideo=false;});
    });
}