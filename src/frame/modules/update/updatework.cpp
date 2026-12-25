/*
 * Copyright (C) 2011 ~ 2018 Deepin Technology Co., Ltd.
 *
 * Author:     sbw <sbw@sbw.so>
 *             kirigaya <kirigaya@mkacg.com>
 *             Hualet <mr.asianwang@gmail.com>
 *
 * Maintainer: sbw <sbw@sbw.so>
 *             kirigaya <kirigaya@mkacg.com>
 *             Hualet <mr.asianwang@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "updatework.h"

#include <QtConcurrent>
#include <QFuture>
#include <QFutureWatcher>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QDir>
#include <QFile>
#include <QLocale>
#include <QTextStream>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QGuiApplication>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>

#ifdef DCC_UPDATE_USE_PACKAGEKIT
#include <PackageKit/Daemon>
#include <PackageKit/Details>
#include <memory>
#endif

#define MIN_NM_ACTIVE 50

namespace dcc{
namespace update{

static int TestMirrorSpeedInternal(const QString &url)
{
    QStringList args;
    args << url << "-s" << "1";

    QProcess process;
    process.start("netselect", args);
    process.waitForFinished();

    const QString output = process.readAllStandardOutput().trimmed();
    const QStringList result = output.split(' ');

    qDebug() << "speed of url" << url << "is" << result.first();

    if (!result.first().isEmpty()) {
        return result.first().toInt();
    }

    return 10000;
}

static QString RemoveAnsiEscapeCodes(QString text)
{
    const QRegularExpression ansi(QString("%1\\[[0-9;]*[A-Za-z]").arg(QChar(27)));
    text.remove(ansi);
    return text;
}

static QString FormatWorkerFailureLog(const QString &stdoutText, const QString &stderrText)
{
    QString log = stderrText;
    const QString marker = QStringLiteral("gxde-update-worker: full log");
    const int markerIndex = log.indexOf(marker);

    if (markerIndex >= 0) {
        const int lineEnd = log.indexOf('\n', markerIndex);
        log = lineEnd >= 0 ? log.mid(lineEnd + 1) : log.mid(markerIndex + marker.length());
    } else {
        log = stdoutText;
        if (!stderrText.trimmed().isEmpty()) {
            if (!log.endsWith('\n') && !log.isEmpty()) {
                log += '\n';
            }
            log += stderrText;
        }
    }

    log = RemoveAnsiEscapeCodes(log);
    log.replace("\r\n", "\n");
    log.replace('\r', '\n');

    QStringList lines;
    for (QString line : log.split('\n')) {
        if (line.startsWith("  ")) {
            line = line.mid(2);
        }

        lines << line;
    }

    while (!lines.isEmpty() && lines.first().trimmed().isEmpty()) {
        lines.removeFirst();
    }

    while (!lines.isEmpty() && lines.last().trimmed().isEmpty()) {
        lines.removeLast();
    }

    return lines.join('\n');
}

static QStringList DesktopNameLanguageKeys()
{
    QString language = QString::fromLocal8Bit(qgetenv("LANGUAGE")).split(':').value(0);
    if (language.isEmpty()) {
        language = QLocale::system().name();
    }

    language.replace('-', '_');
    const int encodingIndex = language.indexOf('.');
    if (encodingIndex >= 0) {
        language = language.left(encodingIndex);
    }

    QStringList keys;
    if (!language.isEmpty()) {
        keys << QStringLiteral("Name[%1]").arg(language);
        const QString shortLanguage = language.section('_', 0, 0);
        if (!shortLanguage.isEmpty() && shortLanguage != language) {
            keys << QStringLiteral("Name[%1]").arg(shortLanguage);
        }
    }

    return keys;
}

static QString DesktopNameFromFile(const QString &path, const QStringList &languageKeys, QString *genericName)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }

    bool inDesktopEntry = false;
    QTextStream stream(&file);
    while (!stream.atEnd()) {
        const QString line = stream.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#')) {
            continue;
        }

        if (line.startsWith('[') && line.endsWith(']')) {
            inDesktopEntry = line == QStringLiteral("[Desktop Entry]");
            continue;
        }

        if (!inDesktopEntry) {
            continue;
        }

        const int equalsIndex = line.indexOf('=');
        if (equalsIndex <= 0) {
            continue;
        }

        const QString key = line.left(equalsIndex);
        const QString value = line.mid(equalsIndex + 1).trimmed();
        if (value.isEmpty()) {
            continue;
        }

        if (languageKeys.contains(key)) {
            return value;
        }

        if (key == QStringLiteral("Name") && genericName && genericName->isEmpty()) {
            *genericName = value;
        }
    }

    return QString();
}

UpdateWorker::UpdateWorker(UpdateModel* model, QObject *parent)
    : QObject(parent)
    , m_model(model)
    , m_downloadJob(nullptr)
    , m_checkUpdateJob(nullptr)
    , m_distUpgradeJob(nullptr)
    , m_otherUpdateJob(nullptr)
    , m_lastoresessionHelper(new LastoressionHelper("com.deepin.LastoreSessionHelper", "/com/deepin/LastoreSessionHelper", QDBusConnection::sessionBus(), this))
    , m_updateInter(new UpdateInter("com.deepin.lastore", "/com/deepin/lastore", QDBusConnection::systemBus(), this))
    , m_managerInter(new ManagerInter("com.deepin.lastore", "/com/deepin/lastore", QDBusConnection::systemBus(), this))
    , m_powerInter(new PowerInter("com.deepin.daemon.Power", "/com/deepin/daemon/Power", QDBusConnection::sessionBus(), this))
    , m_networkInter(new Network("com.deepin.daemon.Network", "/com/deepin/daemon/Network", QDBusConnection::sessionBus(), this))
    , m_smartMirrorInter(new SmartMirrorInter("com.deepin.lastore.Smartmirror", "/com/deepin/lastore/Smartmirror", QDBusConnection::systemBus(), this))
    , m_onBattery(true)
    , m_batteryPercentage(0)
    , m_baseProgress(0)
    , m_aptssProcess(nullptr)
    , m_useApt(systemUsesApt())
#ifdef DCC_UPDATE_USE_PACKAGEKIT
    , m_pkError(PackageKit::Transaction::ErrorUnknown)
#endif
{
    m_managerInter->setSync(false);
    m_updateInter->setSync(false);
    m_powerInter->setSync(false);
    m_lastoresessionHelper->setSync(false);
    m_smartMirrorInter->setSync(true, false);

    connect(m_managerInter, &ManagerInter::JobListChanged, this, &UpdateWorker::onJobListChanged);
    connect(m_managerInter, &ManagerInter::AutoCleanChanged, m_model, &UpdateModel::setAutoCleanCache);

    connect(m_updateInter, &__Updater::AutoDownloadUpdatesChanged, m_model, &UpdateModel::setAutoDownloadUpdates);
    connect(m_updateInter, &__Updater::MirrorSourceChanged, m_model, &UpdateModel::setDefaultMirror);
    connect(m_updateInter, &UpdateInter::AutoCheckUpdatesChanged, m_model, &UpdateModel::setAutoCheckUpdates);

    connect(m_powerInter, &__Power::OnBatteryChanged, this, &UpdateWorker::setOnBattery);
    connect(m_powerInter, &__Power::BatteryPercentageChanged, this, &UpdateWorker::setBatteryPercentage);
    connect(m_smartMirrorInter, &SmartMirrorInter::EnableChanged, m_model, &UpdateModel::setSmartMirrorSwitch);
    connect(m_smartMirrorInter, &SmartMirrorInter::serviceValidChanged, this, &UpdateWorker::onSmartMirrorServiceIsValid);
    /*connect(m_smartMirrorInter, &SmartMirrorInter::serviceStartFinished, this, [=] {
        QTimer::singleShot(100, this, [=] {
            m_model->setSmartMirrorSwitch(m_smartMirrorInter->enable());
        });
    }, Qt::UniqueConnection);*/

