#include "recording_index.h"
#include "channels.h"
#include <QDir>
#include <QDateTime>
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
        auto db=database();
        QSqlQuery q(db);
        const bool timed=s.utcStart>0 && s.channel>0;
        const bool timeSchema=!timed || (q.exec("CREATE TABLE IF NOT EXISTS recording_times("
                           "path TEXT PRIMARY KEY,channel INTEGER NOT NULL,start_utc INTEGER NOT NULL,end_utc INTEGER NOT NULL)") &&
                     q.exec("CREATE INDEX IF NOT EXISTS recording_time_channel ON recording_times(channel,end_utc)"));
        if(timeSchema && prepare(q,"INSERT INTO recording_segments VALUES(?,?,?,?,?,?,?,?,?,?)") && (!timed || db.transaction())){
            for(const auto& value:QVariantList{QDir::cleanPath(s.path),QFileInfo(s.path).absolutePath(),s.session,s.device,
                s.firstMs,s.lastMs,s.fps,s.frames,s.destination,s.destination.isEmpty() ? NoCopy:CopyPending})
                q.addBindValue(value);
            saved=q.exec();
            if(timed){
                if(saved && q.prepare("INSERT INTO recording_times VALUES(?,?,?,?)")){
                    q.addBindValue(QDir::cleanPath(s.path));
                    q.addBindValue(s.channel);
                    q.addBindValue(s.utcStart);
                    q.addBindValue(s.utcStart+s.lastMs-s.firstMs+1);
                    saved=q.exec();
                }else saved=false;
                if(saved) saved=db.commit();
                if(!saved) db.rollback();
            }
        }
    }
    releaseDatabase();
    return saved;
}

QVariantMap recordingDay(const QString& date,int channel) {
    const auto day=QDate::fromString(date,Qt::ISODate);
    const auto start=day.startOfDay();
    const auto end=day.addDays(1).startOfDay();
    if(!start.isValid() || !end.isValid() || end<=start || channel<1 || channel>channelCount)return {{"state","invalid"}};
    auto db=database();
    const auto from=start.toMSecsSinceEpoch(),to=end.toMSecsSinceEpoch();
    QVariantList segments;
    QVariantMap result{{"state","ready"},{"from",from},{"to",to},{"segments",segments}};
    if(!db.isOpen())return {{"state","unavailable"}};
    if(!db.tables().contains("recording_times"))return result;
    QSqlQuery q(db);
    if(!q.prepare("SELECT t.path,t.start_utc,t.end_utc,s.fps,s.frames FROM recording_times t "
                  "JOIN recording_segments s ON s.path=t.path WHERE t.channel=? AND t.end_utc>? "
                  "AND t.start_utc<? ORDER BY t.start_utc,t.path LIMIT 2001"))return {{"state","unavailable"}};
    q.addBindValue(channel);
    q.addBindValue(from);
    q.addBindValue(to);
    if(!q.exec())return {{"state","unavailable"}};
    while(q.next()){
        if(segments.size()==2000){result["limited"]=true;break;}
        segments.append(QVariantMap{{"url",QUrl::fromLocalFile(q.value(0).toString())},
            {"start",q.value(1)},{"end",q.value(2)},{"fps",q.value(3)},{"frames",q.value(4)}});
    }
    q.finish();
    for(auto& item:segments){
        auto segment=item.toMap();
        const QFileInfo file(segment.value("url").toUrl().toLocalFile());
        segment["name"]=file.fileName();
        segment["online"]=file.isFile();
        item=segment;
    }
    result["segments"]=segments;
    return result;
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
