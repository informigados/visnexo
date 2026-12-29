#include "studio.h"
#include "motion.h"
#include <QElapsedTimer>
#include <QDateTime>
#include <QDir>
#include <QSqlDatabase>
#include <QThread>
#include <QSaveFile>
#include <QSettings>
#ifdef _WIN32
#include <windows.h>
#endif
#ifdef Q_OS_MACOS
#include <QCoreApplication>
#include <QPermissions>
#endif
#include <QUuid>
#include <opencv2/imgproc.hpp>

QImage Images::requestImage(const QString& id, QSize* size, const QSize&) {
    if(id.startsWith("floor-plan/")){
        const auto image=floorPlanImage(id.section('/',1,1));
        if(size)*size=image.size();
        return image;
    }
    if (id.startsWith("photo/") || id.startsWith("thumb/")) {
        auto img=photoImage(id.section('/',1,1).toInt(),id.startsWith("thumb/"));
        if (size) *size=img.size();
        return img;
    }
    if (id.startsWith("preview/")) { if (size) *size=preview.size(); return preview; }
    if (id.startsWith("frozen/") || id.startsWith("sample/")) {
        auto img=id.startsWith("frozen/") ? frozen : sampleImage(id.section('/',1,1).toInt(),true);
        if (size) *size=img.size();
        return img;
    }
    if (id.startsWith("event/")) {
        auto preview=eventPreview(id.section('/',1).toInt());
        if (size) *size=preview.size();
        return preview;
    }
    auto img = id.startsWith("result-processed/") ? analyzed.processed :
        id.startsWith("result/") ? analyzed.original : id.startsWith("a") ? current.original : current.processed;
    if (id.startsWith("a/q") || id.startsWith("b/q")) {
        const int side=id.section('/',1,1).mid(1).toInt();
        if ((side==640 || side==1280 || side==1920 || side==3840) && std::max(img.width(),img.height())>side)
            img=img.scaled(side,side,Qt::KeepAspectRatio,Qt::FastTransformation);
    }
    if (size) *size = img.size();
    return img;
}

static bool validEventInterval(int value) {
    return value==0 || value==10 || value==30 || value==60 || value==300;
}
EventPolicy::EventPolicy() {
    QSettings settings;
    logging=settings.value("events/enabled",true).toBool();
    const int value=settings.value("events/intervalSeconds",30).toInt();
    if(validEventInterval(value)) seconds=value;
}
void EventPolicy::setEnabled(bool value) {
    if(logging.exchange(value)==value)return;
    QSettings().setValue("events/enabled",value);
    emit changed();
}
void EventPolicy::setInterval(int value) {
    if(!validEventInterval(value) || seconds.exchange(value)==value)return;
    QSettings().setValue("events/intervalSeconds",value);
    emit changed();
}

Studio::Studio(Images* provider,int id,std::shared_ptr<EventPolicy> policy,std::shared_ptr<EventWriter> writer)
    : images(provider),eventPolicy(policy ? policy : std::make_shared<EventPolicy>()),
      eventWriter(writer ? writer : std::make_shared<EventWriter>()),channel(id) {
    modelIndex=availableDetectors().value(0,2).toInt();
    const auto base=QString("channel/%1/events/").arg(channel);
    level=std::clamp(QSettings().value(base+"sensitivity",1).toInt(),0,2);
    thumbnails=QSettings().value(base+"preview",false).toBool();
    connect(&recorder,&visnexo::Recorder::status,this,&Studio::recording,Qt::QueuedConnection);
    connect(&recorder,&visnexo::Recorder::committed,this,&Studio::videoSaved,Qt::QueuedConnection);
    connect(&recorder,&visnexo::Recorder::secondaryCopyFinished,this,&Studio::secondaryCopyFinished,Qt::QueuedConnection);
    connect(&timer, &QTimer::timeout, this, &Studio::refresh);
    timer.setInterval(16);
}
void Studio::prioritizePreview(int intervalMs) {
    previewIntervalMs=std::clamp(intervalMs,16,250);
    updatePreviewInterval();
}

void Studio::updatePreviewInterval() {
    // The inference scheduler consumes the latest frame promoted by refresh().
    const int interval=aiEnabled ? 16 : previewIntervalMs;
    if(timer.interval()!=interval)timer.setInterval(interval);
}

