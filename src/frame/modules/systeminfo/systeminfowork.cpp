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

#include "systeminfowork.h"
#include "systeminfomodel.h"
#include "widgets/basiclistdelegate.h"
#include "widgets/utils.h"
#include "dsysinfo.h"
#include "ddesktopentry.h"
#include <QDBusInterface>
#include <QDBusMessage>
#include <QStorageInfo>
#include <QDebug>
#include <QDesktopServices>
#include <QFile>
#include <QProcess>
#include <QUrl>

// In systeminfowidget.cpp.
extern const QString systemCopyright();
extern const QString systemLogo();

DCORE_USE_NAMESPACE

namespace dcc{
namespace systeminfo{

static const int ItemWidth = 334;
static const int ItemHeight = 177;

// 读取系统代号：/etc/deepin-version 中 [Addition] 分组的 Milestone。
// 若同时存在 Milestone[zh_CN] 条目，则以 "代号（中文名）" 形式返回，
// 例如 Lizhi（荔枝）；否则只返回代号本身。
static QString systemCodename()
{
    DDesktopEntry entry("/etc/deepin-version");
    if (!entry.contains("Milestone", "Addition"))
        return QString();

    const QString milestone = entry.stringValue("Milestone", "Addition");
    if (milestone.isEmpty())
        return QString();

    // 注意：这里不能用 localizedValue()，它在找不到本地化键时会回退到
    // 非本地化的 Milestone 值，从而出现 "Hetao（Hetao）" 这样的结果。
    const QString milestoneCn = entry.rawValue("Milestone[zh_CN]", "Addition");
    if (milestoneCn.isEmpty())
        return milestone;

    return QString("%1 (%2)").arg(milestone, milestoneCn);
}

SystemInfoWork::SystemInfoWork(SystemInfoModel *model, QObject *parent)
    :QObject(parent),
      m_model(model)
{
    m_systemInfoInter = new SystemInfoInter("com.deepin.daemon.SystemInfo",
                                            "/com/deepin/daemon/SystemInfo",
                                            QDBusConnection::sessionBus(),this);
    m_systemInfoInter->setSync(false);
#ifndef DCC_DISABLE_GRUB
    m_dbusGrub = new GrubDbus("com.deepin.daemon.Grub2",
                              "/com/deepin/daemon/Grub2",
                              QDBusConnection::systemBus(),
                              this);

    m_dbusGrubTheme = new GrubThemeDbus("com.deepin.daemon.Grub2",
                                        "/com/deepin/daemon/Grub2/Theme",
                                        QDBusConnection::systemBus(), this);

    m_dbusGrub->setSync(false, false);
    m_dbusGrubTheme->setSync(false, false);

    connect(m_dbusGrub, &GrubDbus::DefaultEntryChanged, m_model, &SystemInfoModel::setDefaultEntry);
    connect(m_dbusGrub, &GrubDbus::EnableThemeChanged, m_model, &SystemInfoModel::setThemeEnabled);
    connect(m_dbusGrub, &GrubDbus::TimeoutChanged, this, [this] (const int &value) {
        m_model->setBootDelay(value > 1);
    });
    connect(m_dbusGrub, &__Grub2::UpdatingChanged, m_model, &SystemInfoModel::setUpdating);

    connect(m_dbusGrub, &GrubDbus::serviceStartFinished, this, [=] {
        QTimer::singleShot(100, this, &SystemInfoWork::grubServerFinished);
    }, Qt::QueuedConnection);

    connect(m_dbusGrubTheme, &GrubThemeDbus::BackgroundChanged, this, &SystemInfoWork::onBackgroundChanged);

    // 禁用主题状态变化信号(deepin-daemon grub2 的 ThemeDisabled 属性)
    QDBusConnection::systemBus().connect("com.deepin.daemon.Grub2",
                                         "/com/deepin/daemon/Grub2",
                                         "com.deepin.daemon.Grub2",
                                         "ThemeDisabledChanged",
                                         this,
                                         SLOT(onThemeDisabledChanged(bool)));
#endif

    connect(m_systemInfoInter, &__SystemInfo::DistroIDChanged, m_model, &SystemInfoModel::setDistroID);
    connect(m_systemInfoInter, &__SystemInfo::DistroVerChanged, m_model, &SystemInfoModel::setDistroVer);
    // connect(m_systemInfoInter, &__SystemInfo::VersionChanged, m_model, &SystemInfoModel::setVersion);
    // connect(m_systemInfoInter, &__SystemInfo::SystemTypeChanged, m_model, &SystemInfoModel::setType);
    // connect(m_systemInfoInter, &__SystemInfo::ProcessorChanged, m_model, &SystemInfoModel::setProcessor);
    // connect(m_systemInfoInter, &__SystemInfo::MemoryCapChanged, m_model, &SystemInfoModel::setMemory);
    // connect(m_systemInfoInter, &__SystemInfo::DiskCapChanged, m_model, &SystemInfoModel::setDisk);
}

void SystemInfoWork::activate()
{
    m_model->setDistroID(m_systemInfoInter->distroID());
    m_model->setDistroVer(m_systemInfoInter->distroVer());
    // m_model->setVersion(m_systemInfoInter->version());
    // m_model->setType(m_systemInfoInter->systemType());
    // m_model->setProcessor(m_systemInfoInter->processor());
    // m_model->setMemory(m_systemInfoInter->memoryCap());
    // m_model->setDisk(m_systemInfoInter->diskCap());

    // 仅显示系统代号（含中文名），如 Lizhi（荔枝）；
    // 取不到代号时回退为原有的版本信息，避免该项为空。
    QString version = systemCodename();
    if (version.isEmpty()) {
        if (DSysInfo::isDeepin()) {
            version = QString("%1 %2").arg(DSysInfo::deepinVersion())
                                      .arg(DSysInfo::deepinTypeDisplayName());
        } else {
            version = QString("%1 %2").arg(DSysInfo::productTypeString())
                                      .arg(DSysInfo::productVersion());
        }
    }

    m_model->setVersion(version);
    m_model->setType(QSysInfo::WordSize);
    m_model->setProcessor(QString("%1 x %2").arg(DSysInfo::cpuModelName())
                                            .arg(QThread::idealThreadCount()));
    m_model->setMemory(DSysInfo::memoryTotalSize());
    qint64 diskSize = DSysInfo::systemDiskSize();
    if (diskSize <= 0) {
        // Dtk may fail to resolve the system disk for some storage layouts.
        const QStorageInfo root = QStorageInfo::root();
        if (root.isValid() && root.isReady() && root.bytesTotal() > 0)
            diskSize = root.bytesTotal();
    }
    m_model->setDisk(qMax<qint64>(0, diskSize));
}

void SystemInfoWork::deactivate()
{

}

#ifndef DCC_DISABLE_GRUB
void SystemInfoWork::loadGrubSettings()
{
    if (m_dbusGrub->isValid()) {
        grubServerFinished();
    } else {
        m_dbusGrub->startServiceProcess();
    }
}

void SystemInfoWork::setBootDelay(bool value)
{
    Q_EMIT requestSetAutoHideDCC(false);

    QDBusPendingCall call = m_dbusGrub->SetTimeout(value ? 5 : 1);
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [=] (QDBusPendingCallWatcher *w) {
        if (w->isError()) {
            Q_EMIT m_model->bootDelayChanged(m_model->bootDelay());
        }

        Q_EMIT requestSetAutoHideDCC(true);
        w->deleteLater();
    });
}

void SystemInfoWork::setEnableTheme(bool value)
{    /*Q_EMIT requestSetAutoHideDCC(false);

    QDBusPendingCall call = m_dbusGrub->SetEnableTheme(value);
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [=] (QDBusPendingCallWatcher *w) {
        if (w->isError()) {
            Q_EMIT m_model->themeEnabledChanged(m_model->themeEnabled());
        }

        Q_EMIT requestSetAutoHideDCC(true);
        w->deleteLater();
    });*/
    // 使用 tela 设置
    if(value) {
        system("pkexec /usr/share/tela-grub2-themes/install.sh -b -t tela");
    }
    else {
        system("pkexec /usr/share/tela-grub2-themes/install.sh -r -t tela");
    }
    Q_EMIT m_model->themeEnabledChanged(m_model->themeEnabled());
}

void SystemInfoWork::setThemeDisabled(bool value)
{
    // 与启动延时一致:dbus 调用 deepin-daemon grub2 的 SetThemeDisabled,
    // 服务端 polkit 校验(弹密码框),期间 Updating 属性驱动"正在更新"提示
    Q_EMIT requestSetAutoHideDCC(false);

    QDBusMessage msg = QDBusMessage::createMethodCall("com.deepin.daemon.Grub2",
                                                      "/com/deepin/daemon/Grub2",
                                                      "com.deepin.daemon.Grub2",
                                                      "SetThemeDisabled");
    msg << value;
    QDBusPendingCall call = QDBusConnection::systemBus().asyncCall(msg);
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [=] (QDBusPendingCallWatcher *w) {
        if (w->isError()) {
            Q_EMIT m_model->themeDisabledChanged(m_model->themeDisabled());
        }

        Q_EMIT requestSetAutoHideDCC(true);
        w->deleteLater();
    });
}

