#pragma once
#include <QStringList>
#include "network.h"
#include <opencv2/videoio.hpp>
#include <stop_token>
#include <functional>

namespace visnexo {
struct Source {
    QString path;
    int camera = 0;
    int width = 0, height = 0;
    QString expectedName;
    QString streamUrl;
    int fps=0;
    QString fingerprint;
    StreamProfile onvif;
    QList<StreamProfile> alternatives;
    bool live() const { return path.isEmpty(); }
};
struct Frame {
    cv::Mat pixels;
    int count = 0;
    double fps = 0;
    qint64 positionMs = -1;
};
QStringList cameras(QStringList* ids=nullptr);
using Reader = std::function<bool(cv::Mat&)>;
using Open = std::function<Reader(const Source&, double&)>;
using ChangeReader = std::function<bool(Source&,Reader&,cv::Mat&)>;
bool replaceReader(Source& active,Reader& read,Source candidate,cv::Mat& first,const Open& open);
Reader openDevice(const Source&, double&);
QString run(Source source, std::stop_token stop, std::function<void(Frame)> publish,
            std::function<void(QString)> status, Open open = openDevice, ChangeReader change = {});
}