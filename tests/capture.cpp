#include "capture.h"
#include <gtest/gtest.h>
#include <QTemporaryDir>
#include <QFile>
#include <QRegularExpression>
#include <iostream>
using namespace visnexo;

TEST(Capture, LocalVideo) {
    QTemporaryDir temp;
    QString path = temp.filePath("negative.avi");
    cv::VideoWriter writer(path.toStdString(), cv::CAP_FFMPEG, cv::VideoWriter::fourcc('M','J','P','G'), 25, {640,480});
    ASSERT_TRUE(writer.isOpened());
    for (int i=0; i<50; ++i) writer.write(cv::Mat(480,640,CV_8UC3,cv::Scalar(i,90,180)));
    writer.release();
    Frame last;
    run({path}, {}, [&](Frame f){last=f;}, [](QString){});
    EXPECT_EQ(last.count, 50);
    EXPECT_EQ(last.pixels.size(), cv::Size(640,480));
    EXPECT_GT(last.fps, 0);
    std::cout << "FPS: " << last.fps << " cameras: " << cameras().size() << std::endl;
    QFile bad(temp.filePath("bad.avi"));
    ASSERT_TRUE(bad.open(QIODevice::WriteOnly));
    bad.write("invalid");
    bad.close();
    EXPECT_TRUE(run({bad.fileName()}, {}, [](Frame){FAIL();}, [](QString){}).contains("inválido"));
}

TEST(Capture, Reconnect) {
    std::stop_source stop;
    int attempts=0, retries=0;
    run({}, stop.get_token(), [&](Frame){stop.request_stop();}, [&](QString){++retries;},
        [&](const Source&, double&) -> Reader {
            if (++attempts == 1) return {};
            return [](cv::Mat& m){m=cv::Mat::zeros(1,1,CV_8UC3); return true;};
        });
    EXPECT_EQ(attempts,2);
    EXPECT_EQ(retries,1);
}
TEST(Capture, Hardware) {
    if (!qEnvironmentVariableIsSet("VISNEXO_TEST_CAMERA")) GTEST_SKIP();
    const auto list = cameras();
    int index = list.indexOf(QRegularExpression(".*C930e.*", QRegularExpression::CaseInsensitiveOption));
    ASSERT_GE(index, 0);
    std::stop_source stop;
    Frame last;
    run({{}, index}, stop.get_token(), [&](Frame f){
        last=f;
        if (last.count >= 90) stop.request_stop();
    }, [&](QString){stop.request_stop();});
    std::cout << last.pixels.size() << " frames=" << last.count << " FPS=" << last.fps << std::endl;
    EXPECT_EQ(last.count,90);
}
TEST(Capture, ManualPTZ) {
    QByteArray xml=R"(<Profiles token="a&amp;b"><Resolution><Width>3840</Width><Height>2160</Height></Resolution>
        <PTZConfiguration><DefaultRelativePanTiltTranslationSpace>http://www.onvif.org/ver10/tptz/PanTiltSpaces/TranslationGenericSpace</DefaultRelativePanTiltTranslationSpace></PTZConfiguration></Profiles>)";
    QUrl media("http://192.168.1.2/media"),motor("http://192.168.1.2/ptz");
    auto rows=parseProfiles(xml,media,motor);
    ASSERT_EQ(rows.size(),1);
    auto profile=rows.first();
    EXPECT_TRUE(profile.title.contains("UHD"));
    EXPECT_TRUE(ptzBody(profile,"left").contains("x=\"0.05\""));
    EXPECT_TRUE(ptzBody(profile,"right").contains("x=\"-0.05\""));
    EXPECT_TRUE(ptzBody(profile,"left",true).contains("x=\"-0.05\""));
    EXPECT_EQ(ptzBody(profile,"up",true),ptzBody(profile,"up"));
    EXPECT_TRUE(ptzBody(profile,"stop").contains("a&amp;b"));
    EXPECT_TRUE(ptzBody(profile,"out").isEmpty());
    EXPECT_TRUE(ptzBody(profile,"unknown").isEmpty());
    profile.zoom=true;
    EXPECT_TRUE(ptzBody(profile,"in").contains("Zoom"));
    profile.ptz=QUrl("http://192.168.1.3/ptz");
    EXPECT_TRUE(ptzBody(profile,"up").isEmpty());
    EXPECT_FALSE(parseProfiles(xml,media,profile.ptz).first().pan);
}

