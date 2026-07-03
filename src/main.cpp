#include "audio/ToneGenerator.h"
#include "core/APOManager.h"
#include "platform/WindowEffects.h"
#include "wizard/LoudnessCalibrator.h"
#include "wizard/PreferenceMatcher.h"
#include "wizard/WizardController.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>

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

    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("EqoFitter", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    if (auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst())) {
        eqo::platform::applyDarkTitleBar(window);
        eqo::platform::applyBackdrop(window, eqo::platform::Backdrop::Mica);
    }

    return app.exec();
}
