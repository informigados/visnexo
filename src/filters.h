#pragma once
#include <opencv2/core.hpp>
#include <QUrl>
#include <QStringList>

struct Profile {
    int filter = 0, brightness = 0, contrast = 100, threshold = 128;
    static QStringList names();
    bool valid() const;
    bool save(QUrl file) const;
    bool load(QUrl file);
    bool operator==(const Profile&) const = default;
};
cv::Mat process(const cv::Mat& bgr, const Profile& p, cv::Mat& previous);