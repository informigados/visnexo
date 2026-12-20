#pragma once
#include <opencv2/core.hpp>
#include <QVariantList>
#include <memory>

namespace visnexo {
class Detector {
public:
    explicit Detector(const QString& path,bool gpu=false);
    ~Detector();
    QVariantList detect(const cv::Mat& bgr, double threshold);
    static QStringList classes(bool alternate=false);
private:
    struct Model;
    std::unique_ptr<Model> model;
};
}