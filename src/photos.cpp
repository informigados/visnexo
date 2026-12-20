#include <QLocale>
#include "studio.h"
#include <QBuffer>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlQuery>

QSqlDatabase database();
namespace {
bool init(QSqlQuery& q) {
    return q.exec("CREATE TABLE IF NOT EXISTS photos(id INTEGER PRIMARY KEY AUTOINCREMENT,"
                  "title TEXT NOT NULL,album TEXT NOT NULL,utc TEXT,source TEXT,frame INTEGER,"
                  "variant TEXT,image BLOB,thumb BLOB)");
}
bool valid(const QString& text) {
    return !text.isEmpty() && text.size()<=80 && !text.contains(QRegularExpression(R"([\\/:*?"<>|\x00-\x1f])"))
        && !text.endsWith('.');
}
}

bool Studio::snapshot(QString name,QString album,bool processed) {
    name=name.simplified(); album=album.simplified();
    const auto& p=images->current;
    if (!p.frames || (processed && !pipeline.filters) || photoBusy || !valid(album)) return false;
    auto utc=p.metadata.value("utc").toDateTime();
    if (name.isEmpty()) name="C"+QString::number(channel)+utc.toLocalTime().toString(" yyyy-MM-dd HH-mm-ss-zzz");
    if (!valid(name)) return false;
    photoBusy=true;
    photoWriter=std::jthread([this,p,name,album,processed] {
        auto img=processed ? p.processed : p.original;
        QBuffer image,thumb;
        image.open(QIODevice::WriteOnly); thumb.open(QIODevice::WriteOnly);
        bool ok=img.save(&image,"PNG") && img.scaled(260,160,Qt::KeepAspectRatio,Qt::SmoothTransformation).save(&thumb,"JPEG",85);
        if (ok) {
            QSqlQuery q(database());
            ok=init(q) && q.prepare("INSERT INTO photos(title,album,utc,source,frame,variant,image,thumb) VALUES(?,?,?,?,?,?,?,?)");
            if (ok) {
                q.addBindValue(name); q.addBindValue(album); q.addBindValue(p.metadata["utc"]);
                q.addBindValue(p.metadata["source"]); q.addBindValue(p.frames);
                q.addBindValue(processed ? "Processada" : "Original");
                q.addBindValue(image.data()); q.addBindValue(thumb.data());
                ok=q.exec();
            }
        }
        releaseDatabase();
        QMetaObject::invokeMethod(this,[this,ok]{photoBusy=false;emit photoSaved(ok);});
    });
    return true;
}

QVariantList Studio::photos() {
    QSqlQuery q(database());
    QVariantList result;
    if (!init(q) || !q.exec("SELECT id,title,album,utc,source,frame,variant FROM photos "
        "WHERE id NOT IN (SELECT ref FROM trash WHERE kind='photos') ORDER BY id DESC")) {
        emit notice("Erro ao consultar as capturas"); return {};
    }
    while(q.next()) result.append(QVariantMap{{"key",q.value(0)},{"title",q.value(1)},{"album",q.value(2)},
        {"utc",q.value(3).toDateTime()},
        {"time",QLocale(QLocale::Portuguese,QLocale::Brazil).toString(q.value(3).toDateTime().toLocalTime(),"dddd, dd/MM/yyyy HH:mm:ss.zzz")},
        {"source",q.value(4)},{"frame",q.value(5)},{"variant",q.value(6)}});
    return result;
}

static QByteArray photoBytes(int id,bool small) {
    QSqlQuery q(database());
    q.prepare(QString("SELECT %1 FROM photos WHERE id=? AND id NOT IN (SELECT ref FROM trash WHERE kind='photos')")
              .arg(small ? "thumb" : "image"));
    q.addBindValue(id);
    if (!q.exec() || !q.next()) return {};
    return q.value(0).toByteArray();
}
QImage photoImage(int id,bool small) {return QImage::fromData(photoBytes(id,small));}

bool Studio::editPhotos(QVariantList keys,QString name,QString album) {
    name=name.simplified();album=album.simplified();
    if (!valid(album) || keys.isEmpty() || (keys.size()==1 && !valid(name))) return false;
    auto db=database();
    if (!db.transaction()) return false;
    QSqlQuery q(db);
    for (const auto& key:keys) {
        q.prepare(QString("UPDATE photos SET album=?%1 WHERE id=? AND id NOT IN (SELECT ref FROM trash WHERE kind='photos')")
            .arg(keys.size()==1 ? ",title=?" : ""));
        q.addBindValue(album);
        if (keys.size()==1) q.addBindValue(name);
        q.addBindValue(key.toInt());
        if (!q.exec() || q.numRowsAffected()!=1) {db.rollback();return false;}
    }
    if (db.commit()) return true;
    db.rollback();return false;
}
bool Studio::exportPhoto(int id,QUrl folder) {
    if (!folder.isLocalFile() || !folder.host().isEmpty()) return false;
    QSqlQuery q(database());
    q.prepare("SELECT title,utc FROM photos WHERE id=?");
    q.addBindValue(id);
    if(!q.exec() || !q.next()) return false;
    auto title=q.value(0).toString();
    if (!valid(title)) return false;
    auto data=photoBytes(id,false);
    auto stamp=q.value(1).toDateTime().toLocalTime().toString("yyyy-MM-dd_HH-mm-ss-zzz");
    QFile f(QDir(folder.toLocalFile()).filePath(QString("%1_Captura%2_").arg(stamp).arg(id)+title+".png"));
    if (data.isEmpty() || !f.open(QIODevice::NewOnly|QIODevice::WriteOnly)) return false;
    if (f.write(data)==data.size() && f.flush()) return true;
    f.remove();return false;
}