#ifndef DISABLE_SYS_UPDATE_SOURCE_CHECK
    connect(m_lastoresessionHelper, &LastoressionHelper::SourceCheckEnabledChanged, m_model, &UpdateModel::setSourceCheck);
#endif
    setOnBattery(m_powerInter->onBattery());
    setBatteryPercentage(m_powerInter->batteryPercentage());
    onJobListChanged(m_managerInter->jobList());
}

void UpdateWorker::activate()
{
#ifndef DISABLE_SYS_UPDATE_MIRRORS
    refreshMirrors();
#endif

    m_model->setAutoCleanCache(m_managerInter->autoClean());
    m_model->setAutoDownloadUpdates(m_updateInter->autoDownloadUpdates());
    m_model->setAutoCheckUpdates(m_updateInter->autoCheckUpdates());
#ifndef DISABLE_SYS_UPDATE_SOURCE_CHECK
    m_model->setSourceCheck(m_lastoresessionHelper->sourceCheckEnabled());
#endif
    onSmartMirrorServiceIsValid(m_smartMirrorInter->isValid());
}

void UpdateWorker::deactivate()
{

}

void UpdateWorker::checkForUpdates()
{
    if (m_aptssProcess) {
        return;
    }
#ifdef DCC_UPDATE_USE_PACKAGEKIT
    if (m_pkTransaction) {
        return;
    }
#endif

    m_model->setStatus(UpdatesStatus::Checking);
    m_model->setFailureMessage(QString());
    m_model->setUpdateProgress(0);

#ifdef DCC_UPDATE_USE_PACKAGEKIT
    if (!m_useApt) {
        PackageKit::Transaction *transaction = PackageKit::Daemon::refreshCache(false);
        connect(transaction, &PackageKit::Transaction::percentageChanged, this, [this, transaction] {
            // 101 表示进度未知
            if (transaction->percentage() <= 100) {
                m_model->setUpdateProgress(transaction->percentage() / 100.0 * 0.5);
            }
        });
        runPackageKitTransaction(transaction, [this] {
            runPackageKitGetUpdates();
        });
        return;
    }
#endif

    if (!m_useApt) {
        qWarning() << "No apt and dpkg, and this build has no PackageKit: can not check for updates";
        m_model->setFailureMessage(tr("No supported package manager was found"));
        m_model->setStatus(UpdatesStatus::UpdateFailed);
        return;
    }

    m_aptssProcess = new QProcess(this);
    connect(m_aptssProcess, static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished), this, [this](int exitCode, QProcess::ExitStatus exitStatus) {
        const QByteArray errorOutput = m_aptssProcess->readAllStandardError();
        if (exitStatus != QProcess::NormalExit || exitCode != 0) {
            qWarning() << "aptss update failed:" << errorOutput;
            m_model->setFailureMessage(FormatWorkerFailureLog(QString(), QString::fromLocal8Bit(errorOutput)));
            m_model->setStatus(UpdatesStatus::UpdateFailed);
            clearAptssProcess();
            return;
        }

        m_model->setUpdateProgress(0.5);
        clearAptssProcess();
        runAptssCheckList();
    });
    m_aptssProcess->start(updateWorkerPath(), QStringList() << "update");
    return;

    if (checkDbusIsValid()) {
        return;
    }

    QDBusPendingCall call = m_managerInter->UpdateSource();
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, [this, call] {
        if (!call.isError()) {
            QDBusReply<QDBusObjectPath> reply = call.reply();
            const QString jobPath = reply.value().path();
            setCheckUpdatesJob(jobPath);
        } else {
            m_model->setStatus(UpdatesStatus::UpdateFailed);
            if (!m_checkUpdateJob.isNull()) {
                m_managerInter->CleanJob(m_checkUpdateJob->id());
            }
            qWarning() << "check for updates error: " << call.error().message();
        }
    });
}

void UpdateWorker::distUpgradeDownloadUpdates()
{
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(m_managerInter->PrepareDistUpgrade(), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, [this, watcher] {
        if (!watcher->isError()) {
            QDBusReply<QDBusObjectPath> reply = watcher->reply();
            setDownloadJob(reply.value().path());
        } else {
            m_model->setStatus(UpdatesStatus::UpdateFailed);
            if (!m_distUpgradeJob.isNull()) {
                m_managerInter->CleanJob(m_distUpgradeJob->id());
            }
            qWarning() << "download updates error: " << watcher->error().message();
        }
    });
}

void UpdateWorker::distUpgradeInstallUpdates()
{
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(m_managerInter->DistUpgrade(), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, [this, watcher] {
        if (!watcher->isError()) {
            QDBusReply<QDBusObjectPath> reply = watcher->reply();
            setDistUpgradeJob(reply.value().path());
        } else {
            m_model->setStatus(UpdatesStatus::UpdateFailed);
            if (!m_distUpgradeJob.isNull()) {
                m_managerInter->CleanJob(m_distUpgradeJob->id());
            }
            qWarning() << "install updates error: " << watcher->error().message();
        }
    });
}

