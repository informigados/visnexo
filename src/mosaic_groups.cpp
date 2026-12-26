#include "channels.h"
#include <QJsonDocument>
#include <QSettings>
#include <QUuid>
#include <algorithm>
#include <array>

namespace {
constexpr auto groupsKey="Mosaic/groupsV1";
constexpr auto rotationKey="Mosaic/defaultRotationSeconds";
constexpr int defaultRotation=15;
constexpr int minimumRotation=5;
constexpr int maximumRotation=120;

int rotationSeconds(const QVariant& value) {
    bool ok=false;
    const auto seconds=value.toDouble(&ok);
    if(!ok || !(seconds>=minimumRotation && seconds<=maximumRotation) || seconds!=int(seconds))
        return defaultRotation;
    return int(seconds);
}

QVariantList orderedMembers(const QVariantList& input) {
    if(input.size()>channelCount)return {};
    std::array<bool,channelCount> seen{};
    QVariantList result;
    for(const auto& value:input){
        bool ok=false;
        const auto number=value.toDouble(&ok);
        if(!ok || !(number>=0 && number<channelCount))return {};
        const auto index=int(number);
        if(number!=index || seen[index])return {};
        seen[index]=true;
        result.append(index);
    }
    return result;
}

bool writeGroups(const QVariantList& groups) {
    QSettings settings;
    settings.setValue(groupsKey,QJsonDocument::fromVariant(groups).toJson(QJsonDocument::Compact));
    settings.sync();
    return settings.status()==QSettings::NoError;
}
}

QVariantList Studio::mosaicGroups() const {
    const auto rows=QJsonDocument::fromJson(QSettings().value(groupsKey).toByteArray()).toVariant().toList();
    QVariantList valid;
    for(const auto& value:rows){
        auto group=value.toMap();
        const auto members=orderedMembers(group.value("members").toList());
        if(group.value("id").toString().isEmpty() || group.value("name").toString().trimmed().isEmpty() || members.isEmpty())continue;
        group["members"]=members;
        group["rotationSeconds"]=rotationSeconds(group.value("rotationSeconds"));
        valid.append(group);
    }
    return valid;
}

QString Studio::saveMosaicGroup(QString id,QString name,QVariantList members) {
    name=name.simplified();
    const auto ordered=orderedMembers(members);
    if(name.isEmpty() || name.size()>48 || ordered.isEmpty())return {};
    auto groups=mosaicGroups();
    auto existing=groups.end();
    for(auto it=groups.begin();it!=groups.end();++it){
        const auto group=it->toMap();
        if(!id.isEmpty() && group.value("id").toString()==id)existing=it;
        else if(group.value("name").toString().compare(name,Qt::CaseInsensitive)==0)return {};
    }
    if(!id.isEmpty() && existing==groups.end())return {};
    if(id.isEmpty())id=QUuid::createUuid().toString(QUuid::WithoutBraces);
    auto group=existing==groups.end() ? QVariantMap{}:existing->toMap();
    group["id"]=id;
    group["name"]=name;
    group["members"]=ordered;
    if(existing==groups.end())groups.append(group);
    else *existing=group;
    return writeGroups(groups) ? id:QString{};
}

int Studio::defaultMosaicRotationSeconds() const {
    return rotationSeconds(QSettings().value(rotationKey));
}

bool Studio::saveMosaicRotationSeconds(const QString& groupId,int seconds) {
    if(seconds<minimumRotation || seconds>maximumRotation)return false;
    if(groupId.isEmpty()){
        QSettings settings;
        settings.setValue(rotationKey,seconds);
        settings.sync();
        return settings.status()==QSettings::NoError;
    }
    auto groups=mosaicGroups();
    for(auto& value:groups){
        auto group=value.toMap();
        if(group.value("id").toString()!=groupId)continue;
        group["rotationSeconds"]=seconds;
        value=group;
        return writeGroups(groups);
    }
    return false;
}

bool Studio::removeMosaicGroup(QString id) {
    auto groups=mosaicGroups();
    const auto found=std::find_if(groups.begin(),groups.end(),[&](const auto& value){
        return value.toMap().value("id").toString()==id;
    });
    if(found==groups.end())return false;
    groups.erase(found);
    return writeGroups(groups);
}
