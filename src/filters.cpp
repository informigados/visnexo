#include "filters.h"
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/video/tracking.hpp>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QFile>
#include <cmath>

QStringList Profile::names() {
    return {"Escala de cinza","RGB","HSV · matiz","Lab · luminosidade","Equalização",
            "CLAHE","Máscara","Contornos","Mediana","Diferença","Falso colorido",
            "Máscara de movimento","Fundo escurecido por movimento","Fluxo óptico",
            "Nitidez local","Diferença de recompressão JPEG",
            "Visão noturna simulada · verde","Visão noturna simulada · ciano","Realce de sombras"};
}

bool Profile::valid() const {
    return filter>=0 && filter<=ShadowLift && brightness>=-100 && brightness<=100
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

static cv::Mat limitedPreview(const cv::Mat& image,int maxSide) {
    const int side=std::max(image.cols,image.rows);
    if(side<=maxSide)return image;
    const double factor=double(maxSide)/side;
    cv::Mat result;
    cv::resize(image,result,{std::max(1,cvRound(image.cols*factor)),
                             std::max(1,cvRound(image.rows*factor))},0,0,cv::INTER_AREA);
    return result;
}

static cv::Mat opticalPreview(const cv::Mat& gray,cv::Mat& previous) {
    auto small=limitedPreview(gray,480);
    cv::Mat out=cv::Mat::zeros(small.size(),CV_8UC3);
    if(previous.size()==small.size() && std::min(small.cols,small.rows)>=16){
        cv::Mat flow,components[2],angle,magnitude,hsv,channels[3];
        cv::calcOpticalFlowFarneback(previous,small,flow,0.5,3,15,2,5,1.2,0);
        cv::split(flow,components);
        cv::cartToPolar(components[0],components[1],magnitude,angle,true);
        angle.convertTo(channels[0],CV_8U,0.5);
        channels[1]=cv::Mat(small.size(),CV_8U,cv::Scalar(255));
        cv::threshold(magnitude,magnitude,0.25,0,cv::THRESH_TOZERO);
        magnitude.convertTo(channels[2],CV_8U,24);
        cv::merge(channels,3,hsv);
        cv::cvtColor(hsv,out,cv::COLOR_HSV2BGR);
    }
    previous=small;
    if(out.size()!=gray.size())cv::resize(out,out,gray.size(),0,0,cv::INTER_LINEAR);
    return out;
}

static cv::Mat phosphorPalette(const cv::Vec3b& tint) {
    cv::Mat palette(256,1,CV_8UC3);
    for(int i=0;i<256;++i){
        const double level=std::pow(i/255.,0.68);
        const double bloom=0.22*std::pow(level,4);
        auto& color=palette.at<cv::Vec3b>(i,0);
        for(int channel=0;channel<3;++channel)
            color[channel]=cv::saturate_cast<uchar>(level*tint[channel]+bloom*(255-tint[channel]));
    }
    return palette;
}

static const cv::Mat& lensTexture(cv::Size size) {
    // The fixed texture avoids artificial frame-to-frame motion. Each capture
    // worker caches its own resolution so no lock is needed during processing.
    thread_local cv::Mat texture;
    if(texture.size()==size)return texture;
    texture.create(size,CV_8U);
    cv::RNG grain(0x1e450f);
    for(int y=0;y<size.height;++y){
        const double v=(2.*y+1)/size.height-1.;
        auto* row=texture.ptr<uchar>(y);
        for(int x=0;x<size.width;++x){
            const double u=(2.*x+1)/size.width-1.;
            const double radius=(u*u+v*v)/2;
            const double vignette=1.-0.44*radius*radius;
            row[x]=cv::saturate_cast<uchar>(vignette*grain.uniform(239,256));
        }
    }
    return texture;
}

static cv::Mat phosphorPreview(const cv::Mat& gray,bool cyan) {
    static const auto green=phosphorPalette({70,251,104});
    static const auto blue=phosphorPalette({255,220,67});
    cv::Mat toned,out;
    cv::multiply(gray,lensTexture(gray.size()),toned,1./255.);
    cv::applyColorMap(toned,out,cyan ? blue:green);
    return out;
}

static cv::Mat liftShadows(const cv::Mat& image) {
    static const auto curve=[] {
        cv::Mat table(1,256,CV_8U);
        for(int i=0;i<256;++i){
            const double light=i/255.;
            const double shadow=1.-light;
            table.at<uchar>(0,i)=cv::saturate_cast<uchar>(i*(1.+2.2*shadow*shadow*shadow));
        }
        return table;
    }();
    cv::Mat luminanceColor, channels[3], out;
    cv::cvtColor(image,luminanceColor,cv::COLOR_BGR2YCrCb);
    cv::split(luminanceColor,channels);
    cv::LUT(channels[0],curve,channels[0]);
    cv::merge(channels,3,luminanceColor);
    cv::cvtColor(luminanceColor,out,cv::COLOR_YCrCb2BGR);
    return out;
}

cv::Mat process(const cv::Mat& bgr, const Profile& p, cv::Mat& previous) {
    cv::Mat image=bgr, gray, out;
    if (p.brightness || p.contrast!=100) {
        image.release();
        bgr.convertTo(image,-1,p.contrast/100.,p.brightness);
    }
    if (p.filter==1) return image;
    if(p.filter==Profile::ShadowLift)return liftShadows(image);
    if(p.filter==Profile::Sharpen){
        cv::GaussianBlur(image,out,{5,5},0);
        cv::addWeighted(image,1.55,out,-0.55,0,out);
        return out;
    }
    if(p.filter==Profile::JpegDifference){
        auto small=limitedPreview(image,640);
        std::vector<uchar> encoded;
        if(!cv::imencode(".jpg",small,encoded,{cv::IMWRITE_JPEG_QUALITY,90}))return image;
        auto decoded=cv::imdecode(encoded,cv::IMREAD_COLOR);
        if(decoded.empty())return image;
        cv::absdiff(small,decoded,out);
        cv::cvtColor(out,out,cv::COLOR_BGR2GRAY);
        out.convertTo(out,-1,8);
        cv::applyColorMap(out,out,cv::COLORMAP_TURBO);
        if(out.size()!=image.size())cv::resize(out,out,image.size());
        return out;
    }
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
    case Profile::MotionMask:
    case Profile::MotionForeground: {
        cv::Mat mask=cv::Mat::zeros(gray.size(),CV_8U);
        if(previous.size()==gray.size()){
            cv::absdiff(gray,previous,mask);
            cv::threshold(mask,mask,std::max(1,p.threshold/4),255,cv::THRESH_BINARY);
            cv::medianBlur(mask,mask,3);
            cv::dilate(mask,mask,cv::Mat(),{-1,-1},2);
        }
        previous=gray;
        if(p.filter==Profile::MotionMask)return mask;
        image.convertTo(out,-1,0.24);
        image.copyTo(out,mask);
        break;
    }
    case Profile::OpticalFlow: return opticalPreview(gray,previous);
    case Profile::PhosphorGreen:
    case Profile::PhosphorCyan: return phosphorPreview(gray,p.filter==Profile::PhosphorCyan);
    default: return gray;
    }
    return out;
}
