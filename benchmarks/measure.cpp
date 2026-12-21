#include "capture.h"
#include "filters.h"
#include <QCoreApplication>
#include <iostream>
#include <chrono>
#include <algorithm>
#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif

int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    if (argc==3 && app.arguments().at(1)=="--camera") {
        bool ok=false;
        const int index=app.arguments().at(2).toInt(&ok);
        const auto names=visnexo::cameras();
        if (!ok || index<0 || index>=names.size()) return 2;
#ifdef Q_OS_WIN
        cv::VideoCapture stream(index,cv::CAP_DSHOW);
#elif defined(Q_OS_MACOS)
        cv::VideoCapture stream(index,cv::CAP_AVFOUNDATION);
#else
        cv::VideoCapture stream(("/dev/"+names[index].section(' ',0,0)).toStdString(),cv::CAP_V4L2);
#endif
        if (!stream.isOpened()) return 1;
        const double nominal=stream.get(cv::CAP_PROP_FPS);
        cv::Mat frame;
        for (int i=0;i<3;++i) {
            auto start=std::chrono::steady_clock::now();
            for(int j=0;j<30;++j) {
                if (!stream.read(frame) || frame.empty()) return 1;
                if (!j) start=std::chrono::steady_clock::now();
            }
            const auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start);
            std::cout<<"frames=30 resolution="<<frame.size()<<" nominal="<<nominal
                     <<" observed="<<29/elapsed.count()<<" exposure_raw="<<stream.get(cv::CAP_PROP_EXPOSURE)
                     <<" gain_raw="<<stream.get(cv::CAP_PROP_GAIN)<<std::endl;
        }
        return 0;
    }
    if (argc!=2) return 2;
    std::vector<double> timings;
    cv::Mat previous;
    visnexo::Frame last;
    auto start=std::chrono::steady_clock::now();
    auto status=visnexo::run({app.arguments().at(1)}, {}, [&](visnexo::Frame f) {
        auto t=std::chrono::steady_clock::now();
        auto out=process(f.pixels,{},previous);
        timings.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());
        last=std::move(f);
    },[](QString){});
    if (!last.count) return 1;
    auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    std::sort(timings.begin(),timings.end());
    std::cout << status.toStdString() << " frames=" << last.count << " resolution=" << last.pixels.size()
              << " fps=" << last.fps << " P50_ms=" << timings[(timings.size()-1)/2]
              << " P95_ms=" << timings[(95*timings.size()-1)/100] << " seconds=" << elapsed;
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS mem{};
    FILETIME created,finished,kernel,user;
    auto ticks=[](FILETIME t){return (double(t.dwHighDateTime)*4294967296.+t.dwLowDateTime);};
    if (GetProcessMemoryInfo(GetCurrentProcess(),&mem,sizeof(mem)))
        std::cout << " peak_MiB=" << mem.PeakWorkingSetSize/1048576.;
    if (GetProcessTimes(GetCurrentProcess(),&created,&finished,&kernel,&user))
        std::cout << " cpu_single_core_pct=" << (ticks(kernel)+ticks(user))/1e5/elapsed;
#endif
    std::cout << std::endl;
    return status=="Leitura encerrada" ? 0 : 1;
}
