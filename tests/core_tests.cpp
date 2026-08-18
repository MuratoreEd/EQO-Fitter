// Console test harness for the GUI-free engine: EqCurve serialization,
// APOManager's backup-first write lifecycle (against a sandbox directory,
// never the real installation), and the wizard state machine.

#include "core/APOManager.h"
#include "core/EqCurve.h"
#include "wizard/LoudnessCalibrator.h"
#include "wizard/WizardController.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

using eqo::core::APOManager;
using eqo::core::Band;
using eqo::core::EqCurve;
using eqo::wizard::LoudnessCalibrator;
using eqo::wizard::WizardController;

namespace {

int g_failures = 0;

void checkImpl(bool ok, const char* expr, int line)
{
    if (!ok) {
        ++g_failures;
        qWarning("  FAIL (line %d): %s", line, expr);
    }
}

#define CHECK(cond) checkImpl(static_cast<bool>(cond), #cond, __LINE__)

QString readAll(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

bool writeAll(const QString& path, const QByteArray& content)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size();
}

void testEqCurve()
{
    qInfo("EqCurve serialization + preamp");

    EqCurve curve(QStringLiteral("Test"), {{1000, 1.5}, {20, 0}, {62.5, -2.25}});
    CHECK(curve.bands().size() == 3);
    CHECK(curve.bands().first().freqHz == 20.0); // sorted ascending
    CHECK(curve.toConfigText(-3.0) == QStringLiteral("Preamp: -3 dB\nGraphicEQ: 20 0; 62.5 -2.25; 1000 1.5\n"));
    CHECK(curve.autoPreampDb() == -2.0); // -(1.5 max boost + 0.5 headroom)
    CHECK(curve.toConfigText() == QStringLiteral("Preamp: -2 dB\nGraphicEQ: 20 0; 62.5 -2.25; 1000 1.5\n"));

    const EqCurve cutOnly(QStringLiteral("Cut"), {{100, -3}});
    CHECK(cutOnly.autoPreampDb() == 0.0); // cuts cannot clip

    const EqCurve offset = curve.withOffsets({{20, 2}, {8000, -1}}, QStringLiteral("Offset"));
    CHECK(offset.name() == QStringLiteral("Offset"));
    CHECK(offset.gainAt(20) == 2.0);
    CHECK(offset.gainAt(8000) == -1.0); // inserted band
    CHECK(offset.gainAt(1000) == 1.5);  // untouched band
    CHECK(curve.gainAt(20) == 0.0);     // original untouched

    CHECK(EqCurve::formatNumber(62.5) == QStringLiteral("62.5"));
    CHECK(EqCurve::formatNumber(3.0) == QStringLiteral("3"));
    CHECK(EqCurve::formatNumber(-4.25) == QStringLiteral("-4.25"));
    CHECK(EqCurve::formatNumber(-0.001) == QStringLiteral("0"));
}

void testDetection(const QString& root)
{
    qInfo("APOManager environment detection");

    {
        APOManager apo(root + "/nowhere/config", root + "/appdata1");
        CHECK(apo.status() == APOManager::Status::NotInstalled);
        CHECK(!apo.isInstalled());
        CHECK(!apo.applyConfigText(QStringLiteral("Preamp: 0 dB\n"), QStringLiteral("x")));
    }

    QDir().mkpath(root + "/apo/config");
    {
        APOManager apo(root + "/apo/config", root + "/appdata1");
        CHECK(apo.status() == APOManager::Status::ConfigMissing);
    }

    CHECK(writeAll(root + "/apo/config/config.txt", "Preamp: -1 dB\n"));
    {
        APOManager apo(root + "/apo/config", root + "/appdata1");
        CHECK(apo.status() == APOManager::Status::Installed);
        CHECK(apo.readCurrentConfig() == QStringLiteral("Preamp: -1 dB\n"));

        // Custom install locations are a production-only concept - the
        // sandbox constructor already fully controls its own directories.
        CHECK(!apo.setCustomInstallDir(root));
        CHECK(!apo.hasCustomInstallDir());
    }
}

// The bug this guards against: a folder existing was previously treated as
// proof of a real install, so a stale/empty leftover (e.g. from a partial
// uninstall) read as ConfigMissing instead of NotInstalled. Detection now
// requires the endpoint tool (DeviceSelector.exe / Configurator.exe) too.
void testFindEndpointTool(const QString& root)
{
    qInfo("APOManager::findEndpointTool - real-binary detection");

    const QString emptyDir = root + "/endpoint/empty";
    QDir().mkpath(emptyDir);
    CHECK(APOManager::findEndpointTool(emptyDir).isEmpty());

    const QString modernDir = root + "/endpoint/modern";
    QDir().mkpath(modernDir);
    CHECK(writeAll(modernDir + "/DeviceSelector.exe", "stub"));
    CHECK(APOManager::findEndpointTool(modernDir).endsWith(QStringLiteral("DeviceSelector.exe")));

    const QString legacyDir = root + "/endpoint/legacy";
    QDir().mkpath(legacyDir);
    CHECK(writeAll(legacyDir + "/Configurator.exe", "stub"));
    CHECK(APOManager::findEndpointTool(legacyDir).endsWith(QStringLiteral("Configurator.exe")));
}

void testApplyBackupRollback(const QString& root)
{
    qInfo("APOManager backup-first writes, history, rollback");

    const QString configDir = root + "/write/config";
    QDir().mkpath(configDir);
    APOManager apo(configDir, root + "/appdata2");
    CHECK(apo.status() == APOManager::Status::ConfigMissing);

    // First apply: no pre-existing config -> history entry without a backup.
    const EqCurve curve(QStringLiteral("Harman"), {{20, 5}, {1000, 0}});
    CHECK(apo.applyCurve(curve, QStringLiteral("Harman")));
    CHECK(apo.isInstalled());
    const QString content1 = readAll(configDir + "/config.txt");
    CHECK(content1.startsWith(QStringLiteral("# Written by EQO-Fitter")));
    CHECK(content1.endsWith(QStringLiteral("Preamp: -5.5 dB\nGraphicEQ: 20 5; 1000 0\n")));
    auto history1 = apo.history();
    CHECK(history1.size() == 1);
    CHECK(history1[0].backupFileName.isEmpty());
    CHECK(history1[0].label == QStringLiteral("Harman"));

    // Second apply: previous content must be snapshotted byte-for-byte
    // before the new content lands.
    CHECK(apo.applyConfigText(QStringLiteral("Preamp: 0 dB\nGraphicEQ: 100 1\n"), QStringLiteral("Flat-ish")));
    auto history2 = apo.history();
    CHECK(history2.size() == 2);
    CHECK(!history2[1].backupFileName.isEmpty());
    CHECK(readAll(apo.backupsDir() + "/" + history2[1].backupFileName) == content1);

    // Rollback to the state before entry 1 -> byte-identical to content1,
    // and the pre-rollback state is itself preserved.
    CHECK(apo.rollback(1));
    CHECK(readAll(configDir + "/config.txt") == content1);
    auto history3 = apo.history();
    CHECK(history3.size() == 3);
    CHECK(!history3[2].backupFileName.isEmpty());
    CHECK(readAll(apo.backupsDir() + "/" + history3[2].backupFileName)
              .contains(QStringLiteral("GraphicEQ: 100 1")));

    // Error paths must fail gracefully without touching the config.
    CHECK(!apo.rollback(0));  // nothing existed before the first write
    CHECK(!apo.rollback(99)); // out of range
    CHECK(!apo.rollback(-1));
    CHECK(readAll(configDir + "/config.txt") == content1);
}

void testWizardStateMachine(const QString& root)
{
    qInfo("Wizard state machine transitions");

    // APO missing: Welcome routes to setup and Next stays blocked there.
    {
        APOManager apo(root + "/nowhere2/config", root + "/appdata3");
        WizardController wizard(&apo);
        CHECK(wizard.currentScreen() == WizardController::Screen::Welcome);
        CHECK(!wizard.canGoBack());
        CHECK(!wizard.back());
        CHECK(wizard.next());
        CHECK(wizard.currentScreen() == WizardController::Screen::ApoSetup);
        CHECK(!wizard.next()); // guard: APO still missing
        CHECK(wizard.currentScreen() == WizardController::Screen::ApoSetup);
        CHECK(wizard.back());
        CHECK(wizard.currentScreen() == WizardController::Screen::Welcome);
    }

    // APO installed: both routes end to end, including per-band back-steps.
    const QString configDir = root + "/wiz/config";
    QDir().mkpath(configDir);
    CHECK(writeAll(configDir + "/config.txt", "Preamp: 0 dB\n"));
    APOManager apo(configDir, root + "/appdata3");
    WizardController wizard(&apo);

    CHECK(wizard.next());
    CHECK(wizard.currentScreen() == WizardController::Screen::RouteSelect);
    CHECK(!wizard.next()); // route must be chosen explicitly
    CHECK(wizard.chooseLoudnessRoute());
    CHECK(wizard.route() == WizardController::Route::Loudness);
    CHECK(wizard.currentScreen() == WizardController::Screen::CalibIntro);

    // Re-using a saved profile skips the tone test: CalibIntro -> Review,
    // and Back returns to CalibIntro to run a fresh calibration instead.
    CHECK(wizard.reuseCalibration());
    CHECK(wizard.currentScreen() == WizardController::Screen::Review);
    CHECK(wizard.back());
    CHECK(wizard.currentScreen() == WizardController::Screen::CalibIntro);

    CHECK(wizard.next());
    CHECK(wizard.currentScreen() == WizardController::Screen::CalibAnchor);
    CHECK(wizard.next());
    CHECK(wizard.currentScreen() == WizardController::Screen::CalibBand);
    CHECK(wizard.calibBandIndex() == 0);
    for (int band = 1; band < WizardController::kCalibBandCount; ++band) {
        CHECK(wizard.next());
        CHECK(wizard.currentScreen() == WizardController::Screen::CalibBand);
        CHECK(wizard.calibBandIndex() == band);
    }
    CHECK(wizard.next());
    CHECK(wizard.currentScreen() == WizardController::Screen::Review);

    // Back from Review lands on the last band; further backs step bands down.
    CHECK(wizard.back());
    CHECK(wizard.currentScreen() == WizardController::Screen::CalibBand);
    CHECK(wizard.calibBandIndex() == WizardController::kCalibBandCount - 1);
    CHECK(wizard.back());
    CHECK(wizard.calibBandIndex() == WizardController::kCalibBandCount - 2);

    // Backing off the first band returns to the volume-anchor step.
    while (wizard.calibBandIndex() > 0)
        CHECK(wizard.back());
    CHECK(wizard.currentScreen() == WizardController::Screen::CalibBand);
    CHECK(wizard.back());
    CHECK(wizard.currentScreen() == WizardController::Screen::CalibAnchor);

    wizard.restart();
    CHECK(wizard.currentScreen() == WizardController::Screen::Welcome);
    CHECK(wizard.route() == WizardController::Route::None);
    CHECK(wizard.calibBandIndex() == 0);
    CHECK(!wizard.canGoBack());

    CHECK(wizard.next());
    CHECK(wizard.choosePreferenceRoute());
    CHECK(wizard.route() == WizardController::Route::Preference);
    CHECK(wizard.currentScreen() == WizardController::Screen::Baseline);
    CHECK(wizard.next());
    CHECK(wizard.currentScreen() == WizardController::Screen::Refinement);
    CHECK(wizard.next());
    CHECK(wizard.currentScreen() == WizardController::Screen::Review);
    CHECK(wizard.next());
    CHECK(wizard.currentScreen() == WizardController::Screen::Done);
    CHECK(!wizard.next()); // terminal until restart()
}

void testLoudnessCalibrator(const QString& root)
{
    qInfo("Loudness compensation curve");

    const QString configDir = root + "/loud/config";
    QDir().mkpath(configDir);
    CHECK(writeAll(configDir + "/config.txt", "Preamp: 0 dB\n"));
    APOManager apo(configDir, root + "/appdata4");
    LoudnessCalibrator calibrator(&apo);

    CHECK(calibrator.bandCount() == 7);
    CHECK(calibrator.bandFrequency(3) == 1000.0);
    CHECK(calibrator.bandLabel(0) == QStringLiteral("125 Hz"));
    CHECK(calibrator.bandLabel(3) == QStringLiteral("1 kHz"));
    CHECK(!calibrator.isComplete());
    CHECK(calibrator.compensationCurve().isEmpty());

    const double thresholds[] = {-50, -55, -58, -60, -62, -55, -40};
    for (int i = 0; i < 7; ++i)
        calibrator.setThresholdDb(i, thresholds[i]);
    CHECK(calibrator.isComplete());

    // Gains are relative to the 1 kHz anchor (-60), clamped to +/-12 dB.
    const EqCurve curve = calibrator.compensationCurve();
    CHECK(curve.gainAt(125) == 10.0);
    CHECK(curve.gainAt(500) == 2.0);
    CHECK(curve.gainAt(1000) == 0.0);
    CHECK(curve.gainAt(2000) == -2.0);
    CHECK(curve.gainAt(8000) == 12.0); // +20 clamped

    CHECK(calibrator.applyCompensation());
    CHECK(readAll(configDir + "/config.txt")
              .contains(QStringLiteral("GraphicEQ: 125 10; 250 5; 500 2; 1000 0; 2000 -2; 4000 5; 8000 12")));

    calibrator.reset();
    CHECK(!calibrator.isComplete());
}

void testLoudnessProfileReuse(const QString& root)
{
    qInfo("Loudness saved-profile persistence + reuse");

    const QString configDir = root + "/reuse/config";
    QDir().mkpath(configDir);
    CHECK(writeAll(configDir + "/config.txt", "Preamp: 0 dB\n"));
    const QString appData = root + "/appdata_reuse";
    APOManager apo(configDir, appData);
    const double thresholds[] = {-50, -55, -58, -60, -62, -55, -40};

    // Applying a completed calibration persists it to disk.
    {
        LoudnessCalibrator calib(&apo);
        CHECK(!calib.hasSavedProfile());
        CHECK(!calib.loadSavedProfile()); // nothing to load yet
        for (int i = 0; i < 7; ++i)
            calib.setThresholdDb(i, thresholds[i]);
        CHECK(calib.applyCompensation());
        CHECK(calib.hasSavedProfile());
        CHECK(!calib.savedProfileDate().isEmpty());
    }

    // A fresh calibrator (new session) can reload it without re-testing.
    {
        LoudnessCalibrator calib(&apo);
        CHECK(calib.hasSavedProfile());
        CHECK(!calib.isComplete()); // nothing measured in-memory yet
        CHECK(calib.loadSavedProfile());
        CHECK(calib.isComplete());
        CHECK(calib.thresholdDb(0) == -50.0);
        CHECK(calib.thresholdDb(6) == -40.0);
        const EqCurve curve = calib.compensationCurve();
        CHECK(curve.gainAt(125) == 10.0);  // -50 - (-60)
        CHECK(curve.gainAt(8000) == 12.0); // +20 clamped
    }
}

// Smoke test against the REAL EqualizerAPO installation (opt-in via --live).
// Applies a test curve and immediately rolls back; the user's config.txt is
// byte-identical afterwards and every intermediate state is backed up.
void testLiveInstallation()
{
    qInfo("LIVE: production APOManager against the real installation");

    APOManager apo;
    qInfo("  status: %s", qPrintable(apo.statusText()));
    CHECK(apo.isInstalled());
    if (!apo.isInstalled())
        return; // do not touch anything if detection failed

    const QString originalBytes = readAll(apo.configFilePath());
    const int historyBefore = apo.historyCount();

    const EqCurve testCurve(QStringLiteral("EQO-Fitter live smoke test"),
                            {{125, 1}, {1000, 0}, {8000, -1}});
    CHECK(apo.applyCurve(testCurve, testCurve.name()));
    const QString appliedBytes = readAll(apo.configFilePath());
    CHECK(appliedBytes.contains(QStringLiteral("GraphicEQ: 125 1; 1000 0; 8000 -1")));
    CHECK(appliedBytes != originalBytes);

    // The pre-write snapshot must match the original exactly.
    auto entries = apo.history();
    CHECK(entries.size() == historyBefore + 1);
    const auto& applied = entries.last();
    CHECK(!applied.backupFileName.isEmpty());
    CHECK(readAll(apo.backupsDir() + "/" + applied.backupFileName) == originalBytes);

    // Roll back and verify the user's config is restored byte-for-byte.
    CHECK(apo.rollback(static_cast<int>(entries.size()) - 1));
    CHECK(readAll(apo.configFilePath()) == originalBytes);
    qInfo("  config.txt restored byte-identical; backups in %s", qPrintable(apo.backupsDir()));
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    if (app.arguments().contains(QStringLiteral("--live"))) {
        testLiveInstallation();
        if (g_failures > 0) {
            qCritical("%d live check(s) FAILED", g_failures);
            return 1;
        }
        qInfo("Live smoke test passed");
        return 0;
    }

    QTemporaryDir sandbox;
    if (!sandbox.isValid()) {
        qCritical("Could not create sandbox directory");
        return 2;
    }

    testEqCurve();
    testDetection(sandbox.path());
    testFindEndpointTool(sandbox.path());
    testApplyBackupRollback(sandbox.path());
    testWizardStateMachine(sandbox.path());
    testLoudnessCalibrator(sandbox.path());
    testLoudnessProfileReuse(sandbox.path());

    if (g_failures > 0) {
        qCritical("%d check(s) FAILED", g_failures);
        return 1;
    }
    qInfo("All checks passed");
    return 0;
}
