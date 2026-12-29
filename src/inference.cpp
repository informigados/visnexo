#include "studio.h"
#include "detector.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QCryptographicHash>
#include <QFile>

namespace {
struct ModelInfo {const char* title; const char* filename; const char* hash;};
constexpr ModelInfo models[]={
    {"YOLOv8s","yolov8s-oiv7.onnx","7586d5e94909b380693fb29682bd264e26c399a6666ea1026bec35a347662951"},
    {"YOLO26s","yolo26s.onnx","c72bc5ad4e7f7c87666a051d0f01fc02d084688c1ca78e825031827a0590efb1"},
    {"YOLOX-S","yolox_s.onnx","c5c2d13e59ae883e6af3b45daea64af4833a4951c92d116ec270d9ddbe998063"}
};
QString modelPath(int index) {
    const auto dir=QCoreApplication::applicationDirPath();
    const auto adjacent=dir+"/models/"+models[index].filename;
#ifdef Q_OS_MACOS
    const auto bundled=dir+"/../Resources/models/"+models[index].filename;
    if(QFile::exists(bundled))return bundled;
#endif
    if(QFile::exists(adjacent))return adjacent;
    return storageRoot()+"/models/"+models[index].filename;
}
QString verifiedModel(int index) {
    const auto path=modelPath(index);
    QFile file(path);
    QCryptographicHash digest(QCryptographicHash::Sha256);
    if (!file.open(QIODevice::ReadOnly) || !digest.addData(&file) || digest.result().toHex()!=models[index].hash)
        throw std::runtime_error("Modelo ausente ou inválido");
    return path;
}
}

QStringList Studio::modelLabels(bool other) const { return visnexo::Detector::classes(other); }
QVariantList Studio::availableDetectors() const {
    QVariantList available;
    for(int i=0;i<int(std::size(models));++i){
        if(QFile::exists(modelPath(i)))
            available.append(i);
    }
    return available;
}
void Studio::selectDetector(int other) {
    if (modelIndex==other || !availableDetectors().contains(QVariant(other))) return;
    modelIndex=other;
    {std::lock_guard guard(lock);pipeline.label.clear();}
    enableAI(aiEnabled);
}

void Studio::enableAI(bool enabled) {
    ++aiGeneration;
    lastRequest.invalidate();
    aiRevision=-1;
    aiEnabled=enabled;
    updatePreviewInterval();
    images->analyzed={};
    emit aiResult({});
    analyze();
}
void Studio::analyze() {
    if (!aiEnabled || aiBusy || !images->current.frames || aiRevision==revision) return;
    if (timer.isActive() && lastRequest.isValid() && lastRequest.elapsed()<1000./pipeline.hz) return;
    lastRequest.start();
    aiRevision=revision;
    aiBusy=true;
    if (!inference.joinable())
        inference=std::jthread([this](std::stop_token stop){inferenceLoop(stop);});
    {
        std::lock_guard guard(aiLock);
        requestGeneration=aiGeneration;
        job=pipeline;
        jobModel=modelIndex;
        requested=images->current;
        if(!job.filters || requested.processed.size()!=requested.original.size())requested.processed={};
        requested.regions.clear();
    }
    workAvailable.notify_one();
}

void Studio::inferenceLoop(std::stop_token stop) {
    std::unique_ptr<visnexo::Detector> detector;
    int loadedModel=-1;
#ifdef VISNEXO_DIRECTML
    bool gpu=!qEnvironmentVariableIsSet("VISNEXO_CPU_ONLY");
#else
    bool gpu=false;
#endif
    while (!stop.stop_requested()) {
        Pair frame;
        int generation;
        int other;
        visnexo::Pipeline config;
        {
            std::unique_lock guard(aiLock);
            if (!workAvailable.wait(guard,stop,[this]{return requested.frames>0;})) return;
            frame=std::exchange(requested,Pair{});
            generation=requestGeneration;
            config=job;
            other=jobModel;
        }
        if (other!=loadedModel) {
            detector.reset(); loadedModel=other;
            gpu=!qEnvironmentVariableIsSet("VISNEXO_CPU_ONLY");
        }
        frame.metadata["detector"]=models[other].title;
        frame.metadata["model"]=QString::fromLatin1(models[other].filename).chopped(5);
        bool success=false;
        for (;;) {
            try {
                if (!detector) detector=std::make_unique<visnexo::Detector>(verifiedModel(other),gpu);
                auto& img=frame.original;
                cv::Mat bgr(img.height(),img.width(),CV_8UC3,const_cast<uchar*>(img.constBits()),img.bytesPerLine());
                QElapsedTimer timer;
                timer.start();
                const auto area=config.roi.pixels(bgr.size());
                for (auto value:detector->detect(bgr(area),config.confidence/100.)) {
                    auto box=value.toMap();
                    if (!config.label.isEmpty() && box["label"]!=config.label) continue;
                    auto mapped=visnexo::project({box["x"].toDouble(),box["y"].toDouble(),
                        box["w"].toDouble(),box["h"].toDouble()},area,bgr.size());
                    box["x"]=mapped.x; box["y"]=mapped.y;
                    box["w"]=mapped.width; box["h"]=mapped.height;
                    frame.regions.append(box);
                }
                frame.ms=timer.elapsed();
                success=true;
                break;
            } catch (const std::exception&) {
                detector.reset();
                if (!gpu) break;
                gpu=false;
            }
        }
        QMetaObject::invokeMethod(this,[this,generation,frame=std::move(frame),success,gpu]() mutable {
            aiBusy=false;
            if (generation!=aiGeneration) { analyze(); return; }
            if (!success) {
                aiEnabled=false;
                emit aiResult({{"error",true}});
                return;
            }
            images->analyzed=std::move(frame);
            const auto& result=images->analyzed;
            if (!result.regions.isEmpty()) recorder.detection();
            ++analyses;
            inferenceMs=result.ms;
            emit aiResult({{"detector",result.metadata.value("detector")},{"backend",gpu ? "DirectML" : "CPU"},{"id",++aiResultId},{"boxes",result.regions},
                           {"ms",result.ms},{"frame",result.frames},
                           {"width",result.original.width()},{"height",result.original.height()},
                           {"session",result.metadata.value("session")},{"processed",!result.processed.isNull()}});
            analyze();
        });
    }
}
