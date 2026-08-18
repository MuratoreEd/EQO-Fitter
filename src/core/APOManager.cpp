#include "core/APOManager.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QWinEventNotifier>

#include <windows.h>
#include <shellapi.h>
#include <shobjidl.h>

namespace eqo::core {

namespace {

const QString kDefaultInstallDir = QStringLiteral("C:/Program Files/EqualizerAPO");
const QString kRegistryKey = QStringLiteral(R"(HKEY_LOCAL_MACHINE\SOFTWARE\EqualizerAPO)");
const QString kDownloadPageUrl = QStringLiteral("https://sourceforge.net/projects/equalizerapo/");
const QString kLatestInstallerUrl =
    QStringLiteral("https://sourceforge.net/projects/equalizerapo/files/latest/download");
const QString kConfigFileName = QStringLiteral("config.txt");

bool shellOpen(const QString& file, const wchar_t* parameters = nullptr)
{
    const std::wstring wFile = QDir::toNativeSeparators(file).toStdWString();
    const INT_PTR result = reinterpret_cast<INT_PTR>(
        ShellExecuteW(nullptr, L"open", wFile.c_str(), parameters, nullptr, SW_SHOWNORMAL));
    return result > 32;
}

} // namespace

APOManager::APOManager(QObject* parent)
    : QObject(parent)
{
    // %LOCALAPPDATA%/EQO-Fitter regardless of QCoreApplication app name,
    // so backups stay in one place for the GUI app and tools alike.
    m_appDataDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + QStringLiteral("/EQO-Fitter");
    detect();
}

APOManager::APOManager(const QString& configDir, const QString& appDataDir, QObject* parent)
    : QObject(parent)
    , m_configDir(QDir::cleanPath(configDir))
    , m_appDataDir(QDir::cleanPath(appDataDir))
    , m_sandboxed(true)
{
    m_installDir = m_configDir;
    detect();
}

void APOManager::detect()
{
    if (!m_sandboxed) {
        QString installDir;
        QString configDir;

        // A user-provided override takes precedence over the registry: it
        // exists for non-default install locations, and to recover when the
        // default path is a stale/empty leftover with no real binaries in it.
        const QString customDir = readCustomInstallDir();
        if (!customDir.isEmpty() && !findEndpointTool(customDir).isEmpty()) {
            installDir = customDir;
            configDir = customDir + QStringLiteral("/config");
        } else {
            QSettings registry(kRegistryKey, QSettings::NativeFormat);
            installDir = QDir::fromNativeSeparators(registry.value(QStringLiteral("InstallPath")).toString());
            configDir = QDir::fromNativeSeparators(registry.value(QStringLiteral("ConfigPath")).toString());
            if (installDir.isEmpty())
                installDir = kDefaultInstallDir;
            if (configDir.isEmpty())
                configDir = installDir + QStringLiteral("/config");
        }

        m_installDir = QDir::cleanPath(installDir);
        m_configDir = QDir::cleanPath(configDir);
    }

    // A folder merely existing isn't proof of a real install (e.g. a stale
    // leftover from a partial uninstall) - in production, require the
    // endpoint tool too. The sandbox constructor points m_installDir at a
    // caller-controlled test directory, so plain existence is enough there
    // and keeps the config-lifecycle tests independent of real APO binaries.
    Status newStatus = Status::NotInstalled;
    const bool validInstall = m_sandboxed
        ? QDir(m_installDir).exists()
        : !findEndpointTool(m_installDir).isEmpty();
    if (validInstall)
        newStatus = QFile::exists(configFilePath()) ? Status::Installed : Status::ConfigMissing;

    m_status = newStatus;
    emit statusChanged();
}

void APOManager::refresh()
{
    detect();
}

QString APOManager::statusText() const
{
    switch (m_status) {
    case Status::Installed:
        return QStringLiteral("EqualizerAPO detected at %1").arg(QDir::toNativeSeparators(m_installDir));
    case Status::ConfigMissing:
        return QStringLiteral("EqualizerAPO found, but config.txt is missing - it will be created on first apply");
    case Status::NotInstalled:
        return QStringLiteral("EqualizerAPO is not installed");
    }
    return {};
}

QString APOManager::configFilePath() const
{
    return m_configDir + QLatin1Char('/') + kConfigFileName;
}

QString APOManager::backupsDir() const
{
    return m_appDataDir + QStringLiteral("/backups");
}

QString APOManager::historyFilePath() const
{
    return m_appDataDir + QStringLiteral("/history.json");
}

QString APOManager::customInstallDirSettingsPath() const
{
    return m_appDataDir + QStringLiteral("/settings.ini");
}

QString APOManager::readCustomInstallDir() const
{
    const QSettings settings(customInstallDirSettingsPath(), QSettings::IniFormat);
    return settings.value(QStringLiteral("CustomInstallDir")).toString();
}

bool APOManager::hasCustomInstallDir() const
{
    return !m_sandboxed && !readCustomInstallDir().isEmpty();
}

bool APOManager::fail(const QString& message)
{
    emit errorOccurred(message);
    return false;
}

// --- Setup flows ------------------------------------------------------------

bool APOManager::openDownloadPage() const
{
    return shellOpen(kDownloadPageUrl);
}

void APOManager::installSilently()
{
    if (m_sandboxed) {
        emit installFinished(false, QStringLiteral("Installer is disabled in sandbox mode"));
        return;
    }
    if (!m_network)
        m_network = new QNetworkAccessManager(this);

    QNetworkRequest request{QUrl(kLatestInstallerUrl)};
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("EQO-Fitter/0.1"));
    QNetworkReply* reply = m_network->get(request);
    connect(reply, &QNetworkReply::downloadProgress, this, &APOManager::installProgress);
    connect(reply, &QNetworkReply::finished, this, [this, reply] { onInstallerDownloaded(reply); });
}

