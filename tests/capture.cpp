#include "capture.h"
#include <gtest/gtest.h>
#include <QTemporaryDir>
#include <QFile>
#include <QRegularExpression>
#include <QNetworkInterface>
#include <QTcpServer>
#include <QTcpSocket>
#include <iostream>
using namespace visnexo;

TEST(Capture, CameraAddressPresets) {
    const QUrl address("rtsp://192.168.1.20:8554");
    const CameraLogin login{"viewer","p@ss:/+#%?"};
    const auto tapo=cameraStream(address,"tapo",1,true,login);
    const QUrl decoded(tapo.toString(QUrl::FullyEncoded),QUrl::StrictMode);
    EXPECT_EQ(decoded.host(),address.host());
    EXPECT_EQ(decoded.port(),8554);
    EXPECT_EQ(decoded.path(),"/stream2");
    EXPECT_EQ(decoded.userName(QUrl::FullyDecoded),login.user);
    EXPECT_EQ(decoded.password(QUrl::FullyDecoded),login.password);
    EXPECT_EQ(cameraStream(address,"hikvision",17,false,{}).path(),"/Streaming/channels/1701");
    const auto realmonitor=cameraStream(address,"realmonitor",4,true,{});
    EXPECT_EQ(realmonitor.path(),"/cam/realmonitor");
    EXPECT_EQ(realmonitor.query(),"channel=4&subtype=1");
    EXPECT_EQ(cameraStream(address,"ezviz",1,false,{}).path(),"/ch1/main");
    EXPECT_TRUE(cameraStream(address,"ezviz",1,true,{}).isEmpty());
    EXPECT_TRUE(cameraStream(address,"hikvision",0,false,{}).isEmpty());
    EXPECT_TRUE(cameraStream(address,"unknown",1,false,{}).isEmpty());
    EXPECT_EQ(cameraStream(QUrl("rtsp://192.168.1.20/a?channel=4"),"",1,false,{}).query(),"channel=4");
    EXPECT_TRUE(cameraStream(QUrl("http://192.168.1.20/a?channel=4"),"",1,false,{}).isEmpty());
    EXPECT_EQ(cameraStream(address,"tapo-telephoto",1,false,{}).path(),"/stream6");
    EXPECT_EQ(cameraStream(address,"tapo-telephoto",1,true,{}).path(),"/stream7");
    EXPECT_TRUE(cameraStream(QUrl("rtsp://user@192.168.1.20/a"),"",1,false,{}).isEmpty());
    EXPECT_TRUE(cameraStream(QUrl("https://192.168.1.20/a"),"",1,false,login).isEmpty());
    EXPECT_TRUE(cameraStream(QUrl("rtsp://8.8.8.8/a"),"",1,false,login).isEmpty());
    EXPECT_TRUE(cameraStream(address,"tapo",1,false,{"viewer",{}}).isEmpty());
    EXPECT_TRUE(onvifEndpoint(QUrl("http://192.168.1.20:2020/onvif/device_service")));
    EXPECT_TRUE(onvifEndpoint(QUrl("https://192.168.1.20/onvif/device_service")));
    EXPECT_FALSE(onvifEndpoint(QUrl("http://192.168.1.20/onvif?token=test")));
    EXPECT_FALSE(onvifEndpoint(QUrl("http://user@192.168.1.20/onvif")));
    EXPECT_EQ(cameraServiceAddress("192.168.1.20:2020"),QUrl("http://192.168.1.20:2020/onvif/device_service"));
    EXPECT_EQ(cameraServiceAddress("https://192.168.1.20/device"),QUrl("https://192.168.1.20/device"));
    EXPECT_TRUE(cameraServiceAddress("camera.test:80").isEmpty());

    const QUrl playlist("http://192.168.1.20:8080/live/c1.M3U8");
    EXPECT_EQ(cameraStream(playlist,"gateway",1,false,{}),playlist);
    EXPECT_TRUE(hlsStream(playlist));
    EXPECT_FALSE(hlsStream(QUrl("rtsp://192.168.1.20/live/c1.m3u8")));
    EXPECT_TRUE(cameraStream(QUrl("http://192.168.1.20:8080"),"gateway",1,false,{}).isEmpty());
    EXPECT_TRUE(cameraStream(QUrl("https://8.8.8.8/live/c1.m3u8"),"gateway",1,false,{}).isEmpty());
    EXPECT_TRUE(cameraStream(QUrl("https://192.168.1.20/live/c1.m3u8?token=secret"),"gateway",1,false,{}).isEmpty());
    EXPECT_TRUE(cameraStream(playlist,"gateway",1,false,login).isEmpty());
    EXPECT_EQ(cameraStream(QUrl("rtsp://192.168.1.20/live?channel=1"),"gateway",1,false,login).query(),"channel=1");
}

