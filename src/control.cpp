#include "studio.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QJsonDocument>
#include <QDateTime>
#include <QThread>
#include <QSaveFile>
#include <QFile>
#include <QUuid>
#ifdef Q_OS_WIN
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#ifdef Q_OS_MACOS
#include <mach/mach.h>
#else
#include <unistd.h>
#endif
#endif

QSqlDatabase database();
QByteArray protectDeviceCatalog(QByteArray bytes,bool encrypt);
namespace {
constexpr qint64 stalledAfterMs=3000;
QSqlQuery catalog() {
    QSqlQuery q(database());
    q.exec("CREATE TABLE IF NOT EXISTS devices(id TEXT PRIMARY KEY, payload BLOB NOT NULL)");
    return q;
}
QVariantMap decode(const QSqlQuery& q) {
    auto map=QJsonDocument::fromJson(protectDeviceCatalog(q.value(1).toByteArray(),false)).toVariant().toMap();
    if (map["id"]!=q.value(0) || map["version"].toInt()!=1) return {};
    return map;
}
QVariantMap readDevice(const QString& id) {
    auto q=catalog();
    q.prepare("SELECT id,payload FROM devices WHERE id=?");
    q.addBindValue(id);
    if (!q.exec() || !q.next()) return {};
    return decode(q);
}
bool writeDevice(const QVariantMap& values,bool create=false) {
    auto blob=protectDeviceCatalog(QJsonDocument::fromVariant(values).toJson(QJsonDocument::Compact),true);
    if (blob.isEmpty()) return false;
    auto q=catalog();
    q.prepare(create ? "INSERT INTO devices(payload,id) VALUES(?,?)" :
                       "UPDATE devices SET payload=? WHERE id=?");
    q.addBindValue(blob);
    q.addBindValue(values.value("id"));
    return q.exec() && q.numRowsAffected()==1;
}
QVariantMap encodeProfile(const visnexo::StreamProfile& p){
    return {{"media",p.media.toString()},{"ptz",p.ptz.toString()},{"token",p.token},
        {"pan",p.pan},{"zoom",p.zoom},{"sensor",p.sensor},{"bounds",p.bounds},
        {"width",p.width},{"height",p.height},{"title",p.title},
        {"continuousPan",p.continuousPan},{"continuousZoom",p.continuousZoom},{"ptzConfiguration",p.ptzConfiguration},
        {"panVelocitySpace",p.panVelocitySpace},{"zoomVelocitySpace",p.zoomVelocitySpace},
        {"localUser",p.login.user},{"localPassword",p.login.password},{"identity",p.identity}};
}
visnexo::StreamProfile decodeProfile(const QVariantMap& m){
    return {QUrl(m.value("media").toString()),m.value("token").toString(),m.value("title").toString(),
        QUrl(m.value("ptz").toString()),m.value("pan").toBool(),m.value("zoom").toBool(),
        m.value("sensor").toString(),m.value("bounds").toString(),m.value("width").toInt(),m.value("height").toInt(),
        m.value("continuousPan").toBool(),m.value("continuousZoom").toBool(),m.value("ptzConfiguration").toString(),
        m.value("panVelocitySpace").toString(),m.value("zoomVelocitySpace").toString(),
        {m.value("localUser").toString(),m.value("localPassword").toString()},m.value("identity").toMap()};
}
QVariantList rect(visnexo::Zone z) { return {z.x,z.y,z.w,z.h}; }
}

