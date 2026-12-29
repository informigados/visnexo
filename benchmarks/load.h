#pragma once
#include "channels.h"
#include <QTest>
#include <QTemporaryDir>
#include <QQuickWindow>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

// Uses the actual QML mosaic, controllers, recorder and optional detector.
static int loadTest(QQuickWindow* window,QQmlEngine& engine,QTemporaryDir& dir) {
    const int count=qEnvironmentVariableIntValue("VISNEXO_LOAD");
    const int seconds=std::clamp(qEnvironmentVariableIntValue("VISNEXO_SECONDS"),5,1800);
    const bool ai=qEnvironmentVariableIntValue("VISNEXO_LOAD_AI")==1;
    const bool record=qEnvironmentVariableIntValue("VISNEXO_LOAD_NO_RECORD")==0;
    const int requestedFps=qEnvironmentVariableIntValue("VISNEXO_LOAD_INPUT_FPS");
    const int inputFps=requestedFps>0 ? std::clamp(requestedFps,5,30) : 25;
    if(count<1 || count>channelCount) return 101;
    auto path=dir.filePath("load.avi");
    cv::VideoWriter writer(path.toStdString(),cv::CAP_FFMPEG,cv::VideoWriter::fourcc('M','J','P','G'),inputFps,{640,360});
    if (!writer.isOpened()) return 102;
    for (int n=0;n<(seconds+2)*inputFps;++n) {
        cv::Mat frame(360,640,CV_8UC3,cv::Scalar(80,90,100));
        cv::rectangle(frame,{(n*7)%600,150,32,32},cv::Scalar::all(230),-1);
        writer.write(frame);
    }
    writer.release();
    window->setProperty("page",5);
    auto wall=window->findChild<QObject*>("mosaicWall");
    if(!wall) return 106;
    wall->setProperty("arrangement",count==1 ? 3 : count==2 ? 1 : count<=4 ? 0 :
        count<=6 ? 4 : count<=8 ? 5 : count<=10 ? 6 : count<=12 ? 7 : count<=15 ? 8 : 9);
    auto all=engine.rootContext()->contextProperty("channels").toList();
    QList<Studio*> active;
    for(int i=0;i<count;++i){
        auto c=qobject_cast<Studio*>(all[i].value<QObject*>());
        active.append(c);
        c->options({{"hz",2}});
        c->selectDetector(2);
        c->enableAI(ai);
        c->file(QUrl::fromLocalFile(path));
        if(record && !c->record(QUrl::fromLocalFile(dir.path()),{{"fps",10}})) return 103;
    }
    QElapsedTimer clock;
    clock.start();
    active.first()->resources();
    double cpu=0;
    int samples=0,stalls=0;
    qint64 maxUiWaitMs=0;
    while(clock.elapsed()<seconds*1000) {
        const auto before=clock.elapsed();
        QTest::qWait(1000);
        maxUiWaitMs=std::max(maxUiWaitMs,clock.elapsed()-before-1000);
        cpu+=active.first()->resources()["cpu"].toDouble();
        ++samples;
        for(auto c:active) stalls+=c->health()["stalled"].toBool();
        if(wall->property("pageCount").toInt()>1)
            wall->setProperty("pageIndex",(wall->property("pageIndex").toInt()+1)%wall->property("pageCount").toInt());
    }
    for(auto c:active) c->stop();
    if(!QTest::qWaitFor([&]{
        for(auto c:active) {
            auto v=c->health();
            if(v["running"].toBool() || v["recording"].toBool() || v["eventPending"].toInt()) return false;
        }
        return true;
    },10000)) return 104;
    auto report=active.first()->resources();
    report["meanCpu"]=cpu/samples;
    report["stalledSamples"]=stalls;
    report["maxUiWaitMs"]=maxUiWaitMs;
    report["recording"]=record;
    report["ai"]=ai;
    report["inputFps"]=inputFps;
    QVariantList rows;
    bool ok=stalls==0;
    for(auto c:active){
        auto v=c->health();
        rows.append(v);
        ok &= v["delivered"].toInt()>0 && (!record || v["written"].toInt()>0) && !v["dropped"].toInt()
            && !v["storageError"].toBool() && (!ai || v["analyses"].toInt()>0);
    }
    report["channels"]=rows;
    qInfo().noquote()<<QJsonDocument::fromVariant(report).toJson(QJsonDocument::Compact);
    return ok ? 0 : 105;
}
