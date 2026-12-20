#include "motion.h"
#include <algorithm>
#include <opencv2/imgproc.hpp>

namespace visnexo {
Change Motion::inspect(const cv::Mat& frame, int64_t ms, int sensitivity, int mode) {
    current.newEvent = false;
    if (mode!=priorMode || sensitivity!=priorSensitivity) {
        previous.release();
        current={};
        priorMode=mode;
        priorSensitivity=sensitivity;
        lastChange=-2000;
    }
    // Longer intervals accumulate subtle changes from slow movement.
    int interval=mode==1 ? 32 : mode==2 ? 450 : 90;
    if (!previous.empty() && ms-lastSample < interval) return current;
    cv::Mat small, gray;
    auto scale = std::min(1., 960. / std::max(frame.cols, frame.rows));
    if (scale < 1.) cv::resize(frame,small,{},scale,scale,cv::INTER_AREA);
    else small=frame;
    cv::cvtColor(small,gray,cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray,gray,{3,3},0);
    if (gray.size()!=previous.size() || ms-lastSample>1000) {
        previous=gray;
        lastSample=ms;
        lastChange=-2000;
        streak=0;
        return current={};
    }
    lastSample=ms;
    cv::Mat delta;
    cv::absdiff(gray,previous,delta);
    previous=gray;
    cv::threshold(delta,delta,sensitivity==2 ? 15 : 25,255,cv::THRESH_BINARY);
    const int changed=cv::countNonZero(delta);
    current.percent=100.*changed/delta.total();
    int minimum = sensitivity==2 ? 8 : sensitivity==1 ? 45 : 220;
    // Ignore abrupt global illumination or scene changes.
    current.regions.clear();
    if (changed>=minimum && current.percent<45.) {
        cv::dilate(delta,delta,{},cv::Point(-1,-1),2);
        std::vector<std::vector<cv::Point>> contours;
        cv::findContours(delta,contours,cv::RETR_EXTERNAL,cv::CHAIN_APPROX_SIMPLE);
        std::vector<cv::Rect> areas;
        for (const auto& contour:contours) {
            auto box=cv::boundingRect(contour);
            if (box.area()>=minimum+25 && box.area()<delta.total()*0.45)
                areas.push_back(box);
        }
        auto n=std::min<size_t>(areas.size(),12);
        std::partial_sort(areas.begin(),areas.begin()+n,areas.end(),
                          [](auto a,auto b){return a.area()>b.area();});
        for (size_t i=0;i<n;++i) {
            auto b=areas[i];
            current.regions.emplace_back(double(b.x)/delta.cols,double(b.y)/delta.rows,
                                         double(b.width)/delta.cols,double(b.height)/delta.rows);
        }
        if (++streak >= (mode==1 ? 1 : 2)) {
            current.newEvent=ms-lastChange>=1500;
            lastChange=ms;
        }
    } else streak=0;
    current.active=ms-lastChange<1500;
    return current;
}
}