void SystemInfoWork::onThemeDisabledChanged(bool value)
{
    m_model->setThemeDisabled(value);
}

void SystemInfoWork::setDefaultEntry(const QString &entry)
{
    Q_EMIT requestSetAutoHideDCC(false);

    QDBusPendingCall call = m_dbusGrub->SetDefaultEntry(entry);
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [=] (QDBusPendingCallWatcher *w) {
        if (w->isError()) {
            Q_EMIT m_model->defaultEntryChanged(m_model->defaultEntry());
        }

        Q_EMIT requestSetAutoHideDCC(true);
        w->deleteLater();
    });
}

void SystemInfoWork::grubServerFinished()
{
    m_model->setBootDelay(m_dbusGrub->timeout() > 1);
    m_model->setThemeEnabled(m_dbusGrub->enableTheme());
    m_model->setUpdating(m_dbusGrub->updating());

    // 从服务读取禁用主题初始状态
    QDBusInterface grubPropInter("com.deepin.daemon.Grub2",
                                 "/com/deepin/daemon/Grub2",
                                 "org.freedesktop.DBus.Properties",
                                 QDBusConnection::systemBus(),
                                 this);
    QDBusReply<QVariant> reply = grubPropInter.call("Get",
                                                    "com.deepin.daemon.Grub2",
                                                    "ThemeDisabled");
    if (reply.isValid()) {
        m_model->setThemeDisabled(reply.value().toBool());
    }

    getEntryTitles();
    onBackgroundChanged();
}

