#include "audio/ToneGenerator.h"
#include "core/APOManager.h"
#include "platform/WindowEffects.h"
#include "wizard/LoudnessCalibrator.h"
#include "wizard/PreferenceMatcher.h"
#include "wizard/WizardController.h"

#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QUrl>

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("EQO-Fitter"));
    QGuiApplication::setApplicationVersion(QStringLiteral("0.1.0"));

    eqo::core::APOManager apo;
    eqo::audio::ToneGenerator tone;
    eqo::wizard::WizardController wizard(&apo);
    eqo::wizard::PreferenceMatcher matcher(&apo);
    eqo::wizard::LoudnessCalibrator calibrator(&apo);

    // Registered for enum access (WizardController.Welcome etc.); instances
    // are created here and handed to QML as context properties.
    qmlRegisterUncreatableType<eqo::wizard::WizardController>(
        "EqoFitter.Wizard", 1, 0, "WizardController", QStringLiteral("Created in C++"));

    QQmlApplicationEngine engine;
    QQmlContext* context = engine.rootContext();
    context->setContextProperty(QStringLiteral("apo"), &apo);
    context->setContextProperty(QStringLiteral("tone"), &tone);
    context->setContextProperty(QStringLiteral("wizard"), &wizard);
    context->setContextProperty(QStringLiteral("matcher"), &matcher);
    context->setContextProperty(QStringLiteral("calibrator"), &calibrator);
    // Dev-mode styling aid: EQO_START_SCREEN=<Screen enum name> pins the UI
    // to one screen (see Main.qml). Empty in normal runs.
    context->setContextProperty(QStringLiteral("devStartScreen"),
                                QString::fromLocal8Bit(qgetenv("EQO_START_SCREEN")));

    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);

    // Dev mode: point EQO_QML_DIR at the source qml/ folder to load the UI
    // straight from disk (a sibling qmldir registers the Theme singleton), so
    // editing .qml and relaunching skips the C++ rebuild entirely. Any other
    // run uses the QML compiled into the executable.
    const QString devQmlDir = QString::fromLocal8Bit(qgetenv("EQO_QML_DIR"));
    bool loaded = false;
    if (!devQmlDir.isEmpty()) {
        const QString mainQml = devQmlDir + QStringLiteral("/Main.qml");
        if (QFileInfo::exists(mainQml)) {
            qInfo("[dev] Loading QML from %s", qPrintable(mainQml));
            engine.load(QUrl::fromLocalFile(mainQml));
            loaded = true;
        } else {
            qWarning("[dev] EQO_QML_DIR set but %s not found; using built-in QML",
                     qPrintable(mainQml));
        }
    }
    if (!loaded)
        engine.loadFromModule("EqoFitter", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    if (auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst())) {
        eqo::platform::applyDarkTitleBar(window);
        eqo::platform::applyBackdrop(window, eqo::platform::Backdrop::Mica);
    }

    return app.exec();
}