void APOManager::onInstallerDownloaded(QNetworkReply* reply)
{
    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError) {
        emit installFinished(false, QStringLiteral("Download failed: %1").arg(reply->errorString()));
        return;
    }

    const QByteArray data = reply->readAll();
    // SourceForge serves an HTML page instead of the binary on errors; a PE
    // executable always starts with the "MZ" DOS header.
    if (!data.startsWith("MZ")) {
        emit installFinished(false, QStringLiteral("Download did not return an installer executable"));
        return;
    }

    const QString installerPath = QDir::tempPath() + QStringLiteral("/EqualizerAPO-Setup.exe");
    QSaveFile file(installerPath);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
        emit installFinished(false, QStringLiteral("Could not save installer to %1").arg(installerPath));
        return;
    }

    if (!runInstallerElevated(installerPath))
        emit installFinished(false, QStringLiteral("Installer launch was cancelled or failed"));
}

bool APOManager::runInstallerElevated(const QString& installerPath)
{
    const std::wstring wPath = QDir::toNativeSeparators(installerPath).toStdWString();

    SHELLEXECUTEINFOW info{};
    info.cbSize = sizeof(info);
    info.fMask = SEE_MASK_NOCLOSEPROCESS;
    info.lpVerb = L"runas"; // NSIS installer writes to Program Files + HKLM
    info.lpFile = wPath.c_str();
    info.lpParameters = L"/S"; // NSIS silent mode
    info.nShow = SW_SHOWNORMAL;

    if (!ShellExecuteExW(&info) || !info.hProcess)
        return false;

    // Resolve asynchronously when the installer process exits.
    auto* notifier = new QWinEventNotifier(info.hProcess, this);
    connect(notifier, &QWinEventNotifier::activated, this, [this, notifier](HANDLE handle) {
        notifier->setEnabled(false);
        notifier->deleteLater();
        DWORD exitCode = 1;
        GetExitCodeProcess(handle, &exitCode);
        CloseHandle(handle);
        detect();
        const bool ok = exitCode == 0 && m_status != Status::NotInstalled;
        emit installFinished(ok, ok
            ? QStringLiteral("EqualizerAPO installed - select your audio device next")
            : QStringLiteral("Installer exited with code %1").arg(exitCode));
    });
    return true;
}

