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