void UpdateWorker::setAppUpdateInfo(const AppUpdateInfoList &list)
{
    m_updateInter->setSync(true);
    m_managerInter->setSync(true);

    m_updatableApps = m_updateInter->updatableApps();
    m_updatablePackages = m_updateInter->updatablePackages();

    m_updateInter->setSync(false);
    m_managerInter->setSync(false);

    AppUpdateInfoList value = list;
    AppUpdateInfoList infos;

    int pkgCount = m_updatablePackages.count();
    int appCount = value.count();

    if (!pkgCount && !appCount) {
        QFile file("/tmp/.dcc-update-successd");
        if (file.exists()) {
            m_model->setStatus(UpdatesStatus::NeedRestart);
            return;
        }
    }

    for (AppUpdateInfo &val : value) {
        const QString currentVer = val.m_currentVersion;
        const QString lastVer = val.m_avilableVersion;
        AppUpdateInfo info = getInfo(val, currentVer, lastVer);

        infos << info;
    }

    qDebug() << pkgCount << appCount;
    if (pkgCount > appCount) {
        // If there's no actual package dde update, but there're system patches available,
        // then fake one dde update item.

        auto it = std::find_if(infos.constBegin(), infos.constEnd(), [=] (const AppUpdateInfo &info) {
            return info.m_packageId == "dde";
        });

        AppUpdateInfo dde;
        if (it == infos.constEnd()) {
            dde = getDDEInfo();
        }
        else {
            dde = *it;
            infos.removeAt(it - infos.constBegin());
        }

        AppUpdateInfo ddeUpdateInfo = getInfo(dde, dde.m_currentVersion, dde.m_avilableVersion);
        if(ddeUpdateInfo.m_changelog.isEmpty()) {
            ddeUpdateInfo.m_avilableVersion = tr("Patches");
            ddeUpdateInfo.m_changelog = tr("System patches");
        }
        infos.prepend(ddeUpdateInfo);
    }

    DownloadInfo *result = calculateDownloadInfo(infos);
    m_model->setDownloadInfo(result);

    qDebug() << "updatable packages:" <<  m_updatablePackages << result->appInfos();
    qDebug() << "total download size:" << formatCap(result->downloadSize());

    if (result->appInfos().length() == 0) {
        m_model->setStatus(UpdatesStatus::Updated);
    } else {
        if (result->downloadSize()) {
            m_model->setStatus(UpdatesStatus::UpdatesAvailable);
        } else {
            m_model->setStatus(UpdatesStatus::Downloaded);
        }
    }
}

bool UpdateWorker::checkDbusIsValid()
{
    // If DBUS is valid, the check will bee blocked
    if (!m_checkUpdateJob.isNull()) {
        if (m_checkUpdateJob->isValid()) {
            return true;
        } else {
            m_checkUpdateJob->deleteLater();
        }
    }

    if (!m_downloadJob.isNull()) {
        if (m_downloadJob->isValid()) {
            return true;
        } else {
            m_downloadJob->deleteLater();
        }
    }

    if (!m_distUpgradeJob.isNull()) {
        if (m_distUpgradeJob->isValid()) {
            return true;
        } else {
            m_distUpgradeJob->deleteLater();
        }
    }

    if (!m_otherUpdateJob.isNull()) {
        if (m_otherUpdateJob->isValid()) {
            return true;
        } else {
            m_otherUpdateJob->deleteLater();
        }
    }

    return false;
}

void UpdateWorker::onSmartMirrorServiceIsValid(bool isvalid)
{
    if (isvalid) {
        m_model->setSmartMirrorSwitch(m_smartMirrorInter->enable());
    }
    else {
        m_smartMirrorInter->startServiceProcess();
    }
}

void UpdateWorker::pauseDownload()
{
    if (!m_downloadJob.isNull()) {
        m_managerInter->PauseJob(m_downloadJob->id());
        m_model->setStatus(UpdatesStatus::DownloadPaused);
    }
}

void UpdateWorker::resumeDownload()
{
    if (!m_downloadJob.isNull()) {
        m_managerInter->StartJob(m_downloadJob->id());
        m_model->setStatus(UpdatesStatus::Downloading);
    }
}

void UpdateWorker::distUpgrade()
{
    distUpgradePackages(upgradablePackages());
}

