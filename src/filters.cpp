#include "filters.h"
#include <opencv2/imgproc.hpp>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QFile>

QStringList Profile::names() {
    return {"Escala de cinza","RGB","HSV · matiz","Lab · luminosidade","Equalização",
            "CLAHE","Máscara","Contornos","Mediana","Diferença","Falso colorido"};
}

bool Profile::valid() const {
    return filter>=0 && filter<names().size() && brightness>=-100 && brightness<=100
        && contrast>=10 && contrast<=300 && threshold>=0 && threshold<=255;
}

bool Profile::save(QUrl file) const {
    if (!file.isLocalFile() || !file.host().isEmpty() || !valid()) return false;
    QSaveFile out(file.toLocalFile());
    auto bytes = QJsonDocument(QJsonObject{{"version",1},{"opencv",CV_VERSION},{"filter",filter},
        {"brightness",brightness},{"contrast",contrast},{"threshold",threshold}}).toJson();
    return out.open(QIODevice::WriteOnly) && out.write(bytes)==bytes.size() && out.commit();
}

bool Profile::load(QUrl file) {
    if (!file.isLocalFile() || !file.host().isEmpty()) return false;
    QFile in(file.toLocalFile());
    if (!in.open(QIODevice::ReadOnly) || in.size()>4096) return false;
    auto j = QJsonDocument::fromJson(in.readAll()).object();
    Profile next{j["filter"].toInt(-1),j["brightness"].toInt(-101),
                 j["contrast"].toInt(-1),j["threshold"].toInt(-1)};
    if (j["version"].toInt()!=1 || !next.valid()) return false;
    *this=next;
    return true;
}

cv::Mat process(const cv::Mat& bgr, const Profile& p, cv::Mat& previous) {
    cv::Mat image=bgr, gray, out;
    if (p.brightness || p.contrast!=100) {
        image.release();
        bgr.convertTo(image,-1,p.contrast/100.,p.brightness);
    }
    if (p.filter==1) return image;
    if (p.filter==2 || p.filter==3) {
        cv::Mat color;
        cv::cvtColor(image,color,p.filter==2 ? cv::COLOR_BGR2HSV : cv::COLOR_BGR2Lab);
        cv::extractChannel(color,out,0);
        if (p.filter==2) out.convertTo(out,-1,255./179);
        return out;
    }
    cv::cvtColor(image,gray,cv::COLOR_BGR2GRAY);
    switch (p.filter) {
    case 4: cv::equalizeHist(gray,out); break;
    case 5: cv::createCLAHE(2.0)->apply(gray,out); break;
    case 6: cv::threshold(gray,out,p.threshold,255,cv::THRESH_BINARY); break;
    case 7: {
        cv::Mat mask;
        cv::threshold(gray,mask,p.threshold,255,cv::THRESH_BINARY);
        std::vector<std::vector<cv::Point>> contours;
        cv::findContours(mask,contours,cv::RETR_EXTERNAL,cv::CHAIN_APPROX_SIMPLE);
        out=image.clone();
        cv::drawContours(out,contours,-1,{50,230,160},2);
        break;
    }
    case 8: cv::medianBlur(gray,out,5); break;
    case 9:
        if (previous.size()==gray.size()) cv::absdiff(gray,previous,out);
        else out=cv::Mat::zeros(gray.size(),gray.type());
        previous=gray;
        break;
    case 10: cv::applyColorMap(gray,out,cv::COLORMAP_TURBO); break;
    default: return gray;
    }
    return out;
}