Studio::~Studio() {
    stop();
    if (inference.joinable()) { inference.request_stop(); inference.join(); }
    if (motionCommand.joinable()) motionCommand.join();
    if (network.joinable()) network.join();
    if (worker.joinable()) worker.join();
    if (saver.joinable()) saver.join();
    if (photoWriter.joinable()) photoWriter.join();
    if (writer.joinable()) writer.join();
    if (exporter.joinable()) exporter.join();
    if (scanner.joinable()) scanner.join();
    if (timelineScanner.joinable()) timelineScanner.join();
    if (seeker.joinable()) seeker.join();
    const auto name = QString::number(quintptr(QThread::currentThreadId()));
    if (QSqlDatabase::contains(name)) QSqlDatabase::removeDatabase(name);
}
void Studio::stop() { worker.request_stop(); }

void Studio::camera(int index, int mode, QString name) {
    if (index < 0 || name.isEmpty()) return;
#ifdef Q_OS_MACOS
    const auto permission=QCoreApplication::instance()->checkPermission(QCameraPermission{});
    if(permission==Qt::PermissionStatus::Undetermined){
        QCoreApplication::instance()->requestPermission(QCameraPermission{},this,[this,index,mode,name](const QPermission& result){
            if(result.status()==Qt::PermissionStatus::Granted)camera(index,mode,name);
            else emit notice("Permita o acesso à câmera nas configurações do sistema.");
        });
        return;
    }
    if(permission==Qt::PermissionStatus::Denied){
        emit notice("Permita o acesso à câmera nas configurações do sistema.");
        return;
    }
#endif
    visnexo::Source s{{}, index};
    QStringList ids;
    if (visnexo::cameras(&ids).value(index)!=name) { emit notice("Atualize a lista de câmeras"); return; }
    s.fingerprint=ids.value(index);
    s.expectedName = name;
    s.fps=requestedRate;
    if (mode == 1) { s.width=640; s.height=480; }
    if (mode == 2) { s.width=1280; s.height=720; }
    if (mode == 4) { s.width=3840; s.height=2160; }
    if (mode == 3) { s.width=1920; s.height=1080; }
    begin(s);
}
void Studio::file(QUrl url) {
    openLocalVideo(url,0,false);
}
void Studio::fileAt(QUrl url,int frame) {
    openLocalVideo(url,frame,true);
}
void Studio::openLocalVideo(QUrl url,int frame,bool review) {
    const auto path = url.toLocalFile();
    if (frame<0 || !url.isLocalFile() || path.isEmpty() || !url.host().isEmpty() ||
        !QStringList{"mp4","avi","mov","mkv","webm","m4v"}.contains(QFileInfo(path).suffix().toLower())) {
        emit notice("Selecione um vídeo local compatível");
        return;
    }
    visnexo::Source input{path};
    input.startFrame=frame;
    input.reviewPlayback=review;
    begin(input);
}

static QImage wrapFrame(cv::Mat mat, QImage::Format format) {
    auto data = new cv::Mat(std::move(mat));
    return QImage(data->data, data->cols, data->rows, data->step, format,
                  [](void* p){delete static_cast<cv::Mat*>(p);}, data);
}