void UpdateWorker::distUpgradePackages(const QStringList &packages)
{
    if (m_aptssProcess || packages.isEmpty()) {
        return;
    }
#ifdef DCC_UPDATE_USE_PACKAGEKIT
    if (m_pkTransaction) {
        return;
    }
#endif

    const bool restartRequired = packageUpdatesNeedRestart(packages);

    m_model->setStatus(UpdatesStatus::Installing);
    m_model->setRestartRequired(restartRequired);
    m_model->setFailureMessage(QString());
    m_model->setUpgradeProgress(0);
    m_model->setUpgradeMessage(tr("Downloading updates..."));
    m_aptssStdout.clear();
    m_aptssStderr.clear();
    m_aptssStdoutBuffer.clear();

#ifdef DCC_UPDATE_USE_PACKAGEKIT
    if (!m_useApt) {
        PackageKit::Transaction *transaction = PackageKit::Daemon::updatePackages(m_pkPackageIds);
        connect(transaction, &PackageKit::Transaction::percentageChanged, this, [this, transaction] {
            if (transaction->percentage() <= 100) {
                m_model->setUpgradeProgress(transaction->percentage() / 100.0);
            }
        });

        const auto updateMessage = [this, transaction] {
            switch (transaction->status()) {
            case PackageKit::Transaction::StatusDownload: {
                const uint speed = transaction->speed();
                m_model->setUpgradeMessage(speed ? tr("Downloading updates... %1").arg(formatCap(speed / 8) + "/s") : tr("Downloading updates..."));
                break;
            }
            case PackageKit::Transaction::StatusInstall:
            case PackageKit::Transaction::StatusUpdate:
            case PackageKit::Transaction::StatusCommit:
                m_model->setUpgradeMessage(tr("Installing updates from cache..."));
                break;
            default:
                break;
            }
        };
        connect(transaction, &PackageKit::Transaction::statusChanged, this, updateMessage);
        connect(transaction, &PackageKit::Transaction::speedChanged, this, updateMessage);

        connect(transaction, &PackageKit::Transaction::requireRestart, this, [this](PackageKit::Transaction::Restart type, const QString &) {
            if (type >= PackageKit::Transaction::RestartSession) {
                m_model->setRestartRequired(true);
            }
        });

        runPackageKitTransaction(transaction, [this] {
            m_model->setUpgradeProgress(1);
            m_model->setUpgradeMessage(QString());
            m_model->setFailureMessage(QString());
            m_model->setStatus(UpdatesStatus::UpdateSucceeded);

            showRestartReminderIfNeeded(m_model->restartRequired());
        });
        return;
    }
#endif

    if (!m_useApt) {
        qWarning() << "No apt and dpkg, and this build has no PackageKit: can not install updates";
        m_model->setFailureMessage(tr("No supported package manager was found"));
        m_model->setStatus(UpdatesStatus::UpdateFailed);
        return;
    }

    m_aptssProcess = new QProcess(this);
    connect(m_aptssProcess, &QProcess::readyReadStandardOutput, this, [this] {
        const QString output = QString::fromLocal8Bit(m_aptssProcess->readAllStandardOutput());
        m_aptssStdout += output;
        m_aptssStdoutBuffer += output;
        drainAptssUpgradeOutput();
    });
    connect(m_aptssProcess, &QProcess::readyReadStandardError, this, [this] {
        m_aptssStderr += QString::fromLocal8Bit(m_aptssProcess->readAllStandardError());
    });
    connect(m_aptssProcess, static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished), this, [this](int exitCode, QProcess::ExitStatus exitStatus) {
        const QString tail = QString::fromLocal8Bit(m_aptssProcess->readAllStandardOutput());
        m_aptssStdout += tail;
        m_aptssStdoutBuffer += tail;
        drainAptssUpgradeOutput();
        if (!m_aptssStdoutBuffer.isEmpty()) {
            processAptssUpgradeOutput(m_aptssStdoutBuffer);
            m_aptssStdoutBuffer.clear();
        }
        m_aptssStderr += QString::fromLocal8Bit(m_aptssProcess->readAllStandardError());

        if (exitStatus == QProcess::NormalExit && exitCode == 0) {
            m_model->setUpgradeProgress(1);
            m_model->setUpgradeMessage(QString());
            m_model->setFailureMessage(QString());
            m_model->setStatus(UpdatesStatus::UpdateSucceeded);

            showRestartReminderIfNeeded(m_model->restartRequired());
        } else {
            qWarning() << "aptss upgrade failed"
                       << "exitCode:" << exitCode
                       << "exitStatus:" << exitStatus
                       << "stdout:" << m_aptssStdout
                       << "stderr:" << m_aptssStderr;
            m_model->setUpgradeMessage(QString());
            m_model->setFailureMessage(FormatWorkerFailureLog(m_aptssStdout, m_aptssStderr));
            m_model->setStatus(UpdatesStatus::UpdateFailed);
        }

        clearAptssProcess();
    });

    QStringList args;
    args << "upgrade" << packages;
    qDebug() << "starting aptss upgrade worker:" << updateWorkerPath() << args;
    m_aptssProcess->start(updateWorkerPath(), args);
    return;

    m_baseProgress = 0;
    distUpgradeInstallUpdates();
}

void UpdateWorker::downloadAndDistUpgrade()
{
    distUpgradePackages(upgradablePackages());
    return;

    m_baseProgress = 0.5;
    distUpgradeDownloadUpdates();
}

bool UpdateWorker::systemUsesApt()
{
    return !QStandardPaths::findExecutable(QStringLiteral("apt-get")).isEmpty()
        && !QStandardPaths::findExecutable(QStringLiteral("dpkg")).isEmpty();
}

QString UpdateWorker::updateWorkerPath() const
{
    const QString installedPath = QStringLiteral("/usr/lib/gxde-control-center/gxde-update-worker.sh");
    if (QFile::exists(installedPath)) {
        return installedPath;
    }

    const QString legacyInstalledPath = QStringLiteral("/usr/share/gxde-control-center/gxde-update-worker.sh");
    if (QFile::exists(legacyInstalledPath)) {
        return legacyInstalledPath;
    }

    const QString sourcePath = QDir::current().filePath("tools/gxde-control-center/gxde-update-worker.sh");
    if (QFile::exists(sourcePath)) {
        return sourcePath;
    }

    return installedPath;
}

QString UpdateWorker::packageDisplayName(const QString &packageName) const
{
    const QList<QStringList> fileListCommands = m_useApt
        ? QList<QStringList> {
            {QStringLiteral("dpkg-query"), QStringLiteral("-L")},
        }
        : QList<QStringList> {
            {QStringLiteral("pacman"), QStringLiteral("-Qlq")},
            {QStringLiteral("rpm"), QStringLiteral("-ql")},
        };

    QString output;
    for (const QStringList &command : fileListCommands) {
        QProcess process;
        process.start(command.first(), QStringList() << command.last() << packageName);
        if (process.waitForFinished(1000) && process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0) {
            output = QString::fromLocal8Bit(process.readAllStandardOutput());
            break;
        }
    }

    const QStringList languageKeys = DesktopNameLanguageKeys();
    QString fallbackName;
    for (const QString &path : output.split('\n', Qt::SkipEmptyParts)) {
        const QString desktopPath = path.trimmed();
        if (!desktopPath.startsWith(QStringLiteral("/usr/share/applications/")) || !desktopPath.endsWith(QStringLiteral(".desktop"))) {
            continue;
        }

        const QString localizedName = DesktopNameFromFile(desktopPath, languageKeys, &fallbackName);
        if (!localizedName.isEmpty()) {
            return localizedName;
        }
    }

    if (!fallbackName.isEmpty()) {
        return fallbackName;
    }

    return packageName;
}

