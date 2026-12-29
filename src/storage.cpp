#include "studio.h"
#include <QDir>
#include <QThread>
#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QSettings>
#include <QCoreApplication>

#include <QJsonDocument>
#include <QBuffer>
QString storageRoot() {
    QString dir = QCoreApplication::instance()->property("testStorage").toString();
    if (dir.isEmpty()) {
        dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
        const auto legacy=QDir::cleanPath(dir+"/../INsectGuard AI");
        if (!QFileInfo::exists(dir+"/sessions.sqlite") && QFileInfo::exists(legacy+"/sessions.sqlite"))
            dir=legacy;
    }
    QDir().mkpath(dir);
    return dir;
}
QSqlDatabase database() {
    const QString name = QString::number(quintptr(QThread::currentThreadId()));
    if (QSqlDatabase::contains(name)) return QSqlDatabase::database(name);
    auto db = QSqlDatabase::addDatabase("QSQLITE", name);
    db.setDatabaseName(storageRoot() + "/sessions.sqlite");
    if (db.open()) {
        QSqlQuery setup(db);
        setup.exec("PRAGMA busy_timeout=1500");
        setup.exec("CREATE TABLE IF NOT EXISTS trash (id INTEGER PRIMARY KEY AUTOINCREMENT,"
                   "kind TEXT,ref INTEGER,title TEXT,utc TEXT,original TEXT,token TEXT,UNIQUE(kind,ref))");
    }
    return db;
}

static bool init(QSqlQuery& q) {
    return q.exec("CREATE TABLE IF NOT EXISTS sessions (started TEXT, source TEXT, "
                  "width INTEGER, height INTEGER, frames INTEGER, fps REAL, skipped INTEGER, "
                  "median REAL, p95 REAL)");
}

bool recordSession(QString started, QString source, const Pair& p, int skipped, double median, double p95) {
    bool success = false;
    QString name;
    {
        auto db = database();
        name = db.connectionName();
        QSqlQuery q(db);
        if (init(q) && q.prepare("INSERT INTO sessions VALUES(?,?,?,?,?,?,?,?,?)")) {
            q.addBindValue(started);
            q.addBindValue(source);
            q.addBindValue(p.original.width());
            q.addBindValue(p.original.height());
            q.addBindValue(p.frames);
            q.addBindValue(p.fps);
            q.addBindValue(skipped);
            q.addBindValue(median);
            q.addBindValue(p95);
            success = q.exec();
        }
    }
    QSqlDatabase::removeDatabase(name);
    return success;
}

QVariantList Studio::history() {
    QSqlQuery q(database());
    QVariantList rows;
    if (!init(q) || !q.exec("SELECT *,rowid FROM sessions WHERE rowid NOT IN (SELECT ref FROM trash WHERE kind='sessions') ORDER BY rowid DESC"))
        return {};
    while (q.next()) {
        auto text = QCoreApplication::translate("History","%1   ·   %2   ·   %3 × %4   ·   %5 quadros   ·   %6 FPS   ·   %7 pulados   ·   P50/P95 %8/%9 ms")
                    .arg(q.value(0).toDateTime().toLocalTime().toString("dd/MM/yyyy HH:mm:ss"),
                         q.value(1).toString(), q.value(2).toString(), q.value(3).toString(),
                         q.value(4).toString(), QString::number(q.value(5).toDouble(),'f',1),
                         q.value(6).toString(), QString::number(q.value(7).toDouble(),'f',3),
                         QString::number(q.value(8).toDouble(),'f',3));
        rows.append(QVariantMap{{"key",q.value(9)},{"text",text}});
    }
    return rows;
}
bool Studio::clearHistory() {
    return moveToTrash("sessions",0);
}
bool Studio::dark() const { return QSettings().value("dark", QSettings("INformigados","INsectGuard AI").value("dark",true)).toBool(); }
void Studio::setDark(bool value) { QSettings().setValue("dark", value); }

static bool initEvents(QSqlQuery& q) {
    return q.exec("CREATE TABLE IF NOT EXISTS events (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                  "utc TEXT, source TEXT, frame INTEGER, percent REAL, preview BLOB, label INTEGER DEFAULT 0)") &&
           q.exec("CREATE TABLE IF NOT EXISTS event_details(id INTEGER PRIMARY KEY, metadata BLOB)") &&
           q.exec("CREATE TRIGGER IF NOT EXISTS clear_event_details AFTER DELETE ON events "
                  "BEGIN DELETE FROM event_details WHERE id=OLD.id; END");
}

void releaseDatabase() {
    auto name=QString::number(quintptr(QThread::currentThreadId()));
    if (QSqlDatabase::contains(name)) QSqlDatabase::removeDatabase(name);
}

