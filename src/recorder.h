#pragma once
#include <QImage>
#include <QUrl>
#include <QVariantMap>
#include <QObject>
#include <thread>
#include <atomic>
#include <deque>
#include <mutex>
#include <condition_variable>

namespace visnexo {
class Recorder : public QObject {
    Q_OBJECT
public:
    ~Recorder();
    QVariantMap stats() {
        std::lock_guard guard(mutex);
        return {{"recording",armed},{"queued",int(queue.size())},{"written",written.load()},{"dropped",dropped}};
    }
    bool start(QUrl destination,int channel,QVariantMap options);
    void pause(bool value);
    void finish();
    void push(const QImage& original,const QImage& processed,qint64 ms,bool movement,int epoch);
    void detection();
    static bool scheduled(int minute,int from,int until);
signals:
    void status(QString text,bool active);
    void committed(QUrl file);
private:
    struct Sample {
        QImage image;
        qint64 ms=0;
        int epoch=0;
    };
    void write();
    std::mutex mutex;
    std::condition_variable ready;
    std::deque<Sample> queue,history;
    bool armed=false,paused=false,ending=false,processed=false,hit=false;
    int mode=0,fps=10,seconds=300,startMinute=0,endMinute=0,channel=1,pre=0,post=0,maxSide=0;
    std::atomic<int> written{0};
    int epoch=-1,dropped=0;
    qint64 last=-10000,until=-1;
    QString path;
    std::jthread worker;
};
}