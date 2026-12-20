#include "studio.h"
#include <QDateTime>
#include <QDir>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStorageInfo>
#include <QUuid>
#include <QRegularExpression>

QSqlDatabase database();

namespace {
const QMap<QString,QString> titles={
    {"photos","album||' · '||title"},
    {"samples","'Registro '||id||' · '||site"},
    {"sessions","source||' · '||started"},
    {"events","source||' · '||utc"}
};
QDir vault() {
    auto db=QFileInfo(database().databaseName()).absoluteDir();
    return QDir(db.filePath("trash-files"));
}
}

bool Studio::moveToTrash(QString kind,int key) {
    if (writing || !titles.contains(kind) || key<0 || (!key && (kind=="samples" || kind=="photos"))) return false;
    QSqlQuery q(database());
    q.prepare("INSERT OR IGNORE INTO trash(kind,ref,title,utc) SELECT ?,rowid,"+titles.value(kind)+
              ",? FROM "+kind+(key ? " WHERE rowid=?" : ""));
    q.addBindValue(kind);
    q.addBindValue(QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    if (key) q.addBindValue(key);
    return q.exec() && q.numRowsAffected()>0;
}

QVariantList Studio::trash() {
    QSqlQuery q(database());
    QVariantList rows;
    if (!q.exec("SELECT id,kind,title,utc FROM trash ORDER BY id DESC")) {
        emit notice("Não foi possível consultar a lixeira.");
        return {};
    }
    while (q.next()) {
        rows.append(QVariantMap{{"key",q.value(0)},{"kind",q.value(1)},{"title",q.value(2)},
            {"time",q.value(3).toDateTime().toLocalTime().toString("dd/MM/yyyy HH:mm:ss")}});
    }
    return rows;
}

bool Studio::trashFile(QUrl url) {
    if (!url.isLocalFile() || !url.host().isEmpty() || writing || timer.isActive()) return false;
    QFileInfo file(url.toLocalFile());
    const QStringList allowed={"jpg","jpeg","png","bmp","webp","mp4","avi","webm","mkv","mov","m4v","jsonl","csv"};
    if (!file.isFile() || file.isSymLink() || !allowed.contains(file.suffix().toLower())) return false;
    auto dir=vault();
    if (!dir.mkpath(".") || QFileInfo(dir.path()).isSymLink() ||
        QStorageInfo(file.absolutePath()).device()!=QStorageInfo(dir.path()).device()) return false;
    auto token=QUuid::createUuid().toString(QUuid::Id128);
    auto db=database();
    QSqlQuery q(db);
    if (!db.transaction()) return false;
    q.prepare("INSERT INTO trash(kind,title,utc,original,token) VALUES('file',?,?,?,?)");
    q.addBindValue(file.fileName());
    q.addBindValue(QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    q.addBindValue(file.absoluteFilePath());
    q.addBindValue(token);
    const auto stored=dir.filePath(token);
    if (!q.exec() || !QFile::rename(file.absoluteFilePath(),stored)) { db.rollback(); return false; }
    if (db.commit()) return true;
    db.rollback();
    QFile::rename(stored,file.absoluteFilePath());
    return false;
}

bool Studio::changeTrash(int key,bool permanent) {
    if (key<=0 || writing) return false;
    auto db=database();
    QSqlQuery q(db);
    q.prepare("SELECT kind,ref,original,token FROM trash WHERE id=?");
    q.addBindValue(key);
    if (!q.exec() || !q.next()) return false;
    const auto kind=q.value(0).toString();
    const auto ref=q.value(1).toInt();
    const auto original=q.value(2).toString();
    const auto token=q.value(3).toString();
    q.finish();
    if (!db.transaction()) return false;
    auto fail=[&]{db.rollback(); return false;};
    if (kind=="file") {
        auto dir=vault();
        auto path=dir.filePath(token);
        if (token.size()!=32 || token.contains(QRegularExpression("[^0-9a-f]")) ||
            QFileInfo(dir.path()).isSymLink() || QFileInfo(path).isSymLink() ||
            !QFileInfo(path).isFile()) return fail();
        if (permanent) {
            if (!QFile::remove(path)) return fail();
        } else if (QFile::exists(original) || !QFile::rename(path,original)) return fail();
    } else if (!titles.contains(kind)) return fail();
    else if (permanent) {
        q.prepare("DELETE FROM "+kind+" WHERE rowid=?");
        q.addBindValue(ref);
        if (!q.exec() || q.numRowsAffected()!=1) return fail();
    }
    q.prepare("DELETE FROM trash WHERE id=?");
    q.addBindValue(key);
    if (q.exec() && q.numRowsAffected()==1 && db.commit()) return true;
    if (kind=="file" && !permanent) QFile::rename(original,vault().filePath(token));
    return fail();
}