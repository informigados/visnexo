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