TEST(Capture, OnvifLocalAccount) {
    QTcpServer camera;
    for(const auto& ip:QNetworkInterface::allAddresses()){
        if(ip.protocol()==QAbstractSocket::IPv4Protocol && ip.isPrivateUse() && camera.listen(ip))break;
    }
    if(!camera.isListening())GTEST_SKIP()<<"No private IPv4 interface for the local camera fixture";
    const auto host=camera.serverAddress().toString();
    const auto base=QString("http://%1:%2").arg(host).arg(camera.serverPort());
    const auto video=QString("rtsp://%1/stream1").arg(host);
    int authorized=0;
    QObject::connect(&camera,&QTcpServer::newConnection,&camera,[&]{
        auto* client=camera.nextPendingConnection();
        const auto receive=[&,client,buffer=QByteArray{}]() mutable {
            buffer+=client->readAll();
            const auto eoh=buffer.indexOf("\r\n\r\n");
            if(eoh<0)return;
            const auto headers=buffer.left(eoh);
            const auto length=QRegularExpression("Content-Length: (\\d+)",QRegularExpression::CaseInsensitiveOption)
                .match(QString::fromLatin1(headers)).captured(1).toInt();
            if(buffer.size()<eoh+4+length)return;
            const auto body=buffer.mid(eoh+4,length);
            EXPECT_TRUE(body.contains("<wsse:Username>viewer</wsse:Username>"));
            EXPECT_TRUE(body.contains("#PasswordDigest"));
            EXPECT_TRUE(body.contains("<wsu:Created>"));
            EXPECT_FALSE(body.contains("fixture-secret"));
            if(!headers.toLower().contains("\r\nauthorization: digest ")){
                client->write("HTTP/1.1 401 Unauthorized\r\n"
                              "WWW-Authenticate: Digest realm=\"fixture\", nonce=\"testnonce\", qop=\"auth\"\r\n"
                              "Content-Length: 0\r\nConnection: close\r\n\r\n");
            } else {
                ++authorized;
                const auto xml=body.contains("GetCapabilities") ? "<Capabilities><Media><XAddr>"+base+"/media</XAddr></Media></Capabilities>" :
                    body.contains("GetProfiles") ? QString("<GetProfilesResponse><Profiles token='main'><Name>Main stream</Name>"
                        "<VideoEncoderConfiguration><Encoding>H264</Encoding><Resolution><Width>1920</Width><Height>1080</Height></Resolution>"
                        "<RateControl><FrameRateLimit>25</FrameRateLimit></RateControl></VideoEncoderConfiguration>"
                        "</Profiles></GetProfilesResponse>") :
                    body.contains("GetDeviceInformation") ? QString("<GetDeviceInformationResponse><Manufacturer>Example Camera</Manufacturer>"
                        "<Model>VC-01</Model><FirmwareVersion>2.7</FirmwareVersion><SerialNumber>1234</SerialNumber>"
                        "<HardwareId>A1</HardwareId></GetDeviceInformationResponse>") :
                    "<GetStreamUriResponse><Uri>"+video+"</Uri></GetStreamUriResponse>";
                const auto bytes=xml.toUtf8();
                client->write("HTTP/1.1 200 OK\r\nContent-Type: application/soap+xml\r\nContent-Length: "+
                              QByteArray::number(bytes.size())+"\r\nConnection: close\r\n\r\n"+bytes);
            }
            client->disconnectFromHost();
        };
        QObject::connect(client,&QTcpSocket::readyRead,client,receive);
        QObject::connect(client,&QTcpSocket::disconnected,client,&QObject::deleteLater);
    });
    const auto cameras=deviceProfiles(QUrl(base+"/onvif/device_service"),{"viewer","fixture-secret"});
    ASSERT_EQ(cameras.size(),1);
    EXPECT_EQ(cameras.first().identity.value("manufacturer").toString(),"Example Camera");
    EXPECT_EQ(cameras.first().identity.value("model").toString(),"VC-01");
    EXPECT_EQ(cameras.first().identity.value("firmware").toString(),"2.7");
    EXPECT_EQ(cameras.first().identity.value("serial").toString(),"1234");
    EXPECT_EQ(cameras.first().identity.value("hardware").toString(),"A1");
    EXPECT_EQ(cameras.first().identity.value("encoding").toString(),"H264");
    EXPECT_EQ(cameras.first().identity.value("profile").toString(),"Main stream");
    EXPECT_EQ(cameras.first().identity.value("profileFps").toInt(),25);
    EXPECT_EQ(cameras.first().width,1920);
    const QUrl stream(resolveStream(cameras.first()));
    EXPECT_EQ(stream.host(),host);
    EXPECT_EQ(stream.path(),"/stream1");
    EXPECT_EQ(stream.userName(QUrl::FullyDecoded),"viewer");
    EXPECT_EQ(stream.password(QUrl::FullyDecoded),"fixture-secret");
    EXPECT_EQ(authorized,4);
}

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
    run({}, stop.get_token(), [&](Frame frame){
            EXPECT_EQ(frame.bitrateKbps,2400);
            stop.request_stop();
        }, [&](QString){++retries;},
        [&](const Source&, CaptureFormat& format) -> Reader {
            if (++attempts == 1) return {};
            format.bitrateKbps=2400;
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
    Open open=[&](const Source& src,CaptureFormat&)->Reader{
        ++opens;
        auto size=src.width>1280 ? cv::Size(320,240) : cv::Size(src.width,src.height);
        return [size](cv::Mat& m){m=cv::Mat::zeros(size,CV_8UC3);return true;};
    };
    CaptureFormat format;
    auto read=open(usb,format);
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
    EXPECT_FALSE(replaceReader(live,read,next,frame,[](const Source&,CaptureFormat&)->Reader{return {};}));
    ASSERT_TRUE(read(frame));
    EXPECT_EQ(frame.cols,640);
    EXPECT_EQ(live.onvif.token,"a");
    next.streamUrl="rtsp://192.168.1.3/other";
    EXPECT_FALSE(replaceReader(live,read,next,frame,[](const Source&,CaptureFormat&)->Reader{ADD_FAILURE();return {};}));
}
