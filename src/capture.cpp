#include "capture.h"
#include <QFileInfo>
#include <QFile>
#include <QCryptographicHash>
#include <chrono>
#include <cmath>
#include <thread>
#include <vector>
#ifdef _WIN32
#include <dshow.h>
#include <wrl/client.h>
#else
#include <QDir>
#endif

namespace visnexo {
using namespace std::chrono;
using namespace std::chrono_literals;

QStringList cameras(QStringList* ids) {
    if (ids) ids->clear();
    QStringList names;
#ifdef _WIN32
    using Microsoft::WRL::ComPtr;
    auto hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    {
        ComPtr<ICreateDevEnum> devices;
        ComPtr<IEnumMoniker> list;
        if (SUCCEEDED(CoCreateInstance(CLSID_SystemDeviceEnum, nullptr, CLSCTX_INPROC_SERVER,
                                       IID_PPV_ARGS(&devices))) &&
            devices->CreateClassEnumerator(CLSID_VideoInputDeviceCategory, &list, 0) == S_OK) {
            ComPtr<IMoniker> entry;
            while (list->Next(1, entry.ReleaseAndGetAddressOf(), nullptr) == S_OK) {
                ComPtr<IPropertyBag> bag;
                VARIANT value{};
                QString name = "Camera";
                if (SUCCEEDED(entry->BindToStorage(nullptr, nullptr, IID_PPV_ARGS(&bag))) &&
                    SUCCEEDED(bag->Read(L"FriendlyName", &value, nullptr)) && value.vt == VT_BSTR)
                    name = QString::fromWCharArray(value.bstrVal);
                VariantClear(&value);
                if (ids) {
                    QString id;
                    if (bag && SUCCEEDED(bag->Read(L"DevicePath",&value,nullptr)) && value.vt==VT_BSTR)
                        id=QString::fromWCharArray(value.bstrVal);
                    VariantClear(&value);
                    ids->append(id.isEmpty() ? QString{} : QString::fromLatin1(
                        QCryptographicHash::hash(id.toUtf8(),QCryptographicHash::Sha256).toHex()));
                }
                names << QString::number(names.size()) + " · " + name;
            }
        }
    }
    if (SUCCEEDED(hr)) CoUninitialize();
#elif defined(Q_OS_MACOS)
    extern QStringList appleCameras(QStringList*);
    return appleCameras(ids);
#elif defined(Q_OS_LINUX)
    const QDir devices("/dev");
    const QDir stable("/dev/v4l/by-id");
    const auto aliases=stable.entryInfoList(QDir::System | QDir::Files);
    for(const auto& entry:devices.entryInfoList({"video[0-9]*"},QDir::System)){
        const auto base=entry.fileName();
        QFile label("/sys/class/video4linux/"+base+"/name");
        const auto description=label.open(QIODevice::ReadOnly) ? QString::fromUtf8(label.read(512)).trimmed():QString{};
        names.append(base+(description.isEmpty() ? QString{} : " · "+description));
        if(ids){
            const auto alias=std::find_if(aliases.cbegin(),aliases.cend(),[&](const auto& link){
                return link.canonicalFilePath()==entry.absoluteFilePath();
            });
            ids->append(alias==aliases.cend() ? QString{}:QString::fromLatin1(
                QCryptographicHash::hash(alias->fileName().toUtf8(),QCryptographicHash::Sha256).toHex()));
        }
    }
#endif
    return names;
}

static std::vector<int> decoderOptions(std::vector<int> options={}) {
#if CV_VERSION_MAJOR > 4 || (CV_VERSION_MAJOR == 4 && CV_VERSION_MINOR >= 10)
    options.insert(options.end(),{cv::CAP_PROP_N_THREADS,1});
#endif
    return options;
}

Reader openDevice(const Source& s,CaptureFormat& format) {
    format={};
    auto stream = std::make_shared<cv::VideoCapture>();
    if (!s.streamUrl.isEmpty()) {
        const bool hls=hlsStream(QUrl(s.streamUrl));
        if (!stream->open(s.streamUrl.toStdString(),cv::CAP_FFMPEG,decoderOptions({
            cv::CAP_PROP_OPEN_TIMEOUT_MSEC,hls ? hlsOpenTimeoutMs : 5000,
            cv::CAP_PROP_READ_TIMEOUT_MSEC,hls ? 10000 : 4000})))
            return {};
    } else if (s.live()) {
        int index=s.camera;
        if (!s.fingerprint.isEmpty()) {
            QStringList ids;
            cameras(&ids);
            if (ids.count(s.fingerprint)!=1) return {};
            index=ids.indexOf(s.fingerprint);
        } else if (!s.expectedName.isEmpty() && cameras().value(index)!=s.expectedName) return {};
#ifdef _WIN32
        if (!stream->open(index, cv::CAP_DSHOW)) return {};
#elif defined(Q_OS_MACOS)
        if (!stream->open(index, cv::CAP_AVFOUNDATION)) return {};
#elif defined(Q_OS_LINUX)
        const auto name=cameras().value(index).section(' ',0,0);
        if(name.isEmpty() || !stream->open(("/dev/"+name).toStdString(),cv::CAP_V4L2))return {};
#else
        if (!stream->open(index, cv::CAP_ANY)) return {};
#endif
        if (s.width && s.height) {
            stream->set(cv::CAP_PROP_FRAME_WIDTH, s.width);
            stream->set(cv::CAP_PROP_FRAME_HEIGHT, s.height);
        }
        if (s.fps>0) stream->set(cv::CAP_PROP_FPS,s.fps);
    } else {
        if (!QFileInfo(s.path).isFile() ||
            !stream->open(s.path.toStdString(),cv::CAP_FFMPEG,decoderOptions()))
            return {};
        if(s.startFrame>0 && (s.startFrame>=stream->get(cv::CAP_PROP_FRAME_COUNT) ||
                             !stream->set(cv::CAP_PROP_POS_FRAMES,s.startFrame)))return {};
        format.playbackFps=stream->get(cv::CAP_PROP_FPS);
    }
    if(!s.path.isEmpty() || !s.streamUrl.isEmpty()){
        const auto kbps=stream->get(cv::CAP_PROP_BITRATE);
        if(std::isfinite(kbps) && kbps>0)format.bitrateKbps=kbps;
    }
    return [stream](cv::Mat& mat) { return stream->read(mat) && !mat.empty(); };
}

static void waitUntil(std::stop_token stop, steady_clock::time_point deadline) {
    while (!stop.stop_requested() && steady_clock::now() < deadline)
        std::this_thread::sleep_until(std::min(deadline, steady_clock::now() + 10ms));
}

// Called only on the capture thread. Never publish a probe frame to the UI directly.
bool replaceReader(Source& active,Reader& read,Source candidate,cv::Mat& first,const Open& open,CaptureFormat* format) {
    if(!active.live() || !candidate.live())return false;
    const bool usb=active.streamUrl.isEmpty();
    if(usb) {
        if(active.fingerprint.isEmpty() || active.fingerprint!=candidate.fingerprint ||
           !candidate.streamUrl.isEmpty())return false;
        read={}; // DirectShow devices can be exclusive.
    } else {
        if(matchingProfiles(active.onvif,{candidate.onvif}).isEmpty() ||
           !localStream(QUrl(candidate.streamUrl)) ||
           QUrl(candidate.streamUrl).host()!=active.onvif.media.host())return false;
    }
    CaptureFormat nextFormat;
    try {
        auto next=open(candidate,nextFormat);
        cv::Mat probe;
        if(next && next(probe) && !probe.empty() &&
           (!candidate.width || (probe.cols==candidate.width && probe.rows==candidate.height))) {
            read=std::move(next);
            active=std::move(candidate);
            first=std::move(probe);
            if(format)*format=nextFormat;
            return true;
        }
    } catch(const cv::Exception&) {}
    if(usb){
        read=open(active,nextFormat);
        if(format)*format=nextFormat;
    }
    return false;
}

QString run(Source source, std::stop_token stop, std::function<void(Frame)> publish,
            std::function<void(QString)> status, Open open, ChangeReader change) {
    int total = 0, failures = 0;
    while (!stop.stop_requested()) {
        CaptureFormat format;
        try {
            auto read = open(source, format);
            auto start = steady_clock::now();
            int n = 0;
            while (read && !stop.stop_requested()) {
                cv::Mat mat;
                if(change && change(source,read,mat,format)) {
                    n=0;
                    start=steady_clock::now();
                }
                if (stop.stop_requested() || (mat.empty() && (!read || !read(mat)))) break;
                const auto rate=format.playbackFps;
                if (!source.live() && rate >= 1 && rate <= 500)
                    waitUntil(stop, start + duration_cast<steady_clock::duration>(duration<double>(n / rate)));
                if (stop.stop_requested()) break;
                auto now = steady_clock::now();
                if (!n) start = now;
                double elapsed = duration<double>(now - start).count();
                auto position=!source.live() && rate>=1 && rate<=500 ? qRound64((source.startFrame+n)*1000./rate) : -1;
                publish({std::move(mat), ++total, elapsed > 0 ? n / elapsed : 0,position,format.bitrateKbps});
                ++n;
                failures = 0;
            }
        } catch (const cv::Exception&) {
            if (!source.live()) return "Falha ao decodificar o vídeo";
        }
        if (stop.stop_requested()) break;
        if (!source.live()) return total ? "Leitura encerrada" : "Vídeo inválido ou incompatível";
        if (++failures > 3) return "Câmera indisponível";
        status(QString("Reconectando · %1/3").arg(failures));
        waitUntil(stop, steady_clock::now() + 1s);
    }
    return "Captura interrompida";
}
}
