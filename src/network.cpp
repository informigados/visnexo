#include "network.h"
#include <algorithm>
#include <future>
#include <vector>
#include <QAuthenticator>
#include <QCryptographicHash>
#include <QDateTime>
#include <QElapsedTimer>
#include <QTimer>
#include <QThread>
#include <QNetworkInterface>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkDatagram>
#include <QNetworkProxy>
#include <QEventLoop>
#include <QUdpSocket>
#include <QUuid>
#include <QUrlQuery>
#include <QXmlStreamReader>

namespace visnexo {
static bool local(const QHostAddress& address) {
    return address.protocol()==QAbstractSocket::IPv4Protocol && address.isPrivateUse();
}
bool localStream(const QUrl& url) {
    return url.isValid() && local(QHostAddress(url.host())) && !url.hasFragment()
        && (url.scheme()=="rtsp" || url.scheme()=="http" || url.scheme()=="https");
}
bool hlsStream(const QUrl& url) {
    return (url.scheme()=="http" || url.scheme()=="https") &&
           url.path().endsWith(".m3u8",Qt::CaseInsensitive);
}
bool CameraLogin::valid() const {
    const auto validField=[](const QString& value) {
        return value.size()<=128 && std::none_of(value.begin(),value.end(),[](QChar c){
            return c.category()==QChar::Other_Control;
        });
    };
    return user.isEmpty()==password.isEmpty() && validField(user) && validField(password);
}
bool onvifEndpoint(const QUrl& url) {
    return localStream(url) && url.scheme()!="rtsp" && !url.authority().contains('@') &&
           !url.hasQuery() && url.port()!=0 && !url.path().isEmpty();
}
QUrl cameraServiceAddress(QString address) {
    address=address.trimmed();
    if(!address.contains("://"))address.prepend("http://");
    QUrl endpoint(address,QUrl::StrictMode);
    if(endpoint.path().isEmpty() || endpoint.path()=="/")endpoint.setPath("/onvif/device_service");
    return onvifEndpoint(endpoint) ? endpoint:QUrl{};
}
QUrl cameraStream(QUrl address,const QString& preset,int channel,bool secondary,const CameraLogin& login) {
    if(!localStream(address) || address.authority().contains('@') ||
       (address.hasQuery() && ((!preset.isEmpty() && preset!="gateway") || address.scheme()!="rtsp")) ||
       address.port()==0 || !login.valid() || (!login.user.isEmpty() && address.scheme()!="rtsp"))return {};
    if(preset=="gateway"){
        if(address.path().isEmpty() || address.path()=="/")return {};
    } else if(!preset.isEmpty()){
        if(address.scheme()!="rtsp" || (!address.path().isEmpty() && address.path()!="/") ||
           channel<1 || channel>256)return {};
        if(preset=="tapo")address.setPath(secondary ? "/stream2":"/stream1");
        else if(preset=="tapo-telephoto")address.setPath(secondary ? "/stream7":"/stream6");
        else if(preset=="hikvision")address.setPath(QString("/Streaming/channels/%1").arg(channel*100+(secondary ? 2:1)));
        else if(preset=="realmonitor"){
            address.setPath("/cam/realmonitor");
            QUrlQuery query;
            query.addQueryItem("channel",QString::number(channel));
            query.addQueryItem("subtype",secondary ? "1":"0");
            address.setQuery(query);
        } else if(preset=="ezviz" && !secondary)address.setPath("/ch1/main");
        else return {};
    }
    if(!login.user.isEmpty()){
        address.setUserName(login.user,QUrl::DecodedMode);
        address.setPassword(login.password,QUrl::DecodedMode);
    }
    return address;
}
static bool sameDevice(const QUrl& endpoint,const QHostAddress& sender) {
    return onvifEndpoint(endpoint) && QHostAddress(endpoint.host())==sender;
}

static QString securityHeader(const CameraLogin& login) {
    if(login.user.isEmpty())return {};
    const auto nonce=QUuid::createUuid().toRfc4122();
    const auto created=QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    const auto digest=QCryptographicHash::hash(nonce+created.toUtf8()+login.password.toUtf8(),QCryptographicHash::Sha1).toBase64();
    return QStringLiteral(
        "<s:Header><wsse:Security "
        "xmlns:wsse='http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-secext-1.0.xsd' "
        "xmlns:wsu='http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-utility-1.0.xsd'>"
        "<wsse:UsernameToken><wsse:Username>%1</wsse:Username>"
        "<wsse:Password Type='http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-username-token-profile-1.0#PasswordDigest'>%2</wsse:Password>"
        "<wsse:Nonce EncodingType='http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-soap-message-security-1.0#Base64Binary'>%3</wsse:Nonce>"
        "<wsu:Created>%4</wsu:Created></wsse:UsernameToken></wsse:Security></s:Header>")
        .arg(login.user.toHtmlEscaped(),QString::fromLatin1(digest),QString::fromLatin1(nonce.toBase64()),created);
}
static QByteArray soap(QUrl url, const QString& body,const QString& action={},const CameraLogin& login={}) {
    if(!onvifEndpoint(url) || !login.valid())return {};
    QNetworkAccessManager client;
    client.setProxy(QNetworkProxy::NoProxy);
    bool answered=false;
    QObject::connect(&client,&QNetworkAccessManager::authenticationRequired,&client,
        [&](QNetworkReply*,QAuthenticator* authenticator){
            if(answered || login.user.isEmpty())return;
            answered=true;
            authenticator->setUser(login.user);
            authenticator->setPassword(login.password);
        });
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);
    const auto type=QString("application/soap+xml; charset=utf-8")+
                    (action.isEmpty() ? QString{} : "; action=\""+action+"\"");
    request.setHeader(QNetworkRequest::ContentTypeHeader,type);
    const bool ptz=action.startsWith("http://www.onvif.org/ver20/ptz/wsdl/");
    if(ptz){
        request.setRawHeader("SOAPAction",("\""+action+"\"").toUtf8());
        request.setRawHeader("Connection","close");
    }
    const QString otherNamespaces=ptz ? QString{} : QStringLiteral(
        "xmlns:tds='http://www.onvif.org/ver10/device/wsdl' "
        "xmlns:trt='http://www.onvif.org/ver10/media/wsdl' ");
    const QString data=QStringLiteral("<s:Envelope xmlns:s=\"http://www.w3.org/2003/05/soap-envelope\" ")+
        otherNamespaces+QStringLiteral(
        "xmlns:tptz=\"http://www.onvif.org/ver20/ptz/wsdl\" "
        "xmlns:tt=\"http://www.onvif.org/ver10/schema\">")+securityHeader(login)+"<s:Body>"+body+"</s:Body></s:Envelope>";
    auto reply=client.post(request,data.toUtf8());
    QEventLoop loop;
    QObject::connect(reply,&QNetworkReply::finished,&loop,&QEventLoop::quit);
    QObject::connect(reply,&QIODevice::readyRead,&loop,[reply]{
        if (reply->bytesAvailable()>524288) reply->abort();
    });
    QTimer::singleShot(3500,&loop,&QEventLoop::quit);
    if (!reply->isFinished()) loop.exec();
    if (!reply->isFinished() || reply->error()!=QNetworkReply::NoError ||
        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()!=200) return {};
    return reply->readAll();
}