void Studio::begin(visnexo::Source source,QString id,QString name) {
    if (timer.isActive() || searching) return;
    const auto generation=++sourceGeneration;
    switching=false;
    requestedQuality=-1;
    currentSource=source;
    emit qualityChanged();
    emit ptzChanged(source.onvif.supportsPan(),source.onvif.supportsZoom(),ptzBusy);
    deviceId=id;
    deviceName=name;
    updateEventSourceName();
    emit registrationChanged(name);
    emit channelNameChanged();
    if (id.isEmpty()) emit recordingProfileLoaded({});
    received=presented=retries=analyses=0;
    inferenceMs=0;
    delays.clear();
    arrival=ended=firstFrameMs=-1;
    clock.start();
    motion=storageError=false;
    eventCount=0;
    eventProgress=std::make_shared<EventProgress>();
    images->current = pending = {};
    ++aiGeneration;
    images->analyzed={};
    emit aiResult({});
    priorMessage.clear();
    running = true;
    skipped = 0;
    message = "Abrindo fonte…";
    timer.start();
    refresh();
    captureSession=QUuid::createUuid().toString(QUuid::Id128);
    worker = std::jthread([this, source,name,generation,session=captureSession,progress=eventProgress](std::stop_token token) {
#ifdef _WIN32
        // Keep capture workers from starving the GUI when video decoding saturates the CPU.
        SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
#endif
        QString result;
        auto started = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
        const QString kind=QString("C%1 · ").arg(channel)+(!source.streamUrl.isEmpty() ? "Rede" : source.live() ? "Webcam" : "Arquivo")+(name.isEmpty() ? QString{} : " · "+name);
        visnexo::Motion detector;
        qint64 lastEventAttempt=-1;
        QElapsedTimer elapsed;
        elapsed.start();
        Pair last;
        cv::Mat previous;
        Profile prior;
        int lastEpoch=-1;
        std::vector<double> samples;
        try {
            result = visnexo::run(source, token, [&](visnexo::Frame frame) {

                const auto now=clock.elapsed();
                Profile params;
                auto utc=QDateTime::currentDateTimeUtc();
                int sensitivity,mode;
                bool preview;
                QString eventName,eventDevice;
                visnexo::Pipeline config;
                { std::lock_guard guard(lock); arrival=now; if(!received)firstFrameMs=now; ++received; params=profile; config=pipeline; sensitivity=level; mode=motionMode; preview=thumbnails;
                    eventName=eventSourceName; eventDevice=eventDeviceId; }
                if (lastEpoch!=config.epoch) {
                    lastEpoch=config.epoch;
                    detector={}; previous.release();
                }
                auto inputSize=frame.pixels.size();
                auto hidden=config.prepare(frame.pixels);
                auto size=frame.pixels.size();
                auto area=config.roi.pixels(size);
                auto change=config.motion ? detector.inspect(frame.pixels(area),elapsed.elapsed(),sensitivity,mode)
                                          : visnexo::Change{};
                auto t = std::chrono::steady_clock::now();
                if (params!=prior) previous.release();
                prior=params;
                auto processed=config.filters ? process(frame.pixels,params,previous) : frame.pixels;
                if (!hidden.empty()) processed(hidden).setTo(0);
                auto format=processed.channels()==1 ? QImage::Format_Grayscale8 : QImage::Format_BGR888;
                last = {wrapFrame(std::move(frame.pixels), QImage::Format_BGR888),
                        wrapFrame(std::move(processed), format), frame.count, frame.fps};
                last.arrival=now;
                last.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now()-t).count();
                if (samples.size()<10000) samples.push_back(last.ms);
                else samples[(frame.count-1)%10000] = last.ms;
                last.metadata={{"inputWidth",inputSize.width},{"inputHeight",inputSize.height},{"utc",utc.toString(Qt::ISODateWithMs)},{"source",kind},{"session",session},{"deviceId",eventDevice},
                    {"captureMs",now},
                    {"bitrateKbps",frame.bitrateKbps},
                    {"frame",frame.count},{"position",frame.positionMs},{"mode",mode},{"level",sensitivity}};
                for (const auto& region:change.regions) {
                    auto r=visnexo::project(region,area,size);
                    last.regions.append(QVariantMap{{"x",r.x},{"y",r.y},{"w",r.width},{"h",r.height}});
                }
                { std::lock_guard guard(lock); if (pipeline.epoch!=config.epoch) return; }
                recorder.push(last.original,config.filters ? last.processed : QImage{},now,change.active,lastEpoch,utc.toMSecsSinceEpoch());
                // Each channel throttles its own session. Recording still sees all motion.
                if(!source.reviewPlayback && change.newEvent && eventPolicy->accepts(now,lastEventAttempt)){
                    auto metadata=last.metadata;
                    metadata["source"]=QString("C%1 · %2").arg(channel).arg(eventName);
                    lastEventAttempt=now;
                    eventWriter->enqueue({preview ? last.original : QImage{},std::move(metadata),last.frames,change.percent},progress);
                }
                std::lock_guard guard(lock);
                if (pipeline.epoch!=config.epoch) return;
                if (pending.frames) ++skipped;
                motion=change.active;
                pending = last;
                message = !source.streamUrl.isEmpty() ? "Câmera de rede" : source.live() ? "Câmera ativa" : "Reproduzindo vídeo";
            }, [&](QString msg){ detector={}; previous.release();
                std::lock_guard guard(lock); ++retries; motion=false; message=msg; },visnexo::openDevice,
                [&](visnexo::Source& active,visnexo::Reader& reader,cv::Mat& probe,visnexo::CaptureFormat& format){
                    if(!applyQuality(active,reader,probe,format,generation))return false;
                    detector={};
                    previous.release();
                    return true;
                });
            if (last.frames) {
                std::sort(samples.begin(), samples.end());
                if (!recordSession(started, kind, last, skipped,
                                   samples[(samples.size()-1)/2], samples[(95*samples.size()-1)/100]))
                    result += " · Falha ao salvar sessão";
            }
        } catch (const std::exception&) { result = "Falha no processamento"; }
        std::lock_guard guard(lock);
        recorder.finish();
        releaseDatabase();
        motion=false;
        ended=clock.elapsed();
        running = false;
        message = result;
        QMetaObject::invokeMethod(this,[this,generation]{
            if(sourceGeneration==generation && timer.isActive())refresh();
        },Qt::QueuedConnection);
    });
}