std::vector<bool> recordEvents(const std::vector<EventSample>& events) {
    std::vector<bool> saved(events.size(),false);
    std::vector<QByteArray> thumbnails(events.size());
    for(size_t i=0;i<events.size();++i){
        const auto& image=events[i].preview;
        if(!image.isNull()){
            QBuffer buffer(&thumbnails[i]);
            if(!buffer.open(QIODevice::WriteOnly) ||
               !image.scaled(480,360,Qt::KeepAspectRatio,Qt::SmoothTransformation).save(&buffer,"JPEG",80))
                continue;
        }
        saved[i]=true;
    }

    auto db=database();
    QSqlQuery row(db),details(db);
    if(!initEvents(row) || !db.transaction())return std::vector<bool>(events.size());
    const bool prepared=row.prepare("INSERT INTO events(utc,source,frame,percent,preview) VALUES(?,?,?,?,?)") &&
        details.prepare("INSERT INTO event_details VALUES(?,?)");
    if(!prepared){
        db.rollback();
        return std::vector<bool>(events.size());
    }
    for(size_t i=0;i<events.size();++i){
        if(!saved[i])continue;
        const auto& event=events[i];
        auto metadata=event.metadata;
        if(metadata.contains("eventSource"))metadata["source"]=metadata.take("eventSource");
        row.bindValue(0,metadata.value("utc"));
        row.bindValue(1,metadata.value("source"));
        row.bindValue(2,event.frame);
        row.bindValue(3,event.percent);
        row.bindValue(4,thumbnails[i]);
        if(row.exec()){
            details.bindValue(0,row.lastInsertId());
            details.bindValue(1,QJsonDocument::fromVariant(metadata).toJson(QJsonDocument::Compact));
            if(details.exec())continue;
        }
        db.rollback();
        return std::vector<bool>(events.size());
    }
    if(row.exec("INSERT OR IGNORE INTO trash(kind,ref,title,utc) SELECT 'events',id,source||' · '||utc,"
                "strftime('%Y-%m-%dT%H:%M:%fZ','now') FROM events WHERE id NOT IN "
                "(SELECT ref FROM trash WHERE kind='events') ORDER BY id DESC LIMIT -1 OFFSET 200") && db.commit())
        return saved;
    db.rollback();
    return std::vector<bool>(events.size());
}

bool recordEvent(const Pair& pair,double percent,bool preview) {
    return recordEvents({{preview ? pair.original : QImage{},pair.metadata,pair.frames,percent}}).front();
}

QVariantList Studio::events() {
    QSqlQuery q(database());
    QVariantList rows;
    if (!initEvents(q) || !q.exec("SELECT id,utc,source,frame,percent,length(preview),label,metadata FROM events "
                                 "LEFT JOIN event_details USING(id) WHERE id NOT IN (SELECT ref FROM trash WHERE kind='events') ORDER BY id DESC")) {
        emit notice("Não foi possível ler os eventos");
        return {};
    }
    while(q.next()) {
        const auto date=q.value(1).toDateTime().toLocalTime();
        const auto metadata=QJsonDocument::fromJson(q.value(7).toByteArray()).toVariant().toMap();
        rows.append(QVariantMap{{"key",q.value(0)},{"time",date.toString("dd/MM/yyyy HH:mm:ss")},
            {"day",date.date().toString(Qt::ISODate)},{"deviceId",metadata.value("deviceId").toString()},
            {"canLocate",metadata.contains("captureMs")},
            {"source",q.value(2)},{"frame",q.value(3)},{"percent",q.value(4)},
            {"picture",q.value(5).toInt()>0},{"label",q.value(6)}});
    }
    return rows;
}

QImage eventPreview(int id) {
    QSqlQuery q(database());
    q.prepare("SELECT preview FROM events WHERE id=?");
    q.addBindValue(id);
    if (!q.exec() || !q.next()) return {};
    return QImage::fromData(q.value(0).toByteArray(),"JPEG");
}

bool Studio::review(int id,int label) {
    if (label<0 || label>7) return false;
    QSqlQuery q(database());
    q.prepare("UPDATE events SET label=? WHERE id=?");
    q.addBindValue(label);
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected()==1;
}

bool Studio::clearEvents() {
    return moveToTrash("events",0);
}

QVariantMap eventMetadata(int id) {
    QSqlQuery q(database());
    if (!initEvents(q)) return {};
    q.prepare("SELECT utc,source,frame,metadata FROM events LEFT JOIN event_details USING(id) WHERE id=?");
    q.addBindValue(id);
    if (!q.exec() || !q.next()) return {};
    auto meta=QJsonDocument::fromJson(q.value(3).toByteArray()).toVariant().toMap();
    if (meta.isEmpty()) meta={{"source",q.value(1)},{"utc",q.value(0)},{"frame",q.value(2)},
                              {"position",-1},{"session","legacy"}};
    meta["event"]=id;
    return meta;
}
