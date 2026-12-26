#include <QLockFile>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQuickWindow>
#include <QCryptographicHash>
#include <QIcon>
#include "channels.h"
#include "recording_index.h"
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#ifdef Q_OS_WIN
#include <windows.h>
#include <appmodel.h>
#include <shobjidl.h>
#endif

int main(int argc, char** argv) {
#ifdef Q_OS_WIN
    // Keep the taskbar group aligned with both shortcuts in installer/windows.iss.
    UINT32 packageNameSize=0;
    if (GetCurrentPackageFullName(&packageNameSize,nullptr)==APPMODEL_ERROR_NO_PACKAGE &&
        FAILED(SetCurrentProcessExplicitAppUserModelID(L"INformigados.Visnexo")))
        qWarning("Windows could not set the Visnexo taskbar identity.");
    const auto preferredPlatform=qgetenv("QT_QPA_PLATFORM");
    if (!preferredPlatform.isEmpty())
        qputenv("QT_QPA_PLATFORM",preferredPlatform+";windows");
#endif
    qputenv("OPENCV_LOG_LEVEL","SILENT");
    qputenv("OPENCV_FFMPEG_LOGLEVEL","-8");
    QGuiApplication app(argc,argv);
    app.setOrganizationName("INformigados");
    app.setApplicationName("Visnexo");
    app.setApplicationVersion("1.7.0");
    app.setWindowIcon(QIcon(":/images/app/app.png"));
    QQuickStyle::setStyle("Basic");
    const auto dir=storageRoot();
    QLockFile instance(dir+"/visnexo.lock");
    instance.setStaleLockTime(0);
    const QString endpoint="Visnexo-"+QString::fromLatin1(QCryptographicHash::hash(dir.toUtf8(),QCryptographicHash::Sha256).toHex());
    if (!instance.tryLock()) {
        QLocalSocket client;
        client.connectToServer(endpoint);
        return client.waitForConnected(1000) ? 0 : 3;
    }
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    server.listen(endpoint);
    visnexo::recoverPendingCopies();
    auto images = new Images;
    Studio studio(images);
    QQmlApplicationEngine engine;
    installChannels(engine,studio);
    engine.load(QUrl("qrc:/ui/Main.qml"));
    if (engine.rootObjects().isEmpty()) return 2;
    QObject::connect(&server,&QLocalServer::newConnection,&engine,[&]{
        while (auto socket=server.nextPendingConnection()) socket->deleteLater();
        if (auto window=qobject_cast<QQuickWindow*>(engine.rootObjects().first())) {
            if (window->windowState()==Qt::WindowMinimized) window->showNormal();
            window->raise();
            window->requestActivate();
        }
    });
    if (app.arguments().contains("--diagnostic"))
        QTimer::singleShot(700,&app,&QCoreApplication::quit);
    return app.exec();
}