void Studio::refresh() {
    QVariantMap state;
    {
        std::lock_guard guard(lock);
        const auto pendingEvents=eventProgress->pending.load();
        const auto savedEvents=eventProgress->saved.load();
        const bool failedEvents=eventProgress->failed.load()>0;
        if (!pending.frames && running && message==priorMessage &&
            savedEvents==eventCount && failedEvents==storageError) return;
        eventCount=savedEvents;
        storageError=failedEvents;
        priorMessage=message;
        if (pending.frames) {
            images->current = std::exchange(pending, Pair{});
            ++presented;
            delays.push_back(clock.elapsed()-images->current.arrival);
            if (delays.size()>240) delays.pop_front();
            ++revision;
        }
        const auto& p = images->current;
        state = {{"regions",p.regions},{"meta",p.metadata},{"activity",motion},{"eventCount",eventCount},{"storageError",storageError},{"running",running},{"message",message},{"frames",p.frames},{"skipped",skipped},
                 {"fps",p.fps},{"ms",p.ms},{"revision",revision},{"bitrateKbps",p.metadata.value("bitrateKbps",0)},
                 {"inputResolution",QString("%1 × %2").arg(p.metadata.value("inputWidth").toInt()).arg(p.metadata.value("inputHeight").toInt())},
                 {"width",p.original.width()},{"height",p.original.height()},
                 {"resolution",QString("%1 × %2").arg(p.original.width()).arg(p.original.height())}};
        if (!running) {
            timer.stop();
            if(pendingEvents && !eventPollScheduled){
                eventPollScheduled=true;
                QTimer::singleShot(200,this,[this]{
                    eventPollScheduled=false;
                    if(!timer.isActive())refresh();
                });
            }
        }
    }
    if(!timer.isActive() && switching){
        switching=false;
        emit qualityChanged();
    }
    emit updateView(state);
    analyze();
}

void Studio::save(QUrl folder) {
    if (!folder.isLocalFile() || !folder.host().isEmpty() || !images->current.frames) return;
    if (saver.joinable()) { emit notice("Salvamento em andamento"); return; }
    saver = std::jthread([this, p=images->current, dir=QDir(folder.toLocalFile())] {
        QString prefix = dir.filePath("Visnexo-" + QUuid::createUuid().toString(QUuid::Id128));
        auto write = [&](QString suffix, const QImage& image) {
            QSaveFile file(prefix + suffix);
            return file.open(QIODevice::WriteOnly) && image.save(&file, "PNG") && file.commit();
        };
        bool ok = write("-original.png",p.original) && write("-processada.png",p.processed);
        QMetaObject::invokeMethod(this,[this,ok]{
            saver.join();
            emit notice(ok ? "Duas imagens PNG salvas" : "Falha ao salvar o par de imagens");
        });
    });
}

void Studio::configure(int filter, int brightness, int contrast, int threshold) {
    Profile next{filter,brightness,contrast,threshold};
    std::lock_guard guard(lock);
    if (next.valid()) profile=next;
}
void Studio::selectFilter(int filter) {
    std::lock_guard guard(lock);
    auto next=profile;
    next.filter=filter;
    if(next.valid())profile=next;
}
void Studio::exportProfile(QUrl path) {
    emit notice(profile.save(path) ? "Perfil salvo" : "Falha ao salvar perfil");
}
QVariantList Studio::importProfile(QUrl path) {
    Profile next;
    if (!next.load(path)) { emit notice("Perfil inválido"); return {}; }
    return {next.filter,next.brightness,next.contrast,next.threshold};
}

