#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSurfaceFormat>
#include <QUrl>

#include "S32K144CanBridge.h"
#ifdef HMI_HAS_SERIALPORT
#include "S32K144SerialBridge.h"
#endif

int main(int argc, char *argv[]) {
    QSurfaceFormat fmt;
    fmt.setSamples(4);
    QSurfaceFormat::setDefaultFormat(fmt);

    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("hmi_automotive_qt"));
    app.setApplicationVersion(QStringLiteral("1.1.0"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption fullscreenOpt(QStringLiteral("fullscreen"),
                                           QStringLiteral("Start cluster window in fullscreen mode"));
    const QCommandLineOption canIfaceOpt(QStringLiteral("can-iface"),
                                         QStringLiteral("SocketCAN interface name (default: can0)"),
                                         QStringLiteral("iface"),
                                         QStringLiteral("can0"));
    parser.addOption(fullscreenOpt);
    parser.addOption(canIfaceOpt);
    parser.process(app);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/imports"));
    engine.addImportPath(QStringLiteral("qrc:/content"));

    S32K144CanBridge canBridge;
    if (parser.isSet(canIfaceOpt)) {
        canBridge.setInterfaceName(parser.value(canIfaceOpt));
    }
    engine.rootContext()->setContextProperty(QStringLiteral("canBridge"), &canBridge);
    engine.rootContext()->setContextProperty(QStringLiteral("startFullscreen"),
                                             parser.isSet(fullscreenOpt));

#ifdef HMI_HAS_SERIALPORT
    S32K144SerialBridge serialBridge;
    engine.rootContext()->setContextProperty(QStringLiteral("serialBridge"), &serialBridge);
#else
    engine.rootContext()->setContextProperty(QStringLiteral("serialBridge"), QVariant::fromValue(nullptr));
#endif

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection
    );

    engine.load(QUrl(QStringLiteral("qrc:/content/App.qml")));
    return app.exec();
}