void UpdateWorker::runAptssCheckList()
{
    m_aptssProcess = new QProcess(this);
    connect(m_aptssProcess, static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished), this, [this](int exitCode, QProcess::ExitStatus exitStatus) {
        if (exitStatus != QProcess::NormalExit || exitCode != 0) {
            const QString errorOutput = QString::fromLocal8Bit(m_aptssProcess->readAllStandardError());
            qWarning() << "aptss list --upgradable failed:" << errorOutput;
            m_model->setFailureMessage(FormatWorkerFailureLog(QString(), errorOutput));
            m_model->setStatus(UpdatesStatus::UpdateFailed);
            clearAptssProcess();
            return;
        }

        QList<AppUpdateInfo> infos;
        m_updatablePackages.clear();

        const QString output = QString::fromLocal8Bit(m_aptssProcess->readAllStandardOutput());
        for (const QString &line : output.split('\n', Qt::SkipEmptyParts)) {
            const QStringList fields = line.split('\t');
            if (fields.count() < 3) {
                continue;
            }

            AppUpdateInfo info;
            info.m_packageId = fields.at(0);
            info.m_name = packageDisplayName(info.m_packageId);
            info.m_avilableVersion = fields.at(1);
            info.m_currentVersion = fields.at(2);
            info.m_changelog = tr("System package update");

            infos << info;
            m_updatablePackages << info.m_packageId;
        }

        if (infos.isEmpty()) {
            clearAptssProcess();
            m_model->setUpdateProgress(1);
            m_model->setDownloadInfo(new DownloadInfo(0, infos));
            m_model->setStatus(UpdatesStatus::Updated);
            return;
        }

        const QStringList packages = upgradablePackages();
        clearAptssProcess();
        runAptssDownloadSize(infos, packages);
    });
    m_aptssProcess->start(updateWorkerPath(), QStringList() << "upgradable-list");
}

void UpdateWorker::runAptssDownloadSize(const QList<AppUpdateInfo> &infos, const QStringList &packages)
{
    if (m_aptssProcess) {
        return;
    }

    m_aptssProcess = new QProcess(this);
    connect(m_aptssProcess, static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished), this, [this, infos](int exitCode, QProcess::ExitStatus exitStatus) {
        qlonglong downloadSize = 0;

        if (exitStatus == QProcess::NormalExit && exitCode == 0) {
            const QString output = QString::fromLocal8Bit(m_aptssProcess->readAllStandardOutput()).trimmed();
            const QStringList lines = output.split('\n', Qt::SkipEmptyParts);
            for (int i = lines.count() - 1; i >= 0; --i) {
                bool ok = false;
                const qlonglong size = lines.at(i).trimmed().toLongLong(&ok);
                if (ok) {
                    downloadSize = size;
                    break;
                }
            }
        } else {
            qWarning() << "aptss download-size failed:" << m_aptssProcess->readAllStandardError();
        }

        clearAptssProcess();
        m_model->setUpdateProgress(1);
        m_model->setDownloadInfo(new DownloadInfo(downloadSize, infos));
        m_model->setStatus(UpdatesStatus::UpdatesAvailable);
    });

    QStringList args;
    args << "download-size" << packages;
    m_aptssProcess->start(updateWorkerPath(), args);
}

QStringList UpdateWorker::upgradablePackages() const
{
    QStringList packages;
    for (const QString &package : m_updatablePackages) {
        packages << package;
    }

    return packages;
}

bool UpdateWorker::packageUpdatesNeedRestart(const QStringList &packages) const
{
    for (const QString &package : packages) {
        const QString name = package.toLower();
        if (name.contains("dde") || name.contains("deepin") || name.contains("gxde")) {
            return true;
        }
    }

    return false;
}

void UpdateWorker::showRestartReminderIfNeeded(bool restartRequired)
{
    Q_UNUSED(restartRequired)
    return; // temporarily disabled

    if (!restartRequired) {
        return;
    }

    QProcess::startDetached("/usr/lib/gxde-control-center/reboot-reminder-dialog");

    QFile file("/tmp/.dcc-update-successd");
    if (!file.exists()) {
        file.open(QIODevice::WriteOnly);
        file.close();
    }
}

void UpdateWorker::clearAptssProcess()
{
    if (!m_aptssProcess) {
        return;
    }

    m_aptssStdoutBuffer.clear();
    m_aptssProcess->deleteLater();
    m_aptssProcess = nullptr;
}

void UpdateWorker::drainAptssUpgradeOutput()
{
    int newline = -1;
    while ((newline = m_aptssStdoutBuffer.indexOf('\n')) >= 0) {
        const QString line = m_aptssStdoutBuffer.left(newline);
        m_aptssStdoutBuffer.remove(0, newline + 1);
        processAptssUpgradeOutput(line);
    }
}

void UpdateWorker::processAptssUpgradeOutput(const QString &line)
{
    const QString text = line.trimmed();
    if (text.isEmpty()) {
        return;
    }

    // A newer worker may pass the machine-readable progress through directly.
    const QString progressPrefix = QStringLiteral("#APM_PROGRESS ");
    if (text.startsWith(progressPrefix)) {
        const QJsonDocument document = QJsonDocument::fromJson(text.mid(progressPrefix.length()).toUtf8());
        if (document.isObject()) {
            const QJsonObject object = document.object();
            const int rawPercent = object.value(QStringLiteral("percent")).toInt(-1);
            const QString speed = object.value(QStringLiteral("speed_human")).toString();
            if (rawPercent >= 0) {
                const int percent = qBound(0, rawPercent, 100);
                const QString detail = speed.isEmpty()
                    ? QStringLiteral("%1%").arg(percent)
                    : QStringLiteral("%1% %2").arg(percent).arg(speed);
                m_model->setUpgradeMessage(tr("Downloading updates... %1").arg(detail));
                if (percent / 100.0 > m_model->upgradeProgress()) {
                    m_model->setUpgradeProgress(percent / 100.0);
                }
            }
        }
        return;
    }

    if (text.startsWith('#')) {
        const QString message = text.mid(1).trimmed();
        if (message == QStringLiteral("Updates installed successfully")) {
            m_model->setUpgradeProgress(1);
            m_model->setUpgradeMessage(tr("Updates installed successfully"));
        } else if (message == QStringLiteral("Installing updates from cache...")) {
            m_model->setUpgradeMessage(tr("Installing updates from cache..."));
        } else if (message.startsWith(QStringLiteral("Downloading updates..."))) {
            const QString detail = message.mid(QStringLiteral("Downloading updates...").length()).trimmed();
            m_model->setUpgradeMessage(detail.isEmpty() ? tr("Downloading updates...") : tr("Downloading updates... %1").arg(detail));
        } else {
            m_model->setUpgradeMessage(message);
        }
        return;
    }

    bool ok = false;
    const int progress = text.toInt(&ok);
    if (ok && progress >= 0 && progress <= 100
            && progress / 100.0 > m_model->upgradeProgress()) {
        m_model->setUpgradeProgress(progress / 100.0);
    }
}

