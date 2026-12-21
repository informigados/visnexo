#pragma once
#include "studio.h"
#include "languages.h"
#include <QQmlApplicationEngine>
#include <QQmlContext>

inline constexpr int channelCount=32;

inline void installChannels(QQmlApplicationEngine& engine,Studio& primary) {
    auto languages=new Languages(&engine);
    engine.rootContext()->setContextProperty("languages",languages);
    QObject::connect(languages,&Languages::changed,&engine,&QQmlEngine::retranslate);
    QVariantList channels;
    for (int i=1;i<=channelCount;++i) {
        auto provider=i==1 ? primary.images : new Images;
        auto controller=i==1 ? &primary : new Studio(provider,i,primary.eventPolicy);
        if (i!=1) controller->setParent(&primary);
        engine.addImageProvider(i==1 ? "frames" : QString("cam%1").arg(i),provider);
        channels<<QVariant::fromValue(static_cast<QObject*>(controller));
    }
    engine.rootContext()->setContextProperty("channels",channels);
    engine.rootContext()->setContextProperty("studio",&primary);
    engine.rootContext()->setContextProperty("eventPolicy",primary.eventPolicy.get());
}
