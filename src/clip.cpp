#include "studio.h"
#include <QDir>
#include <QUuid>
#include <QStorageInfo>

static bool compatible(QUrl file) {
    QFileInfo info(file.toLocalFile());
    return file.isLocalFile() && file.host().isEmpty() && info.fileName().startsWith("Visnexo_C")
        && info.suffix()=="avi" && !info.fileName().endsWith(".part.avi");
}
void Studio::seekRecording(QUrl file,int index) {
    if (!compatible(file)) return;
    requestedFile=file;
    requestedIndex=index;
    if (seeking) return;
    seeking=true;
    seeker=std::jthread([this,file,index]{
        int count=0;
        double fps=0;
        QImage preview;
        try {
            cv::VideoCapture video(file.toLocalFile().toStdString(),cv::CAP_FFMPEG);
            count=int(video.get(cv::CAP_PROP_FRAME_COUNT));
            fps=video.get(cv::CAP_PROP_FPS);
            cv::Mat frame;
            if (count>index && index>=0 && fps>0 && (index==0 || video.set(cv::CAP_PROP_POS_FRAMES,index)) && video.read(frame))
                preview=QImage(frame.data,frame.cols,frame.rows,frame.step,QImage::Format_BGR888).copy();
        } catch (const cv::Exception&) {}
        QMetaObject::invokeMethod(this,[this,file,index,count,fps,preview]{
            seeking=false;
            if (requestedFile!=file || requestedIndex!=index) { seekRecording(requestedFile,requestedIndex); return; }
            images->preview=preview;
            emit previewReady(file,index,preview.isNull()?0:count,fps);
        });
    });
}

void Studio::trimRecording(QUrl file,QUrl folder,int start,int end) {
    if (!compatible(file) || !folder.isLocalFile() || !folder.host().isEmpty() ||
        exportingVideo || start<0 || end<=start) {emit notice("Confira o trecho ou aguarde a exportação"); return;}
    exportingVideo=true;
    exporter=std::jthread([this,file,folder,start,end]{
        auto base=QDir(folder.toLocalFile()).filePath(QFileInfo(file.toLocalFile()).baseName()+
            QString("_trecho_%1-%2_").arg(start).arg(end)+QUuid::createUuid().toString(QUuid::Id128).left(10));
        auto temp=base+".part.avi",output=base+".avi";
        bool ok=false;
        try {
            cv::VideoCapture input(file.toLocalFile().toStdString(),cv::CAP_FFMPEG);
            cv::VideoWriter writer;
            cv::Mat frame;
            double fps=input.get(cv::CAP_PROP_FPS);
            if (end<=input.get(cv::CAP_PROP_FRAME_COUNT) && fps>0 && fps<=60 &&
                (!start || input.set(cv::CAP_PROP_POS_FRAMES,start))) {
                int n=start;
                while (n<end && input.read(frame)) {
                    if ((n-start)%30==0 && QStorageInfo(folder.toLocalFile()).bytesAvailable()<256LL*1024*1024) break;
                    if (n==start && !writer.open(temp.toStdString(),cv::CAP_FFMPEG,
                        cv::VideoWriter::fourcc('M','J','P','G'),fps,frame.size())) break;
                    writer.write(frame);
                    ++n;
                }
                writer.release();
                if (n==end) {
                    cv::VideoCapture check(temp.toStdString(),cv::CAP_FFMPEG);
                    ok=check.read(frame) && int(check.get(cv::CAP_PROP_FRAME_COUNT))==end-start;
                    check.release();
                }
            }
        } catch (const cv::Exception&) {}
        ok=ok && QFile::rename(temp,output);
        QMetaObject::invokeMethod(this,[this,ok,output]{
            exportingVideo=false;
            emit trimmed(ok ? QUrl::fromLocalFile(output) : QUrl());
            emit notice(ok ? "Trecho exportado" : "Falha na exportação. Confira o espaço e o arquivo de origem");
        });
    });
}