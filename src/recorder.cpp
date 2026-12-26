#include "recorder.h"
#include "recording_index.h"
#include <QDateTime>
#include <QDir>
#include <QStorageInfo>
#include <QTemporaryFile>
#include <QCryptographicHash>
#include <QUuid>
#include <cstdlib>
#include <opencv2/videoio.hpp>
#include <opencv2/imgproc.hpp>

namespace visnexo {
bool copyRecording(const QString& sourcePath,const QString& folder,bool acceptExisting) {
    QFile source(sourcePath);
    const auto target=QDir(folder).filePath(QFileInfo(source).fileName());
    if(!source.open(QIODevice::ReadOnly))return false;
    if(QFileInfo::exists(target)){
        QFile existing(target);
        if(!acceptExisting || QFileInfo(target).isSymLink() ||
           QFileInfo(source).canonicalFilePath()==QFileInfo(existing).canonicalFilePath() ||
           source.size()!=existing.size() || !existing.open(QIODevice::ReadOnly))return false;
        QCryptographicHash a(QCryptographicHash::Sha256),b(QCryptographicHash::Sha256);
        return a.addData(&source) && b.addData(&existing) && a.result()==b.result();
    }
    QTemporaryFile copy(QDir(folder).filePath(".visnexo-copy-XXXXXX.part"));
    if(!copy.open())return false;
    QCryptographicHash digest(QCryptographicHash::Sha256);
    while(!source.atEnd()){
        const auto chunk=source.read(1024*1024);
        if(chunk.isEmpty() || copy.write(chunk)!=chunk.size())return false;
        digest.addData(chunk);
    }
    if(!copy.flush() || copy.size()!=source.size() || !copy.seek(0))return false;
    QCryptographicHash verified(QCryptographicHash::Sha256);
    if(!verified.addData(&copy) || verified.result()!=digest.result())return false;
    if(!copy.rename(target))return false;
    copy.setAutoRemove(false);
    return true;
}

Recorder::~Recorder() {
    finish();
    if(worker.joinable())worker.join();
    {
        std::lock_guard guard(copyMutex);
        copyClosing=true;
    }
    copyReady.notify_one();
    if(copyThread.joinable())copyThread.join();
}

void Recorder::enqueueCopy(const QString& file,bool indexed) {
    if(secondaryPath.isEmpty())return;
    {
        std::lock_guard guard(copyMutex);
        if(copyJobs.size()<16){
            copyJobs.push_back({file,secondaryPath,indexed});
            if(!copyThread.joinable())copyThread=std::jthread([this]{copyCompletedSegments();});
            copyReady.notify_one();
            return;
        }
    }
    if(indexed)finishRecordingCopy(file,false);
    emit secondaryCopyFinished(QUrl::fromLocalFile(file),false);
}

void Recorder::copyCompletedSegments() {
    for(;;){
        CopyJob job;
        {
            std::unique_lock guard(copyMutex);
            copyReady.wait(guard,[&]{return copyClosing || !copyJobs.empty();});
            if(copyJobs.empty())return;
            job=std::move(copyJobs.front());
            copyJobs.pop_front();
        }
        const bool copied=copyRecording(job.file,job.folder);
        if(job.indexed)finishRecordingCopy(job.file,copied);
        emit secondaryCopyFinished(QUrl::fromLocalFile(job.file),copied);
    }
}
bool Recorder::scheduled(int m,int from,int to) {
    return from==to || (from<to ? m>=from && m<to : m>=from || m<to);
}
bool Recorder::start(QUrl folder,int id,QVariantMap v) {
    if (!folder.isLocalFile() || !folder.host().isEmpty() || folder.toLocalFile().isEmpty()) return false;
    const auto secondary=v.value("secondary").toUrl();
    if(!secondary.isEmpty() && (!secondary.isLocalFile() || !secondary.host().isEmpty() ||
       secondary.toLocalFile().isEmpty()))return false;
    if(!secondary.isEmpty()){
        const auto primaryPath=QFileInfo(folder.toLocalFile()).canonicalFilePath();
        const auto copyPath=QFileInfo(secondary.toLocalFile()).canonicalFilePath();
        if(!primaryPath.isEmpty() && primaryPath.compare(copyPath,Qt::CaseInsensitive)==0)return false;
    }
    {
        std::lock_guard g(mutex);
        if (armed) return false;
    }
    if (worker.joinable()) worker.join();
    std::lock_guard g(mutex);
    path=folder.toLocalFile();
    secondaryPath=secondary.toLocalFile();
    session=v.value("captureSession").toString();
    device=v.value("captureDevice").toString();
    channel=id;
    fps=std::clamp(v.value("fps",10).toInt(),1,30);
    seconds=std::clamp(v.value("seconds",300).toInt(),1,3600);
    mode=std::clamp(v["mode"].toInt(),0,3);
    clipSeconds=mode==0 ? std::clamp(v["clipSeconds"].toInt(),0,600):0;
    clipStart=-1;
    pre=std::clamp(v["pre"].toInt(),0,10)*1000;
    post=std::clamp(v["post"].toInt(),1,60)*1000;
    startMinute=std::clamp(v["from"].toInt(),0,1439);
    endMinute=std::clamp(v["to"].toInt(),0,1439);
    maxSide=std::clamp(v["side"].toInt(),0,4096);
    processed=v["processed"].toBool();
    paused=ending=hit=false;
    armed=true;
    dropped=0;
    written=0;
    epoch=-1;
    last=-10000;
    until=-1;
    worker=std::jthread([this]{write();});
    return true;
}
void Recorder::pause(bool value) {
    std::lock_guard g(mutex);
    if (!armed || ending || clipSeconds || paused==value) return;
    paused=value;
    if (value) {
        history.clear(); until=-1; hit=false;
        if (queue.empty() || !queue.back().image.isNull()) queue.push_back({});
        ready.notify_one();
    }
}
void Recorder::finish() {
    std::lock_guard g(mutex);
    ending=true;
    history.clear();
    ready.notify_one();
}
void Recorder::detection() {
    std::lock_guard g(mutex);
    if (armed && !paused && !ending) hit=true;
}
void Recorder::push(const QImage& a,const QImage& b,qint64 ms,bool movement,int generation,qint64 utcMs) {
    std::lock_guard g(mutex);
    if (!armed || paused || ending) return;
    if(clipStart>=0 && ms-clipStart>=clipSeconds*1000LL){
        ending=true;
        ready.notify_one();
        return;
    }
    auto boundary=[&] {
        if (queue.empty() || !queue.back().image.isNull()) queue.push_back({});
        ready.notify_one();
    };
    if (epoch!=generation) {
        history.clear(); until=-1;
        if (epoch>=0) { boundary(); hit=false; }
        epoch=generation;
    }
    if ((mode==1 && movement) || (mode==2 && hit)) until=ms+post;
    hit=false;
    if (ms-last<500/fps) return;
    last=ms;
    if (processed && b.isNull()) {
        ending=true;
        history.clear();
        ready.notify_one();
        return;
    }
    Sample sample{processed ? b : a,ms,generation,utcMs};
    auto bytes=sample.image.sizeInBytes();
    if (bytes<=0) return;
    if(clipSeconds && clipStart<0)clipStart=ms;
    auto capacity=std::clamp<qsizetype>((64*1024*1024)/bytes,1,240);
    if (mode==3 && !scheduled(QTime::currentTime().msecsSinceStartOfDay()/60000,startMinute,endMinute)) {
        if (until>=0) { boundary(); until=-1; }
        return;
    }
    if (mode==3) until=ms;
    if ((mode==1 || mode==2) && ms>until) {
        if (until>=0) { boundary(); until=-1; }
        if (pre && (history.empty() || (ms-history.back().ms)*fps>=950)) {
            history.push_back(sample);
            while (history.size()>capacity || ms-history.front().ms>pre) history.pop_front();
        }
        return;
    }
    while (!history.empty()) {
        if (ms-history.front().ms<=pre && queue.size()<capacity) queue.push_back(history.front());
        history.pop_front();
    }
    if (queue.size()>=capacity+2) {
        if (++dropped==1 || dropped%100==0) emit status(QString("Sobrecarga · %1 descartes").arg(dropped),true);
    }
    else queue.push_back(sample);
    ready.notify_one();
}

void Recorder::write() {
    cv::VideoWriter video;
    QString temp,final;
    QDir folder(path);
    int count=0;
    qint64 first=0,previous=0,utcStart=0;
    cv::Size size;
    auto checkDisk=[&] {
        QStorageInfo disk(path);
        if (!disk.isReady() || disk.bytesAvailable()<256LL*1024*1024)
            throw std::runtime_error("Espaço insuficiente ou volume indisponível");
    };
    auto close=[&] {
        if (!video.isOpened()) return;
        video.release();
        cv::VideoCapture check(temp.toStdString(),cv::CAP_FFMPEG);
        cv::Mat decoded;
        if (!check.read(decoded) || int(check.get(cv::CAP_PROP_FRAME_COUNT))!=count)
            throw std::runtime_error("Vídeo incompleto. Confira o arquivo parcial");
        check.release();
        if (!QFile::rename(temp,final)) throw std::runtime_error("Falha ao finalizar arquivo parcial");
        const bool indexed=!session.isEmpty() && indexRecording({final,session,device,secondaryPath,first,previous,fps,count,channel,utcStart});
        enqueueCopy(final,indexed);
        emit committed(QUrl::fromLocalFile(final));
        emit status("Aguardando quadros",true);
    };
    QString result="Encerrada";
    try {
        if (!folder.exists()) throw std::runtime_error("Pasta indisponível");
        checkDisk();
        emit status("Aguardando quadros",true);
        for (;;) {
            Sample sample;
            {
                std::unique_lock g(mutex);
                ready.wait(g,[&]{return ending || !queue.empty();});
                if (queue.empty()) break;
                sample=std::move(queue.front());
                queue.pop_front();
            }
            if (sample.image.isNull()) {close();continue;}
            auto img=sample.image.convertToFormat(QImage::Format_BGR888);
            cv::Mat bgr(img.height(),img.width(),CV_8UC3,const_cast<uchar*>(img.constBits()),img.bytesPerLine());
            double factor=maxSide ? std::min(1.,double(maxSide)/std::max(bgr.cols,bgr.rows)) : 1.;
            cv::Size target(int(bgr.cols*factor)&~1,int(bgr.rows*factor)&~1);
            if (target.width<2 || target.height<2) throw std::runtime_error("Resolução insuficiente");
            if (target!=bgr.size()) cv::resize(bgr,bgr,target,0,0,cv::INTER_AREA);
            const bool clockChanged=utcStart>0 && sample.utcMs>0 &&
                std::abs((sample.utcMs-utcStart)-(sample.ms-first))>1000;
            if (size!=target || sample.ms-previous>2000 || sample.ms-first>=seconds*1000 || clockChanged) close();
            if (!video.isOpened()) {
                checkDisk();
                auto stamp=QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss-zzz");
                auto base=folder.filePath(QString("Visnexo_C%1_%2_%3").arg(channel).arg(stamp,QUuid::createUuid().toString(QUuid::Id128).left(10)));
                temp=base+".part.avi"; final=base+".avi";
                size=target;
                if (!video.open(temp.toStdString(),cv::CAP_FFMPEG,cv::VideoWriter::fourcc('M','J','P','G'),fps,size))
                    throw std::runtime_error("Falha ao criar AVI");
                count=0; first=sample.ms; utcStart=sample.utcMs;
                emit status("Gravando",true);
            }
            previous=sample.ms;
            int expected=int((sample.ms-first)*fps/1000)+1;
            while (count<expected) {
                if (count%(fps*2)==0) checkDisk();
                video.write(bgr);
                ++written;
                ++count;
            }
        }
        close();
    } catch (const cv::Exception&) { result="Erro de codificação ou leitura"; }
      catch (const std::exception& e) { result=QString::fromUtf8(e.what()); }
    {
        std::lock_guard g(mutex);
        queue.clear(); history.clear(); armed=false;
        if (dropped) result+=QString(" · %1 descartes").arg(dropped);
    }
    emit status(result,false);
}
}
