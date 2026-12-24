#include "channels.h"
#include <QBuffer>
#include <QFileInfo>
#include <QImageReader>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QThread>
#include <QUuid>
#include <algorithm>
#include <cmath>

QSqlDatabase database();

namespace {
bool prepare(QSqlQuery& query,const QString& statement) {
    return query.exec("CREATE TABLE IF NOT EXISTS floor_plans("
                      "id TEXT PRIMARY KEY,name TEXT NOT NULL,image BLOB NOT NULL,aspect REAL NOT NULL DEFAULT 1.333333333333)") &&
           query.exec("CREATE TABLE IF NOT EXISTS floor_plan_pins("
                      "plan TEXT NOT NULL,channel INTEGER NOT NULL,x REAL NOT NULL,y REAL NOT NULL,"
                      "PRIMARY KEY(plan,channel))") &&
           query.exec("CREATE TABLE IF NOT EXISTS floor_plan_areas("
                      "id TEXT PRIMARY KEY,plan TEXT NOT NULL,name TEXT NOT NULL,"
                      "x REAL NOT NULL,y REAL NOT NULL,w REAL NOT NULL,h REAL NOT NULL)") &&
           query.exec("CREATE TABLE IF NOT EXISTS floor_plan_scale("
                      "plan TEXT PRIMARY KEY,width REAL NOT NULL,height REAL NOT NULL)") &&
           query.exec("CREATE TABLE IF NOT EXISTS floor_plan_area_type("
                      "area TEXT PRIMARY KEY,kind INTEGER NOT NULL)") &&
           query.exec("CREATE TABLE IF NOT EXISTS floor_plan_location("
                      "plan TEXT PRIMARY KEY,site TEXT NOT NULL,level TEXT NOT NULL)") && query.prepare(statement);
}

bool validName(const QString& id,const QString& name) {
    if(name.isEmpty() || name.size()>64)return false;
    QSqlQuery query(database());
    if(!prepare(query,"SELECT name FROM floor_plans WHERE id<>?"))return false;
    query.addBindValue(id.isNull() ? QStringLiteral(""):id);
    if(!query.exec())return false;
    while(query.next())
        if(query.value(0).toString().compare(name,Qt::CaseInsensitive)==0)return false;
    return true;
}
}

QVariantList Studio::floorPlans() const {
    QVariantList result;
    QSqlQuery query(database());
    if(prepare(query,"SELECT p.id,p.name,length(p.image)>0,p.aspect,s.width,s.height,l.site,l.level "
                     "FROM floor_plans p LEFT JOIN floor_plan_scale s ON s.plan=p.id "
                     "LEFT JOIN floor_plan_location l ON l.plan=p.id ORDER BY p.name COLLATE NOCASE,p.id") && query.exec())
        while(query.next())result.append(QVariantMap{{"id",query.value(0)},{"name",query.value(1)},
            {"imported",query.value(2).toBool()},{"aspect",query.value(3)},
            {"widthMeters",query.value(4).toDouble()},{"heightMeters",query.value(5).toDouble()},
            {"site",query.value(6).toString()},{"level",query.value(7).toString()}});
    return result;
}

bool Studio::setFloorPlanLocation(QString id,QString site,QString level) {
    site=site.simplified();
    level=level.simplified();
    QSqlQuery query(database());
    if(site.size()>64 || level.size()>48 ||
       !prepare(query,"INSERT OR REPLACE INTO floor_plan_location(plan,site,level) SELECT id,?,? FROM floor_plans WHERE id=?"))
        return false;
    query.addBindValue(site);
    query.addBindValue(level);
    query.addBindValue(id);
    return query.exec() && query.numRowsAffected()==1;
}

bool Studio::setFloorPlanScale(QString id,double width,double height) {
    const auto valid=[](double value){return std::isfinite(value) && value>=0.1 && value<=100000;};
    QSqlQuery query(database());
    if(width==0 && height==0){
        if(!prepare(query,"DELETE FROM floor_plan_scale WHERE plan=?"))return false;
        query.addBindValue(id);
        return query.exec() && query.numRowsAffected()==1;
    }
    if(!valid(width) || !valid(height) || width/height<0.05 || width/height>20 ||
       !prepare(query,"INSERT OR REPLACE INTO floor_plan_scale(plan,width,height) SELECT id,?,? FROM floor_plans WHERE id=?"))
        return false;
    query.addBindValue(width);
    query.addBindValue(height);
    query.addBindValue(id);
    return query.exec() && query.numRowsAffected()==1;
}

