#pragma once
#include "capture.h"
#include "filters.h"
#include "pipeline.h"
#include "recorder.h"
#include "event_writer.h"
#include <QElapsedTimer>
#include "network.h"
#include <QQuickImageProvider>
#include <QTimer>
#include <QUrl>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <memory>

QString storageRoot();
struct Pair {
    QImage original, processed;
    int frames = 0;
    double fps = 0, ms = 0;
    QVariantMap metadata;
    QVariantList regions;
    qint64 arrival=0;
};

class Images : public QQuickImageProvider {
public:
    Images() : QQuickImageProvider(Image) {}
    Pair current, analyzed;
    QImage frozen,preview;
    QImage requestImage(const QString& id, QSize* size, const QSize&) override;
};

class EventPolicy final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(int interval READ interval WRITE setInterval NOTIFY changed)
public:
    EventPolicy();
    bool enabled() const { return logging.load(); }
    int interval() const { return seconds.load(); }
    void setEnabled(bool value);
    void setInterval(int value);
    bool accepts(qint64 nowMs,qint64 lastSavedMs) const {
        return enabled() && (lastSavedMs<0 || nowMs-lastSavedMs>=interval()*1000LL);
    }
signals:
    void changed();
private:
    std::atomic_bool logging{true};
    std::atomic_int seconds{0};
};