bool APOManager::launchDeviceSelector() const
{
    const QString path = findEndpointTool(m_installDir);
    return !path.isEmpty() && shellOpen(path);
}

QString APOManager::findEndpointTool(const QString& dir)
{
    // APO 1.4+ ships DeviceSelector.exe; older releases used Configurator.exe.
    for (const QString& name : {QStringLiteral("DeviceSelector.exe"), QStringLiteral("Configurator.exe")}) {
        const QString path = dir + QLatin1Char('/') + name;
        if (QFile::exists(path))
            return path;
    }
    return {};
}

bool APOManager::setCustomInstallDir(const QString& dir)
{
    if (m_sandboxed)
        return fail(QStringLiteral("Custom install locations aren't used in sandbox mode"));

    const QString cleaned = QDir::cleanPath(dir);
    if (findEndpointTool(cleaned).isEmpty()) {
        return fail(QStringLiteral("%1 doesn't look like an EqualizerAPO install "
                                    "(no DeviceSelector.exe or Configurator.exe found)")
                        .arg(QDir::toNativeSeparators(cleaned)));
    }

    if (!QDir().mkpath(m_appDataDir))
        return fail(QStringLiteral("Could not create %1").arg(m_appDataDir));

    QSettings settings(customInstallDirSettingsPath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("CustomInstallDir"), cleaned);
    settings.sync();

    detect();
    return true;
}

void APOManager::clearCustomInstallDir()
{
    if (m_sandboxed)
        return;

    QSettings settings(customInstallDirSettingsPath(), QSettings::IniFormat);
    settings.remove(QStringLiteral("CustomInstallDir"));
    settings.sync();
    detect();
}

QString APOManager::pickInstallFolder() const
{
    const bool ownsCom = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED));

    QString picked;
    IFileOpenDialog* dialog = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER,
                                   IID_PPV_ARGS(&dialog)))) {
        DWORD options = 0;
        dialog->GetOptions(&options);
        dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
        dialog->SetTitle(L"Select your EqualizerAPO install folder");
        if (SUCCEEDED(dialog->Show(GetActiveWindow()))) {
            IShellItem* item = nullptr;
            if (SUCCEEDED(dialog->GetResult(&item))) {
                PWSTR path = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                    picked = QDir::fromNativeSeparators(QString::fromWCharArray(path));
                    CoTaskMemFree(path);
                }
                item->Release();
            }
        }
        dialog->Release();
    }

    if (ownsCom)
        CoUninitialize();
    return picked;
}

// --- Config lifecycle ---------------------------------------------------------

QString APOManager::readCurrentConfig() const
{
    QFile file(configFilePath());
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.readAll());
}

bool APOManager::backupCurrentConfig(QString* backupName)
{
    backupName->clear();
    if (!QFile::exists(configFilePath()))
        return true; // nothing to preserve

    if (!QDir().mkpath(backupsDir()))
        return fail(QStringLiteral("Could not create backup directory %1").arg(backupsDir()));

    const QString base = QStringLiteral("config_")
        + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss_zzz"));
    QString name = base + QStringLiteral(".txt");
    for (int i = 1; QFile::exists(backupsDir() + QLatin1Char('/') + name); ++i)
        name = base + QStringLiteral("_%1.txt").arg(i);

    if (!QFile::copy(configFilePath(), backupsDir() + QLatin1Char('/') + name))
        return fail(QStringLiteral("Could not back up config.txt to %1").arg(backupsDir()));

    *backupName = name;
    return true;
}

bool APOManager::writeConfigAtomically(const QByteArray& bytes)
{
    QSaveFile file(configFilePath());
    if (!file.open(QIODevice::WriteOnly))
        return fail(QStringLiteral("Could not open %1 for writing").arg(configFilePath()));
    if (file.write(bytes) != bytes.size() || !file.commit())
        return fail(QStringLiteral("Could not write %1").arg(configFilePath()));
    return true;
}