void Studio::observe(int sensitivity, bool preview) {
    const auto base=QString("channel/%1/events/").arg(channel);
    sensitivity=std::clamp(sensitivity,0,2);
    QSettings settings;
    settings.setValue(base+"sensitivity",sensitivity);
    settings.setValue(base+"preview",preview);
    std::lock_guard guard(lock);
    level=sensitivity;
    thumbnails=preview;
}

QVariantMap Studio::eventOptions() {
    std::lock_guard guard(lock);
    return {{"sensitivity",level},{"preview",thumbnails}};
}

void Studio::updateEventSourceName() {
    auto name=QSettings().value(QString("channel/%1").arg(channel)).toString();
    if(name.isEmpty())name=deviceName;
    if(name.isEmpty())name=currentSource.onvif.identity.value("model").toString();
    if(name.isEmpty())name=currentSource.expectedName;
    if(name.isEmpty() && !currentSource.path.isEmpty())name=QFileInfo(currentSource.path).fileName();
    if(name.isEmpty() && !currentSource.streamUrl.isEmpty()){
        const QUrl url(currentSource.streamUrl);
        name=url.host();
        if(url.port()>0)name+=":"+QString::number(url.port());
    }
    if(name.isEmpty())name=QString("Canal %1").arg(channel);
    std::lock_guard guard(lock);
    eventSourceName=name.simplified().left(128);
    eventDeviceId=deviceId;
}

bool Studio::findCameraProfiles(QString address,QString user,QString password) {
    const auto endpoint=visnexo::cameraServiceAddress(address);
    const visnexo::CameraLogin login{user,password};
    if(searching || timer.isActive() || endpoint.isEmpty() || !login.valid())return false;
    searching=true;
    network=std::jthread([this,endpoint,login]{
        auto list=visnexo::deviceProfiles(endpoint,login);
        QMetaObject::invokeMethod(this,[this,list]{finishDiscovery(list);});
    });
    return true;
}

void Studio::discover() {
    if (searching || timer.isActive()) return;
    searching=true;
    network=std::jthread([this]{
        QList<QUrl> endpoints;
        auto list=visnexo::discover(&endpoints);
        QMetaObject::invokeMethod(this,[this,list,endpoints]{
            networkEndpoints=endpoints;
            finishDiscovery(list);
        });
    });
}

static QString hardwareLabel(const QVariantMap& details) {
    const auto manufacturer=details.value("manufacturer").toString();
    const auto model=details.value("model").toString();
    return model.startsWith(manufacturer,Qt::CaseInsensitive) ? model:(manufacturer+" "+model).trimmed();
}

void Studio::finishDiscovery(QList<visnexo::StreamProfile> list) {
    profiles=std::move(list);
    searching=false;
    QStringList names;
    for(const auto& profile:profiles){
        const auto hardware=hardwareLabel(profile.identity);
        const auto name=profile.identity.value("profile").toString();
        names<<(hardware.isEmpty() ? QString{}:hardware+" · ")+profile.title+
               (name.isEmpty() ? QString{}:" · "+name);
    }
    emit discovered(names);
}

QStringList Studio::discoveredEndpoints() const {
    QStringList addresses;
    for(const auto& endpoint:networkEndpoints)addresses<<endpoint.toString(QUrl::FullyEncoded);
    return addresses;
}