#ifdef DCC_UPDATE_USE_PACKAGEKIT
void UpdateWorker::runPackageKitTransaction(PackageKit::Transaction *transaction, const std::function<void()> &onSuccess)
{
    m_pkTransaction = transaction;
    m_pkError = PackageKit::Transaction::ErrorUnknown;
    m_pkErrorDetails.clear();

    connect(transaction, &PackageKit::Transaction::errorCode, this, [this](PackageKit::Transaction::Error error, const QString &details) {
        m_pkError = error;
        if (!m_pkErrorDetails.isEmpty()) {
            m_pkErrorDetails += '\n';
        }
        m_pkErrorDetails += details;
    });

    connect(transaction, &PackageKit::Transaction::finished, this, [this, onSuccess](PackageKit::Transaction::Exit status, uint) {
        m_pkTransaction = nullptr;

        if (status == PackageKit::Transaction::ExitSuccess) {
            onSuccess();
            return;
        }

        qWarning() << "PackageKit transaction failed:" << status << m_pkError << m_pkErrorDetails;
        m_model->setUpgradeMessage(QString());
        m_model->setFailureMessage(m_pkErrorDetails);

        if (m_pkError == PackageKit::Transaction::ErrorNoNetwork) {
            m_model->setStatus(UpdatesStatus::NoNetwork);
        } else if (m_pkError == PackageKit::Transaction::ErrorNoSpaceOnDevice) {
            m_model->setStatus(UpdatesStatus::NoSpace);
        } else {
            m_model->setStatus(UpdatesStatus::UpdateFailed);
        }
    });
}

void UpdateWorker::runPackageKitGetUpdates()
{
    m_model->setUpdateProgress(0.5);
    m_updatablePackages.clear();
    m_pkPackageIds.clear();

    auto infos = std::make_shared<QList<AppUpdateInfo>>();
    PackageKit::Transaction *transaction = PackageKit::Daemon::getUpdates();
    connect(transaction, &PackageKit::Transaction::package, this, [this, infos](PackageKit::Transaction::Info info, const QString &packageId, const QString &summary) {
        if (info == PackageKit::Transaction::InfoBlocked) {
            return;
        }

        // Fedora 的 multilib 包（如 glibc.x86_64 和 glibc.i686）同名不同架构，
        // 必须全部提交更新，否则事务会因版本不一致失败；列表中只显示一次
        m_pkPackageIds << packageId;
        const QString packageName = PackageKit::Transaction::packageName(packageId);
        if (m_updatablePackages.contains(packageName)) {
            return;
        }

        AppUpdateInfo update;
        update.m_packageId = packageName;
        update.m_name = packageDisplayName(update.m_packageId);
        update.m_avilableVersion = PackageKit::Transaction::packageVersion(packageId);
        update.m_changelog = summary.isEmpty() ? tr("System package update") : summary;

        *infos << update;
        m_updatablePackages << update.m_packageId;
    });

    runPackageKitTransaction(transaction, [this, infos] {
        if (infos->isEmpty()) {
            m_model->setUpdateProgress(1);
            m_model->setDownloadInfo(new DownloadInfo(0, *infos));
            m_model->setStatus(UpdatesStatus::Updated);
            return;
        }

        runPackageKitDownloadSize(*infos);
    });
}

void UpdateWorker::runPackageKitDownloadSize(const QList<AppUpdateInfo> &infos)
{
    auto downloadSize = std::make_shared<qlonglong>(0);
    PackageKit::Transaction *transaction = PackageKit::Daemon::getDetails(m_pkPackageIds);
    connect(transaction, &PackageKit::Transaction::details, this, [downloadSize](const PackageKit::Details &details) {
        *downloadSize += details.value(QStringLiteral("download-size")).toLongLong();
    });

    runPackageKitTransaction(transaction, [this, infos, downloadSize] {
        m_model->setUpdateProgress(1);
        m_model->setDownloadInfo(new DownloadInfo(*downloadSize, infos));
        m_model->setStatus(UpdatesStatus::UpdatesAvailable);
    });
}
#endif

void UpdateWorker::setAutoCheckUpdates(const bool autocheckUpdates)
{
    m_updateInter->SetAutoCheckUpdates(autocheckUpdates);

    if (!autocheckUpdates) {
        setAutoDownloadUpdates(false);
    }
}

void UpdateWorker::setAutoDownloadUpdates(const bool &autoDownload)
{
    m_updateInter->SetAutoDownloadUpdates(autoDownload);
}

void UpdateWorker::setMirrorSource(const MirrorInfo &mirror)
{
    m_updateInter->SetMirrorSource(mirror.m_id);
}

#ifndef DISABLE_SYS_UPDATE_SOURCE_CHECK
void UpdateWorker::setSourceCheck(bool enable)
{
    m_lastoresessionHelper->SetSourceCheckEnabled(enable);
}
#endif

void UpdateWorker::testMirrorSpeed()
{
    QList<MirrorInfo> mirrors = m_model->mirrorInfos();

    QStringList urlList;
    for (MirrorInfo &info : mirrors) {
        urlList << info.m_url;
    }

    // reset the data;
    m_model->setMirrorSpeedInfo(QMap<QString,int>());

    QFutureWatcher<int> *watcher = new QFutureWatcher<int>(this);
    connect(watcher, &QFutureWatcher<int>::resultReadyAt, [this, urlList, watcher, mirrors] (int index) {
        QMap<QString, int> speedInfo = m_model->mirrorSpeedInfo();

        int result = watcher->resultAt(index);
        QString mirrorId = mirrors.at(index).m_id;
        speedInfo[mirrorId] = result;

        m_model->setMirrorSpeedInfo(speedInfo);
    });

    QFuture<int> future = QtConcurrent::mapped(urlList, TestMirrorSpeedInternal);
    watcher->setFuture(future);
}

void UpdateWorker::checkNetselect()
{
    QProcess *process = new QProcess;

    const bool isNetselectExist = process->execute("netselect", QStringList() << "127.0.0.1") == 0;

    m_model->setNetselectExist(isNetselectExist);

    process->deleteLater();
}

void UpdateWorker::setSmartMirror(bool enable)
{
    m_smartMirrorInter->SetEnable(enable);

    QTimer::singleShot(100, this, [=] {
        Q_EMIT m_smartMirrorInter->serviceValidChanged(m_smartMirrorInter->isValid());
    });
}