class Studio : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool ptzPanInverted READ ptzPanInverted WRITE setPtzPanInverted NOTIFY ptzPanInvertedChanged)
public:
    bool ptzPanInverted() const;
    void setPtzPanInverted(bool inverted);
    Images* images;
    const std::shared_ptr<EventPolicy> eventPolicy;
    const std::shared_ptr<EventWriter> eventWriter;
    explicit Studio(Images* provider,int id=1,std::shared_ptr<EventPolicy> policy={},
                    std::shared_ptr<EventWriter> writer={});
    Q_INVOKABLE QVariantMap health();
    Q_INVOKABLE bool videoStalled();
    Q_INVOKABLE void prioritizePreview(int intervalMs);
    Q_INVOKABLE QVariantMap resources();
    Q_INVOKABLE bool report(QUrl file,QVariantList channels);
    Q_INVOKABLE QVariantList mosaicGroups() const;
    Q_INVOKABLE int defaultMosaicRotationSeconds() const;
    Q_INVOKABLE bool saveMosaicRotationSeconds(const QString& groupId,int seconds);
    Q_INVOKABLE QString saveMosaicGroup(QString id,QString name,QVariantList members);
    Q_INVOKABLE bool removeMosaicGroup(QString id);
    Q_INVOKABLE QVariantList floorPlans() const;
    Q_INVOKABLE QString importFloorPlan(QUrl file,QString name);
    Q_INVOKABLE QString createFloorPlan(QString name,int format);
    Q_INVOKABLE bool setFloorPlanScale(QString id,double width,double height);
    Q_INVOKABLE bool setFloorPlanLocation(QString id,QString site,QString level);
    Q_INVOKABLE bool renameFloorPlan(QString id,QString name);
    Q_INVOKABLE bool removeFloorPlan(QString id);
    Q_INVOKABLE QVariantList floorPlanPins(QString id) const;
    Q_INVOKABLE bool placeFloorPlanPin(QString id,int channel,double x,double y);
    Q_INVOKABLE bool removeFloorPlanPin(QString id,int channel);
    Q_INVOKABLE QVariantList floorPlanAreas(QString plan) const;
    Q_INVOKABLE QString saveFloorPlanArea(QString plan,QString id,QString name,double x,double y,double w,double h,int kind=0);
    Q_INVOKABLE bool removeFloorPlanArea(QString plan,QString id);
    Q_INVOKABLE bool saveRecordingProfile(QVariantMap values);
    Q_INVOKABLE QString registeredName() const { return deviceName; }
    Q_INVOKABLE QVariantList savedDevices();
    Q_INVOKABLE bool saveDevice(QString name);
    Q_INVOKABLE bool openDevice(QString id);
    Q_INVOKABLE bool forgetDevice(QString id);
    Q_INVOKABLE void stream(QUrl url);
    Q_INVOKABLE bool openCameraStream(QString address,QString preset,int channel,bool secondary,QString user,QString password);
    Q_INVOKABLE bool findCameraProfiles(QString address,QString user,QString password);
    Q_INVOKABLE bool record(QUrl folder,QVariantMap options);
    Q_INVOKABLE QVariantMap recordingForEvent(int id);
    Q_INVOKABLE void scanRecordingDay(const QString& date,int channel);
    Q_INVOKABLE bool retryRecordingCopy(QUrl file);
    Q_INVOKABLE QUrl recordingFolder(bool secondary) const;
    Q_INVOKABLE QVariantMap recordingSpace(QUrl folder) const;
    Q_INVOKABLE bool saveRecordingFolder(QUrl folder,bool secondary);
    Q_INVOKABLE void pauseRecording(bool value) { recorder.pause(value); }
    Q_INVOKABLE void endRecording() { recorder.finish(); }
    Q_INVOKABLE void seekRecording(QUrl file,int frame);
    Q_INVOKABLE void fileAt(QUrl file,int frame);
    Q_INVOKABLE void trimRecording(QUrl file,QUrl folder,int start,int end);
    Q_INVOKABLE void scan(QUrl folder);
    Q_INVOKABLE void exportRecording(QUrl file,QUrl folder);
    Q_INVOKABLE QString aliasName() const;
    Q_INVOKABLE QString channelName() const;
    Q_INVOKABLE void renameChannel(QString name);
    Q_INVOKABLE QVariantMap cameraDetails(int profile=-1);
    Q_INVOKABLE QStringList discoveredEndpoints() const;
    Q_INVOKABLE void usbRate(int fps) { requestedRate=std::clamp(fps,0,60); }
    ~Studio();
    Q_INVOKABLE QStringList devices() const { return visnexo::cameras(); }
    Q_INVOKABLE QVariantMap streamOptions() const;
    Q_INVOKABLE bool switchQuality(int index);
    Q_INVOKABLE void camera(int index, int mode, QString name);
    Q_INVOKABLE void discover();
    Q_INVOKABLE bool ptz(QString command);
    Q_INVOKABLE void connectProfile(int index);
    Q_INVOKABLE void options(QVariantMap values);
    Q_INVOKABLE QStringList modelLabels(bool alternate) const;
    Q_INVOKABLE QVariantList availableDetectors() const;
    Q_INVOKABLE int selectedDetector() const { return modelIndex; }
    Q_INVOKABLE void selectDetector(int index);
    Q_INVOKABLE bool snapshot(QString name,QString album,bool processed);
    Q_INVOKABLE QVariantList photos();
    Q_INVOKABLE bool editPhotos(QVariantList keys,QString title,QString album);
    Q_INVOKABLE bool exportPhoto(int id,QUrl folder);
    Q_INVOKABLE void enableAI(bool enabled);
    Q_INVOKABLE QVariantList trash();
    Q_INVOKABLE bool moveToTrash(QString kind,int key);
    Q_INVOKABLE bool trashFile(QUrl url);
    Q_INVOKABLE bool changeTrash(int key,bool permanent);
    Q_INVOKABLE void observe(int level, bool previews);
    Q_INVOKABLE QVariantMap eventOptions();
    Q_INVOKABLE void setMotionMode(int value);
    Q_INVOKABLE QVariantMap freeze(int eventId);
    Q_INVOKABLE QVariantMap loadSample(int id);
    Q_INVOKABLE void discard();
    Q_INVOKABLE void storeSample(QVariantList boxes, QString site, QString notes, int split, bool negative);
    Q_INVOKABLE QVariantList samples();
    Q_INVOKABLE bool deleteSample(int id);
    Q_INVOKABLE void exportSamples(QUrl file, QVariantList ids, bool includeImages);
    Q_INVOKABLE QStringList classes() const;
    Q_INVOKABLE QVariantList events();
    Q_INVOKABLE bool review(int id, int label);
    Q_INVOKABLE bool clearEvents();
    Q_INVOKABLE void file(QUrl url);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void save(QUrl folder);
    Q_INVOKABLE QVariantList history();
    Q_INVOKABLE bool clearHistory();
    Q_INVOKABLE bool dark() const;
    Q_INVOKABLE void setDark(bool value);
    Q_INVOKABLE QStringList filters() const { return Profile::names(); }
    Q_INVOKABLE void configure(int filter, int brightness, int contrast, int threshold);
    Q_INVOKABLE void selectFilter(int filter);
    Q_INVOKABLE void exportProfile(QUrl path);
    Q_INVOKABLE QVariantList importProfile(QUrl path);
