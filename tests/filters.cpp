#include "filters.h"
#include <QTemporaryDir>
#include <gtest/gtest.h>

TEST(Lab, Profiles) {
    QTemporaryDir dir;
    auto file=QUrl::fromLocalFile(dir.filePath("profile.json"));
    Profile p{6,-15,130,140}, other;
    ASSERT_TRUE(p.save(file));
    ASSERT_TRUE(other.load(file));
    EXPECT_EQ(p,other);
    p.filter=999;
    EXPECT_FALSE(p.save(file));
}

TEST(Lab, Filters) {
    cv::Mat image(64,64,CV_8UC3,cv::Scalar(0,0,255)), previous;
    for(int i=0; i<Profile::names().size(); ++i) {
        auto out=process(image,{i,20,110,100},previous);
        EXPECT_EQ(out.size(),image.size());
        EXPECT_EQ(image.at<cv::Vec3b>(0,0)[1],0);
    }
    previous.release();
    auto first=process(image,{9},previous);
    EXPECT_EQ(cv::countNonZero(first),0);
    auto diff=process(cv::Mat::zeros(image.size(),image.type()),{9},previous);
    EXPECT_EQ(diff.at<uchar>(0,0),76);
}

TEST(Lab, MotionEffects) {
    cv::Mat first=cv::Mat::zeros(80,100,CV_8UC3),second=first.clone(),previous;
    second(cv::Rect(20,20,25,25)).setTo(cv::Scalar::all(220));
    EXPECT_EQ(cv::countNonZero(process(first,{Profile::MotionMask},previous)),0);
    EXPECT_GT(cv::countNonZero(process(second,{Profile::MotionMask},previous)),0);
    EXPECT_EQ(cv::countNonZero(process(second,{Profile::MotionMask},previous)),0);
    previous.release();
    EXPECT_EQ(cv::countNonZero(process(second,{Profile::OpticalFlow},previous).reshape(1)),0);
    cv::Mat shifted=first.clone();
    shifted(cv::Rect(25,20,25,25)).setTo(cv::Scalar::all(220));
    EXPECT_GT(cv::countNonZero(process(shifted,{Profile::OpticalFlow},previous).reshape(1)),0);
}

TEST(Lab, PhosphorAndShadowLift) {
    const cv::Mat lowLight(96,128,CV_8UC3,cv::Scalar(35,35,35));
    cv::Mat previous;
    const auto green=process(lowLight,{Profile::PhosphorGreen},previous);
    const auto cyan=process(lowLight,{Profile::PhosphorCyan},previous);
    const auto center=green.at<cv::Vec3b>(48,64);
    const auto blue=cyan.at<cv::Vec3b>(48,64);
    EXPECT_GT(center[1],center[0]);
    EXPECT_GT(center[1],center[2]);
    EXPECT_GT(blue[0],blue[2]);
    EXPECT_GT(blue[1],blue[2]);
    EXPECT_GT(center[1],green.at<cv::Vec3b>(0,0)[1]);
    EXPECT_EQ(cv::norm(green,process(lowLight,{Profile::PhosphorGreen},previous),cv::NORM_INF),0);
    const auto shadows=process(lowLight,{Profile::ShadowLift},previous);
    EXPECT_GT(shadows.at<cv::Vec3b>(48,64)[1],35);
    EXPECT_EQ(lowLight.at<cv::Vec3b>(48,64),cv::Vec3b(35,35,35));
    const cv::Mat black=cv::Mat::zeros(lowLight.size(),lowLight.type());
    for(int filter:{Profile::PhosphorGreen,Profile::PhosphorCyan,Profile::ShadowLift})
        EXPECT_EQ(cv::countNonZero(process(black,{filter},previous).reshape(1)),0);
}