QVariantMap Studio::cameraDetails(int profile) {
    if(profile>=0 && profile>=profiles.size())return {};
    const auto& p=profile>=0 ? profiles.at(profile):currentSource.onvif;
    auto result=p.identity;
    const QUrl stream(profile<0 ? currentSource.streamUrl:QString{});
    const auto host=p.media.isEmpty() ? stream.host():p.media.host();
    if(!host.isEmpty()){
        result.insert("address",host);
        result.insert("protocol",!p.media.isEmpty() ? QString("ONVIF") :
            visnexo::hlsStream(stream) ? QString("HLS · ")+stream.scheme().toUpper() : stream.scheme().toUpper());
        const int port=!p.media.isEmpty() ? p.media.port() : stream.port();
        if(port>0)result.insert("port",port);
    } else if(profile<0 && !currentSource.expectedName.isEmpty()){
        result.insert("reportedName",currentSource.expectedName);
        result.insert("protocol","USB");
    } else if(profile<0 && !currentSource.path.isEmpty())result.insert("reportedName",QFileInfo(currentSource.path).fileName());
    if(p.width>0 && p.height>0)result.insert("profileSize",QString("%1 × %2").arg(p.width).arg(p.height));
    if(profile<0 && !stream.isEmpty()){
        std::lock_guard guard(lock);
        result.insert("gateway",currentSource.videoGateway);
        result.insert("connectionState",message);
        result.insert("reconnects",retries);
        if(firstFrameMs>=0)result.insert("firstFrameMs",firstFrameMs);
        if(running && arrival>=0)result.insert("lastFrameAgeMs",std::max<qint64>(0,captureElapsedMs()-arrival));
    }
    if(profile<0 && images->current.frames){
        const auto& metadata=images->current.metadata;
        result.insert("receivedSize",QString("%1 × %2").arg(metadata.value("inputWidth").toInt())
                                                     .arg(metadata.value("inputHeight").toInt()));
        if(images->current.fps>0)result.insert("receivedFps",images->current.fps);
        const auto bitrate=metadata.value("bitrateKbps").toDouble();
        if(bitrate>0)result.insert("bitrateKbps",bitrate);
    }
    return result;
}
void Studio::connectProfile(int index) {
    if (searching || timer.isActive() || index<0 || index>=profiles.size()) return;
    searching=true;
    network=std::jthread([this,profile=profiles.at(index)]() mutable {
        auto uri=visnexo::resolveStream(profile);
        if(!uri.isEmpty())profile=visnexo::completePtzProfile(std::move(profile));
        QMetaObject::invokeMethod(this,[this,uri,profile]{
            searching=false;
            emit connectionDone(!uri.isEmpty());
            if (uri.isEmpty()) { emit notice("Transmissão indisponível ou protegida"); return; }
            visnexo::Source s;
            s.streamUrl=uri;
            s.onvif=profile;
            s.alternatives=visnexo::matchingProfiles(profile,profiles);
            begin(s);
        });
    });
}

bool Studio::ptz(QString command) {
    const auto p=currentSource.onvif;
    const bool inverted=ptzPanInverted();
    if(switching || ptzBusy || !timer.isActive() || !images->current.frames || visnexo::ptzBody(p,command,inverted).isEmpty())return false;
    if (command!="stop" && (pipeline.hide || QUrl(currentSource.streamUrl).host()!=p.media.host()))return false;
    ptzBusy=true;
    emit ptzChanged(p.supportsPan(),p.supportsZoom(),true);
    motionCommand=std::jthread([this,p,command,inverted]{
        bool ok=visnexo::sendPtz(p,command,inverted);
        QMetaObject::invokeMethod(this,[this,ok,p]{
            ptzBusy=false;
            const auto& active=currentSource.onvif;
            emit ptzChanged(active.supportsPan(),active.supportsZoom(),false);
            if (!ok && active.media==p.media && active.token==p.token)
                emit notice("A câmera não confirmou o comando PTZ.");
        });
    });
    return true;
}

bool Studio::ptzPanInverted() const {
    return QSettings().value(QString("ptz/%1/invertPan").arg(channel),false).toBool();
}

void Studio::setPtzPanInverted(bool inverted) {
    if(inverted==ptzPanInverted())return;
    QSettings().setValue(QString("ptz/%1/invertPan").arg(channel),inverted);
    emit ptzPanInvertedChanged();
}

void Studio::setMotionMode(int value) {
    std::lock_guard guard(lock);
    motionMode=std::clamp(value,0,2);
}

void Studio::options(QVariantMap v) {
    visnexo::Pipeline p;
    p.zoom=std::clamp(v.value("zoom",100).toInt(),100,400);
    p.turn=std::clamp(v["turn"].toInt(),0,3);
    p.mirror=v["mirror"].toBool();
    p.hide=v["hide"].toBool();
    p.motion=v.value("motion",true).toBool();
    p.filters=v.value("filters",true).toBool();
    p.roi=visnexo::Zone::parse(v["roi"].toList());
    p.mask=visnexo::Zone::parse(v["mask"].toList());
    p.hz=std::clamp(v.value("hz",5).toInt(),1,30);
    p.confidence=std::clamp(v.value("confidence",35).toInt(),5,99);
    p.label=v["label"].toString();
    {
        std::lock_guard guard(lock);
        p.epoch=pipeline.epoch+1;
        pipeline=p;
        pending={};
        motion=false;
    }
    if (p.hide || timer.isActive()) {
        images->current={};
        priorMessage.clear();
        refresh();
    }
    enableAI(aiEnabled);
}