static QString element(const QByteArray& data,QStringView key) {
    QXmlStreamReader xml(data);
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isDTD()) break;
        if (xml.isStartElement() && xml.name()==key) return xml.readElementText().trimmed();
    }
    return {};
}
static QUrl capabilityAddress(const QByteArray& data,QStringView service) {
    QXmlStreamReader xml(data);
    while(!xml.atEnd()){
        xml.readNext();
        if(xml.isDTD())return {};
        if(!xml.isStartElement() || xml.name()!=service)continue;
        while(xml.readNextStartElement()){
            if(xml.name()==u"XAddr")return QUrl(xml.readElementText().trimmed());
            xml.skipCurrentElement();
        }
        return {};
    }
    return {};
}

static QVariantMap identity(const QByteArray& data) {
    QXmlStreamReader xml(data);
    const QMap<QString,QString> fields{{"Manufacturer","manufacturer"},{"Model","model"},
        {"FirmwareVersion","firmware"},{"SerialNumber","serial"},{"HardwareId","hardware"}};
    QVariantMap result;
    bool inResponse=false;
    while(!xml.atEnd()){
        xml.readNext();
        if(xml.isDTD())return {};
        if(xml.isStartElement() && xml.name()==u"GetDeviceInformationResponse")inResponse=true;
        else if(xml.isEndElement() && xml.name()==u"GetDeviceInformationResponse")inResponse=false;
        else if(inResponse && xml.isStartElement()){
            const auto key=fields.value(xml.name().toString());
            if(key.isEmpty())xml.skipCurrentElement();
            else {
                const auto value=xml.readElementText().simplified().left(128);
                if(!value.isEmpty())result.insert(key,value);
            }
        }
    }
    return xml.hasError() ? QVariantMap{}:result;
}
QList<StreamProfile> deviceProfiles(const QUrl& device,const CameraLogin& login) {
    if(!onvifEndpoint(device) || !login.valid())return {};
    const auto sameService=[&](const QUrl& service){
        return sameDevice(service,QHostAddress(device.host())) &&
               (device.scheme()!="https" || service.scheme()=="https");
    };
    auto capabilities=soap(device,"<tds:GetCapabilities><tds:Category>All</tds:Category></tds:GetCapabilities>",{},login);
    auto media=capabilityAddress(capabilities,u"Media");
    if(!sameService(media))
        media=capabilityAddress(soap(device,"<tds:GetCapabilities><tds:Category>Media</tds:Category></tds:GetCapabilities>",{},login),u"Media");
    if (!sameService(media)) return {};
    auto data=soap(media,"<trt:GetProfiles/>",{},login);
    QUrl ptz=capabilityAddress(capabilities,u"PTZ");
    if (data.contains("PTZConfiguration") && !sameService(ptz)) {
        auto caps=soap(device,"<tds:GetCapabilities><tds:Category>PTZ</tds:Category></tds:GetCapabilities>",{},login);
        ptz=capabilityAddress(caps,u"PTZ");
    }
    auto result=parseProfiles(data,media,sameService(ptz) ? ptz:QUrl{});
    if(result.isEmpty())return result;
    const auto details=identity(soap(device,"<tds:GetDeviceInformation/>",
        "http://www.onvif.org/ver10/device/wsdl/GetDeviceInformation",login));
    for(auto& profile:result){
        profile.login=login;
        profile.identity.insert(details);
    }
    return result;
}

