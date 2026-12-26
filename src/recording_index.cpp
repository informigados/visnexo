#include "recording_index.h"
#include "studio.h"
#include <QDir>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlQuery>

QSqlDatabase database();

namespace visnexo {
static bool prepare(QSqlQuery& query,const QString& sql) {
    return query.exec("CREATE TABLE IF NOT EXISTS recording_segments("
                      "path TEXT PRIMARY KEY,directory TEXT NOT NULL,session TEXT NOT NULL,device TEXT,"
                      "first_ms INTEGER,last_ms INTEGER,fps INTEGER,frames INTEGER,destination TEXT,copy_state INTEGER)") &&
           query.exec("CREATE INDEX IF NOT EXISTS recording_session ON recording_segments(session,first_ms)") &&
           query.exec("CREATE INDEX IF NOT EXISTS recording_directory ON recording_segments(directory)") &&
           query.prepare(sql);
}

bool indexRecording(const RecordingSegment& s) {
    bool saved=false;
    {
        QSqlQuery q(database());
        if(prepare(q,"INSERT INTO recording_segments VALUES(?,?,?,?,?,?,?,?,?,?)")){
            for(const auto& value:QVariantList{QDir::cleanPath(s.path),QFileInfo(s.path).absolutePath(),s.session,s.device,
                s.firstMs,s.lastMs,s.fps,s.frames,s.destination,s.destination.isEmpty() ? NoCopy:CopyPending})
                q.addBindValue(value);
            saved=q.exec();
        }
    }
    releaseDatabase();
    return saved;
}
void finishRecordingCopy(const QString& path,bool copied) {
    {
        QSqlQuery q(database());
        if(prepare(q,"UPDATE recording_segments SET copy_state=? WHERE path=? AND copy_state=?")){
            q.addBindValue(copied ? CopyComplete:CopyFailed);
            q.addBindValue(QDir::cleanPath(path));
            q.addBindValue(CopyPending);
            q.exec();
        }
    }
    releaseDatabase();
}
void recoverPendingCopies() {
    QSqlQuery q(database());
    if(prepare(q,"UPDATE recording_segments SET copy_state=? WHERE copy_state=?")){
        q.addBindValue(CopyFailed);
        q.addBindValue(CopyPending);
        q.exec();
    }
}
QString claimRecordingCopy(const QString& path) {
    QSqlQuery q(database());
    if(!prepare(q,"UPDATE recording_segments SET copy_state=? WHERE path=? AND copy_state=? RETURNING destination"))return {};
    q.addBindValue(CopyPending);
    q.addBindValue(QDir::cleanPath(path));
    q.addBindValue(CopyFailed);
    return q.exec() && q.next() ? q.value(0).toString():QString{};
}
QVariantMap recordingCopies(const QString& directory) {
    QVariantMap states;
    QSqlQuery q(database());
    if(!prepare(q,"SELECT path,copy_state FROM recording_segments WHERE directory=?"))return states;
    q.addBindValue(QDir(directory).absolutePath());
    if(q.exec())while(q.next())states.insert(q.value(0).toString(),q.value(1));
    return states;
}
QVariantMap indexedRecording(const QString& session,qint64 offset) {
    QSqlQuery q(database());
    if(!prepare(q,"SELECT path,first_ms,fps,frames FROM recording_segments "
                  "WHERE session=? AND first_ms<=? AND last_ms>=? LIMIT 2"))return {{"state","unavailable"}};
    q.addBindValue(session);
    q.addBindValue(offset);
    q.addBindValue(offset);
    if(!q.exec())return {{"state","unavailable"}};
    if(!q.next())return {{"state","missing"}};
    const auto path=q.value(0).toString();
    const auto elapsed=offset-q.value(1).toLongLong();
    const int fps=q.value(2).toInt(),frames=q.value(3).toInt();
    if(q.next())return {{"state","ambiguous"}};
    if(frames<1 || fps<1 || !QFileInfo(path).isFile())return {{"state","offline"}};
    const auto frame=std::clamp<qint64>(elapsed*fps/1000,0,frames-1);
    return {{"state","ready"},{"url",QUrl::fromLocalFile(path)},{"frame",frame}};
}
}