void SystemInfoWork::onBackgroundChanged()
{
    QDBusPendingCall call = m_dbusGrubTheme->GetBackground();
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(call, this);

    connect(watcher, &QDBusPendingCallWatcher::finished, this, &SystemInfoWork::getBackgroundFinished);
}

void SystemInfoWork::setBackground(const QString &path)
{
    Q_EMIT requestSetAutoHideDCC(false);

    QDBusPendingCall call = m_dbusGrubTheme->SetBackgroundSourceFile(path);
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [=] (QDBusPendingCallWatcher *w) {
        Q_EMIT requestSetAutoHideDCC(true);

        if (w->isError()) {
            onBackgroundChanged();
        } else {
            setEnableTheme(true);
        }

        w->deleteLater();
    });
}

void SystemInfoWork::getEntryTitles()
{
    QDBusPendingCall call = m_dbusGrub->GetSimpleEntryTitles();
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [=] (QDBusPendingCallWatcher *w) {
        if (!w->isError()) {
            QDBusReply<QStringList> reply = w->reply();
            QStringList entries = reply.value();
            m_model->setEntryLists(entries);
            m_model->setDefaultEntry(m_dbusGrub->defaultEntry());
        } else {
            qWarning() << "get grub entry list failed : " << w->error().message();
        }

        w->deleteLater();
    });
}

void SystemInfoWork::getBackgroundFinished(QDBusPendingCallWatcher *w)
{
    if (!w->isError()) {
        QDBusPendingReply<QString> reply = w->reply();
        m_model->setBackgroundPath(reply.value());
        const qreal ratio = qApp->devicePixelRatio();

        QPixmap pix = QPixmap(reply.value()).scaled(QSize(ItemWidth * ratio, ItemHeight * ratio),
                                                    Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);

        const QRect r(0, 0, ItemWidth * ratio, ItemHeight * ratio);
        const QSize size(ItemWidth * ratio, ItemHeight * ratio);

        if (pix.width() > ItemWidth * ratio || pix.height() > ItemHeight * ratio)
            pix = pix.copy(QRect(pix.rect().center() - r.center(), size));

        pix.setDevicePixelRatio(ratio);

        m_model->setBackground(pix);
    } else {
        qWarning() << w->error().message();
    }

    w->deleteLater();
}
#endif

}
}

QString dcc::systeminfo::SystemInfoWork::copyright() const
{
    return systemCopyright();
}

QString dcc::systeminfo::SystemInfoWork::logo() const
{
    const QString path = systemLogo();
    return path.startsWith(':') ? "qrc" + path : QUrl::fromLocalFile(path).toString();
}

QString dcc::systeminfo::SystemInfoWork::licenseTitle() const
{
    return getLicense(":/systeminfo/gpl/gpl-3.0-%1-%2.txt", "title");
}

QString dcc::systeminfo::SystemInfoWork::licenseBody() const
{
    return getLicense(":/systeminfo/gpl/gpl-3.0-%1-%2.txt", "body");
}

void dcc::systeminfo::SystemInfoWork::openWebsite() const
{
    QDesktopServices::openUrl(QUrl("https://www.gxde.top"));
}

#ifndef DCC_DISABLE_GRUB
bool dcc::systeminfo::SystemInfoWork::liveSupported() const
{
    return QFile::exists("/usr/bin/gxde-live-local");
}

bool dcc::systeminfo::SystemInfoWork::liveInstalled() const
{
    QProcess process;
    process.start("gxde-live-local", QStringList() << "check");
    process.waitForFinished();
    return process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0;
}

void dcc::systeminfo::SystemInfoWork::setLiveImage(const QString &path)
{
    QProcess *process = new QProcess(this);
    connect(process, static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
            this, [this, process](int exitCode, QProcess::ExitStatus) {
        qDebug() << process->readAllStandardOutput() << process->readAllStandardError();
        process->deleteLater();

        QStringList args { "-i" };
        if (exitCode) {
            args << "dialog-error" << "控制中心"
                 << QString("Live 环境配置失败！\n返回值：%1").arg(exitCode);
        } else {
            args << "dialog-ok" << "控制中心" << "Live 环境配置完成！\n重启后即可在 grub 寻找入口";
        }
        QProcess::startDetached("notify-send", args);

        Q_EMIT liveFinished(liveInstalled());
    });

    if (path.isEmpty())
        process->start("pkexec", QStringList() << "gxde-live-local" << "del");
    else
        process->start("pkexec", QStringList() << "gxde-live-local" << "set" << path);
}
#endif