QList<StreamProfile> parseProfiles(const QByteArray& data,const QUrl& media,const QUrl& ptz) {
    QList<StreamProfile> result;
    QXmlStreamReader xml(data);
    bool pan=false,zoom=false,continuousPan=false,continuousZoom=false,inPtz=false,inResolution=false;
    QString token,width,height,sensor,bounds,ptzConfiguration,profileName,encoding,frameRate;
    bool videoSource=false,profileHeader=false,encoder=false;
    while (!xml.atEnd() && result.size()<12) {
        xml.readNext();
        if (xml.isDTD()) break;
        if (xml.isStartElement()) {
            if (xml.name()==u"Profiles") {
                token=xml.attributes().value("token").toString();
                width.clear(); height.clear();
                sensor.clear(); bounds.clear(); videoSource=false;
                ptzConfiguration.clear();
                profileName.clear();encoding.clear();frameRate.clear();
                profileHeader=true;encoder=false;
                pan=zoom=continuousPan=continuousZoom=inPtz=inResolution=false;
            } else if(profileHeader && xml.name()==u"Name"){
                profileName=xml.readElementText().simplified().left(80);
                profileHeader=false;
            } else if (xml.name()==u"VideoSourceConfiguration") {videoSource=true;profileHeader=false;}
            else if (xml.name()==u"VideoEncoderConfiguration") {encoder=true;profileHeader=false;}
            else if(encoder && xml.name()==u"Encoding")encoding=xml.readElementText().simplified().left(24);
            else if(encoder && xml.name()==u"FrameRateLimit")frameRate=xml.readElementText();
            else if (videoSource && xml.name()==u"SourceToken") sensor=xml.readElementText().trimmed();
            else if (videoSource && xml.name()==u"Bounds") {
                const auto a=xml.attributes();
                bounds=a.value("x").toString()+","+a.value("y").toString()+","+
                       a.value("width").toString()+","+a.value("height").toString();
            }
            else if (xml.name()==u"PTZConfiguration") {
                inPtz=true;
                ptzConfiguration=xml.attributes().value("token").toString();
            }
            else if (xml.name()==u"Resolution") inResolution=true;
            else if (inPtz && xml.name()==u"DefaultRelativePanTiltTranslationSpace")
                pan=xml.readElementText().trimmed().endsWith("/TranslationGenericSpace");
            else if (inPtz && xml.name()==u"DefaultRelativeZoomTranslationSpace")
                zoom=xml.readElementText().trimmed().endsWith("/TranslationGenericSpace");
            else if (inPtz && xml.name()==u"DefaultContinuousPanTiltVelocitySpace")
                continuousPan=xml.readElementText().trimmed().endsWith("/VelocityGenericSpace");
            else if (inPtz && xml.name()==u"DefaultContinuousZoomVelocitySpace")
                continuousZoom=xml.readElementText().trimmed().endsWith("/VelocityGenericSpace");
            else if (inResolution && xml.name()==u"Width") width=QString::number(xml.readElementText().toInt());
            else if (inResolution && xml.name()==u"Height") height=QString::number(xml.readElementText().toInt());
        } else if(xml.isEndElement() && xml.name()==u"VideoSourceConfiguration") videoSource=false;
        else if(xml.isEndElement() && xml.name()==u"VideoEncoderConfiguration")encoder=false;
        else if(xml.isEndElement() && xml.name()==u"PTZConfiguration") inPtz=false;
        else if(xml.isEndElement() && xml.name()==u"Resolution") inResolution=false;
        else if (xml.isEndElement() && xml.name()==u"Profiles" && !token.isEmpty()) {
            int side=std::max(width.toInt(),height.toInt());
            QString tier=side>=3840 ? "UHD" : side>=1920 ? "Full HD" : side>=1280 ? "HD" : side>0 ? "SD" : "Auto";
            StreamProfile profile{media,token,QString("%1   ·   Perfil %2   ·   %3   ·   %4 × %5")
                         .arg(media.host()).arg(result.size()+1).arg(tier,width,height)};
            if ((pan || zoom || continuousPan || continuousZoom || !ptzConfiguration.isEmpty()) &&
                sameDevice(ptz,QHostAddress(media.host())) && localStream(ptz)) {
                profile.ptz=ptz;
                profile.pan=pan;
                profile.zoom=zoom;
                profile.continuousPan=continuousPan;
                profile.continuousZoom=continuousZoom;
                profile.ptzConfiguration=ptzConfiguration;
                if(pan || zoom || continuousPan || continuousZoom)profile.title+="   ·   PTZ";
            }
            profile.sensor=sensor;
            profile.bounds=bounds;
            profile.width=width.toInt();
            profile.height=height.toInt();
            if(!profileName.isEmpty())profile.identity.insert("profile",profileName);
            if(!encoding.isEmpty())profile.identity.insert("encoding",encoding);
            if(frameRate.toInt()>0)profile.identity.insert("profileFps",frameRate.toInt());
            result.append(profile);
        }
    }
    return xml.hasError() ? QList<StreamProfile>{} : result;
}