signals:
    void qualityChanged();
    void registrationChanged(QString name);
    void channelNameChanged();
    void recordingProfileLoaded(QVariantMap values);
    void profileLoaded(QVariantMap values);
    void photoSaved(bool ok);
    void recording(QString text,bool active);
    void secondaryCopyFinished(QUrl file,bool copied);
    void previewReady(QUrl file,int index,int count,double fps);
    void trimmed(QUrl file);
    void listing(QVariantList files);
    void recordingDayListed(QVariantMap day);
    void videoSaved(QUrl file);
    void aiResult(QVariantMap result);
    void updateView(QVariantMap state);
    void ptzChanged(bool pan,bool zoom,bool moving);
    void ptzPanInvertedChanged();
    void discovered(QStringList names);
    void connectionDone(bool resolved);
    void sampleSaved(bool ok, QString message);
    void exported(bool ok);
    void notice(QString message);
private:
    int channel,requestedRate=0;
    visnexo::Recorder recorder;
    std::jthread scanner,timelineScanner,exporter,seeker;
    bool seeking=false;
    QUrl requestedFile;
    int requestedIndex=0;
    bool scanning=false,exportingVideo=false;
    visnexo::Pipeline pipeline,job;
    QElapsedTimer lastRequest;
    QString priorMessage;
    void analyze();
    int modelIndex=0,jobModel=0;
    bool photoBusy=false;
    std::jthread photoWriter;
    bool aiEnabled=false, aiBusy=false;
    int aiGeneration=0,aiRevision=-1,aiResultId=0;
    std::mutex aiLock;
    std::condition_variable_any workAvailable;
    Pair requested;
    int requestGeneration=0;
    void inferenceLoop(std::stop_token stop);
    std::jthread inference;
    void begin(visnexo::Source source,QString id={},QString name={});
    visnexo::Source currentSource;
    bool switching=false;
    int requestedQuality=-1;
    quint64 sourceGeneration=0;
    bool applyQuality(visnexo::Source&,visnexo::Reader&,cv::Mat&,visnexo::CaptureFormat&,quint64);
    void finishQuality(quint64 generation,bool ok,visnexo::Source source);
    QString deviceId,deviceName;
    QElapsedTimer clock;
    qint64 arrival=-1,ended=-1,firstFrameMs=-1;
    int received=0,presented=0,retries=0,analyses=0;
    double inferenceMs=0;
    std::deque<qint64> delays;
    void refresh();
    std::mutex lock;
    Profile profile;
    Pair pending;
    bool running = false;
    QString message = "Aguardando fonte";
    int skipped = 0, revision = 0;
    qint64 captureElapsedMs() const;
    void updatePreviewInterval();
    int previewIntervalMs=16;
    bool captureStalled(qint64 gap) const;
    QTimer timer;
    QVariantMap draft;
    std::jthread writer;
    bool writing=false;
    int motionMode=0;
    int level=1, eventCount=0;
    std::shared_ptr<EventProgress> eventProgress=std::make_shared<EventProgress>();
    bool eventPollScheduled=false;
    bool thumbnails=false, motion=false, storageError=false, searching=false;
    QString eventSourceName;
    QString eventDeviceId;
    QString captureSession;
    void openLocalVideo(QUrl file,int frame,bool review);
    void updateEventSourceName();
    QList<visnexo::StreamProfile> profiles;
    QList<QUrl> networkEndpoints;
    void finishDiscovery(QList<visnexo::StreamProfile> list);
    bool ptzBusy=false;
    std::jthread worker, saver, network, motionCommand;
};
bool recordSession(QString started, QString source, const Pair& pair, int skipped, double median, double p95);
bool recordEvent(const Pair& pair, double percent, bool preview);
QImage sampleImage(int id, bool thumbnail=false);
QVariantMap eventMetadata(int id);
QImage eventPreview(int id);
void releaseDatabase();
QImage photoImage(int id,bool small);
QImage floorPlanImage(const QString& id);
