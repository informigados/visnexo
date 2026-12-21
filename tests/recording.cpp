#include "recorder.h"
#include <QTemporaryDir>
#include <opencv2/videoio.hpp>
#include <gtest/gtest.h>

using visnexo::Recorder;

TEST(Video, Schedule) {
    EXPECT_TRUE(Recorder::scheduled(90,1320,120));
    EXPECT_FALSE(Recorder::scheduled(120,1320,120));
    EXPECT_TRUE(Recorder::scheduled(1320,1320,120));
    EXPECT_FALSE(Recorder::scheduled(300,600,900));
}
TEST(Video, ConcurrentEventAndContinuous) {
    QTemporaryDir tmp;
    ASSERT_TRUE(tmp.isValid());
    auto url=QUrl::fromLocalFile(tmp.path());
    {
        Recorder continuous,event,ai;
        ASSERT_TRUE(continuous.start(url,1,{{"seconds",1}}));
        ASSERT_TRUE(event.start(url,2,{{"mode",1},{"pre",1},{"post",1},{"processed",true}}));
        ASSERT_TRUE(ai.start(url,3,{{"mode",2}}));
        QImage a(80,60,QImage::Format_BGR888),b(80,60,QImage::Format_Grayscale8);
        a.fill(Qt::red); b.fill(Qt::black);
        for(int i=0;i<40;++i) {
            if (i==10) ai.detection();
            continuous.push(a,b,i*100,false,1);
            event.push(a,b,i*100,i==15,1);
            ai.push(a,b,i*100,false,1);
        }
    }
    QDir d(tmp.path());
    EXPECT_EQ(d.entryList({"*.part.avi"}).size(),0);
    EXPECT_EQ(d.entryList({"Visnexo_C1_*.avi"}).size(),4);
    for (int channel:{2,3}) {
        auto files=d.entryList({QString("Visnexo_C%1_*.avi").arg(channel)});
        ASSERT_EQ(files.size(),1);
        cv::VideoCapture input(d.filePath(files.first()).toStdString(),cv::CAP_FFMPEG);
        cv::Mat frame;
        ASSERT_TRUE(input.read(frame));
        EXPECT_EQ(int(input.get(cv::CAP_PROP_FRAME_COUNT)),channel==2 ? 21 : 11);
        EXPECT_EQ(cv::mean(frame)[2]>200,channel==3);
    }
}

TEST(Video, TimedClipAndSecondaryCopy) {
    QTemporaryDir primary,secondary;
    ASSERT_TRUE(primary.isValid() && secondary.isValid());
    const auto local=QUrl::fromLocalFile(primary.path());
    const auto replica=QUrl::fromLocalFile(secondary.path());
    {
        Recorder recorder;
        EXPECT_FALSE(recorder.start(local,1,{{"secondary",local}}));
        ASSERT_TRUE(recorder.start(local,1,{{"clipSeconds",2},{"secondary",replica}}));
        QImage frame(80,60,QImage::Format_BGR888);
        frame.fill(Qt::green);
        for(int i=0;i<30;++i)recorder.push(frame,{},1000+i*100,false,1);
    }
    QDir original(primary.path()),backup(secondary.path());
    const auto files=original.entryList({"*.avi"},QDir::Files);
    ASSERT_EQ(files.size(),1);
    EXPECT_EQ(backup.entryList(QDir::Files|QDir::Hidden),files);
    QFile first(original.filePath(files.first())),second(backup.filePath(files.first()));
    ASSERT_TRUE(first.open(QIODevice::ReadOnly) && second.open(QIODevice::ReadOnly));
    EXPECT_EQ(first.readAll(),second.readAll());
    cv::VideoCapture video(first.fileName().toStdString(),cv::CAP_FFMPEG);
    EXPECT_EQ(int(video.get(cv::CAP_PROP_FRAME_COUNT)),20);
    EXPECT_FALSE(visnexo::copyRecording(first.fileName(),secondary.path()));
}
