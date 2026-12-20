#include "detector.h"
#include <opencv2/imgcodecs.hpp>
#include <opencv2/videoio.hpp>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <iostream>
int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    if(argc<3) return 1;
    try {
        visnexo::Detector detector(app.arguments()[1],qEnvironmentVariableIsSet("VISNEXO_DML"));
        for(int i=2;i<argc;++i) {
            cv::Mat image=cv::imread(argv[i]);
            cv::VideoCapture video;
            if(image.empty() && !video.open(argv[i],cv::CAP_FFMPEG)) return 2;
            std::vector<double> ms;
            QMap<QString,int> counts;
            for(int j=0;j<6;++j) {
                if (video.isOpened()) {
                    video.set(cv::CAP_PROP_POS_MSEC,j*4000);
                    if (!video.read(image)) return 3;
                }
                QElapsedTimer timer;
                timer.start();
                auto results=detector.detect(image,.35);
                ms.push_back(timer.nsecsElapsed()/1.e6);
                for(auto r:results) ++counts[r.toMap()["label"].toString()];
            }
            std::sort(ms.begin(),ms.end());
            std::cout<<argv[i]<<" median_ms="<<(ms[2]+ms[3])/2<<" ";
            for(auto it=counts.begin();it!=counts.end();++it) std::cout<<it.key().toStdString()<<"="<<it.value()<<" ";
            std::cout<<std::endl;
        }
    } catch (const std::exception& e) {std::cerr<<e.what();return 4;}
}