TEST(Capture, ContinuousOnlyPTZ) {
    const QByteArray xml=R"(<Profiles token="camera">
        <PTZConfiguration token="motor">
        <DefaultContinuousPanTiltVelocitySpace>http://www.onvif.org/ver10/tptz/PanTiltSpaces/VelocityGenericSpace</DefaultContinuousPanTiltVelocitySpace>
        <DefaultContinuousZoomVelocitySpace>http://www.onvif.org/ver10/tptz/ZoomSpaces/VelocityGenericSpace</DefaultContinuousZoomVelocitySpace>
        </PTZConfiguration></Profiles>)";
    const QUrl media("http://192.168.1.2/media"),motor("http://192.168.1.2/ptz");
    const auto profiles=parseProfiles(xml,media,motor);
    ASSERT_EQ(profiles.size(),1);
    const auto& profile=profiles.first();
    EXPECT_FALSE(profile.pan);
    EXPECT_TRUE(profile.supportsPan());
    EXPECT_TRUE(profile.supportsZoom());
    EXPECT_EQ(profile.ptzConfiguration,QString("motor"));
    const auto tilt=ptzBody(profile,"up");
    EXPECT_TRUE(tilt.contains("ContinuousMove"));
    EXPECT_TRUE(tilt.contains("y=\"0.65\""));
    EXPECT_FALSE(tilt.contains("space="));
    EXPECT_TRUE(tilt.contains("PT1S"));
    EXPECT_TRUE(ptzBody(profile,"out").contains("x=\"-0.35\""));
    EXPECT_TRUE(ptzBody(profile,"stop").contains("<tptz:PanTilt>true"));
    EXPECT_TRUE(ptzBody(profile,"stop").contains("<tptz:Zoom>true"));
}

TEST(Capture, AuthorizedPTZDevice) {
    const auto host=qEnvironmentVariable("VISNEXO_TEST_PTZ_HOST");
    if(host.isEmpty())GTEST_SKIP();
    const auto command=qEnvironmentVariable("VISNEXO_TEST_PTZ_DIRECTION");
    ASSERT_TRUE(command=="left" || command=="right" || command=="up" || command=="down");
    const auto cameraProfiles=discover();
    for(const auto& advertised:cameraProfiles){
        if(advertised.media.host()!=host)continue;
        const auto active=completePtzProfile(advertised);
        if(!active.supportsPan())continue;
        EXPECT_TRUE(sendPtz(active,command));
        return;
    }
    FAIL()<<"No PTZ profile found on the authorized camera";
}

TEST(Capture, ResolutionChangeRollback) {
    Source usb;
    usb.fingerprint="camera-id";
    usb.width=640; usb.height=480;
    int opens=0;
    Open open=[&](const Source& src,double&)->Reader{
        ++opens;
        auto size=src.width>1280 ? cv::Size(320,240) : cv::Size(src.width,src.height);
        return [size](cv::Mat& m){m=cv::Mat::zeros(size,CV_8UC3);return true;};
    };
    double rate=0;
    auto read=open(usb,rate);
    auto target=usb;
    target.width=1280; target.height=720;
    cv::Mat frame;
    ASSERT_TRUE(replaceReader(usb,read,target,frame,open));
    EXPECT_EQ(frame.size(),cv::Size(1280,720));
    frame.release();
    target.width=3840;target.height=2160;
    EXPECT_FALSE(replaceReader(usb,read,target,frame,open));
    EXPECT_TRUE(frame.empty());
    ASSERT_TRUE(read(frame));
    EXPECT_EQ(frame.size(),cv::Size(1280,720));
    EXPECT_EQ(usb.width,1280);
    target.fingerprint="unrelated";
    EXPECT_FALSE(replaceReader(usb,read,target,frame,open));
    EXPECT_EQ(opens,4);
}

TEST(Capture, ProfileIsolation) {
    auto profiles=parseProfiles(R"(<Response>
        <Profiles token="a"><VideoSourceConfiguration><SourceToken>one</SourceToken><Bounds x="0" y="0" width="1920" height="1080"/></VideoSourceConfiguration><Resolution><Width>640</Width><Height>360</Height></Resolution></Profiles>
        <Profiles token="b"><VideoSourceConfiguration><SourceToken>one</SourceToken><Bounds x="0" y="0" width="1920" height="1080"/></VideoSourceConfiguration><Resolution><Width>1280</Width><Height>720</Height></Resolution></Profiles>
        </Response>)",QUrl("http://192.168.1.2/media"),{});
    ASSERT_EQ(profiles.size(),2);
    auto a=profiles.first(),b=profiles.last(),other=b;
    other.token="c";other.sensor="two";
    auto crop=b;crop.token="d";crop.bounds="0,0,640,480";
    auto unknown=b;unknown.sensor.clear();
    auto foreign=b;foreign.token="z";foreign.media=QUrl("http://192.168.1.3/media");
    auto accepted=matchingProfiles(a,{a,b,b,other,crop,foreign});
    EXPECT_EQ(accepted.size(),2);
    EXPECT_TRUE(matchingProfiles(unknown,{unknown}).isEmpty());
    Source live;
    live.streamUrl="rtsp://192.168.1.2/first";live.onvif=a;
    Source next=live;
    next.streamUrl="rtsp://192.168.1.2/second";next.onvif=b;
    Reader read=[](cv::Mat& m){m=cv::Mat::zeros(360,640,CV_8UC3);return true;};
    cv::Mat frame;
    EXPECT_FALSE(replaceReader(live,read,next,frame,[](const Source&,double&)->Reader{return {};}));
    ASSERT_TRUE(read(frame));
    EXPECT_EQ(frame.cols,640);
    EXPECT_EQ(live.onvif.token,"a");
    next.streamUrl="rtsp://192.168.1.3/other";
    EXPECT_FALSE(replaceReader(live,read,next,frame,[](const Source&,double&)->Reader{ADD_FAILURE();return {};}));
}