QVariantList Studio::savedDevices() {
    auto q=catalog();
    QVariantList rows;
    if (q.exec("SELECT id,payload FROM devices ORDER BY rowid DESC")) while(q.next()) {
        auto v=decode(q);
        rows.append(QVariantMap{{"id",q.value(0)},{"name",v.value("name","Cadastro ilegível")},
            {"kind",v.value("kind","Bloqueado")},{"masked",v.value("hide",false)},{"valid",!v.isEmpty()}});
    }
    return rows;
}
bool Studio::saveDevice(QString name) {
    name=name.simplified();
    if (switching || name.isEmpty() || name.size()>48 || !images->current.frames) return false;
    const auto& s=currentSource;
    if (s.live() && s.streamUrl.isEmpty() && s.fingerprint.isEmpty()) return false;
    QString id=deviceId.isEmpty() ? QUuid::createUuid().toString(QUuid::Id128) : deviceId;
    auto p=pipeline;
    QVariantMap v{{"version",1},{"id",id},{"name",name},
        {"kind",!s.live() ? "Vídeo" : s.streamUrl.isEmpty() ? "USB" : "Rede"},
        {"path",s.path},{"url",s.streamUrl},{"usb",s.fingerprint},{"usbName",s.expectedName},{"width",s.width},{"height",s.height},{"fps",s.fps},
        {"turn",p.turn},{"zoom",p.zoom},{"mirror",p.mirror},{"motion",p.motion},{"filters",p.filters},
        {"hide",p.hide},{"mask",rect(p.mask)},{"roi",rect(p.roi)},{"confidence",p.confidence},
        {"hz",p.hz},{"label",p.label},{"model",modelIndex},{"mode",motionMode},{"level",level},
        {"filter",profile.filter},{"brightness",profile.brightness},{"contrast",profile.contrast},{"threshold",profile.threshold}};
    if(s.videoGateway)v["videoGateway"]=true;
    if(!s.onvif.token.isEmpty()){
        v["onvif"]=encodeProfile(s.onvif);
        QVariantList profilesForSensor;
        for(const auto& p:s.alternatives)profilesForSensor.append(encodeProfile(p));
        v["alternatives"]=profilesForSensor;
    }
    if (!deviceId.isEmpty()) {
        auto old=readDevice(id);
        if (old.isEmpty()) return false;
        if (old.contains("record")) v["record"]=old["record"];
    }
    if (!writeDevice(v,deviceId.isEmpty())) return false;
    deviceName=name;
    deviceId=id;
    updateEventSourceName();
    emit registrationChanged(name);
    emit channelNameChanged();
    return true;
}
bool Studio::saveRecordingProfile(QVariantMap v) {
    if (deviceId.isEmpty() || recorder.stats()["recording"].toBool()) return false;
    auto row=readDevice(deviceId);
    if (row.isEmpty()) return false;
    QVariantMap clean;
    auto integer=[&](QString key,int lo,int hi) {
        bool ok=false;
        int n=v.value(key).toInt(&ok);
        if (!ok || n<lo || n>hi) return false;
        clean[key]=n;
        return true;
    };
    if (!integer("mode",0,3) || !integer("pre",0,10) || !integer("post",1,60) ||
        !integer("from",0,1439) || !integer("to",0,1439) ||
        !integer("fps",5,30) || !integer("side",0,1280) || !integer("seconds",60,1800) ||
        !QList<int>{5,10,15,25,30}.contains(clean["fps"].toInt()) ||
        !QList<int>{0,640,1280}.contains(clean["side"].toInt()) ||
        !QList<int>{60,300,900,1800}.contains(clean["seconds"].toInt())) return false;
    clean["processed"]=v.value("processed").toBool();
    row["record"]=clean;
    return writeDevice(row);
}
bool Studio::forgetDevice(QString id) {
    auto q=catalog();
    q.prepare("DELETE FROM devices WHERE id=?");
    q.addBindValue(id);
    if (!q.exec() || q.numRowsAffected()!=1) return false;
    auto root=qobject_cast<Studio*>(parent());
    if (!root) root=this;
    auto list=root->findChildren<Studio*>();
    list.append(root);
    for(auto c:list) if(c->deviceId==id) {
        c->deviceId.clear(); c->deviceName.clear(); c->updateEventSourceName();
        emit c->registrationChanged({}); emit c->channelNameChanged();
    }
    return true;
}
bool Studio::openDevice(QString id) {
    if (timer.isActive() || searching || recorder.stats()["recording"].toBool()) return false;
    auto v=readDevice(id);
    if (v.isEmpty() || !v.contains("hide") || v["mask"].toList().size()!=4) return false;
    visnexo::Source s;
    s.path=v["path"].toString();
    s.streamUrl=v["url"].toString();
    s.videoGateway=!s.streamUrl.isEmpty() && v.value("videoGateway").toBool();
    s.fingerprint=v["usb"].toString();
    s.expectedName=v.take("usbName").toString();
    s.width=v["width"].toInt();
    s.height=v["height"].toInt();
    s.fps=v["fps"].toInt();
    if (s.live() && s.streamUrl.isEmpty() && s.fingerprint.isEmpty()) return false;
    if (!s.streamUrl.isEmpty() && !visnexo::localStream(QUrl(s.streamUrl))) return false;
    auto device=v.take("onvif").toMap();
    auto alternatives=v.take("alternatives").toList();
    if(!device.isEmpty() && !s.streamUrl.isEmpty() && QUrl(device["media"].toString()).host()==QUrl(s.streamUrl).host()){
        s.onvif=decodeProfile(device);
        QList<visnexo::StreamProfile> all;
        for(const auto& entry:alternatives)all.append(decodeProfile(entry.toMap()));
        s.alternatives=visnexo::matchingProfiles(s.onvif,all);
    }
    enableAI(false);
    images->current={};
    selectDetector(v["model"].toInt());
    setMotionMode(v["mode"].toInt());
    observe(v["level"].toInt(),thumbnails);
    configure(v["filter"].toInt(),v["brightness"].toInt(),v["contrast"].toInt(),v["threshold"].toInt());
    options(v);
    v.remove("url");
    v.remove("path");
    v.remove("usb");
    emit recordingProfileLoaded(v.take("record").toMap());
    emit profileLoaded(v);
    begin(s,id,v["name"].toString());
    return true;
}

qint64 Studio::captureElapsedMs() const {
    return ended>=0 ? ended : clock.isValid() ? clock.elapsed() : 0;
}

bool Studio::videoStalled() {
    std::lock_guard guard(lock);
    return captureStalled(captureElapsedMs()-std::max<qint64>(arrival,0));
}
bool Studio::captureStalled(qint64 gap) const {
    const bool openingHls=arrival<0 && visnexo::hlsStream(QUrl(currentSource.streamUrl));
    return running && gap>=(openingHls ? visnexo::hlsOpenTimeoutMs : stalledAfterMs);
}