bool APOManager::applyCurve(const EqCurve& curve, const QString& label)
{
    return applyConfigText(curve.toConfigText(), label);
}

bool APOManager::applyConfigText(const QString& text, const QString& label)
{
    if (m_status == Status::NotInstalled)
        return fail(QStringLiteral("EqualizerAPO is not installed"));

    // Safety lifecycle: never touch config.txt before the backup succeeded.
    QString backupName;
    if (!backupCurrentConfig(&backupName))
        return false;

    QString content = QStringLiteral("# Written by EQO-Fitter on %1 (%2)\n")
                          .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")),
                               label)
        + text;
    if (!content.endsWith(QLatin1Char('\n')))
        content += QLatin1Char('\n');

    if (!writeConfigAtomically(content.toUtf8()))
        return false;

    appendHistory({QDateTime::currentDateTime(), backupName, label});
    detect(); // ConfigMissing -> Installed after the first write
    emit configApplied(label);
    return true;
}

// --- History / rollback -------------------------------------------------------

QVector<HistoryEntry> APOManager::history() const
{
    QFile file(historyFilePath());
    if (!file.open(QIODevice::ReadOnly))
        return {};

    QVector<HistoryEntry> entries;
    const QJsonArray array = QJsonDocument::fromJson(file.readAll()).array();
    entries.reserve(array.size());
    for (const QJsonValue& value : array) {
        const QJsonObject obj = value.toObject();
        entries.append({
            QDateTime::fromString(obj.value(QStringLiteral("timestamp")).toString(), Qt::ISODateWithMs),
            obj.value(QStringLiteral("backup")).toString(),
            obj.value(QStringLiteral("label")).toString(),
        });
    }
    return entries;
}

int APOManager::historyCount() const
{
    return static_cast<int>(history().size());
}

bool APOManager::appendHistory(const HistoryEntry& entry)
{
    if (!QDir().mkpath(m_appDataDir))
        return fail(QStringLiteral("Could not create %1").arg(m_appDataDir));

    QJsonArray array;
    {
        QFile file(historyFilePath());
        if (file.open(QIODevice::ReadOnly))
            array = QJsonDocument::fromJson(file.readAll()).array();
    }
    array.append(QJsonObject{
        {QStringLiteral("timestamp"), entry.timestamp.toString(Qt::ISODateWithMs)},
        {QStringLiteral("backup"), entry.backupFileName},
        {QStringLiteral("label"), entry.label},
    });

    QSaveFile file(historyFilePath());
    if (!file.open(QIODevice::WriteOnly))
        return fail(QStringLiteral("Could not write %1").arg(historyFilePath()));
    file.write(QJsonDocument(array).toJson(QJsonDocument::Indented));
    return file.commit();
}

bool APOManager::rollback(int index)
{
    const QVector<HistoryEntry> entries = history();
    if (index < 0 || index >= entries.size())
        return fail(QStringLiteral("Invalid history index %1").arg(index));

    const HistoryEntry& entry = entries[index];
    if (entry.backupFileName.isEmpty())
        return fail(QStringLiteral("No config existed before '%1' - nothing to restore").arg(entry.label));

    QFile backupFile(backupsDir() + QLatin1Char('/') + entry.backupFileName);
    if (!backupFile.open(QIODevice::ReadOnly))
        return fail(QStringLiteral("Backup file %1 is missing").arg(entry.backupFileName));
    const QByteArray snapshot = backupFile.readAll();

    // The current state is itself preserved before being replaced.
    QString backupName;
    if (!backupCurrentConfig(&backupName))
        return false;
    if (!writeConfigAtomically(snapshot))
        return false;

    const QString label = QStringLiteral("Rollback to state before '%1'").arg(entry.label);
    appendHistory({QDateTime::currentDateTime(), backupName, label});
    detect();
    emit configApplied(label);
    return true;
}

} // namespace eqo::core