QString Studio::createFloorPlan(QString name,int format) {
    name=name.simplified();
    if(format<0 || format>2 || !validName({},name))return {};
    constexpr double aspects[]{4./3.,3./4.,16./9.};
    const auto id=QUuid::createUuid().toString(QUuid::Id128);
    QSqlQuery query(database());
    if(!prepare(query,"INSERT INTO floor_plans(id,name,image,aspect) VALUES(?,?,X'',?)"))return {};
    query.addBindValue(id);
    query.addBindValue(name);
    query.addBindValue(aspects[format]);
    return query.exec() ? id:QString{};
}

QString Studio::importFloorPlan(QUrl file,QString name) {
    name=name.simplified();
    if(!file.isLocalFile() || !file.host().isEmpty())return {};
    const QFileInfo input(file.toLocalFile());
    if(!input.isFile() || input.size()<=0 || input.size()>20*1024*1024 || !validName({},name))return {};
    QImageReader reader(input.absoluteFilePath());
    reader.setDecideFormatFromContent(true);
    reader.setAutoTransform(true);
    if(!QList<QByteArray>{"png","jpeg","bmp"}.contains(reader.format()))return {};
    const auto size=reader.size();
    if(size.isEmpty() || qint64(size.width())*size.height()>24'000'000)return {};
    if(std::max(size.width(),size.height())>4096)reader.setScaledSize(size.scaled(4096,4096,Qt::KeepAspectRatio));
    auto image=reader.read();
    if(image.isNull())return {};
    const auto id=QUuid::createUuid().toString(QUuid::Id128);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    if(!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer,"PNG"))return {};
    QSqlQuery query(database());
    if(!prepare(query,"INSERT INTO floor_plans(id,name,image) VALUES(?,?,?)"))return {};
    query.addBindValue(id);
    query.addBindValue(name);
    query.addBindValue(bytes);
    return query.exec() ? id:QString{};
}

bool Studio::renameFloorPlan(QString id,QString name) {
    name=name.simplified();
    if(id.isEmpty() || !validName(id,name))return false;
    QSqlQuery query(database());
    if(!prepare(query,"UPDATE floor_plans SET name=? WHERE id=?"))return false;
    query.addBindValue(name);
    query.addBindValue(id);
    return query.exec() && query.numRowsAffected()==1;
}

bool Studio::removeFloorPlan(QString id) {
    auto db=database();
    QSqlQuery pins(db),areas(db),scale(db),types(db),location(db),plan(db);
    if(!prepare(pins,"DELETE FROM floor_plan_pins WHERE plan=?") ||
       !areas.prepare("DELETE FROM floor_plan_areas WHERE plan=?") ||
       !scale.prepare("DELETE FROM floor_plan_scale WHERE plan=?") ||
       !location.prepare("DELETE FROM floor_plan_location WHERE plan=?") ||
       !types.prepare("DELETE FROM floor_plan_area_type WHERE area IN (SELECT id FROM floor_plan_areas WHERE plan=?)") ||
       !plan.prepare("DELETE FROM floor_plans WHERE id=?") || !db.transaction())return false;
    pins.addBindValue(id);
    areas.addBindValue(id);
    plan.addBindValue(id);
    scale.addBindValue(id);
    location.addBindValue(id);
    types.addBindValue(id);
    if(pins.exec() && types.exec() && areas.exec() && scale.exec() && location.exec() && plan.exec() &&
       plan.numRowsAffected()==1 && db.commit())return true;
    db.rollback();
    return false;
}

QVariantList Studio::floorPlanPins(QString id) const {
    QVariantList result;
    QSqlQuery query(database());
    if(!prepare(query,"SELECT channel,x,y FROM floor_plan_pins WHERE plan=? ORDER BY channel"))return result;
    query.addBindValue(id);
    if(query.exec())while(query.next())
        result.append(QVariantMap{{"channel",query.value(0)},{"x",query.value(1)},{"y",query.value(2)}});
    return result;
}

