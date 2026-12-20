#pragma once
#include <QVariantMap>
#include <opencv2/imgproc.hpp>

namespace visnexo {
struct Zone {
    int x=0,y=0,w=100,h=100;
    cv::Rect pixels(cv::Size size) const {
        int l=x*size.width/100,t=y*size.height/100;
        return {l,t,((x+w)*size.width+99)/100-l,((y+h)*size.height+99)/100-t};
    }
    static Zone parse(QVariantList a) {
        if (a.size()!=4) return {};
        int x=std::clamp(a[0].toInt(),0,99),y=std::clamp(a[1].toInt(),0,99);
        return {x,y,std::clamp(a[2].toInt(),1,100-x),std::clamp(a[3].toInt(),1,100-y)};
    }
};

struct Pipeline {
    int epoch=0,turn=0,zoom=100,confidence=35,hz=5;
    bool mirror=false,hide=false,motion=true,filters=true;
    Zone mask,roi;
    QString label;
    // Privacy is anchored to sensor coordinates. The ROI follows the displayed image.
    cv::Rect prepare(cv::Mat& image) const {
        cv::Rect hidden;
        if (hide) {
            hidden=mask.pixels(image.size());
            image(hidden).setTo(0);
        }
        if (turn) {
            auto b=hidden;
            if (turn==1) hidden={image.rows-b.br().y,b.x,b.height,b.width};
            if (turn==2) hidden={image.cols-b.br().x,image.rows-b.br().y,b.width,b.height};
            if (turn==3) hidden={b.y,image.cols-b.br().x,b.height,b.width};
            cv::rotate(image,image,turn-1);
        }
        if (mirror) {
            cv::flip(image,image,1);
            hidden.x=image.cols-hidden.br().x;
        }
        if (zoom>100) {
            int w=std::max(1,image.cols*100/zoom),h=std::max(1,image.rows*100/zoom);
            cv::Rect crop((image.cols-w)/2,(image.rows-h)/2,w,h);
            image=image(crop).clone();
            hidden=(hidden & crop)-crop.tl();
        }
        return hidden;
    }
};
inline cv::Rect2d project(cv::Rect2d b,cv::Rect area,cv::Size size) {
    return {(area.x+b.x*area.width)/size.width,(area.y+b.y*area.height)/size.height,
            b.width*area.width/size.width,b.height*area.height/size.height};
}
}