QList<StreamProfile> matchingProfiles(const StreamProfile& active,const QList<StreamProfile>& all) {
    QList<StreamProfile> options;
    if(active.sensor.isEmpty() || active.token.isEmpty() || !localStream(active.media))return options;
    for(const auto& p:all) {
        if(p.media!=active.media || p.sensor!=active.sensor || p.bounds!=active.bounds ||
           p.token.isEmpty() || p.width<=0 || p.height<=0)continue;
        if(std::none_of(options.begin(),options.end(),[&](const auto& candidate){return candidate.token==p.token;}))
            options.append(p);
    }
    return options;
}

static QString ptzAction(const QString& operation) {
    return "http://www.onvif.org/ver20/ptz/wsdl/"+operation;
}

StreamProfile completePtzProfile(StreamProfile p) {
    if((p.supportsPan() && p.supportsZoom()) || p.ptzConfiguration.isEmpty() || !localStream(p.ptz) ||
       !sameDevice(p.ptz,QHostAddress(p.media.host())))return p;
    const auto body="<tptz:GetConfigurationOptions><tptz:ConfigurationToken>"+
                    p.ptzConfiguration.toHtmlEscaped()+"</tptz:ConfigurationToken></tptz:GetConfigurationOptions>";
    QXmlStreamReader xml(soap(p.ptz,body,ptzAction("GetConfigurationOptions"),p.login));
    QString space;
    while(!xml.atEnd()){
        xml.readNext();
        if(xml.isDTD() || (xml.isStartElement() && xml.name()==u"Fault"))break;
        if(xml.isStartElement()){
            if(xml.name()==u"RelativePanTiltTranslationSpace" || xml.name()==u"RelativeZoomTranslationSpace" ||
               xml.name()==u"ContinuousPanTiltVelocitySpace" || xml.name()==u"ContinuousZoomVelocitySpace")
                space=xml.name().toString();
            else if(xml.name()==u"URI" && !space.isEmpty()){
                const auto uri=xml.readElementText();
                if(space=="RelativePanTiltTranslationSpace")p.pan|=uri.endsWith("/TranslationGenericSpace");
                if(space=="RelativeZoomTranslationSpace")p.zoom|=uri.endsWith("/TranslationGenericSpace");
                if(space=="ContinuousPanTiltVelocitySpace" && !p.continuousPan && uri.endsWith("/VelocityGenericSpace")){
                    p.continuousPan=true;
                    p.panVelocitySpace=uri;
                }
                if(space=="ContinuousZoomVelocitySpace" && !p.continuousZoom && uri.endsWith("/VelocityGenericSpace")){
                    p.continuousZoom=true;
                    p.zoomVelocitySpace=uri;
                }
            }
        } else if(xml.isEndElement() && xml.name()==space)space.clear();
    }
    return p;
}