bool Studio::placeFloorPlanPin(QString id,int channel,double x,double y) {
    if(channel<0 || channel>=channelCount || !std::isfinite(x) || !std::isfinite(y) ||
       x<0 || x>1 || y<0 || y>1)return false;
    QSqlQuery query(database());
    if(!prepare(query,"INSERT OR REPLACE INTO floor_plan_pins(plan,channel,x,y) "
                      "SELECT id,?,?,? FROM floor_plans WHERE id=?"))return false;
    query.addBindValue(channel);
    query.addBindValue(x);
    query.addBindValue(y);
    query.addBindValue(id);
    return query.exec() && query.numRowsAffected()==1;
}

bool Studio::removeFloorPlanPin(QString id,int channel) {
    QSqlQuery query(database());
    if(!prepare(query,"DELETE FROM floor_plan_pins WHERE plan=? AND channel=?"))return false;
    query.addBindValue(id);
    query.addBindValue(channel);
    return query.exec() && query.numRowsAffected()==1;
}

QVariantList Studio::floorPlanAreas(QString plan) const {
    QVariantList result;
    QSqlQuery query(database());
    if(!prepare(query,"SELECT a.id,a.name,a.x,a.y,a.w,a.h,COALESCE(t.kind,0) FROM floor_plan_areas a "
                      "LEFT JOIN floor_plan_area_type t ON t.area=a.id WHERE a.plan=? ORDER BY a.rowid"))return result;
    query.addBindValue(plan);
    if(query.exec())while(query.next())
        result.append(QVariantMap{{"id",query.value(0)},{"name",query.value(1)},{"x",query.value(2)},
                                  {"y",query.value(3)},{"w",query.value(4)},{"h",query.value(5)},{"kind",query.value(6)}});
    return result;
}

QString Studio::saveFloorPlanArea(QString plan,QString id,QString name,double x,double y,double w,double h,int kind) {
    name=name.simplified();
    if(name.isEmpty() || name.size()>64 || !std::isfinite(x) || !std::isfinite(y) ||
       !std::isfinite(w) || !std::isfinite(h) || x<0 || y<0 || w<0.0001 || h<0.0001 || kind<0 || kind>3 ||
       x+w>1.000001 || y+h>1.000001)return {};
    auto db=database();
    QSqlQuery query(db),type(db);
    const bool editing=!id.isEmpty();
    if(!prepare(query,editing ? "UPDATE floor_plan_areas SET name=?,x=?,y=?,w=?,h=? WHERE id=? AND plan=?":
                                "INSERT INTO floor_plan_areas(name,x,y,w,h,id,plan) "
                                "SELECT ?,?,?,?,?,?,id FROM floor_plans WHERE id=?") ||
       !type.prepare("INSERT OR REPLACE INTO floor_plan_area_type(area,kind) VALUES(?,?)") || !db.transaction())return {};
    if(!editing)id=QUuid::createUuid().toString(QUuid::Id128);
    for(const auto& value:QVariantList{name,x,y,w,h,id,plan})query.addBindValue(value);
    type.addBindValue(id);
    type.addBindValue(kind);
    if(query.exec() && query.numRowsAffected()==1 && type.exec() && db.commit())return id;
    db.rollback();
    return {};
}

bool Studio::removeFloorPlanArea(QString plan,QString id) {
    auto db=database();
    QSqlQuery query(db),type(db);
    if(!prepare(query,"DELETE FROM floor_plan_areas WHERE plan=? AND id=?") ||
       !type.prepare("DELETE FROM floor_plan_area_type WHERE area=?") || !db.transaction())return false;
    query.addBindValue(plan);
    query.addBindValue(id);
    type.addBindValue(id);
    if(query.exec() && query.numRowsAffected()==1 && type.exec() && db.commit())return true;
    db.rollback();
    return false;
}

QImage floorPlanImage(const QString& id) {
    const auto name=QString::number(quintptr(QThread::currentThreadId()));
    const bool temporary=!QSqlDatabase::contains(name);
    QByteArray bytes;
    {
        QSqlQuery query(database());
        if(query.prepare("SELECT image FROM floor_plans WHERE id=?")){
            query.addBindValue(id);
            if(query.exec() && query.next())bytes=query.value(0).toByteArray();
        }
    }
    if(temporary)QSqlDatabase::removeDatabase(name);
    return QImage::fromData(bytes,"PNG");
}
