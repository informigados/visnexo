#pragma once
#include <QUrl>
#include <QList>
namespace visnexo {
struct StreamProfile {
    QUrl media;
    QString token, title;
    QUrl ptz;
    bool pan=false,zoom=false;
    QString sensor;
    QString bounds;
    int width=0,height=0;
};
QList<StreamProfile> parseProfiles(const QByteArray& data,const QUrl& media,const QUrl& ptz);
QList<StreamProfile> matchingProfiles(const StreamProfile& active,const QList<StreamProfile>& all);
QString ptzBody(const StreamProfile& profile,QString command);
bool sendPtz(const StreamProfile& profile,QString command);
QList<StreamProfile> discover();
QString resolveStream(const StreamProfile& profile);
bool localStream(const QUrl& url);
}