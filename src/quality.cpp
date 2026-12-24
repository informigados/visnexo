#include "studio.h"
#include <array>
#include <utility>

namespace {
const std::array<QSize,5> sizes={QSize(0,0),QSize(640,480),QSize(1280,720),QSize(1920,1080),QSize(3840,2160)};
}

QVariantMap Studio::streamOptions() const {
    const auto& source=currentSource;
    QStringList labels;
    int selected=-1;
    const bool usb=source.live() && source.streamUrl.isEmpty() && !source.fingerprint.isEmpty();
    if(usb){
        labels={"Automática","SD · 640 × 480","HD · 1280 × 720","Full HD · 1920 × 1080","UHD · 3840 × 2160"};
        for(int i=0;i<int(sizes.size());++i)
            if(sizes[i]==QSize(source.width,source.height))selected=i;
    } else {
        for(const auto& p:source.alternatives){
            if(p.token==source.onvif.token)selected=labels.size();
            labels<<p.title.section("   ·   ",1);
        }
    }
    return {{"items",labels},{"index",selected},{"busy",switching},{"usb",usb}};
}

bool Studio::switchQuality(int index) {
    const auto info=streamOptions();
    if(index<0 || index>=info["items"].toStringList().size() || index==info["index"].toInt() ||
       switching || ptzBusy || !timer.isActive() || !images->current.frames ||
       recorder.stats()["recording"].toBool())return false;
    {
        std::lock_guard guard(lock);
        if(!running || worker.get_stop_token().stop_requested())return false;
        requestedQuality=index;
        switching=true;
    }
    emit qualityChanged();
    return true;
}

bool Studio::applyQuality(visnexo::Source& source,visnexo::Reader& reader,cv::Mat& first,visnexo::CaptureFormat& format,quint64 generation) {
    int index;
    {
        std::lock_guard guard(lock);
        index=std::exchange(requestedQuality,-1);
    }
    if(index<0)return false;
    auto next=source;
    if(source.streamUrl.isEmpty()){
        next.width=sizes.at(index).width();
        next.height=sizes.at(index).height();
    } else {
        next.onvif=source.alternatives.at(index);
        next.streamUrl=visnexo::resolveStream(next.onvif);
        if(!next.streamUrl.isEmpty())next.onvif=visnexo::completePtzProfile(std::move(next.onvif));
        next.width=next.onvif.width;
        next.height=next.onvif.height;
    }
    bool ok=visnexo::replaceReader(source,reader,std::move(next),first,visnexo::openDevice,&format);
    QMetaObject::invokeMethod(this,[this,generation,ok,source]{finishQuality(generation,ok,source);});
    return ok;
}

void Studio::finishQuality(quint64 generation,bool ok,visnexo::Source source){
    if(generation!=sourceGeneration || !switching)return;
    switching=false;
    if(ok){
        currentSource=std::move(source);
        ++aiGeneration;
        images->analyzed={};
        emit aiResult({});
        emit ptzChanged(currentSource.onvif.supportsPan(),currentSource.onvif.supportsZoom(),ptzBusy);
    }
    emit qualityChanged();
    emit notice(ok ? "Perfil aplicado. Confira a resolução recebida." :
                     "Perfil indisponível. Tentando manter a configuração anterior.");
}