QString ptzBody(const StreamProfile& p,QString command,bool invertPan) {
    if ((!p.pan && !p.zoom && !p.continuousPan && !p.continuousZoom) || p.token.isEmpty() || !localStream(p.ptz) ||
        !sameDevice(p.ptz,QHostAddress(p.media.host()))) return {};
    const QString token="<tptz:ProfileToken>"+p.token.toHtmlEscaped()+"</tptz:ProfileToken>";
    if(command=="stop") return "<tptz:Stop>"+token+
        "<tptz:PanTilt>true</tptz:PanTilt><tptz:Zoom>true</tptz:Zoom></tptz:Stop>";
    QString vector;
    bool continuous=false;
    QString axis;
    QString velocitySpace;
    if ((p.pan || p.continuousPan) && (command=="left" || command=="right" || command=="up" || command=="down")) {
        continuous=p.continuousPan;
        axis="PanTilt";
        const int x=((command=="left")-(command=="right"))*(invertPan ? -1:1);
        const int y=(command=="up")-(command=="down");
        const double step=continuous ? .65:.05;
        velocitySpace=p.panVelocitySpace;
        vector=QString("<tt:PanTilt x=\"%1\" y=\"%2\"").arg(x*step,0,'f',2).arg(y*step,0,'f',2);
    } else if((p.zoom || p.continuousZoom) && (command=="in" || command=="out")){
        continuous=p.continuousZoom;
        axis="Zoom";
        velocitySpace=p.zoomVelocitySpace;
        vector=QString("<tt:Zoom x=\"%1\"").arg((command=="in" ? 1:-1)*(continuous ? .35:.05),0,'f',2);
    }
    if (vector.isEmpty()) return {};
    const auto space=continuous ? velocitySpace :
        "http://www.onvif.org/ver10/tptz/"+axis+"Spaces/TranslationGenericSpace";
    if(!space.isEmpty())vector+=" space=\""+space.toHtmlEscaped()+"\"";
    vector+="/>";
    if(continuous)return "<tptz:ContinuousMove>"+token+"<tptz:Velocity>"+vector+
        "</tptz:Velocity><tptz:Timeout>PT1S</tptz:Timeout></tptz:ContinuousMove>";
    return "<tptz:RelativeMove>"+token+"<tptz:Translation>"+vector+"</tptz:Translation></tptz:RelativeMove>";
}
static bool confirmsPtz(const QByteArray& reply,const QString& operation) {
    QXmlStreamReader xml(reply);
    while(!xml.atEnd()){
        xml.readNext();
        if(xml.isDTD() || (xml.isStartElement() && xml.name()==u"Fault"))return false;
        if(xml.isStartElement() && xml.name()==operation+"Response")return true;
    }
    return false;
}
bool sendPtz(const StreamProfile& p,QString command,bool invertPan) {
    const auto body=ptzBody(p,command,invertPan);
    if(body.isEmpty())return false;
    const bool pulse=body.startsWith("<tptz:ContinuousMove>");
    const QString operation=command=="stop" ? "Stop" : pulse ? "ContinuousMove":"RelativeMove";
    const bool moved=confirmsPtz(soap(p.ptz,body,ptzAction(operation),p.login),operation);
    if(!pulse)return moved;
    // Stop is attempted even if the move response was lost. The ONVIF timeout
    // also bounds movement when the connection fails before Stop arrives.
    if(moved)QThread::msleep(400);
    const bool stopped=confirmsPtz(soap(p.ptz,ptzBody(p,"stop"),ptzAction("Stop"),p.login),"Stop");
    return moved && stopped;
}

