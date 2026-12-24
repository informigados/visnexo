#include "motion.h"
#include "network.h"
#include "capture.h"
#include <gtest/gtest.h>
#include <opencv2/imgproc.hpp>
#include <iostream>

TEST(Motion, RejectsNoiseAndLight) {
    visnexo::Motion detector;
    for (int i=0;i<60;++i) {
        cv::Mat mat(200,320,CV_8UC3);
        cv::randu(mat,cv::Scalar::all(i%2*170),cv::Scalar::all(i%2*170+8));
        EXPECT_FALSE(detector.inspect(mat,100*i,2).newEvent);
    }
}
TEST(Motion, GroupsAndRearms) {
    visnexo::Motion detector;
    int count=0;
    for(int i=0;i<60;++i) {
        cv::Mat mat=cv::Mat::zeros(200,320,CV_8UC3);
        int x=i<15 ? i*6 : (i<40 ? 90 : (i-40)*6+90);
        cv::rectangle(mat,{x,30,18,18},cv::Scalar::all(255),-1);
        count+=detector.inspect(mat,100*i,1).newEvent;
    }
    EXPECT_EQ(count,2);
}
TEST(Motion, FieldVideo) {
    if (!qEnvironmentVariableIsSet("VISNEXO_CLIP")) GTEST_SKIP();
    cv::VideoCapture video(qgetenv("VISNEXO_CLIP").toStdString(),cv::CAP_FFMPEG);
    ASSERT_TRUE(video.isOpened());
    auto rate=video.get(cv::CAP_PROP_FPS);
    ASSERT_GT(rate,0);
    visnexo::Motion detectors[3];
    int counts[3]{}, frames=0;
    cv::Mat frame;
    while(frames<rate*45 && video.read(frame)) {
        for(int i=0;i<3;++i)
            counts[i]+=detectors[i].inspect(frame,1000.*frames/rate,i).newEvent;
        ++frames;
    }
    std::cout<<"frames="<<frames<<" fps="<<rate<<" events="<<counts[0]<<","<<counts[1]<<","<<counts[2]<<std::endl;
    EXPECT_GT(frames,0);
    EXPECT_GT(counts[2],0);
}

TEST(Motion, AuthorizedStream) {
    if (!qEnvironmentVariableIsSet("VISNEXO_ONVIF")) GTEST_SKIP();
    visnexo::Source source;
    const auto endpoint=qEnvironmentVariable("VISNEXO_ONVIF_ENDPOINT");
    const auto profiles=endpoint.isEmpty() ? visnexo::discover():visnexo::deviceProfiles(QUrl(endpoint));
    std::cout<<"profiles="<<profiles.size()<<std::endl;
    int index=qEnvironmentVariableIntValue("VISNEXO_ONVIF");
    ASSERT_TRUE(index>=0 && index<profiles.size());
    const auto& profile=profiles.at(index);
    std::cout<<"identityFields="<<profile.identity.size()<<std::endl;
    source.streamUrl=visnexo::resolveStream(profile);
    ASSERT_FALSE(source.streamUrl.isEmpty());
    std::stop_source stop;
    visnexo::Motion motion;
    int count=0, events=0;
    auto start=std::chrono::steady_clock::now();
    visnexo::run(source,stop.get_token(),[&](visnexo::Frame f) {
        auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
        events+=motion.inspect(f.pixels,ms,1).newEvent;
        count=f.count;
        if (ms>=12000 || count>=500) {
            std::cout<<"frames="<<count<<" size="<<f.pixels.size()<<" fps="<<f.fps<<" events="<<events<<std::endl;
            stop.request_stop();
        }
    },[&](QString){stop.request_stop();});
    EXPECT_GT(count,1);
}
TEST(Network, LocalOnly) {
    EXPECT_TRUE(visnexo::localStream(QUrl("rtsp://192.168.10.1/main")));
    EXPECT_FALSE(visnexo::localStream(QUrl("file:///test")));
    EXPECT_FALSE(visnexo::localStream(QUrl("https://example.org")));
}

TEST(Motion, FastAndSlow) {
    visnexo::Motion quick,slow;
    cv::Mat empty=cv::Mat::zeros(120,240,CV_8UC3);
    auto frame=empty.clone();
    cv::rectangle(frame,{90,50,9,9},cv::Scalar::all(255),-1);
    quick.inspect(empty,0,2,1);
    auto fast=quick.inspect(frame,35,2,1);
    ASSERT_TRUE(fast.newEvent);
    ASSERT_EQ(fast.regions.size(),1);
    EXPECT_TRUE(fast.regions.front().contains(cv::Point2d{94./240,54./120}));
    EXPECT_TRUE(quick.inspect(frame,70,2,1).regions.empty());
    slow.inspect(empty,0,2,2);
    EXPECT_FALSE(slow.inspect(frame,470,2,2).newEvent);
    cv::rectangle(frame,{99,50,2,9},cv::Scalar::all(255),-1);
    EXPECT_TRUE(slow.inspect(frame,940,2,2).newEvent);
    EXPECT_FALSE(slow.inspect(empty,3000,2,2).active);
}
