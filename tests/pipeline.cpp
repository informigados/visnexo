#include "pipeline.h"
#include "filters.h"
#include <gtest/gtest.h>

TEST(Pipeline, PrivacyBeforeTransform) {
    for (int turn=0;turn<4;++turn) for (bool mirror:{true,false}) for (int zoom:{100,150}) {
        visnexo::Pipeline p;
        p.hide=true; p.mask={10,20,36,49}; p.turn=turn; p.mirror=mirror; p.zoom=zoom;
        cv::Mat image(61,93,CV_8UC3,cv::Scalar::all(255)), previous;
        auto area=p.prepare(image);
        ASSERT_GT(area.area(),0);
        EXPECT_EQ(cv::norm(image(area)),0);
        EXPECT_EQ(cv::countNonZero(image.reshape(1)),(image.rows*image.cols-area.area())*3);
        auto processed=process(image,Profile{10,30,100,128},previous);
        processed(area).setTo(0);
        EXPECT_EQ(cv::norm(processed(area)),0);
    }
}

TEST(Pipeline, CoordinateMapping) {
    auto area=visnexo::Zone::parse({25,10,50,110}).pixels({200,100});
    EXPECT_EQ(area,cv::Rect(50,10,100,90));
    auto box=visnexo::project({0,.5,1,.5},area,{200,100});
    EXPECT_DOUBLE_EQ(box.y,.55);
    EXPECT_DOUBLE_EQ(box.width,.5);
    EXPECT_DOUBLE_EQ(box.x,.25);
}