#ifndef DISABLE_SYS_UPDATE_MIRRORS
void UpdateWorker::refreshMirrors()
{
    QDBusPendingCall call = m_updateInter->ListMirrorSources(QLocale::system().name());
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, [this, call] {
        if (!call.isError()) {
            QDBusReply<MirrorInfoList> reply = call.reply();
            MirrorInfoList list  = reply.value();
            m_model->setMirrorInfos(list);
        } else {
            qWarning() << "list mirror sources error: " << call.error().message();
        }
    });

    m_model->setDefaultMirror(m_updateInter->mirrorSource());
}
#endif

void UpdateWorker::setCheckUpdatesJob(const QString &jobPath)
{
    if (!m_checkUpdateJob.isNull())
        return;

    m_model->setStatus(UpdatesStatus::Checking);

    m_checkUpdateJob = new JobInter("com.deepin.lastore", jobPath, QDBusConnection::systemBus(), this);
    connect(m_checkUpdateJob, &__Job::StatusChanged, [this] (const QString & status) {
        if (status == "failed") {
            qWarning() << "check for updates job failed";
            m_managerInter->CleanJob(m_checkUpdateJob->id());

            checkDiskSpace(m_checkUpdateJob);

            m_checkUpdateJob->deleteLater();
        } else if (status == "success" || status == "succeed"){
            m_checkUpdateJob->deleteLater();

            QDBusPendingCallWatcher *w = new QDBusPendingCallWatcher(m_updateInter->ApplicationUpdateInfos(QLocale::system().name()), this);
            connect(w, &QDBusPendingCallWatcher::finished, this, &UpdateWorker::onAppUpdateInfoFinished);
        }
    });

    connect(m_checkUpdateJob, &__Job::ProgressChanged, m_model, &UpdateModel::setUpdateProgress);

    m_checkUpdateJob->ProgressChanged(m_checkUpdateJob->progress());
    m_checkUpdateJob->StatusChanged(m_checkUpdateJob->status());
}

void UpdateWorker::setDownloadJob(const QString &jobPath)
{
    if (!m_downloadJob.isNull())
        return;

    setAppUpdateInfo(m_updateInter->ApplicationUpdateInfos(QLocale::system().name()));

    m_downloadJob = new JobInter("com.deepin.lastore",
                                 jobPath,
                                 QDBusConnection::systemBus(), this);

    connect(m_downloadJob, &__Job::ProgressChanged, [this] (double value){
        DownloadInfo *info = m_model->downloadInfo();
        info->setDownloadProgress(value);
        m_model->setUpgradeProgress(value);
    });

    connect(m_downloadJob, &__Job::StatusChanged, this, &UpdateWorker::onDownloadStatusChanged);

    m_downloadJob->StatusChanged(m_downloadJob->status());
    m_downloadJob->ProgressChanged(m_downloadJob->progress());
}

void UpdateWorker::setDistUpgradeJob(const QString &jobPath)
{
    if (!m_distUpgradeJob.isNull())
        return;

    setAppUpdateInfo(m_updateInter->ApplicationUpdateInfos(QLocale::system().name()));

    m_distUpgradeJob = new JobInter("com.deepin.lastore",
                                 jobPath,
                                 QDBusConnection::systemBus(), this);

    connect(m_distUpgradeJob, &__Job::ProgressChanged, [this] (double value){
        m_model->setUpgradeProgress(m_baseProgress + (1 - m_baseProgress) * value);
    });

    connect(m_distUpgradeJob, &__Job::StatusChanged, this, &UpdateWorker::onUpgradeStatusChanged);

    m_model->setStatus(UpdatesStatus::Installing);

    m_distUpgradeJob->ProgressChanged(m_distUpgradeJob->progress());
    m_distUpgradeJob->StatusChanged(m_distUpgradeJob->status());
}

void UpdateWorker::setAutoCleanCache(const bool autoCleanCache)
{
    m_managerInter->SetAutoClean(autoCleanCache);
}

void UpdateWorker::onJobListChanged(const QList<QDBusObjectPath> & jobs)
{
    for (const auto &job : jobs)
    {
        const QString &path = job.path();
        qDebug() << path;

        JobInter jobInter("com.deepin.lastore", path, QDBusConnection::systemBus());

        if (!jobInter.isValid())
            continue;

        // id maybe scrapped
        const QString &id = jobInter.id();

        if (id == "update_source")
            setCheckUpdatesJob(path);
        else if (id == "prepare_dist_upgrade")
            setDownloadJob(path);
        else if (id == "dist_upgrade")
            setDistUpgradeJob(path);
    }
}

void UpdateWorker::onAppUpdateInfoFinished(QDBusPendingCallWatcher *w)
{
    QDBusPendingReply<AppUpdateInfoList> reply = *w;

    if (reply.isError()) {
        const QJsonObject &obj = QJsonDocument::fromJson(reply.
                                                         error().
                                                         message().
                                                         toUtf8())
                                 .object();

        if (obj["Type"].toString().contains("dependenciesBroken")) {
            m_model->setStatus(UpdatesStatus::DeependenciesBrokenError);
        }
        else {
            m_model->setStatus(UpdatesStatus::UpdateFailed);
        }

        w->deleteLater();
        return;
    }

    setAppUpdateInfo(reply.value());

    w->deleteLater();
}

void UpdateWorker::onDownloadStatusChanged(const QString &status)
{
    qDebug() << "download: <<<" << status;
    if (status == "failed")  {
        m_managerInter->CleanJob(m_downloadJob->id());

        checkDiskSpace(m_downloadJob);

        qWarning() << "download updates job failed";
        m_downloadJob->deleteLater();
    } else if (status == "success" || status == "succeed") {
        m_downloadJob->deleteLater();

        // install the updates immediately.
        if (!m_model->autoDownloadUpdates())
            distUpgradeInstallUpdates();
        else {
            // lastore not have download dbus
            QTimer::singleShot(0, this, [=] {
                if (m_model->downloadInfo()->downloadSize()) {
                    checkForUpdates();
                }
                else {
                    m_model->setStatus(UpdatesStatus::Downloaded);
                }
            });
        }
    } else if (status == "paused") {
        m_model->setStatus(UpdatesStatus::DownloadPaused);
    } else if (status == "running") {
        m_model->setStatus(UpdatesStatus::Downloading);
    }
}

