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
    bool continuousPan=false,continuousZoom=false;
    QString ptzConfiguration;
    QString panVelocitySpace,zoomVelocitySpace;
    bool supportsPan() const { return pan || continuousPan; }
    bool supportsZoom() const { return zoom || continuousZoom; }
};
QList<StreamProfile> parseProfiles(const QByteArray& data,const QUrl& media,const QUrl& ptz);
QList<StreamProfile> matchingProfiles(const StreamProfile& active,const QList<StreamProfile>& all);
QString ptzBody(const StreamProfile& profile,QString command,bool invertPan=false);
StreamProfile completePtzProfile(StreamProfile profile);
bool sendPtz(const StreamProfile& profile,QString command,bool invertPan=false);
QList<StreamProfile> discover();
QString resolveStream(const StreamProfile& profile);
bool localStream(const QUrl& url);
}
