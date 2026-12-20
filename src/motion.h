#pragma once
#include <opencv2/core.hpp>
#include <cstdint>

namespace visnexo {
struct Change {
    bool active = false;
    bool newEvent = false;
    double percent = 0;
    std::vector<cv::Rect2d> regions;
};
class Motion {
public:
    Change inspect(const cv::Mat& frame, int64_t ms, int sensitivity, int mode=0);
private:
    cv::Mat previous;
    int64_t lastSample = -100, lastChange = -2000;
    int streak = 0, priorMode=-1, priorSensitivity=-1;
    Change current;
};
}