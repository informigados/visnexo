#include "recorder.h"
#include "recording_index.h"
#include "studio.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QEventLoop>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <opencv2/videoio.hpp>
#include <gtest/gtest.h>

using visnexo::Recorder;

TEST(Video, ConcurrentEventQueueDrainsOnShutdown) {
    QTemporaryDir root;
    ASSERT_TRUE(root.isValid());
    auto* app=QCoreApplication::instance();
    const auto previous=app->property("testStorage");
    releaseDatabase();
    app->setProperty("testStorage",root.path());
    const auto cleanup=qScopeGuard([&]{releaseDatabase();app->setProperty("testStorage",previous);});
    const auto progress=std::make_shared<EventProgress>();
    {
        EventWriter writer;
        std::vector<std::jthread> sources;
        for(int channel=1;channel<=4;++channel){
            sources.emplace_back([&writer,&progress,channel]{
                const auto source=QString("C%1").arg(channel);
                for(int frame=1;frame<=32;++frame)
                    writer.enqueue({{},{{"source",source},{"utc","2026-12-29T12:00:00.000Z"},
                                        {"session",source},{"captureMs",frame*100}},frame,1.0},progress);
            });
        }
    }
    EXPECT_EQ(progress->pending.load(),0);
    EXPECT_EQ(progress->failed.load(),0);
    EXPECT_EQ(progress->saved.load(),128);
    Images images;
    Studio studio(&images);
    const auto events=studio.events();
    ASSERT_EQ(events.size(),128);
    const auto event=events.first().toMap();
    const auto metadata=eventMetadata(event.value("key").toInt());
    EXPECT_EQ(metadata.value("session"),event.value("source"));
    EXPECT_EQ(metadata.value("captureMs").toInt(),event.value("frame").toInt()*100);
}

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

TEST(Video, IndexedEventAndCopyRetry) {
    QTemporaryDir root;
    ASSERT_TRUE(root.isValid());
    auto* app=QCoreApplication::instance();
    const auto previous=app->property("testStorage");
    releaseDatabase();
    app->setProperty("testStorage",root.path());
    const auto cleanup=qScopeGuard([&]{releaseDatabase();app->setProperty("testStorage",previous);});
    QDir folder(root.path());
    ASSERT_TRUE(folder.mkdir("primary"));
    const auto primary=QUrl::fromLocalFile(folder.filePath("primary"));
    const auto replica=QUrl::fromLocalFile(folder.filePath("replica"));
    const QDate day(2026,12,26);
    const auto midnight=day.startOfDay().toMSecsSinceEpoch();
    const auto recordedAt=midnight-400;
    {
        Recorder recorder;
        ASSERT_TRUE(recorder.start(primary,3,{{"captureSession","session-test"},{"captureDevice","camera-test"},{"secondary",replica}}));
        QImage image(80,60,QImage::Format_RGB32);
        image.fill(Qt::blue);
        for(int i=0;i<10;++i)recorder.push(image,{},1000+i*100,false,1,recordedAt+i*100);
    }
    Images images;
    Studio studio(&images,2);
    Pair event;
    event.frames=15;
    event.metadata={{"utc",QString("2026-12-26T12:00:00.000Z")},{"source","C3 · Entrada"},
                    {"session","session-test"},{"deviceId","camera-test"},{"captureMs",1500}};
    ASSERT_TRUE(recordEvent(event,1,false));
    auto rows=studio.events();
    ASSERT_EQ(rows.size(),1);
    const auto row=rows.first().toMap();
    EXPECT_EQ(row.value("deviceId").toString(),"camera-test");
    const auto match=studio.recordingForEvent(row.value("key").toInt());
    ASSERT_EQ(match.value("state").toString(),"ready");
    EXPECT_EQ(match.value("frame").toInt(),5);
    EXPECT_EQ(visnexo::indexedRecording("different-session",1500).value("state").toString(),"missing");
    EXPECT_EQ(visnexo::indexedRecording("session-test",2000).value("state").toString(),"missing");
    const auto file=match.value("url").toUrl();
    const auto path=file.toLocalFile();
    const auto timeline=visnexo::recordingDay(day.toString(Qt::ISODate),3);
    EXPECT_EQ(timeline.value("from").toLongLong(),midnight);
    const auto segments=timeline.value("segments").toList();
    ASSERT_EQ(segments.size(),1);
    const auto span=segments.first().toMap();
    EXPECT_EQ(span.value("url").toUrl(),file);
    EXPECT_EQ(span.value("start").toLongLong(),recordedAt);
    EXPECT_EQ(span.value("end").toLongLong(),midnight+501);
    EXPECT_TRUE(span.value("online").toBool());
    EXPECT_EQ(visnexo::recordingDay(day.addDays(-1).toString(Qt::ISODate),3).value("segments").toList().size(),1);
    EXPECT_TRUE(visnexo::recordingDay(day.toString(Qt::ISODate),2).value("segments").toList().isEmpty());
    EXPECT_EQ(visnexo::recordingDay("2026-02-30",3).value("state").toString(),"invalid");
    EXPECT_EQ(visnexo::recordingCopies(primary.toLocalFile()).value(path).toInt(),visnexo::CopyFailed);
    ASSERT_TRUE(folder.mkdir("replica"));
    QEventLoop wait;
    bool copied=false;
    QObject::connect(&studio,&Studio::secondaryCopyFinished,&wait,[&](QUrl result,bool ok){
        copied=result==file && ok;
        wait.quit();
    });
    ASSERT_TRUE(studio.retryRecordingCopy(file));
    QTimer::singleShot(4000,&wait,&QEventLoop::quit);
    wait.exec();
    EXPECT_TRUE(copied);
    EXPECT_EQ(visnexo::recordingCopies(primary.toLocalFile()).value(path).toInt(),visnexo::CopyComplete);
    ASSERT_TRUE(QFile::remove(path));
    EXPECT_EQ(studio.recordingForEvent(row.value("key").toInt()).value("state").toString(),"offline");
    EXPECT_FALSE(visnexo::recordingDay(day.toString(Qt::ISODate),3).value("segments").toList().first().toMap().value("online").toBool());
}
