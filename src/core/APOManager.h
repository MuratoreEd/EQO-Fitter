#pragma once

#include "core/EqCurve.h"

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QVector>

class QNetworkAccessManager;
class QNetworkReply;

namespace eqo::core {

struct HistoryEntry
{
    QDateTime timestamp;
    // Snapshot of config.txt as it was *before* this write; empty when no
    // config existed yet. Lives in backupsDir().
    QString backupFileName;
    QString label;
};

// All EqualizerAPO integration: environment detection, installer flows,
// config.txt writes with a backup-first safety lifecycle, and rollback.
//
// Every write follows the same invariant: the previous config.txt is copied
// into the backup store and logged in history.json BEFORE the new content is
// committed atomically (QSaveFile), so EqualizerAPO - which live-reloads the
// file - can never observe a half-written config and no state is ever lost.
class APOManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool installed READ isInstalled NOTIFY statusChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)
    Q_PROPERTY(bool hasCustomInstallDir READ hasCustomInstallDir NOTIFY statusChanged)

public:
    enum class Status { NotInstalled, ConfigMissing, Installed };
    Q_ENUM(Status)

    // Production: detects EqualizerAPO via HKLM\SOFTWARE\EqualizerAPO
    // (InstallPath / ConfigPath) with the default install path as fallback;
    // backups live in %LOCALAPPDATA%\EQO-Fitter.
    explicit APOManager(QObject* parent = nullptr);
    // Sandbox: operates on an arbitrary config/app-data directory pair so
    // tests never touch the real installation.
    APOManager(const QString& configDir, const QString& appDataDir, QObject* parent = nullptr);

    Status status() const { return m_status; }
    bool isInstalled() const { return m_status == Status::Installed; }
    QString statusText() const;
    Q_INVOKABLE void refresh();

    QString installDir() const { return m_installDir; }
    QString configFilePath() const;
    QString backupsDir() const;
    // Root of EQO-Fitter's own storage (%LOCALAPPDATA%\EQO-Fitter in
    // production, the injected dir under test) - where features like the
    // saved loudness profile persist their data.
    QString appDataDir() const { return m_appDataDir; }

    // --- Setup flows -------------------------------------------------------
    Q_INVOKABLE bool openDownloadPage() const;
    // Downloads the latest installer and runs it silently (NSIS /S) after a
    // single UAC prompt. Progress/result arrive via installProgress /
    // installFinished; the state is re-detected when the installer exits.
    Q_INVOKABLE void installSilently();
    // Launches DeviceSelector.exe (APO >= 1.4) or Configurator.exe (older)
    // so the user can activate their audio endpoints. ShellExecute is used
    // because the tool self-elevates.
    Q_INVOKABLE bool launchDeviceSelector() const;

    // --- Manual install location --------------------------------------------
    // Auto-detection (registry + default path) requires proof of a real
    // install: a folder existing is not enough (a stale/empty leftover from
    // a partial uninstall would otherwise read as ConfigMissing rather than
    // NotInstalled). These let the user point at a real, non-default install.

    // Path to the endpoint-selection tool inside dir (DeviceSelector.exe for
    // APO >= 1.4, Configurator.exe for older releases), or empty if dir has
    // neither - the signal used everywhere to tell a real install apart from
    // an empty/stale folder.
    static QString findEndpointTool(const QString& dir);

    // Native folder-browse dialog; returns the chosen path, or empty if the
    // user cancelled. Does not validate or apply the selection.
    Q_INVOKABLE QString pickInstallFolder() const;
    // Validates dir contains a real EqualizerAPO install, persists it, and
    // re-detects. Returns false (state untouched) if it doesn't.
    Q_INVOKABLE bool setCustomInstallDir(const QString& dir);
    // Forgets any persisted override and re-detects via registry/default path.
    Q_INVOKABLE void clearCustomInstallDir();
    bool hasCustomInstallDir() const;

    // --- Config lifecycle --------------------------------------------------
    Q_INVOKABLE QString readCurrentConfig() const;
    bool applyCurve(const EqCurve& curve, const QString& label);
    Q_INVOKABLE bool applyConfigText(const QString& text, const QString& label);

    // Oldest-first. Each entry's backup is the pre-write snapshot, so
    // rollback(i) restores the config exactly as it was before entry i.
    QVector<HistoryEntry> history() const;
    Q_INVOKABLE int historyCount() const;
    Q_INVOKABLE bool rollback(int index);

signals:
    void statusChanged();
    void installProgress(qint64 receivedBytes, qint64 totalBytes);
    void installFinished(bool ok, const QString& message);
    void configApplied(const QString& label);
    void errorOccurred(const QString& message);

private:
    void detect();
    // Copies config.txt into the backup store. Returns false (and emits
    // errorOccurred) on copy failure; a missing config.txt is not an error -
    // backupName is left empty.
    bool backupCurrentConfig(QString* backupName);
    bool writeConfigAtomically(const QByteArray& bytes);
    bool appendHistory(const HistoryEntry& entry);
    QString historyFilePath() const;
    QString customInstallDirSettingsPath() const;
    QString readCustomInstallDir() const;
    void onInstallerDownloaded(QNetworkReply* reply);
    bool runInstallerElevated(const QString& installerPath);
    bool fail(const QString& message);

    QString m_installDir;
    QString m_configDir;
    QString m_appDataDir;
    Status m_status = Status::NotInstalled;
    bool m_sandboxed = false;
    QNetworkAccessManager* m_network = nullptr;
};

} // namespace eqo::core
