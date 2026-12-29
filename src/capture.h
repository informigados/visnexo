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
    int startFrame=0;
    bool reviewPlayback=false;
    bool videoGateway=false;
    bool live() const { return path.isEmpty(); }
};
struct Frame {
    cv::Mat pixels;
    int count = 0;
    double fps = 0;
    qint64 positionMs = -1;
    double bitrateKbps = 0;
};
struct CaptureFormat { double playbackFps=0, bitrateKbps=0; };
QStringList cameras(QStringList* ids=nullptr);
using Reader = std::function<bool(cv::Mat&)>;
using Open = std::function<Reader(const Source&,CaptureFormat&)>;
using ChangeReader = std::function<bool(Source&,Reader&,cv::Mat&,CaptureFormat&)>;
bool replaceReader(Source& active,Reader& read,Source candidate,cv::Mat& first,const Open& open,CaptureFormat* format=nullptr);
Reader openDevice(const Source&,CaptureFormat&);
QString run(Source source, std::stop_token stop, std::function<void(Frame)> publish,
            std::function<void(QString)> status, Open open = openDevice, ChangeReader change = {});
}