QList<StreamProfile> discover(QList<QUrl>* endpoints) {
    const auto probe=QStringLiteral(
        "<s:Envelope xmlns:s='http://www.w3.org/2003/05/soap-envelope' "
        "xmlns:a='http://schemas.xmlsoap.org/ws/2004/08/addressing' "
        "xmlns:d='http://schemas.xmlsoap.org/ws/2005/04/discovery' "
        "xmlns:dn='http://www.onvif.org/ver10/network/wsdl'><s:Header>"
        "<a:MessageID>uuid:%1</a:MessageID><a:To>urn:schemas-xmlsoap-org:ws:2005:04:discovery</a:To>"
        "<a:Action>http://schemas.xmlsoap.org/ws/2005/04/discovery/Probe</a:Action></s:Header>"
        "<s:Body><d:Probe><d:Types>dn:NetworkVideoTransmitter</d:Types></d:Probe></s:Body></s:Envelope>")
        .arg(QUuid::createUuid().toString(QUuid::WithoutBraces)).toUtf8();
    QMap<QString,QUrl> devices;
    for (const auto& nic:QNetworkInterface::allInterfaces()) {
        if (!nic.flags().testFlag(QNetworkInterface::IsRunning) ||
            (nic.type()!=QNetworkInterface::Wifi && nic.type()!=QNetworkInterface::Ethernet)) continue;
        for (const auto& entry:nic.addressEntries()) {
            if (!local(entry.ip())) continue;
            QUdpSocket socket;
            if (!socket.bind(entry.ip(),0)) continue;
            socket.setMulticastInterface(nic);
            socket.setSocketOption(QAbstractSocket::MulticastTtlOption,1);
            socket.writeDatagram(probe,QHostAddress("239.255.255.250"),3702);
            QElapsedTimer timer;
            timer.start();
            while (timer.elapsed()<1500 && devices.size()<32) {
                if (!socket.hasPendingDatagrams() && !socket.waitForReadyRead(150)) continue;
                auto packet=socket.receiveDatagram();
                auto ip=packet.senderAddress();
                if (!local(ip) || !ip.isInSubnet(entry.ip(),entry.prefixLength()) ||
                    !packet.data().contains("ProbeMatch")) continue;
                QUrl device(element(packet.data(),u"XAddrs").section(' ',0,0));
                if (sameDevice(device,ip)) devices[ip.toString()]=device;
            }
        }
    }
    const auto addresses=devices.values();
    if(endpoints)*endpoints=addresses;
    QList<StreamProfile> result;
    constexpr qsizetype batchSize=8;
    for(qsizetype offset=0;offset<addresses.size();offset+=batchSize){
        std::vector<std::future<QList<StreamProfile>>> pending;
        for(const auto& device:addresses.mid(offset,batchSize))
            pending.push_back(std::async(std::launch::async,[device]{return deviceProfiles(device);}));
        for(auto& item:pending)result.append(item.get());
    }
    return result;
}

QString resolveStream(const StreamProfile& profile) {
    auto data=soap(profile.media,QStringLiteral(
        "<trt:GetStreamUri><trt:StreamSetup><tt:Stream>RTP-Unicast</tt:Stream>"
        "<tt:Transport><tt:Protocol>RTSP</tt:Protocol></tt:Transport></trt:StreamSetup>"
        "<trt:ProfileToken>%1</trt:ProfileToken></trt:GetStreamUri>").arg(profile.token.toHtmlEscaped()),{},profile.login);
    auto uri=element(data,u"Uri");
    QUrl url(uri);
    if(!localStream(url) || url.host()!=profile.media.host())return {};
    if(!profile.login.user.isEmpty()){
        if(url.scheme()!="rtsp")return {};
        url.setUserName(profile.login.user,QUrl::DecodedMode);
        url.setPassword(profile.login.password,QUrl::DecodedMode);
    }
    return url.toString(QUrl::FullyEncoded);
}
}
