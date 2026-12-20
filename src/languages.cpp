#include "languages.h"
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QSettings>

Languages::Languages(QObject *parent):QTranslator(parent) {
    QFile file(":/i18n/catalog.json");
    if(!file.open(QIODevice::ReadOnly)) qFatal("Missing translation catalog");
    const auto data=QJsonDocument::fromJson(file.readAll()).object();
    const auto messages=data.value("messages").toObject();
    for(const auto entry:data.value("languages").toArray()){
        const auto language=entry.toObject();
        const auto key=language.value("code").toString();
        codes<<key;
        labels<<language.value("name").toString();
        QJsonObject translations;
        for(auto it=messages.begin();it!=messages.end();++it){
            const auto translated=it.value().toObject().value(key).toString();
            if(!translated.isEmpty()) translations.insert(it.key(),translated);
        }
        catalogs.append(translations);
    }
    if(codes.value(0)!="pt-BR" || messages.isEmpty()) qFatal("Invalid translation catalog");
    active=qMax(0,codes.indexOf(QSettings().value("language").toString()));
    QCoreApplication::installTranslator(this);
}

bool Languages::select(int index) {
    if(index<0 || index>=codes.size())return false;
    if(index==active)return true;
    active=index;
    QSettings().setValue("language",code());
    emit changed();
    return true;
}

QString Languages::translate(const char *,const char *source,const char *,int) const {
    if(!active || !source)return {};
    return catalogs.at(active).value(QString::fromUtf8(source)).toString();
}
