#include "detector.h"
#include <onnxruntime_cxx_api.h>
#ifdef VISNEXO_DIRECTML
#include <dml_provider_factory.h>
#endif
#include <opencv2/imgproc.hpp>
#include <QMap>
#include <algorithm>
#include <cmath>
#include <filesystem>

namespace visnexo {
namespace {
const QMap<int,QString> labels={
    {381, "Pessoa"},
    {322, "Pessoa"},
    {594, "Pessoa"},
    {63, "Pessoa"},
    {216, "Pessoa"},
    {90, "Carro"},
    {42, "Bicicleta"},
    {558, "Caminhão"},
    {73, "Ônibus"},
    {564, "Van"},
    {567, "Veículo"},
    {342, "Moto"},
    {550, "Trem"},
    {52, "Barco"},
    {3, "Avião"},
    {7, "Animal"},
    {160, "Cachorro"},
    {96, "Gato"},
    {321, "Mamífero"},
    {255, "Cavalo"},
    {99, "Gado"},
    {452, "Ovelha"},
    {219, "Cabra"},
    {387, "Porco"},
    {411, "Coelho"},
    {343, "Roedor"},
    {488, "Esquilo"},
    {206, "Raposa"},
    {108, "Galinha"},
    {49, "Ave"},
    {479, "Ave"},
    {176, "Ave"},
    {184, "Ave"},
    {84, "Ave"},
    {371, "Ave"},
    {416, "Ave"},
    {379, "Ave"},
    {361, "Ave"},
    {174, "Ave"},
    {225, "Ave"},
    {320, "Ave"},
    {276, "Inseto"},
    {75, "Borboleta"},
    {35, "Abelha"},
    {8, "Formiga"},
    {167, "Libélula"},
    {38, "Besouro"},
    {98, "Lagarta"},
    {300, "Joaninha"},
    {482, "Aranha"},
    {532, "Carrapato"},
    {440, "Escorpião"},
    {102, "Centopeia"},
    {469, "Caracol"},
    {315, "Lagarto"},
    {421, "Réptil"},
    {470, "Serpente"},
    {209, "Sapo"},
    {192, "Peixe"},
    {33, "Urso"},
    {179, "Elefante"},
    {215, "Girafa"},
    {599, "Zebra"},
    {393, "Planta"},
    {195, "Flor"},
    {553, "Árvore"},
    {258, "Planta"},
    {257, "Casa"},
    {70, "Edificação"},
    {164, "Porta"},
    {587, "Janela"},
    {104, "Cadeira"},
    {514, "Mesa"},
    {136, "Sofá"},
    {34, "Cama"},
    {15, "Mochila"},
    {237, "Bolsa"},
    {57, "Garrafa"},
    {345, "Caneca"},
    {60, "Tigela"},
    {304, "Notebook"},
    {527, "Televisão"},
    {54, "Livro"},
    {82, "Câmera"},
    {113, "Relógio"},
    {19, "Bola"},
    {562, "Guarda-chuva"},
    {248, "Capacete"},
    {62, "Caixa"},
    {547, "Brinquedo"},
    {341, "Mariposa ou borboleta"},
    {302, "Veículo terrestre"},
    {339, "Celular"},
    {128, "Monitor"},
    {127, "Teclado"},
    {129, "Mouse"},
    {497, "Poste de luz"},
    {548, "Semáforo"},
    {549, "Placa de trânsito"},
    {261, "Pessoa"}
};
const QMap<int,QString> coco={
    {0,"Pessoa"},{1,"Bicicleta"},{2,"Carro"},{3,"Moto"},{4,"Avião"},{5,"Ônibus"},{6,"Trem"},
    {7,"Caminhão"},{8,"Barco"},{9,"Semáforo"},{14,"Ave"},{15,"Gato"},{16,"Cachorro"},
    {17,"Cavalo"},{18,"Ovelha"},{19,"Gado"},{20,"Elefante"},{21,"Urso"},{22,"Zebra"},{23,"Girafa"},
    {62,"Monitor"},{64,"Mouse"},{66,"Teclado"},{67,"Celular"}
};
struct Candidate { cv::Rect2f box; float score; QString label; };
constexpr int side=640;
}

struct Detector::Model {
    Ort::Env env{ORT_LOGGING_LEVEL_ERROR,"Visnexo"};
    Ort::Session session{nullptr};
    Ort::MemoryInfo memory=Ort::MemoryInfo::CreateCpu(OrtArenaAllocator,OrtMemTypeDefault);
    std::vector<float> pixels=std::vector<float>(3*side*side);
    std::string input,output;
    bool alternate,endToEnd;
    Model(const QString& path,bool gpu) : alternate(path.endsWith("yolox_s.onnx")),endToEnd(path.endsWith("yolo26s.onnx")) {
        Ort::SessionOptions options;
        options.SetIntraOpNumThreads(4);
        options.SetInterOpNumThreads(1);
        options.AddConfigEntry("session.intra_op.allow_spinning","0");
#ifdef VISNEXO_DIRECTML
        if (gpu) {
            options.SetExecutionMode(ExecutionMode::ORT_SEQUENTIAL);
            options.DisableMemPattern();
            const OrtDmlApi* api=nullptr;
            Ort::ThrowOnError(Ort::GetApi().GetExecutionProviderApi("DML",ORT_API_VERSION,
                              reinterpret_cast<const void**>(&api)));
            Ort::ThrowOnError(api->SessionOptionsAppendExecutionProvider_DML(options,0));
        }
#endif
#ifdef _WIN32
        const auto file=path.toStdWString();
        session=Ort::Session(env,file.c_str(),options);
#else
        const auto file=path.toUtf8();
        session=Ort::Session(env,file.constData(),options);
#endif
        Ort::AllocatorWithDefaultOptions allocator;
        input=session.GetInputNameAllocated(0,allocator).get();
        output=session.GetOutputNameAllocated(0,allocator).get();
        auto shape=session.GetInputTypeInfo(0).GetTensorTypeAndShapeInfo().GetShape();
        if (endToEnd && shape.size()==4 && shape[0]==-1) shape[0]=1;
        if (shape!=std::vector<int64_t>{1,3,side,side})
            throw std::runtime_error("Formato de entrada incompatível");
    }
};

Detector::Detector(const QString& path,bool gpu):model(std::make_unique<Model>(path,gpu)) {}
Detector::~Detector()=default;
QStringList Detector::classes(bool alternate) {
    auto result=(alternate ? coco : labels).values();
    result.removeDuplicates();
    result.sort();
    return result;
}

QVariantList Detector::detect(const cv::Mat& bgr,double threshold) {
    if (bgr.empty() || bgr.type()!=CV_8UC3) return {};
    float scale=float(side)/std::max(bgr.cols,bgr.rows);
    int w=std::max(1,cvRound(bgr.cols*scale)), h=std::max(1,cvRound(bgr.rows*scale));
    int left=(side-w)/2,top=(side-h)/2;
    if (model->alternate) left=top=0;
    cv::Mat square(side,side,CV_8UC3,cv::Scalar::all(114));
    cv::resize(bgr,square(cv::Rect(left,top,w,h)),{w,h});
    auto& m=*model;
    for(int i=0;i<side*side;++i) {
        const auto& px=square.ptr<cv::Vec3b>()[i];
        for(int c=0;c<3;++c) m.pixels[c*side*side+i]=m.alternate ? float(px[c]) : px[2-c]/255.f;
    }
    const int64_t dims[]={1,3,side,side};
    auto tensor=Ort::Value::CreateTensor<float>(m.memory,m.pixels.data(),m.pixels.size(),dims,4);
    const char* input=m.input.c_str();
    const char* outputs[]={m.endToEnd ? "logits" : m.output.c_str(),"pred_boxes"};
    auto values=m.session.Run(Ort::RunOptions{nullptr},&input,&tensor,1,outputs,m.endToEnd ? 2 : 1);
    const auto shape=values[0].GetTensorTypeAndShapeInfo().GetShape();
    std::vector<Candidate> candidates;
    if (m.endToEnd) {
        if (shape!=std::vector<int64_t>{1,300,80} ||
            values[1].GetTensorTypeAndShapeInfo().GetShape()!=std::vector<int64_t>{1,300,4})
            throw std::runtime_error("Saída YOLO26 inválida");
        auto scores=values[0].GetTensorData<float>();
        auto boxData=values[1].GetTensorData<float>();
        for(int i=0;i<300;++i,scores+=80,boxData+=4) {
            int k=int(std::max_element(scores,scores+80)-scores);
            float score=1.f/(1.f+std::exp(-scores[k]));
            if (score<=threshold || !coco.contains(k)) continue;
            cv::Rect2f box(((boxData[0]-.5f*boxData[2])*side-left)/w,
                           ((boxData[1]-.5f*boxData[3])*side-top)/h,
                           boxData[2]*side/w,boxData[3]*side/h);
            box &= cv::Rect2f(0,0,1,1);
            if (box.area()>0) candidates.push_back({box,score,coco.value(k)});
        }
    } else if (m.alternate) {
        if (shape!=std::vector<int64_t>{1,8400,85}) throw std::runtime_error("Saída YOLOX inválida");
        auto p=values[0].GetTensorData<float>();
        for (int stride:{8,16,32}) for(int y=0;y<side/stride;++y) for(int x=0;x<side/stride;++x,p+=85) {
            if (p[4]<=threshold) continue;
            int k=int(std::max_element(p+5,p+85)-(p+5));
            float score=p[4]*p[k+5];
            if (score<=threshold || !coco.contains(k)) continue;
            float bw=std::exp(p[2])*stride/w,bh=std::exp(p[3])*stride/h;
            cv::Rect2f box((p[0]+x)*stride/w-bw/2,(p[1]+y)*stride/h-bh/2,bw,bh);
            box &= cv::Rect2f(0,0,1,1);
            if (box.area()>0) candidates.push_back({box,score,coco.value(k)});
        }
    } else {
    if (shape.size()!=3 || shape[0]!=1 || shape[1]!=605 || shape[2]!=8400)
        throw std::runtime_error("Formato de saída incompatível");
    const float* data=values[0].GetTensorData<float>();
    constexpr int n=8400;
    std::vector<float> best(n,float(threshold));
    std::vector<int> index(n,-1);
    for(auto it=labels.cbegin();it!=labels.cend();++it) {
        auto confidence=data+(it.key()+4)*n;
        for(int i=0;i<n;++i)
            if (confidence[i]>best[i]) { best[i]=confidence[i]; index[i]=it.key(); }
    }
    for(int i=0;i<n;++i) {
        if (index[i]<0) continue;
        float width=data[i+2*n]/w,height=data[i+3*n]/h;
        float x=(data[i]-left)/w-width/2, y=(data[i+n]-top)/h-height/2;
        cv::Rect2f box=cv::Rect2f(x,y,width,height)&cv::Rect2f(0,0,1,1);
        if (box.area()>0) candidates.push_back({box,best[i],labels.value(index[i])});
    }
    }
    std::sort(candidates.begin(),candidates.end(),[](const auto& a,const auto& b){return a.score>b.score;});
    std::vector<Candidate> kept;
    QVariantList result;
    for(const auto& hit:candidates) {
        auto b=hit.box;
        bool duplicate=!m.endToEnd && std::any_of(kept.begin(),kept.end(),[&](const Candidate& other){
            float overlap=(b&other.box).area();
            return overlap>(b.area()+other.box.area()-overlap)*(hit.label==other.label ? .45f : .78f);
        });
        if (duplicate) continue;
        kept.push_back(hit);
        result.append(QVariantMap{{"x",b.x},{"y",b.y},{"w",b.width},{"h",b.height},
                                  {"label",hit.label},{"score",hit.score}});
        if (result.size()==40) break;
    }
    return result;
}
}
