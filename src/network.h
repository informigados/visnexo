#pragma once
#include <QUrl>
#include <QList>
#include <QVariantMap>
namespace visnexo {
struct CameraLogin {
    QString user,password;
    bool valid() const;
};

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
    CameraLogin login;
    QVariantMap identity;
    bool supportsPan() const { return pan || continuousPan; }
    bool supportsZoom() const { return zoom || continuousZoom; }
};
QList<StreamProfile> parseProfiles(const QByteArray& data,const QUrl& media,const QUrl& ptz);
QList<StreamProfile> matchingProfiles(const StreamProfile& active,const QList<StreamProfile>& all);
QString ptzBody(const StreamProfile& profile,QString command,bool invertPan=false);
StreamProfile completePtzProfile(StreamProfile profile);
bool sendPtz(const StreamProfile& profile,QString command,bool invertPan=false);
QList<StreamProfile> discover(QList<QUrl>* endpoints=nullptr);
QList<StreamProfile> deviceProfiles(const QUrl& device,const CameraLogin& login={});
QString resolveStream(const StreamProfile& profile);
bool localStream(const QUrl& url);
inline constexpr int hlsOpenTimeoutMs=12000;
bool hlsStream(const QUrl& url);
bool onvifEndpoint(const QUrl& url);
QUrl cameraServiceAddress(QString address);
QUrl cameraStream(QUrl address,const QString& preset,int channel,bool secondary,const CameraLogin& login);
}