void UpdateWorker::onUpgradeStatusChanged(const QString &status)
{
    qDebug() << "upgrade: <<<" << status;
    if (status == "failed")  {
        // cleanup failed job
        m_managerInter->CleanJob(m_distUpgradeJob->id());

        checkDiskSpace(m_distUpgradeJob);

        qWarning() << "install updates job failed";
        m_distUpgradeJob->deleteLater();
    } else if (status == "success" || status == "succeed") {
        m_distUpgradeJob->deleteLater();

        m_model->setStatus(UpdatesStatus::UpdateSucceeded);
        showRestartReminderIfNeeded(m_model->restartRequired());
    }
}

void UpdateWorker::checkDiskSpace(JobInter *job)
{
    if (job->description().contains("You don't have enough free space") ||
            !m_lastoresessionHelper->IsDiskSpaceSufficient()) {
        m_model->setStatus(UpdatesStatus::NoSpace);
    } else {
        m_model->setStatus(UpdatesStatus::UpdateFailed);
    }
}

DownloadInfo *UpdateWorker::calculateDownloadInfo(const AppUpdateInfoList &list)
{
    const qlonglong size = m_managerInter->PackagesDownloadSize(m_updatablePackages);

    DownloadInfo *ret = new DownloadInfo(size, list);
    return ret;
}

AppUpdateInfo UpdateWorker::getInfo(const AppUpdateInfo &packageInfo, const QString &currentVersion, const QString &lastVersion) const
{
    auto fetchVersionedChangelog = [](QJsonObject changelog, QString & destVersion) {

        for (QString version : changelog.keys()) {
            if (version == destVersion) {
                return changelog.value(version).toString();
            }
        }

        return QStringLiteral("");
    };

    QString metadataDir = "/lastore/metadata/" + packageInfo.m_packageId;

    AppUpdateInfo info;
    info.m_packageId = packageInfo.m_packageId;
    info.m_name = packageInfo.m_name;
    info.m_currentVersion = currentVersion;
    info.m_avilableVersion = lastVersion;
    info.m_icon = metadataDir + "/meta/icons/" + packageInfo.m_packageId + ".svg";

    QFile manifest(metadataDir + "/meta/manifest.json");
    if (manifest.open(QFile::ReadOnly)) {
        QByteArray data = manifest.readAll();
        QJsonDocument doc = QJsonDocument::fromJson(data);
        QJsonObject object = doc.object();

        info.m_changelog = fetchVersionedChangelog(object["changelog"].toObject(), info.m_avilableVersion);

        QJsonObject locales = object["locales"].toObject();
        QJsonObject locale = locales[QLocale::system().name()].toObject();
        if (locale.isEmpty())
            locale = locales["en_US"].toObject();
        QJsonObject changelog = locale["changelog"].toObject();
        QString versionedChangelog = fetchVersionedChangelog(changelog, info.m_avilableVersion);

        if (!versionedChangelog.isEmpty())
            info.m_changelog = versionedChangelog;
    }

    return info;
}

AppUpdateInfo UpdateWorker::getDDEInfo()
{
    AppUpdateInfo dde;
    dde.m_name = "Deepin";
    dde.m_packageId = "dde";

    QFile file("/var/lib/lastore/update_infos.json");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QJsonArray array = QJsonDocument::fromJson(file.readAll()).array();
        for (const QJsonValue &json : array) {
            const QJsonObject &obj = json.toObject();
            if (obj["Package"].toString() == "dde") {

                dde.m_currentVersion = obj["CurrentVersion"].toString();
                dde.m_avilableVersion = obj["LastVersion"].toString();

                return dde;
            }
        }
    }

    return dde;
}

void UpdateWorker::setBatteryPercentage(const BatteryPercentageInfo &info)
{
    m_batteryPercentage = info.value("Display", 0);
    const bool low = m_onBattery ? m_batteryPercentage < 50 : false;
    m_model->setLowBattery(low);
}

void UpdateWorker::setOnBattery(bool onBattery)
{
    m_onBattery = onBattery;
    const bool low = m_onBattery ? m_batteryPercentage < 50 : false;
    m_model->setLowBattery(low);
}

}
}

namespace {
QDBusMessage updateDaemonCall(const QString &method)
{
    return QDBusMessage::createMethodCall("com.gxde.daemon.system.update",
                                          "/com/gxde/daemon/system/update",
                                          "com.gxde.daemon.system.update",
                                          method);
}

const QString TestingGroupScript = QStringLiteral("/usr/share/gxde-control-center/join-testing-group.sh");
const QString OfflineUpgraderService = QStringLiteral("com.deepin.dde.OfflineUpgrader");
}

bool dcc::update::UpdateWorker::upgradeNotificationsDisabled() const
{
    const auto result = QDBusConnection::sessionBus().call(updateDaemonCall("IsDisabledUpgradeNotifications")).arguments();
    return !result.isEmpty() && result.first().toBool();
}

void dcc::update::UpdateWorker::setUpgradeNotificationsDisabled(bool disabled)
{
    QDBusMessage call = updateDaemonCall("DisabledUpgradeNotifications");
    call << disabled;
    QDBusConnection::sessionBus().call(call);
}

bool dcc::update::UpdateWorker::testingGroupAvailable() const
{
#ifndef DCC_DISABLE_TESTING_GROUP
    return QFile::exists(TestingGroupScript);
#else
    return false;
#endif
}

void dcc::update::UpdateWorker::joinTestingGroup() const
{
    // Same as UpdateView::ShowTesingDialog: the script starts a dtk2 app,
    // which needs a platform and no layer shell.
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    const bool wayland = QGuiApplication::platformName().startsWith("wayland")
            || qEnvironmentVariable("XDG_SESSION_TYPE") == "wayland";
    environment.insert(QStringLiteral("QT_QPA_PLATFORM"),
                       wayland ? QStringLiteral("wayland") : QStringLiteral("dxcb;xcb;dwayland;wayland"));
    environment.remove(QStringLiteral("QT_WAYLAND_SHELL_INTEGRATION"));

    QProcess process;
    process.setProgram(QStringLiteral("bash"));
    process.setArguments({ TestingGroupScript });
    process.setProcessEnvironment(environment);
    if (!process.startDetached())
        qWarning() << "Failed to start join-testing-group.sh";
}

void dcc::update::UpdateWorker::setUpdatePageShown(bool shown)
{
    // Keep dde-offline-upgrader away while the page is shown.
    if (!shown) {
        QDBusConnection::sessionBus().unregisterService(OfflineUpgraderService);
        return;
    }

    if (!m_checkedUpdates) {
        m_checkedUpdates = true;
        checkForUpdates();
    }
    QDBusConnection::sessionBus().registerService(OfflineUpgraderService);
}
