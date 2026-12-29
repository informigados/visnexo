#include <QProcess>
#include <QSqlDatabase>
#include <QSqlQuery>
QSqlDatabase database();
#include "channels.h"
#include "../benchmarks/load.h"
#include <opencv2/imgproc.hpp>
#include <QGuiApplication>
#include <QWheelEvent>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QStandardPaths>
#include <QUuid>
#include <QDir>
#include <QSettings>
#include <QRegularExpression>
#include <QQuickItem>
#include <QTest>
#include <QSignalSpy>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJSValue>

static QQuickItem* findItem(QQuickItem* parent,QString name) {
    if (parent->objectName()==name) return parent;
    for (auto child:parent->childItems())
        if (auto found=findItem(child,name)) return found;
    return nullptr;
}

static int exerciseDataset(QQuickWindow* window, Studio& studio, QTemporaryDir& tmp) {
    window->setProperty("page",0);
    if (!QMetaObject::invokeMethod(window,"markFrame")) return 20;
    QTest::qWait(250);
    auto area=findItem(window->contentItem(),"drawArea");
    auto save=findItem(window->contentItem(),"saveSample");
    if (!area || !save || area->width()<100) return 21;
    auto point=[&](double x,double y){
        return area->mapToScene({x*area->width(),y*area->height()}).toPoint();
    };
    QTest::mousePress(window,Qt::LeftButton,{},point(.5,.08));
    QTest::mouseMove(window,point(.63,.21),30);
    QTest::mouseRelease(window,Qt::LeftButton,{},point(.63,.21));
    QTest::qWait(150);
    if (qEnvironmentVariableIsSet("VISNEXO_PREVIEW")) window->grabWindow().save("annotation.png");
    if (!save->isEnabled()) return 22;
    QSignalSpy stored(&studio,&Studio::sampleSaved);
    QTest::mouseClick(window,Qt::LeftButton,{},save->mapToScene(save->boundingRect().center()).toPoint());
    if (stored.isEmpty() && !stored.wait(3000)) return 23;
    if (!stored.takeFirst().first().toBool() || studio.samples().size()!=1) return 24;
    auto id=studio.samples().first().toMap()["id"].toInt();
    auto record=studio.loadSample(id);
    auto boxes=record["boxes"].toList();
    if (record["frame"].toInt()!=50 || record["position"].toInt()!=1960 || boxes.size()!=1 ||
        std::abs(boxes.first().toMap()["x"].toDouble()-.5)>.01 || sampleImage(id).size()!=QSize(640,480)) return 25;
    studio.storeSample(boxes,"Jardim","=teste",1,false);
    if (!stored.wait(3000) || !stored.takeFirst().first().toBool()) return 26;
    if (studio.freeze(0)["id"].toInt()!=id) return 33;
    auto originals=studio.events();
    if (originals.size()!=1 || studio.freeze(originals.first().toMap()["key"].toInt()).isEmpty()) return 34;
    studio.storeSample({},"Jardim","",2,true);
    if (!stored.wait(3000) || stored.takeFirst().first().toBool()) return 27;
    studio.storeSample({},"Jardim","",1,true);
    if (!stored.wait(3000) || !stored.takeFirst().first().toBool()) return 28;
    studio.discard();
    if (!studio.clearEvents() || !studio.events().isEmpty() || studio.samples().size()!=2) return 35;
    window->setProperty("page",2);
    QTest::qWait(250);
    if (qEnvironmentVariableIsSet("VISNEXO_PREVIEW")) window->grabWindow().save("journal.png");
    QSignalSpy exported(&studio,&Studio::exported);
    for (bool images:{false,true}) {
        QFile file(tmp.filePath(images ? "data.jsonl" : "data.csv"));
        studio.exportSamples(QUrl::fromLocalFile(file.fileName()),{id},images);
        if (!exported.wait(3000) || !exported.takeFirst().first().toBool() || !file.open(QIODevice::ReadOnly)) return 29;
        auto bytes=file.readAll();
        if (!images && !bytes.contains("'=teste")) return 30;
        if (images && QJsonDocument::fromJson(bytes).object()["jpegBase64"].toString().isEmpty()) return 31;
    }
    if (!studio.deleteSample(id) || studio.samples().size()!=1) return 32;
    auto trash=studio.trash();
    if (trash.size()!=3 || !studio.changeTrash(trash.first().toMap()["key"].toInt(),false)
        || studio.samples().size()!=2) return 36;
    if (!studio.deleteSample(id) || !studio.changeTrash(studio.trash().first().toMap()["key"].toInt(),true)
        || !sampleImage(id).isNull()) return 37;
    QFile exportedFile(tmp.filePath("data.csv"));
    auto url=QUrl::fromLocalFile(exportedFile.fileName());
    if (!studio.trashFile(url) || exportedFile.exists()) return 38;
    auto key=studio.trash().first().toMap()["key"].toInt();
    if (!exportedFile.open(QIODevice::WriteOnly)) return 39;
    exportedFile.write("collision");
    exportedFile.close();
    if (studio.changeTrash(key,false) || !exportedFile.rename(tmp.filePath("other.csv"))) return 40;
    if (!studio.changeTrash(key,false) || !QFileInfo::exists(url.toLocalFile())) return 41;
    if (!studio.trashFile(url) || !studio.changeTrash(studio.trash().first().toMap()["key"].toInt(),true)) return 42;
    for (int i=0;i<12;++i) {
        auto file=tmp.filePath(QString("row%1.csv").arg(i));
        QFile f(file);
        if (!f.open(QIODevice::WriteOnly)) return 43;
        f.close();
        if (!studio.trashFile(QUrl::fromLocalFile(file))) return 44;
    }
    auto media=findItem(window->contentItem(),"section1");
    if (!media) return 49;
    QTest::mouseClick(window,Qt::LeftButton,{},media->mapToScene(media->boundingRect().center()).toPoint());
    QTest::qWait(100);
    auto nav=findItem(window->contentItem(),"navigation4");
    if (!nav || nav->property("text").toString()!="Lixeira") return 49;
    QTest::mouseClick(window,Qt::LeftButton,{},nav->mapToScene(nav->boundingRect().center()).toPoint());
    if (window->property("page").toInt()!=4) return 50;
    QTest::qWait(180);
    if (qEnvironmentVariableIsSet("VISNEXO_PREVIEW")) window->grabWindow().save("trash.png");
    auto click=[&](QString name) {
        auto button=findItem(window->contentItem(),name);
        if (!button || !button->isEnabled()) return false;
        QTest::mouseClick(window,Qt::LeftButton,{},button->mapToScene(button->boundingRect().center()).toPoint());
        QTest::qWait(60);
        return true;
    };
    auto selected=findItem(window->contentItem(),"selectPagetrash");
    if (!selected || !click("selectPagetrash") || selected->parentItem()->property("count").toInt()!=10) return 70;
    if (!click("selectAlltrash") || selected->parentItem()->property("count").toInt()!=studio.trash().size()) return 71;
    auto next=findItem(window->contentItem(),"nextTrash");
    if (!next || !next->isEnabled()) return 45;
    QTest::mouseClick(window,Qt::LeftButton,{},next->mapToScene(next->boundingRect().center()).toPoint());
    QTest::qWait(80);
    if (next->isEnabled()) return 46;
    if (!click("selectPagetrash") || selected->parentItem()->property("count").toInt()!=studio.trash().size()-10) return 72;
    auto confirm=window->findChild<QObject*>("confirmtrash");
    if (!confirm || !click("purgeSelected") || !confirm->property("visible").toBool()) return 79;
    if(!QMetaObject::invokeMethod(confirm,"reject") || studio.trash().size()!=14) return 80;
    QTest::qWait(100);
    if(!click("purgeSelected") || !QMetaObject::invokeMethod(confirm,"accept") ||
       !QTest::qWaitFor([&]{return studio.trash().size()==10;},3000)) return 81;
    if (!click("selectAlltrash") || !click("batchActiontrash") ||
        !QMetaObject::invokeMethod(confirm,"accept") ||
        !QTest::qWaitFor([&]{return studio.trash().isEmpty();},3000)) return 82;
    QSignalSpy photo(&studio,&Studio::photoSaved);
    for(int i=0;i<2;++i)
        if (!studio.snapshot("Campo","Insetos",i) || !photo.wait(3000) || !photo.last().first().toBool()) return 73;
    auto pics=studio.photos();
    if (pics.size()!=2) return 74;
    auto a=pics.first().toMap()["key"],b=pics.last().toMap()["key"];
    auto time=pics.first().toMap()["time"];
    if (!studio.editPhotos({a,b},"","Jardim") || !studio.editPhotos({a},"Mosca","Insetos") ||
        studio.editPhotos({b},"../bad","Campo") || studio.photos().first().toMap()["time"]!=time) return 75;
    window->setProperty("page",8);
    QTest::qWait(180);
    if (qEnvironmentVariableIsSet("VISNEXO_PREVIEW")) window->grabWindow().save("photos.png");
    auto check=findItem(window->contentItem(),"photoCheck"+a.toString());
    if(!check || !click("photoCheck"+a.toString()) || !check->property("checked").toBool()) return 83;
    if (!studio.exportPhoto(a.toInt(),QUrl::fromLocalFile(tmp.path())) ||
        studio.exportPhoto(a.toInt(),QUrl::fromLocalFile(tmp.path()))) return 76;
    window->setProperty("page",0);
    if (!studio.moveToTrash("photos",a.toInt()) || studio.photos().size()!=1 ||
        !studio.changeTrash(studio.trash().first().toMap()["key"].toInt(),false) ||
        studio.photos().size()!=2 || !studio.moveToTrash("photos",b.toInt()) ||
        !studio.changeTrash(studio.trash().first().toMap()["key"].toInt(),true) ||
        !photoImage(b.toInt(),false).isNull()) return 77;
    window->setProperty("page",0);
    QSignalSpy inferred(&studio,&Studio::aiResult);
    window->setProperty("aiOn",true);
    if (!inferred.wait(6000) || inferred.last().first().toMap()["frame"].toInt()!=50) return 47;
    if (studio.freeze(-1)["frame"].toInt()!=50) return 48;
    const auto result=inferred.last().first().toMap();
    if(!result["processed"].toBool() || result["width"].toInt()!=640 || result["height"].toInt()!=480) return 229;
    window->setProperty("aiProcessed",true);
    if(!QMetaObject::invokeMethod(window,"openPresentation",Q_ARG(QVariant,0),Q_ARG(QVariant,3))) return 230;
    QTest::qWait(180);
    auto aiView=findItem(window->contentItem(),"monitorAiLiveView");
    if(!aiView || !aiView->isVisible() ||
       !aiView->property("sourcePath").toString().startsWith("image://frames/result-processed/")) return 231;
    const auto center=aiView->mapToScene(aiView->boundingRect().center()).toPoint();
    QWheelEvent wheel(center,window->mapToGlobal(center),{},QPoint(0,480),Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
    QCoreApplication::sendEvent(window,&wheel);
    QTest::qWait(80);
    if(aiView->property("zoom").toDouble()<=1.0) return 232;
    QTest::mousePress(window,Qt::LeftButton,{},center);
    QTest::mouseMove(window,center+QPoint(65,40),80);
    QTest::mouseRelease(window,Qt::LeftButton,{},center+QPoint(65,40));
    if(aiView->property("panX").toDouble()<=10) return 233;
    QTest::keyClick(window,Qt::Key_Escape);
    window->setProperty("aiProcessed",false);
    if (qEnvironmentVariableIsSet("VISNEXO_AI_TEST")) {
        auto img=QImage(qEnvironmentVariable("VISNEXO_AI_TEST")).convertToFormat(QImage::Format_BGR888);
        if (img.isNull()) return 51;
        studio.images->current.original=img;
        studio.images->current.metadata["session"]="test-objects";
        studio.enableAI(true);
        if (!inferred.wait(6000)) return 52;
        QStringList names;
        for(auto box:studio.freeze(-1)["boxes"].toList()) names<<box.toMap()["label"].toString();
        if (!names.contains("Pessoa") || !names.contains("Ônibus")) return 53;
        const int originalModel=studio.selectedDetector();
        const auto available=studio.availableDetectors();
        if(available.contains(QVariant(2))){
            if(studio.selectedDetector()!=2){
                studio.selectDetector(2);
                if(!inferred.wait(6000))return 78;
            }
            const auto reviewed=studio.freeze(-1);
            if(reviewed["model"]!="yolox_s" || reviewed["boxes"].toList().isEmpty())return 78;
        }
        if(available.contains(QVariant(1))){
            if(studio.selectedDetector()!=1){
                studio.selectDetector(1);
                if(!inferred.wait(8000))return 85;
            }
            const auto reviewed=studio.freeze(-1);
            if(reviewed["model"]!="yolo26s")return 86;
            bool bus=false,person=false;
            for(auto value:reviewed["boxes"].toList()){
                const auto box=value.toMap();
                if(box["label"]=="Ônibus" && box["w"].toDouble()>.6 && box["h"].toDouble()>.3)bus=true;
                if(box["label"]=="Pessoa")person=true;
            }
            if(!person || !bus)return 87;
        }
        if(studio.selectedDetector()!=originalModel){
            studio.selectDetector(originalModel);
            if(!inferred.wait(6000))return 84;
        }
    }
    studio.discard();
    if (qEnvironmentVariableIsSet("VISNEXO_PREVIEW")) {
        QTest::qWait(150);
        window->grabWindow().save("ai.png");
        for (int index:{5,6,7}) {
            window->setProperty("page",index);
            QTest::qWait(100);
            window->grabWindow().save(QString("page%1.png").arg(index));
        }
        window->setProperty("page",0);
        auto panel=window->findChild<QObject*>("analysis");
        if (!panel || !QMetaObject::invokeMethod(panel,"open")) return 55;
        QTest::qWait(200);
        window->grabWindow().save("settings.png");
        QMetaObject::invokeMethod(panel,"close");
    }
    return 0;
}

static int exerciseChannels(QQuickWindow* window,QQmlEngine& engine,const QString& dir,const QString& path) {
    auto all=engine.rootContext()->contextProperty("channels").toList();
    if (all.size()!=channelCount) return 56;
    const auto slowPath=QDir(dir).filePath("channel-fixture.avi");
    cv::VideoCapture input(path.toStdString(),cv::CAP_FFMPEG);
    cv::VideoWriter fixture(slowPath.toStdString(),cv::CAP_FFMPEG,cv::VideoWriter::fourcc('M','J','P','G'),10,{640,480});
    if(!input.isOpened() || !fixture.isOpened())return 244;
    cv::Mat frame;
    while(input.read(frame))fixture.write(frame);
    fixture.release();
    input.release();
    auto channel=[&](int i){return qobject_cast<Studio*>(all[i].value<QObject*>());};
    window->setProperty("page",5);
    auto recorderUI=window->findChild<QObject*>("library");
    if(!recorderUI)return 148;
    recorderUI->setProperty("folder",QUrl::fromLocalFile(dir));
    for (int i=1;i<4;++i) {
        auto c=channel(i);
        c->options({{"hide",true},{"mask",QVariantList{0,0,50,50}},{"motion",false}});
        c->configure(10,0,100,128);
        c->file(QUrl::fromLocalFile(slowPath));
        if (i==1) {
            if(!QTest::qWaitFor([&]{return c->images->current.frames>0;},2000) ||
               !QMetaObject::invokeMethod(recorderUI,"quick",Q_ARG(QVariant,i),Q_ARG(QVariant,true)) ||
               !c->health()["recording"].toBool() || c->ptz("up"))return 149;
        } else if (!c->record(QUrl::fromLocalFile(dir),{{"processed",i==2}}))return 57;
    }
    QTest::qWait(800);
    if (qEnvironmentVariableIsSet("VISNEXO_PREVIEW")) window->grabWindow().save("mosaic.png");
    for(int i=1;i<4;++i) {
        auto& p=channel(i)->images->current;
        if (!p.frames || p.original.pixelColor(50,50)!=QColor(Qt::black)
            || p.processed.pixelColor(50,50)!=QColor(Qt::black)) return 58;
    }
    auto wall=findItem(window->contentItem(),"mosaicWall");
    auto view=findItem(window->contentItem(),"liveView1");
    auto card=[&](int n){return findItem(window->contentItem(),"mosaicCard"+QString::number(n));};
    if(!wall || !view || !card(0) || !card(1) || !card(2) || !card(3)) return 112;
    if(channel(1)->switchQuality(1) || !channel(1)->streamOptions()["items"].toStringList().isEmpty())return 153;
    card(1)->setProperty("streamInfo",QVariantMap{{"items",QStringList{"SD · 640 × 480","HD · 1280 × 720"}},
        {"usb",true},{"busy",false},{"index",0}});
    auto button=findItem(window->contentItem(),"openTools1");
    if(!button)return 150;
    QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,button->mapToScene(button->boundingRect().center()).toPoint());
    QTest::qWait(80);
    if(qEnvironmentVariableIsSet("VISNEXO_PREVIEW"))window->grabWindow().save("cameraTools.png");
    if(!button->property("selected").toBool())return 151;
    auto quality=findItem(window->contentItem(),"sourceQuality1");
    if(!quality || !quality->isVisible() || quality->isEnabled())return 154;
    card(1)->setProperty("streamInfo",channel(1)->streamOptions());
    QTest::keyClick(window,Qt::Key_Escape);
    QTest::qWait(60);
    if(button->property("selected").toBool())return 152;
    const int counts[]={4,2,4,1,6,8,10,12,15,16};
    for(int layout=0;layout<10;++layout) {
        wall->setProperty("arrangement",layout);
        int visible=0;
        for(int n=0;n<channelCount;++n){
            auto tile=card(n);
            if(!tile) return 127;
            if(!tile->isVisible())continue;
            ++visible;
            const auto rect=tile->mapRectToScene(tile->boundingRect());
            if(rect.width()<140 || rect.height()<84 || rect.left()<0 || rect.right()>window->width()+1 ||
                rect.bottom()>window->height()+1) return 128;
            for(int j=0;j<n;++j)
                if(card(j)->isVisible() && rect.intersects(card(j)->mapRectToScene(card(j)->boundingRect())))return 129;
        }
        if(visible!=counts[layout])return 130;
    }
    QTest::qWait(60);
    if(qEnvironmentVariableIsSet("VISNEXO_PREVIEW"))window->grabWindow().save("grid16.png");
    wall->setProperty("arrangement",1);
    QTest::qWait(50);
    if(!card(0)->isVisible() || !card(1)->isVisible() || card(2)->isVisible() || card(3)->isVisible()) return 113;
    view=findItem(window->contentItem(),"liveView1");
    if(!view || !QMetaObject::invokeMethod(view,"magnify",Q_ARG(QVariant,20),Q_ARG(QVariant,5),Q_ARG(QVariant,5)) ||
       view->property("zoom").toDouble()!=8 || view->property("panX").toDouble()<=0) return 114;
    if(qEnvironmentVariableIsSet("VISNEXO_PREVIEW")) window->grabWindow().save("duo.png");
    auto before=channel(0)->photos().size();
    wall->setProperty("secondary",2);
    wall->setProperty("primary",1);
    if(!QMetaObject::invokeMethod(wall,"captureVisible")) return 122;
    auto gallery=window->findChild<QObject*>("gallery");
    if(!gallery || !QTest::qWaitFor([&]{return !gallery->property("saving").toBool();},2500)) return 123;
    auto saved=channel(0)->photos();
    if(saved.size()!=before+2) return 124;
    QStringList captured;
    for(int i=0;i<2;++i) {
        auto row=saved[i].toMap();
        auto img=photoImage(row["key"].toInt(),false);
        if(row["album"]!="Mosaico" || img.size()!=QSize(640,480) ||
           img.pixelColor(50,50)!=QColor(Qt::black) || img.pixelColor(500,380)==QColor(Qt::black)) return 125;
        captured.append(row["source"].toString().left(2));
    }
    if(!captured.contains("C2") || !captured.contains("C3")) return 126;
    wall->setProperty("arrangement",2);
    QTest::qWait(80);
    if(card(1)->width()<=card(0)->width() || !card(3)->isVisible() || card(3)->y()<=card(2)->y()) return 115;
    view=findItem(window->contentItem(),"liveView1");
    if(!view || !QMetaObject::invokeMethod(view,"reset") || view->property("zoom").toDouble()!=1) return 116;
    if(qEnvironmentVariableIsSet("VISNEXO_PREVIEW")) window->grabWindow().save("focus.png");
    wall->setProperty("solo",3);
    QTest::qWait(50);
    if(card(1)->isVisible() || !card(3)->isVisible()) return 117;
    wall->setProperty("solo",-1);
    wall->setProperty("arrangement",0);
    wall->setProperty("primary",0);
    if (!channel(1)->saveDevice("Fonte reservada")) return 86;
    auto hub=window->findChild<QObject*>("central");
    if (!hub || !QMetaObject::invokeMethod(hub,"open")) return 87;
    QTest::qWait(230);
    if (qEnvironmentVariableIsSet("VISNEXO_PREVIEW")) window->grabWindow().save("control.png");
    QMetaObject::invokeMethod(hub,"close");
    auto count=[&]{return QDir(dir).entryList({"Visnexo_C?_*.avi"}).filter(QRegularExpression("(?<!part)[.]avi$")).size();};
    if (!QTest::qWaitFor([&]{return count()==3;},6000)) return 59;
    wall->setProperty("arrangement",7);
    wall->setProperty("primary",11);
    if(!card(15)->isVisible() || card(9)->isVisible())return 131;
    if(!QMetaObject::invokeMethod(window,"present",Q_ARG(QVariant,1)))return 132;
    QTest::qWait(100);
    if(!window->property("presenting").toBool() || !card(1)->isVisible() || card(0)->isVisible()
        || card(1)->width()<window->width()-1 || card(1)->height()<window->height()-1)return 133;
    if(qEnvironmentVariableIsSet("VISNEXO_PREVIEW"))window->grabWindow().save("fullscreen.png");
    QTest::keyClick(window,Qt::Key_Escape);
    QTest::qWait(100);
    if(window->property("presenting").toBool() || !card(15)->isVisible() || wall->property("primary").toInt()!=11)return 134;
    QTest::keyClick(window,Qt::Key_F11);
    QTest::qWait(80);
    if(!window->property("presenting").toBool() || !card(15)->isVisible() ||
       !card(22)->isVisible() || card(23)->isVisible() || card(1)->isVisible())return 135;
    QTest::keyClick(window,Qt::Key_Escape);
    QTest::qWait(60);
    if(window->property("presenting").toBool()) return 136;
    auto doubleClick=[&](QQuickItem* item){
        const auto point=item->mapToScene(item->boundingRect().center()).toPoint();
        QTest::mouseMove(window,point,20);
        QTest::mouseDClick(window,Qt::LeftButton,Qt::NoModifier,point);
        QTest::qWait(80);
    };
    auto escape=[&](){QTest::keyClick(window,Qt::Key_Escape); QTest::qWait(80);};
    for(int layout:{9,3}){
        wall->setProperty("arrangement",layout);
        wall->setProperty("primary",1);
        QTest::qWait(80);
        view=findItem(window->contentItem(),"liveView1");
        if(!view)return 139;
        doubleClick(view);
        if(wall->property("solo").toInt()!=1 || window->property("presenting").toBool()){
            qWarning()<<"Grid double-click"<<layout<<wall->property("solo")<<wall->property("primary")
                      <<view->isVisible()<<view->property("state")<<window->property("presenting");
            return 139;
        }
        doubleClick(view);
        if(!window->property("presenting").toBool() || wall->property("displayIndex").toInt()!=1)return 140;
        escape();
        if(window->property("presenting").toBool() || wall->property("solo").toInt()!=1)return 141;
        escape();
        if(wall->property("solo").toInt()!=-1 || wall->property("arrangement").toInt()!=layout ||
           wall->property("primary").toInt()!=1 || card(15)->isVisible()!=(layout==9))return 142;
    }
    window->setProperty("page",0);
    QTest::qWait(100);
    auto original=findItem(window->contentItem(),"monitorOriginalLiveView");
    if(!original || !original->isVisible())return 213;
    original->setProperty("zoom",2.0);
    QTest::qWait(50);
    if(original->property("limitX").toDouble()<=0 && original->property("limitY").toDouble()<=0)return 214;
    original->setProperty("zoom",1.0);
    channel(0)->ptzChanged(true,true,false);
    QTest::qWait(80);
    auto ptz=findItem(window->contentItem(),"monitorOriginalLiveViewPtz");
    if(!ptz || !ptz->isVisible())return 215;
    QTest::mouseClick(window,Qt::LeftButton,{},ptz->mapToScene(ptz->boundingRect().center()).toPoint());
    QTest::qWait(150);
    auto motorPanel=window->findChild<QObject*>("monitorCameraTools");
    if(!motorPanel || !motorPanel->property("ptzOnly").toBool() ||
       !motorPanel->property("opened").toBool())return 216;
    auto grip=findItem(window->contentItem(),"cameraToolsDragMonitor1");
    if(!grip)return 217;
    const auto start=grip->mapToScene(grip->boundingRect().center()).toPoint();
    const auto initialX=motorPanel->property("x").toDouble();
    const auto initialY=motorPanel->property("y").toDouble();
    QTest::mousePress(window,Qt::LeftButton,{},start);
    QTest::mouseMove(window,start+QPoint(-32,22),60);
    QTest::mouseMove(window,start+QPoint(-90,55),60);
    QTest::mouseRelease(window,Qt::LeftButton,{},start+QPoint(-90,55));
    if(motorPanel->property("x").toDouble()>=initialX-20 ||
       motorPanel->property("y").toDouble()<=initialY+10){
        qWarning()<<"PTZ panel drag"<<initialX<<initialY<<motorPanel->property("x")<<motorPanel->property("y");
        return 218;
    }
    QMetaObject::invokeMethod(motorPanel,"close");
    QTest::qWait(80);
    window->setProperty("focusPane",1);
    QTest::keyClick(window,Qt::Key_F11);
    QTest::qWait(120);
    if(window->property("projectedPane").toInt()!=1)return 219;
    QTest::mouseMove(window,original->mapToScene(original->boundingRect().center()).toPoint(),60);
    QTest::qWait(120);
    if(!ptz->isVisible())return 220;
    QTest::mouseClick(window,Qt::LeftButton,{},ptz->mapToScene(ptz->boundingRect().center()).toPoint());
    QTest::qWait(150);
    if(!motorPanel->property("opened").toBool())return 221;
    if(qEnvironmentVariableIsSet("VISNEXO_PREVIEW"))window->grabWindow().save("ptz-fullscreen.png");
    QMetaObject::invokeMethod(motorPanel,"close");
    QTest::qWait(80);
    escape();
    escape();
    channel(0)->ptzChanged(false,false,false);
    auto monitor=findItem(window->contentItem(),"monitorImage2");
    if(!monitor || !monitor->isVisible())return 143;
    doubleClick(monitor);
    if(window->property("focusPane").toInt()!=2)return 144;
    doubleClick(monitor);
    if(window->property("projectedPane").toInt()!=2 || monitor->width()<window->width()-1)return 145;
    auto processedView=findItem(window->contentItem(),"monitorProcessedLiveView");
    if(!processedView || !processedView->isVisible())return 226;
    const auto center=processedView->mapToScene(processedView->boundingRect().center()).toPoint();
    QWheelEvent wheel(center,window->mapToGlobal(center),{},QPoint(0,480),Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
    QCoreApplication::sendEvent(window,&wheel);
    QTest::qWait(80);
    if(processedView->property("zoom").toDouble()<=1.0)return 227;
    QTest::mousePress(window,Qt::LeftButton,{},center);
    QTest::mouseMove(window,center+QPoint(65,40),80);
    QTest::mouseRelease(window,Qt::LeftButton,{},center+QPoint(65,40));
    if(processedView->property("panX").toDouble()<=10)return 228;
    auto effects=findItem(window->contentItem(),"monitorFullscreenTools");
    auto picker=findItem(window->contentItem(),"monitorFullscreenToolsFilter");
    if(!effects || !picker || !picker->isVisible())return 222;
    QTest::mouseClick(window,Qt::LeftButton,{},picker->mapToScene(picker->boundingRect().center()).toPoint());
    QTest::qWait(150);
    auto option=findItem(window->contentItem(),"monitorFullscreenToolsFilterOption1");
    if(!option || !option->isVisible())return 223;
    QTest::mouseClick(window,Qt::LeftButton,{},option->mapToScene(option->boundingRect().center()).toPoint());
    QTest::qWait(120);
    if(window->property("selectedFilter").toInt()!=1 || window->property("projectedPane").toInt()!=2)return 224;
    if(!QMetaObject::invokeMethod(effects,"variantRequested") || window->property("projectedPane").toInt()!=1 ||
       !QMetaObject::invokeMethod(effects,"variantRequested") || window->property("projectedPane").toInt()!=2)return 225;
    QTest::qWait(80);
    if(qEnvironmentVariableIsSet("VISNEXO_PREVIEW"))window->grabWindow().save("fullscreen-effects.png");
    escape();
    if(window->property("focusPane").toInt()!=2 || window->property("presenting").toBool())return 146;
    escape();
    if(window->property("focusPane").toInt()!=0 || window->property("selectedFilter").toInt()!=1)return 147;
    window->setProperty("page",5);
    wall->setProperty("solo",-1);
    wall->setProperty("primary",0);
    wall->setProperty("arrangement",9);
    QTest::qWait(70);
    auto clickMosaic=[&](const QString& name){
        auto control=findItem(window->contentItem(),name);
        if(!control || !control->isVisible() || !control->isEnabled())return false;
        QTest::mouseClick(window,Qt::LeftButton,{},control->mapToScene(control->boundingRect().center()).toPoint());
        return true;
    };
    QTest::keyClick(window,Qt::Key_F11);
    QTest::qWait(120);
    if(!wall->property("clean").toBool() || wall->property("pageCount").toInt()!=8 ||
       !card(15)->isVisible() || !clickMosaic("mosaicNextPage"))return 234;
    if(card(0)->isVisible() || !card(16)->isVisible() || !card(31)->isVisible())return 235;
    auto presented=findItem(window->contentItem(),"mosaicPresentationTools16");
    if(!presented || !presented->isVisible() || !clickMosaic("mosaicToggleTools") || presented->isVisible() ||
       !clickMosaic("mosaicToggleTools") || !presented->isVisible())return 236;
    QTest::keyClick(window,Qt::Key_PageUp);
    if(wall->property("pageIndex").toInt()!=0 || !card(0)->isVisible() || card(16)->isVisible())return 237;
    auto rotation=wall->findChild<QObject*>("mosaicPageRotation");
    if(!rotation || rotation->property("running").toBool() ||
       !clickMosaic("mosaicRotatePages") || !rotation->property("running").toBool())return 259;
    rotation->setProperty("interval",100);
    if(!QTest::qWaitFor([&]{return card(16)->isVisible();},700))return 260;
    auto pagePicker=findItem(window->contentItem(),"mosaicPagePicker");
    if(!pagePicker || !pagePicker->setProperty("value",8) ||
       !QMetaObject::invokeMethod(pagePicker,"valueModified"))return 313;
    if(!card(127)->isVisible() || findItem(window->contentItem(),"liveView0") ||
       !findItem(window->contentItem(),"liveView127") ||
       !QTest::qWaitFor([&]{return card(0)->isVisible();},700))return 313;
    rotation->setProperty("interval",15000);
    if(!QMetaObject::invokeMethod(wall,"advance",Q_ARG(QVariant,0)) ||
       rotation->property("running").toBool())return 261;
    QTest::keyClick(window,Qt::Key_Escape);
    if(!wall->property("clean").toBool() || !rotation->property("running").toBool())return 262;
    wall->setProperty("arrangement",4);
    const auto running=wall->property("runningChannels");
    wall->setProperty("runningChannels",QVariantMap{{"1",true},{"2",true},{"3",true},{"4",true},
                                                   {"16",true},{"20",true},{"31",true}});
    if(!clickMosaic("mosaicActiveOnly") || wall->property("pageCount").toInt()!=2 ||
       card(15)->isVisible() || !card(16)->isVisible() || card(31)->isVisible())return 238;
    QTest::keyClick(window,Qt::Key_PageDown);
    if(!QTest::qWaitFor([&]{return card(31)->isVisible() && !card(16)->isVisible();},400)){
        qWarning()<<"Mosaic page"<<wall->property("pageIndex")<<wall->property("pageChannels");
        return 239;
    }
    auto lastTile=findItem(window->contentItem(),"liveView31");
    if(!lastTile || !QMetaObject::invokeMethod(wall,"advance",Q_ARG(QVariant,31)) ||
       wall->property("isolated").toInt()!=31)return 240;
    QTest::keyClick(window,Qt::Key_Escape);
    if(!wall->property("clean").toBool() || !card(31)->isVisible() || wall->property("pageIndex").toInt()!=1)return 241;
    wall->setProperty("runningChannels",QVariantMap{{"0",true}});
    if(wall->property("pageIndex").toInt()!=0 || !card(0)->isVisible() || card(31)->isVisible())return 242;
    if(!clickMosaic("mosaicActiveOnly"))return 243;
    wall->setProperty("runningChannels",running);
    QTest::keyClick(window,Qt::Key_Escape);
    QTest::qWait(80);
    if(wall->property("rotatePages").toBool() || rotation->property("running").toBool())return 263;
    auto& groupStore=*channel(0);
    if(!clickMosaic("mosaicRotatePages") || !rotation->property("running").toBool() ||
       !clickMosaic("mosaicRotationSettings"))return 301;
    auto setRotation=[&](int seconds){
        auto field=findItem(window->contentItem(),"mosaicRotationSeconds");
        return field && field->isVisible() && field->setProperty("value",seconds) &&
               clickMosaic("mosaicSaveRotation");
    };
    if(rotation->property("running").toBool() || !setRotation(35) ||
       !QTest::qWaitFor([&]{return rotation->property("running").toBool();},700) ||
       wall->property("rotationSeconds").toInt()!=35 || groupStore.defaultMosaicRotationSeconds()!=35 ||
       !clickMosaic("mosaicRotatePages") || rotation->property("running").toBool())return 302;
    if(!groupStore.mosaicGroups().isEmpty() || !groupStore.saveMosaicGroup({},"Duplicado",{1,1}).isEmpty() ||
       !groupStore.saveMosaicGroup({},"Inválido",{channelCount}).isEmpty())return 245;
    channel(31)->file(QUrl::fromLocalFile(slowPath));
    if(!QTest::qWaitFor([&]{return channel(31)->health()["ready"].toBool();},2000))return 246;
    wall->setProperty("arrangement",0);
    if(!clickMosaic("mosaicGroups"))return 247;
    QTest::qWait(130);
    if(!clickMosaic("mosaicGroupNew"))return 248;
    QTest::qWait(80);
    auto groupName=findItem(window->contentItem(),"mosaicGroupName");
    if(!groupName || !groupName->isVisible())return 249;
    groupName->setProperty("text","Entrada");
    for(const auto& action:{"mosaicGroupAdd1","mosaicGroupAdd0","mosaicGroupMoveUp"}){
        if(!clickMosaic(action)){
            qWarning()<<"Mosaic set action unavailable"<<action;
            if(qEnvironmentVariableIsSet("VISNEXO_PREVIEW"))window->grabWindow().save("mosaic-groups-failure.png");
            return 250;
        }
        QTest::qWait(80);
    }
    if(qEnvironmentVariableIsSet("VISNEXO_PREVIEW"))window->grabWindow().save("mosaic-groups.png");
    if(!clickMosaic("mosaicGroupSave"))return 251;
    QTest::qWait(130);
    const auto savedGroups=groupStore.mosaicGroups();
    if(savedGroups.size()!=1)return 252;
    const auto group=savedGroups.first().toMap();
    const auto groupId=group.value("id").toString();
    if(groupId.isEmpty() || group.value("members").toList()!=QVariantList{0,1} ||
       !card(0)->isVisible() || !card(1)->isVisible() || card(2)->isVisible() ||
       card(31)->isVisible() || card(0)->x()>=card(1)->x() || !channel(31)->health()["running"].toBool())return 253;
    if(!QTest::qWaitFor([&]{return QSettings().value("Mosaic/activeGroupId").toString()==groupId;},1500))return 256;
    if(wall->property("rotationSeconds").toInt()!=15 || !clickMosaic("mosaicRotationSettings") ||
       !setRotation(70) || wall->property("rotationSeconds").toInt()!=70 ||
       groupStore.saveMosaicRotationSeconds(groupId,121))return 303;
    if(!groupStore.saveMosaicGroup({},"entrada",{2}).isEmpty() ||
       groupStore.saveMosaicGroup(groupId,"Portaria",{1,0})!=groupId ||
       !QMetaObject::invokeMethod(wall,"reloadGroups") || card(1)->x()>=card(0)->x() ||
       wall->property("rotationSeconds").toInt()!=70)return 254;
    if(!groupStore.removeMosaicGroup(groupId) || !QMetaObject::invokeMethod(wall,"reloadGroups") ||
       !groupStore.mosaicGroups().isEmpty() || !wall->property("activeGroupId").toString().isEmpty() ||
       !card(1)->isVisible() || card(4)->isVisible() || wall->property("rotationSeconds").toInt()!=35)return 255;
    channel(31)->stop();
    const auto normalChannels=wall->property("runningChannels");
    const auto normalRecording=wall->property("recordingChannels");
    wall->setProperty("runningChannels",QVariantMap{{"30",true}});
    wall->setProperty("recordingChannels",QVariantMap{{"30",true}});
    card(30)->setProperty("stalled",true);
    if(card(30)->isVisible() || wall->property("recordingCount").toInt()!=1 ||
       !clickMosaic("mosaicStalledOnly") || !wall->property("stalledOnly").toBool() ||
       !card(30)->isVisible() || card(0)->isVisible())return 257;
    card(30)->setProperty("stalled",false);
    if(card(30)->isVisible() || !clickMosaic("mosaicStalledOnly") ||
       wall->property("stalledOnly").toBool() || !card(0)->isVisible())return 258;
    wall->setProperty("runningChannels",normalChannels);
    wall->setProperty("recordingChannels",normalRecording);
    if(!QMetaObject::invokeMethod(wall,"openSource",Q_ARG(QVariant,1)))return 264;
    QTest::qWait(130);
    if(!clickMosaic("manualCameraNetwork"))return 265;
    auto address=findItem(window->contentItem(),"cameraNetworkAddress");
    auto feedback=findItem(window->contentItem(),"cameraNetworkFeedback");
    if(!address || !address->isVisible() || !feedback)return 266;
    address->setProperty("text","http://8.8.8.8/onvif/device_service");
    if(!clickMosaic("openCameraNetwork") || !feedback->isVisible() ||
       channel(1)->health()["running"].toBool())return 267;
    auto sourceDialog=card(1)->findChild<QObject*>("mosaicSource1");
    auto method=findItem(window->contentItem(),"cameraNetworkMethod");
    if(!sourceDialog || !method || !method->setProperty("currentIndex",7))return 268;
    address->setProperty("text","http://8.8.8.8/live.m3u8");
    if(!clickMosaic("openCameraNetwork") || !feedback->isVisible() ||
       channel(1)->health()["running"].toBool())return 308;
    const auto gateway=qEnvironmentVariable("VISNEXO_TEST_GATEWAY");
    if(!gateway.isEmpty()){
        if(!QMetaObject::invokeMethod(sourceDialog,"close") ||
           !QMetaObject::invokeMethod(wall,"openSource",Q_ARG(QVariant,29)))return 309;
        QTest::qWait(130);
        if(!clickMosaic("manualCameraNetwork"))return 309;
        auto gatewayMethod=card(29)->findChild<QObject*>("cameraNetworkMethod");
        auto gatewayAddress=card(29)->findChild<QObject*>("cameraNetworkAddress");
        if(!gatewayMethod || !gatewayAddress || !gatewayMethod->setProperty("currentIndex",7) ||
           !gatewayAddress->setProperty("text",gateway))return 309;
        if(!clickMosaic("openCameraNetwork") ||
           !QTest::qWaitFor([&]{return channel(29)->health()["ready"].toBool();},15000))return 309;
        auto gatewayChannel=channel(29);
        const auto live=gatewayChannel->cameraDetails();
        if(!live.value("protocol").toString().startsWith("HLS") || !live.value("gateway").toBool() ||
           !live.contains("firstFrameMs") || !live.contains("lastFrameAgeMs") ||
           !live.contains("reconnects") || live.value("port").toInt()!=QUrl(gateway).port() ||
           !gatewayChannel->saveDevice("Gateway HLS de teste"))return 310;
        const auto gatewayId=gatewayChannel->savedDevices().first().toMap().value("id").toString();
        QSignalSpy gatewayUpdates(gatewayChannel,&Studio::updateView);
        gatewayChannel->stop();
        if(!QTest::qWaitFor([&]{return !gatewayUpdates.isEmpty() &&
            !gatewayUpdates.last().first().toMap().value("running").toBool();},5000) ||
           !gatewayChannel->openDevice(gatewayId) ||
           !QTest::qWaitFor([&]{return gatewayChannel->health()["ready"].toBool();},15000) ||
           !gatewayChannel->cameraDetails().value("gateway").toBool())return 311;
        gatewayChannel->stop();
        if(!QTest::qWaitFor([&]{return !gatewayChannel->health()["running"].toBool();},5000) ||
           !gatewayChannel->forgetDevice(gatewayId))return 312;
    }
    if(!QMetaObject::invokeMethod(sourceDialog,"close"))return 268;
    auto identity=wall->findChild<QObject*>("mosaicCameraIdentity");
    const QVariant details=QVariantMap{{"manufacturer","Fixture"},{"model","VC-01"},{"firmware","2.7"}};
    if(!identity || !QMetaObject::invokeMethod(identity,"inspect",Q_ARG(QVariant,details)) ||
       !identity->property("visible").toBool())return 269;
    QTest::qWait(80);
    auto model=findItem(window->contentItem(),"cameraDetail_model");
    if(!model || !model->isVisible() || model->property("text").toString()!="VC-01" ||
       !QMetaObject::invokeMethod(identity,"close"))return 272;
    auto mapStudio=channel(0);
    QImage samplePlan(700,450,QImage::Format_RGB32);
    samplePlan.fill(Qt::white);
    const auto imagePath=dir+"/floor-plan-test.png";
    if(!samplePlan.save(imagePath))return 273;
    const auto imported=mapStudio->importFloorPlan(QUrl::fromLocalFile(imagePath),"Residência");
    const auto drawn=mapStudio->createFloorPlan("Sítio",2);
    if(imported.isEmpty() || drawn.isEmpty() || !QFile::remove(imagePath) ||
       floorPlanImage(imported).size()!=samplePlan.size() ||
       !mapStudio->renameFloorPlan(imported,"Empresa") || !mapStudio->createFloorPlan("empresa",0).isEmpty() ||
       mapStudio->placeFloorPlanPin(drawn,1,1.1,0.5) || !mapStudio->placeFloorPlanPin(drawn,1,0.5,0.5))return 274;
    window->setProperty("page",10);
    QTest::qWait(150);
    auto maps=findItem(window->contentItem(),"floorMaps");
    if(!maps || !maps->isVisible() || !maps->setProperty("planId",drawn))return 275;
    auto paper=findItem(window->contentItem(),"floorMapPaper");
    auto pin=findItem(window->contentItem(),"floorPin1");
    if(!paper || !paper->isVisible() || !pin || !pin->isVisible() || paper->width()<100)return 276;
    auto drag=[&](QPoint from,QPoint to){
        QTest::mousePress(window,Qt::LeftButton,{},from);
        QTest::mouseMove(window,to,40);
        QTest::mouseRelease(window,Qt::LeftButton,{},to);
    };
    const auto pinCenter=pin->mapToScene(pin->boundingRect().center()).toPoint();
    drag(pinCenter,pinCenter+QPoint(38,20));
    const auto moved=mapStudio->floorPlanPins(drawn).first().toMap();
    if(moved["x"].toDouble()<=0.5 || moved["y"].toDouble()<=0.5)return 277;
    maps->setProperty("editingAreas",true);
    QTest::qWait(100);
    if(!clickMosaic("floorMapDrawArea"))return 278;
    const auto areaStart=paper->mapToScene(QPointF(paper->width()*0.12,paper->height()*0.14)).toPoint();
    const auto areaEnd=paper->mapToScene(QPointF(paper->width()*0.45,paper->height()*0.36)).toPoint();
    drag(areaStart,areaEnd);
    QTest::qWait(130);
    auto areaName=findItem(window->contentItem(),"floorMapAreaName");
    if(!areaName || !areaName->isVisible())return 279;
    areaName->setProperty("text","Frente");
    if(!clickMosaic("floorMapSaveArea") || mapStudio->floorPlanAreas(drawn).size()!=1)return 280;
    const auto area=mapStudio->floorPlanAreas(drawn).first().toMap();
    if(area["name"].toString()!="Frente" || area["w"].toDouble()<0.3 ||
       mapStudio->floorPlanPins(drawn).first().toMap()!=moved)return 281;
    if(mapStudio->setFloorPlanScale(drawn,0.01,40) ||
       !mapStudio->setFloorPlanScale(drawn,120,60) ||
       !mapStudio->setFloorPlanLocation(drawn,"Edifício","2") ||
       !mapStudio->setFloorPlanLocation(imported,"Edifício","1"))return 286;
    const auto landmark=mapStudio->saveFloorPlanArea(drawn,{},"Portão",0.1,0.7,0.06,0.01,3);
    if(landmark.isEmpty() || mapStudio->floorPlanAreas(drawn).last().toMap()["kind"].toInt()!=3 ||
       !QMetaObject::invokeMethod(maps,"reload"))return 287;
    if(mapStudio->floorPlanPins(drawn).first().toMap()!=moved || !clickMosaic("floorMapZoomIn"))return 288;
    if(maps->property("zoom").toDouble()<=1 || mapStudio->floorPlanPins(drawn).first().toMap()!=moved)return 289;
    if(!QMetaObject::invokeMethod(maps,"setZoom",Q_ARG(QVariant,1.0)) ||
       !QMetaObject::invokeMethod(maps,"selectSite",Q_ARG(QVariant,QString("Edifício"))))return 290;
    const auto visiblePlans=maps->property("visiblePlans").value<QJSValue>().toVariant().toList();
    if(visiblePlans.size()!=2 || visiblePlans.first().toMap()["id"].toString()!=imported)return 291;
    QTest::qWait(120);
    if(qEnvironmentVariableIsSet("VISNEXO_PREVIEW"))window->grabWindow().save("maps.png");
    QTest::keyClick(window,Qt::Key_F1);
    QTest::qWait(130);
    if(window->property("page").toInt()!=9 || !clickMosaic("helpOpenPage") || window->property("page").toInt()!=10)return 282;
    pin=findItem(window->contentItem(),"floorPin1");
    if(!pin || !pin->isVisible())return 284;
    pin->forceActiveFocus();
    QTest::keyClick(window,Qt::Key_Return);
    if(window->property("page").toInt()!=5 || wall->property("solo").toInt()!=1)return 285;
    wall->setProperty("solo",-1);
    if(!mapStudio->removeFloorPlan(drawn) || !mapStudio->floorPlanAreas(drawn).isEmpty() ||
       !mapStudio->floorPlanPins(drawn).isEmpty() || !mapStudio->removeFloorPlan(imported))return 283;
    auto library=window->findChild<QObject*>("library");
    library->setProperty("folder",QUrl::fromLocalFile(dir));
    window->setProperty("page",6);
    if (!QTest::qWaitFor([&]{return library->property("files").toList().size()==3;},3000)) return 60;
    for (const auto& entry:library->property("files").toList()) {
        auto file=entry.toMap()["url"].toUrl().toLocalFile();
        cv::VideoCapture reader(file.toStdString(),cv::CAP_FFMPEG);
        cv::Mat frame;
        if(!reader.read(frame) || cv::mean(frame(cv::Rect(10,10,200,200)))[2]>4) return 61;
    }
    if (qEnvironmentVariableIsSet("VISNEXO_PREVIEW")) { QTest::qWait(100);window->grabWindow().save("library.png"); }
    auto url=library->property("files").toList().first().toMap()["url"];
    auto clip=window->findChild<QObject*>("clipDialog");
    if (!clip || !QMetaObject::invokeMethod(clip,"showFile",Q_ARG(QVariant,url)) ||
        !QTest::qWaitFor([&]{return clip->property("frames").toInt()>8;},4000)) return 62;
    if (qEnvironmentVariableIsSet("VISNEXO_PREVIEW")) { QTest::qWait(150);window->grabWindow().save("clip.png"); }
    auto c=channel(1);
    QSignalSpy exported(c,&Studio::trimmed);
    c->trimRecording(url.toUrl(),QUrl::fromLocalFile(dir),2,8);
    if (!exported.wait(5000)) return 63;
    auto cut=exported.last().first().toUrl();
    cv::VideoCapture reader(cut.toLocalFile().toStdString(),cv::CAP_FFMPEG);
    if (reader.get(cv::CAP_PROP_FRAME_COUNT)!=6) return 64;
    QTemporaryDir target;
    if (!target.isValid()) return 65;
    QSignalSpy copied(c,&Studio::notice);
    c->exportRecording(cut,QUrl::fromLocalFile(target.path()));
    if (!copied.wait(4000) || !copied.last().first().toString().contains("SHA-256")) return 66;
    QVariantMap pref{{"mode",3},{"processed",true},{"fps",15},{"side",640},{"seconds",900},
                     {"pre",0},{"post",15},{"from",1320},{"to",0}};
    if(!c->saveRecordingProfile(pref) || channel(2)->saveRecordingProfile(pref)) return 118;
    auto invalid=pref;
    invalid["fps"]=28;
    if(c->saveRecordingProfile(invalid)) return 119;
    QTemporaryDir archive;
    if(!archive.isValid() || !QFile::copy(url.toUrl().toLocalFile(),archive.filePath("Visnexo_C128_test.avi"))) return 137;
    QSignalSpy found(channel(127),&Studio::listing);
    channel(127)->scan(QUrl::fromLocalFile(archive.path()));
    if(!found.wait(2500) || found.first().first().toList().size()!=1)return 138;
    auto targetChannel=channel(2);
    auto list=targetChannel->savedDevices();
    if(list.size()!=1 || !list.first().toMap()["masked"].toBool()) return 88;
    auto id=list.first().toMap()["id"].toString();
    auto stats=targetChannel->health();
    if(stats["received"].toInt()!=50 || !stats["written"].toInt() || stats["delivered"].toInt()+stats["skipped"].toInt()!=50) return 89;
    QFile output(dir+"/health.json");
    if(!targetChannel->report(QUrl::fromLocalFile(output.fileName()),all) || !output.open(QIODevice::ReadOnly)) return 90;
    auto data=output.readAll();
    if(data.contains("reservada") || data.contains("negative.avi") || QJsonDocument::fromJson(data).object()["channels"].toArray().size()!=channelCount) return 91;
    targetChannel->options({{"hide",false}});
    bool leaked=false;
    auto guard=QObject::connect(targetChannel,&Studio::updateView,window,[&](QVariantMap state){
        if(state["frames"].toInt() && targetChannel->images->current.original.pixelColor(50,50)!=QColor(Qt::black)) leaked=true;
    });
    if(!targetChannel->openDevice(id) || targetChannel->openDevice(id)) return 92;
    if(!QTest::qWaitFor([&]{return targetChannel->images->current.frames>0;},3000) || leaked) return 93;
    auto control=findItem(window->contentItem(),"recControl2");
    QVariant restored;
    if(!control || !QMetaObject::invokeMethod(control,"preferences",Q_RETURN_ARG(QVariant,restored))
        || restored.toMap()!=pref || targetChannel->health()["recording"].toBool()) return 120;
    QObject::disconnect(guard);
    targetChannel->stop();
    if(!QTest::qWaitFor([&]{return !targetChannel->health()["running"].toBool();},3000)) return 94;
    if(!targetChannel->saveDevice("Renomeada") || targetChannel->savedDevices().size()!=1) return 95;
    targetChannel->renameChannel("Entrada");
    if(targetChannel->channelName()!="Entrada" || targetChannel->registeredName()!="Renomeada")return 270;
    targetChannel->renameChannel({});
    if(targetChannel->channelName()!="Renomeada")return 271;
    if(QProcess::execute(QCoreApplication::applicationFilePath(),{"--verify-profile",dir,id})!=0) return 99;
    QSqlQuery query(database());
    if(!query.exec("SELECT payload FROM devices") || !query.next() || query.value(0).toByteArray().contains("negative.avi")) return 96;
    auto corrupted=query.value(0).toByteArray();
    if(corrupted.isEmpty())return 96;
    corrupted[corrupted.size()-1]=char(corrupted.back()^1);
    query.finish();
    query.prepare("UPDATE devices SET payload=? WHERE id=?");
    query.addBindValue(corrupted);
    query.addBindValue(id);
    if(!query.exec() || query.numRowsAffected()!=1 || channel(3)->openDevice(id)) return 97;
    if(!targetChannel->forgetDevice(id) || !targetChannel->savedDevices().isEmpty()) return 98;
    return 0;
}

int main(int argc, char** argv) {
    QGuiApplication app(argc,argv);

    app.setOrganizationName("INformigados");
    app.setApplicationName(QUuid::createUuid().toString(QUuid::Id128));
    app.setApplicationVersion("1.4.0");
    const int startupArgument=app.arguments().indexOf("--startup-language");
    const QString startupLanguage=startupArgument<0 ? QString{}:app.arguments().value(startupArgument+1);
    if(startupArgument>=0){
        if(startupLanguage.isEmpty())return 202;
        QSettings settings;
        settings.setValue("language",startupLanguage);
        settings.sync();
        if(settings.status()!=QSettings::NoError)return 203;
    }
    if(app.arguments().contains("--languages")){
        QSettings settings;
        settings.setValue("language","es");
        {
            Languages initial(nullptr);
            if(initial.code()!="es" || initial.select(-1) || initial.select(initial.names().size()))return 186;
        }
        settings.setValue("language","unknown");
    }
    QTemporaryDir tmp;
    if (!tmp.isValid()) return 3;
    app.setProperty("testStorage",tmp.path());
    QQuickStyle::setStyle("Basic");
    auto images = new Images;
    Studio studio(images);
    if(argc==4 && app.arguments()[1]=="--verify-profile") {
        app.setProperty("testStorage",app.arguments()[2]);
        QSignalSpy loaded(&studio,&Studio::recordingProfileLoaded);
        if(!studio.openDevice(app.arguments()[3]) || studio.registeredName()!="Renomeada") return 110;
        if(loaded.size()!=1 || loaded.first().first().toMap()["fps"].toInt()!=15) return 121;
        if(!QTest::qWaitFor([&]{return images->current.frames>0;},3000) ||
            images->current.original.pixelColor(50,50)!=QColor(Qt::black) ||
            images->current.processed.pixelColor(50,50)!=QColor(Qt::black)) return 111;
        studio.stop();
        return 0;
    }
    QQmlApplicationEngine engine;
    bool warnings=false;
    QObject::connect(&engine,&QQmlEngine::warnings,&app,[&](const QList<QQmlError>&){warnings=true;});
    installChannels(engine,studio);
    if(app.arguments().contains("--local-ui"))
        engine.load(QUrl::fromLocalFile(QDir::current().absoluteFilePath("ui/Main.qml")));
    else engine.load(QUrl("qrc:/ui/Main.qml"));
    if (engine.rootObjects().isEmpty()) return 2;
    auto window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    if(startupArgument>=0){
        QTest::qWait(140);
        const QStringList codes={"pt-BR","pt-PT","es","en"};
        const QStringList moreTitles={"Mais","Mais","Más","More"};
        const int index=codes.indexOf(startupLanguage);
        auto menu=findItem(window->contentItem(),"menuLanguage");
        auto more=findItem(window->contentItem(),"section3");
        if(index>=0 && menu && more && menu->property("currentIndex").toInt()==index &&
           more->property("accessibleTitle").toString()==moreTitles[index] && !warnings)return 0;
        qWarning()<<"Startup language"<<startupLanguage
                  <<"selector"<<(menu ? menu->property("currentIndex").toInt():-1)
                  <<"section"<<(more ? more->property("accessibleTitle").toString():QString())
                  <<"QML warnings"<<warnings;
        return 204;
    }
    if(app.arguments().contains("--languages")){
        QDir output(qEnvironmentVariable("VISNEXO_OUTPUT",tmp.path()));
        if(!output.mkpath("."))return 180;
        const QStringList codes={"pt-BR","pt-PT","es","en"};
        const QStringList trash={"Lixeira","Reciclagem","Papelera","Trash"};
        window->resize(800,600);
        window->setProperty("page",7);
        QTest::qWait(180);
        auto menu=findItem(window->contentItem(),"menuLanguage");
        auto about=findItem(window->contentItem(),"aboutLanguage");
        if(!menu || !about || menu->property("currentIndex").toInt()!=0)return 181;
        auto click=[&](QQuickItem *item){
            QTest::mouseClick(window,Qt::LeftButton,{},item->mapToScene(item->boundingRect().center()).toPoint());
            QTest::qWait(200);
        };
        for(int i:{1,2,3,0}){
            auto picker=i%2 ? menu:about;
            click(picker);
            auto option=findItem(window->contentItem(),picker->objectName()+"Option"+QString::number(i));
            if(!option || !option->isVisible())return 182;
            click(option);
            if(menu->property("currentIndex").toInt()!=i || about->property("currentIndex").toInt()!=i ||
                QSettings().value("language").toString()!=codes[i])return 183;
            for(int page:{7,9,8,5,10,0,6,1,2,3,4}){
                window->setProperty("page",page);
                QTest::qWait(65);
                if(page==4){
                    auto tab=findItem(window->contentItem(),"navigation4");
                    if(!tab || tab->property("translated").toString()!=trash[i])return 183;
                }
                if(page==7){
                    for(const auto &account:{"informigados","alexbritodev"}){
                        auto photo=findItem(window->contentItem(),QString("authorPhoto")+account);
                        auto name=findItem(window->contentItem(),QString("authorName")+account);
                        if(!photo || !name || photo->property("status").toInt()!=1 ||
                           photo->width()<72 || photo->height()<72)return 205;
                        const auto gap=name->mapToScene(QPointF()).x()-photo->mapToScene(QPointF(photo->width(),0)).x();
                        if(gap<0 || gap>16)return 206;
                    }
                }
                if(!window->grabWindow().save(output.filePath(codes[i]+"-"+QString::number(page)+".png")))return 184;
            }
            window->setProperty("page",7);
            QTest::qWait(60);
        }
        return warnings ? 185:0;
    }
    if(app.arguments().contains("--visual-review")) {
        QDir output(qEnvironmentVariable("VISNEXO_OUTPUT",tmp.path()));
        if(!output.mkpath("."))return 160;
        for(bool dark:{false,true}){
            window->setProperty("dark",dark);
            const QString style=dark ? "dark" : "light";
            auto color=[&](const char* key){return window->property(key).value<QColor>();};
            auto luminance=[](QColor c) {
                auto linear=[](double x){return x<=.04045 ? x/12.92 : std::pow((x+.055)/1.055,2.4);};
                return .2126*linear(c.redF())+.7152*linear(c.greenF())+.0722*linear(c.blueF());
            };
            auto check=[&](const char* fg,const char* bg,double target=4.5){
                auto a=luminance(color(fg)),b=luminance(color(bg));
                const auto contrast=(std::max(a,b)+.05)/(std::min(a,b)+.05);
                if(contrast<target)qWarning()<<style<<fg<<bg<<contrast;
                return contrast>=target;
            };
            for(auto fg:{"ink","muted","green","info","warning","success","danger"})
                if(!check(fg,"surface") || !check(fg,"bg"))return 161;
            if(!check("info","infoWash") || !check("danger","dangerWash") || !check("success","successWash") ||
               !check("warning","warningWash") || !check("actionInk","action") || !check("green","wash") ||
               !check("focusRing","surface",3) || !check("edge","bg",3))return 162;
            for(auto size:{QSize(800,600),QSize(1160,760),QSize(1600,960),QSize(2560,1440)}){
                window->resize(size);
                QTest::qWait(85);
                auto prefix=style+QString::number(size.width())+"-";
                QVector<QRectF> bounds;
                for(int i=0;i<4;++i){
                    auto nav=findItem(window->contentItem(),"section"+QString::number(i));
                    if(!nav || !nav->isVisible() || nav->property("text").toString().isEmpty())return 163;
                    auto r=nav->mapRectToScene(nav->boundingRect());
                    if(r.left()<0 || r.right()>size.width()+1 || r.height()<32 || r.width()<32)return 164;
                    for(auto other:bounds)if(other.intersects(r))return 165;
                    bounds.append(r);
                }
                auto tabs=findItem(window->contentItem(),"sectionTabs");
                if(!tabs)return 163;
                const auto tabsBounds=tabs->mapRectToScene(tabs->boundingRect());
                for(int page=0;page<11;++page){
                    window->setProperty("page",page);
                    QTest::qWait(55);
                    auto active=findItem(window->contentItem(),"navigation"+QString::number(page));
                    if(!active || !active->property("selected").toBool() ||
                       tabs->mapRectToScene(tabs->boundingRect())!=tabsBounds)return 165;
                    if(size.width()<=1160 || page==0 || page==5)
                        if(!window->grabWindow().save(output.filePath(prefix+QString::number(page)+".png")))return 166;
                }
                if(size.width()==800){
                    window->setProperty("page",0);
                    window->setProperty("aiOn",true);
                    QTest::qWait(80);
                    auto title=findItem(window->contentItem(),"processedTitle");
                    if(!title || !title->isVisible() || title->property("truncated").toBool())return 207;
                    if(!window->grabWindow().save(output.filePath(style+"-three-panes.png")))return 208;
                    window->setProperty("aiOn",false);
                    QTest::qWait(80);
                    auto monitorButton=findItem(window->contentItem(),"openMonitorCameraTools");
                    auto monitorTools=window->findChild<QObject*>("monitorCameraTools");
                    if(!monitorButton || !monitorTools || !monitorButton->isVisible())return 211;
                    QTest::mouseClick(window,Qt::LeftButton,{},monitorButton->mapToScene(monitorButton->boundingRect().center()).toPoint());
                    QTest::qWait(150);
                    if(!monitorTools->property("opened").toBool() ||
                       !window->grabWindow().save(output.filePath(style+"-monitor-controls.png")))return 212;
                    QMetaObject::invokeMethod(monitorTools,"close");
                    QTest::qWait(80);
                    window->setProperty("page",6);
                    auto destinations=window->findChild<QObject*>("recordingDestinations");
                    if(!destinations || !QMetaObject::invokeMethod(destinations,"open"))return 209;
                    QTest::qWait(150);
                    if(!window->grabWindow().save(output.filePath(style+"-destinations.png")))return 210;
                    QMetaObject::invokeMethod(destinations,"close");
                    QTest::qWait(80);
                }
            }
            auto choose=[&](const char *name){
                auto button=findItem(window->contentItem(),name);
                if(!button)return false;
                QTest::mouseClick(window,Qt::LeftButton,{},button->mapToScene(button->boundingRect().center()).toPoint());
                QTest::qWait(70);
                return true;
            };
            window->setProperty("page",4);
            QTest::qWait(70);
            if(!choose("section3") || window->property("page").toInt()!=9 ||
               !choose("section1") || window->property("page").toInt()!=4)return 175;
            window->resize(1160,760);
            window->setProperty("page",8);
            QTest::qWait(100);
            auto album=findItem(window->contentItem(),"albumFilter");
            if(!album)return 170;
            QTest::mouseClick(window,Qt::LeftButton,{},album->mapToScene(album->boundingRect().center()).toPoint());
            QTest::qWait(220);
            auto option=findItem(window->contentItem(),"albumFilterOption2");
            if(!option || !option->isVisible())return 171;
            QTest::mouseMove(window,option->mapToScene(option->boundingRect().center()).toPoint());
            QTest::qWait(100);
            auto shot=window->grabWindow();
            if(!shot.save(output.filePath(style+"-albums.png")))return 172;
            const auto sample=option->mapToScene(QPointF(5,option->height()/2))*shot.devicePixelRatio();
            if(album->property("highlightedIndex").toInt()!=2 || album->property("currentIndex").toInt()!=0 ||
               shot.pixelColor(sample.toPoint()).rgb()!=color("action").rgb())return 173;
            QTest::keyClick(window,Qt::Key_Down);
            if(album->property("highlightedIndex").toInt()!=3)return 174;
            QTest::keyClick(window,Qt::Key_Escape);
            window->setProperty("page",0);
            for(QString level:{"info","success","warning","error"}){
                if(!QMetaObject::invokeMethod(window,"alert",Q_ARG(QVariant,QString("Mensagem de teste")),Q_ARG(QVariant,level)))return 167;
                QTest::qWait(160);
                auto bar=window->findChild<QObject*>("noticeBar");
                if(!bar || bar->property("kind").toString()!=level)return 168;
                window->grabWindow().save(output.filePath(style+"-"+level+".png"));
                QMetaObject::invokeMethod(bar,"clear");
            }
        }
        return warnings ? 169:0;
    }
    if (qEnvironmentVariableIsSet("VISNEXO_LOAD")) return loadTest(window,engine,tmp);
    if (qEnvironmentVariableIsSet("VISNEXO_UI_CAMERA")) {
        int index=qEnvironmentVariableIntValue("VISNEXO_UI_CAMERA");
        QObject::connect(&studio,&Studio::discovered,&app,[&](QStringList names){
            if (index<0 || index>=names.size()) {app.exit(10);return;}
            studio.connectProfile(index);
        });
        QObject::connect(&studio,&Studio::updateView,&app,[&](QVariantMap state){
            if (state["frames"].toInt()>=140) studio.stop();
            if (!state["running"].toBool()) {
                auto events=studio.events();
                for (auto row:events) if (row.toMap()["picture"].toBool()) {app.exit(11);return;}
                qInfo()<<"Quadros"<<state["frames"].toInt()<<state["resolution"].toString()
                       <<"FPS"<<state["fps"].toDouble()<<"eventos"<<events.size();
                app.exit(state["frames"].toInt()>=140 && studio.history().size()==1 ? 0 : 12);
            }
        });
        QTimer::singleShot(45000,&app,[&]{app.exit(13);});
        QTimer::singleShot(50,&studio,&Studio::discover);
        return app.exec();
    }
    QString path = tmp.filePath("negative.avi");
    cv::VideoWriter writer(path.toStdString(),cv::CAP_FFMPEG,cv::VideoWriter::fourcc('M','J','P','G'),25,{640,480});
    if (!writer.isOpened()) return 4;
    studio.observe(1,true);
    for (int i=0;i<50;++i) {
        cv::Mat frame(480,640,CV_8UC3,cv::Scalar(i,90,180));
        cv::rectangle(frame,{30+i*6,50,32,32},cv::Scalar::all(230),-1);
        writer.write(frame);
    }
    writer.release();
    if(app.arguments().contains("--help-events")){
        QDir output(qEnvironmentVariable("VISNEXO_OUTPUT",tmp.path()));
        if(!output.mkpath("."))return 190;
        window->resize(800,600);
        window->setProperty("page",1);
        QTest::qWait(200);
        auto click=[&](QString name){
            auto item=findItem(window->contentItem(),name);
            if(!item || !item->isVisible())return false;
            QTest::mouseClick(window,Qt::LeftButton,{},item->mapToScene(item->boundingRect().center()).toPoint());
            QTest::qWait(180);
            return true;
        };
        auto policy=studio.eventPolicy;
        if(!policy->enabled() || policy->interval()!=30 || !click("eventInterval") ||
           !click("eventIntervalOption1") || policy->interval()!=10 || !click("eventInterval") ||
           !click("eventIntervalOption2") || policy->interval()!=30)return 191;
        if(!policy->accepts(0,-1) || policy->accepts(30099,100) || !policy->accepts(30100,100))return 192;
        if(!click("logEvents") || policy->enabled() || EventPolicy().enabled() || EventPolicy().interval()!=30)return 193;
        window->grabWindow().save(output.filePath("paused.png"));
        QTest::keyClick(window,Qt::Key_F1);
        QTest::qWait(180);
        if(!window->property("helping").toBool() || !window->grabWindow().save(output.filePath("guide.png")))return 194;
        auto search=findItem(window->contentItem(),"helpSearch");
        if(!search)return 195;
        search->setProperty("text","conjuntos mosaico");
        QTest::qWait(100);
        if(!click("helpOpenPage") || window->property("page").toInt()!=5)return 196;
        window->setProperty("page",1);
        auto second=engine.rootContext()->contextProperty("channels").toList()[1].value<Studio*>();
        if(!second || second->eventPolicy!=policy)return 197;
        bool motionSeen=false,done=false;
        auto connection=QObject::connect(second,&Studio::updateView,window,[&](QVariantMap state){
            motionSeen|=state["activity"].toBool();
            done=!state["running"].toBool() && state["frames"].toInt()==50 && !state["eventCount"].toInt();
        });
        second->file(QUrl::fromLocalFile(path));
        if(!QTest::qWaitFor([&]{return done;},6000) || !motionSeen || !studio.events().isEmpty())return 198;
        QObject::disconnect(connection);
        if(!click("logEvents") || !policy->enabled())return 199;
        studio.renameChannel("Entrada de teste");
        studio.observe(1,true);
        studio.file(QUrl::fromLocalFile(path));
        if(!studio.record(QUrl::fromLocalFile(tmp.path()),{{"fps",10}}))return 294;
        if(!QTest::qWaitFor([&]{return studio.events().size()==1;},5000))return 200;
        const auto event=studio.events().first().toMap();
        if(event["source"].toString()!=QStringLiteral("C1 · Entrada de teste") || !event["picture"].toBool())return 292;
        const auto space=studio.recordingSpace(QUrl::fromLocalFile(tmp.path()));
        if(space["total"].toLongLong()<=0 || space["free"].toLongLong()<0 ||
           !studio.recordingSpace(QUrl("https://example.com")).isEmpty())return 293;
        studio.stop();
        const auto key=event["key"].toInt();
        if(!QTest::qWaitFor([&]{return studio.recordingForEvent(key).value("state").toString()=="ready";},5000))return 295;
        auto recordings=findItem(window->contentItem(),"library");
        auto viewer=window->findChild<QObject*>("clipDialog");
        if(!recordings || !viewer || !QMetaObject::invokeMethod(recordings,"openEvent",Q_ARG(QVariant,key)) ||
           !QTest::qWaitFor([&]{return viewer->property("frames").toInt()>0;},3000) ||
           viewer->property("current").toInt()!=studio.recordingForEvent(key).value("frame").toInt() ||
           !QMetaObject::invokeMethod(viewer,"close"))return 296;
        QTest::qWait(200);
        window->grabWindow().save(output.filePath("events.png"));
        window->setProperty("page",6);
        QTest::qWait(120);
        if(!click("openRecordingTimeline"))return 304;
        if(!QTest::qWaitFor([&]{return findItem(window->contentItem(),"recordingTimelineSegment0");},3500))return 305;
        window->grabWindow().save(output.filePath("recording-timeline.png"));
        if(!click("recordingTimelineSegment0") ||
           !QTest::qWaitFor([&]{return viewer->property("frames").toInt()>0;},3000) ||
           viewer->property("current").toInt()!=0)return 306;
        return warnings ? 201:0;
    }
    if (qEnvironmentVariableIsSet("VISNEXO_PREVIEW")) {
        QTimer::singleShot(1200,window,[&]{
            window->setProperty("dark",false);
            window->resize(840,620);
        });
        QTimer::singleShot(1350,window,[&]{window->grabWindow().save("light.png");});
        QTimer::singleShot(1500,window,[&]{window->setProperty("page",1);});
        QTimer::singleShot(1900,window,[&]{window->grabWindow().save("review.png");});
    }
    QTimer::singleShot(300,window,[&]{
        if (qEnvironmentVariableIsSet("VISNEXO_PREVIEW")) window->grabWindow().save("preview.png");
        studio.file(QUrl::fromLocalFile(path));
    });
    QObject::connect(&studio,&Studio::updateView,&app,[&](QVariantMap s){
        if (s["running"].toBool()) return;
        if (s["frames"].toInt()!=50 || studio.history().size()!=1 || !studio.history().first().toMap()["text"].toString().contains("50 quadros")) {
            app.exit(5); return;
        }
        auto events=studio.events();
        if (events.size()!=1) {app.exit(7); return;}
        int id=events.first().toMap()["key"].toInt();
        if (eventPreview(id).isNull() || !studio.review(id,1) ||
            studio.events().first().toMap()["label"].toInt()!=1 ) {app.exit(8);return;}
        studio.save(QUrl::fromLocalFile(tmp.path()));
    });
    QObject::connect(&studio,&Studio::notice,&app,[&](QString){
        auto files = QDir(tmp.path()).entryList({"*.png"});
        bool ok = files.size()==2 && studio.clearHistory() && studio.history().isEmpty();
        for (auto f:files) {
            auto c = QImage(tmp.filePath(f)).pixelColor(0,0);
            ok &= f.contains("processada") ? c.red()==c.green() : c.red()>c.green();
        }
        if (!ok) {app.exit(6); return;}
        QTimer::singleShot(0,window,[&]{
            auto code=exerciseDataset(window,studio,tmp);
            qInfo()<<"Dataset result"<<code;
            if (!code) code=exerciseChannels(window,engine,tmp.path(),path);
            qInfo()<<"Channels result"<<code;
            app.exit(warnings ? 54 : code);
        });
    });
    return app.exec();
}