QVariantMap Studio::health() {
    std::lock_guard guard(lock);
    auto data=recorder.stats();
    const auto elapsed=captureElapsedMs();
    const auto gap=elapsed-std::max<qint64>(arrival,0);
    auto sorted=delays;
    std::sort(sorted.begin(),sorted.end());
    auto percentile=[&](int n){return sorted.empty() ? qint64(0) : sorted[(n*sorted.size()-1)/100];};
    auto rate=[&](int count){return elapsed>0 ? count*1000./elapsed : 0.;};
    data.insert(QVariantMap{{"channel",channel},{"running",running},{"elapsedMs",elapsed},
        {"received",received},{"delivered",presented},{"skipped",skipped},{"retries",retries},
        {"captureFps",rate(received)},{"deliveryFps",rate(presented)},{"p50Ms",percentile(50)},{"p95Ms",percentile(95)},
        {"gapMs",gap},{"stalled",captureStalled(gap)},{"ai",aiEnabled},{"analyses",analyses},
        {"inferenceMs",inferenceMs},{"masked",pipeline.hide},{"storageError",eventProgress->failed.load()>0},
        {"eventPending",eventProgress->pending.load()},{"eventSaved",eventProgress->saved.load()},
        {"eventFailed",eventProgress->failed.load()},
        {"ready",bool(images->current.frames)},{"registered",!deviceId.isEmpty()}});
    return data;
}
QVariantMap Studio::resources() {
#ifdef Q_OS_WIN
    PROCESS_MEMORY_COUNTERS mem{};
    GetProcessMemoryInfo(GetCurrentProcess(),&mem,sizeof(mem));
    FILETIME created,exit,kernel,user;
    static QElapsedTimer sample;
    static quint64 prior=0;
    static double percent=-1;
    if ((!sample.isValid() || sample.elapsed()>=500) &&
        GetProcessTimes(GetCurrentProcess(),&created,&exit,&kernel,&user)) {
        auto ticks=[](FILETIME v){return (quint64(v.dwHighDateTime)<<32)+v.dwLowDateTime;};
        auto total=ticks(kernel)+ticks(user);
        if (sample.isValid()) percent=(total-prior)/100./sample.elapsed()/std::max(1,QThread::idealThreadCount());
        prior=total;
        sample.start();
    }
    return {{"cpu",percent},{"memoryMiB",mem.WorkingSetSize/1048576.},{"peakMiB",mem.PeakWorkingSetSize/1048576.}};
#else
    static QElapsedTimer sample;
    static qint64 previous=0;
    static double percent=-1;
    struct rusage usage{};
    double memory=-1,peak=-1;
    if(getrusage(RUSAGE_SELF,&usage)==0){
        auto micros=[](const timeval& time){return qint64(time.tv_sec)*1000000+time.tv_usec;};
        const auto total=micros(usage.ru_utime)+micros(usage.ru_stime);
        if(!sample.isValid() || sample.elapsed()>=500){
            if(sample.isValid())percent=(total-previous)/10./sample.elapsed()/std::max(1,QThread::idealThreadCount());
            previous=total;
            sample.start();
        }
#ifdef Q_OS_MACOS
        peak=usage.ru_maxrss/1048576.;
#else
        peak=usage.ru_maxrss/1024.;
#endif
    }
#ifdef Q_OS_MACOS
    mach_task_basic_info_data_t info{};
    mach_msg_type_number_t count=MACH_TASK_BASIC_INFO_COUNT;
    if(task_info(mach_task_self(),MACH_TASK_BASIC_INFO,reinterpret_cast<task_info_t>(&info),&count)==KERN_SUCCESS)
        memory=info.resident_size/1048576.;
#elif defined(Q_OS_LINUX)
    QFile statm("/proc/self/statm");
    if(statm.open(QIODevice::ReadOnly)){
        bool ok=false;
        const auto pages=statm.read(128).split(' ').value(1).toLongLong(&ok);
        const auto pageSize=sysconf(_SC_PAGESIZE);
        if(ok && pageSize>0)memory=double(pages)*pageSize/1048576.;
    }
#endif
    return {{"cpu",percent},{"memoryMiB",memory},{"peakMiB",peak}};
#endif
}
bool Studio::report(QUrl url,QVariantList channels) {
    if (!url.isLocalFile() || !url.host().isEmpty() || !url.toLocalFile().endsWith(".json",Qt::CaseInsensitive)) return false;
    QVariantList rows;
    for (auto item:channels) {
        auto c=qobject_cast<Studio*>(item.value<QObject*>());
        if (!c) return false;
        rows.append(c->health());
    }
    if (rows.isEmpty()) return false;
    QVariantMap data{{"utc",QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
                     {"process",resources()},{"channels",rows}};
    auto bytes=QJsonDocument::fromVariant(data).toJson();
    QSaveFile file(url.toLocalFile());
    return file.open(QIODevice::WriteOnly) && file.write(bytes)==bytes.size() && file.commit();
}
