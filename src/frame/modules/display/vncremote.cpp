#include "vncremote.h"
#include "widgets/labels/tipslabel.h"
#include "widgets/settingsgroup.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QProcess>
#include <QDBusConnection>
#include <pwd.h>
#include <unistd.h>
#include <DApplication>

#define CHROOTDBUS_DESTINATION "com.gxde.daemon.system.info"
#define CHROOTDBUS_PATH "/com/gxde/daemon/system/info"
#define CHROOTDBUS_INTERFACE "com.gxde.daemon.system.info"

namespace {
const char kEnabledFlag[] = ".config/GXDE/gxde-x11vnc";
const char kX11PasswordFile[] = ".vnc/passwd";
const char kGXDEPasswordFile[] = ".config/GXDE/vnc-password";
const char kWayvncConfigFile[] = ".config/GXDE/wayvnc/config";
const char kWayvncKeyFile[] = ".config/GXDE/wayvnc/rsa_key.pem";

QString homeFile(const char *relativePath)
{
    return QDir::homePath() + QLatin1Char('/') + QLatin1String(relativePath);
}

bool isWaylandSession()
{
    return Dtk::Widget::DApplication::isWayland();
}

QString currentUserName()
{
    if (const struct passwd *pw = getpwuid(getuid()))
        return QString::fromUtf8(pw->pw_name);
    const QByteArray envUser = qgetenv("USER");
    if (!envUser.isEmpty())
        return QString::fromUtf8(envUser);
    return QString::fromUtf8(qgetenv("LOGNAME"));
}

void killVNCServers()
{
    QProcess::execute(QStringLiteral("killall"),
                      QStringList() << QStringLiteral("-9") << QStringLiteral("x11vnc"));
    QProcess::execute(QStringLiteral("killall"),
                      QStringList() << QStringLiteral("-9") << QStringLiteral("wayvnc"));
}

bool writePrivateFile(const QString &path, const QByteArray &content)
{
    const QFileInfo info(path);
    if (!QDir().mkpath(info.absolutePath()))
        return false;

    QFile file(path);
    if (!file.open(QFile::WriteOnly | QFile::Truncate))
        return false;
    if (file.write(content) != content.size())
        return false;
    file.close();
    return file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
}

bool storeX11Password(const QString &password)
{
    if (!QFile::exists(QStringLiteral("/usr/bin/x11vnc")))
        return true;

    QDir().mkpath(homeFile(".vnc"));
    QProcess process;
    process.start(QStringLiteral("/usr/bin/x11vnc"), QStringList() << QStringLiteral("-storepasswd"));
    if (!process.waitForStarted())
        return false;
    process.write((password + QLatin1Char('\n') + password + QLatin1String("\ny\n")).toUtf8());
    if (!process.waitForFinished())
        return false;
    return process.exitCode() == 0;
}

QString readStoredPassword()
{
    QFile file(homeFile(kGXDEPasswordFile));
    if (!file.open(QIODevice::ReadOnly))
        return QString();
    return QString::fromUtf8(file.readAll());
}

void removeVNCPasswordFiles()
{
    QFile::remove(homeFile(kX11PasswordFile));
    QFile::remove(homeFile(kWayvncConfigFile));
    QFile::remove(homeFile(kWayvncKeyFile));
    QFile::remove(homeFile(kGXDEPasswordFile));
}
} // namespace

using namespace dcc;
using namespace dcc::widgets;
using namespace dcc::display;

dcc::display::VNCRemote::VNCRemote(QWidget *parent)
    : ContentWidget{parent}
{
    m_mainlayout         = new QVBoxLayout;
    m_widget             = new TranslucentFrame;

    SettingsGroup *group = new SettingsGroup();

    m_enableSwitch = new SwitchWidget(tr("VNC Remote"));
    group->appendItem(m_enableSwitch);

    // 连接密码设置
    QVBoxLayout *passwordControlLayout = new QVBoxLayout();

    TipsLabel *userHint = new TipsLabel(
        tr("Wayland VNC user name: %1")
            .arg(vnc::userName()));
    userHint->setWordWrap(true);
    QFont userHintFont = userHint->font();
    userHintFont.setBold(true);
    userHintFont.setPointSize(userHintFont.pointSize() + 1);
    userHint->setFont(userHintFont);
    userHint->setStyleSheet(QStringLiteral(
        "QLabel { padding: 10px; border: 1px solid #01bdff; border-radius: 6px; "
        "color: #01bdff; background-color: rgba(1, 189, 255, 40); }"));
    passwordControlLayout->addWidget(userHint);

    passwordTips = new TipsLabel(tr("Connect Password:"));

    //统一输入框样式
    passwordFirst = new PasswdEditWidget();
    passwordAgain = new PasswdEditWidget();

    SettingsGroup *passwordGroup = new SettingsGroup();
    passwordGroup->appendItem(passwordFirst);
    passwordGroup->appendItem(passwordAgain);

    passwordFirst->setTitle(tr("New Password"));
    passwordAgain->setTitle(tr("Repeat Password"));

    passwordControlLayout->addWidget(passwordTips);
    passwordControlLayout->addWidget(group);
    passwordControlLayout->addWidget(passwordGroup);

    removePasswordButton = new QPushButton(tr("Remove Password"));
    setPasswordButton = new QPushButton(tr("Set"));

    passwordSettingStatus = new TipsLabel("");

    passwordControlLayout->addWidget(setPasswordButton);
    passwordControlLayout->addWidget(removePasswordButton);
    passwordControlLayout->addWidget(passwordSettingStatus);

    // 加载设置
    LoadSetting();

    //connect(m_enableSwitch, &SwitchWidget::checkedChanged, this, &VNCRemote::EnableOptionChange);
    connect(m_enableSwitch, &SwitchWidget::checkedChanged, this, &VNCRemote::SetVNCEnabled);
    connect(setPasswordButton, &QPushButton::clicked, this, &VNCRemote::SetVNCPassword);
    connect(removePasswordButton, &QPushButton::clicked, this, &VNCRemote::RemovePassword);

    m_mainlayout->addLayout(passwordControlLayout);
    const QString connectTips = tr("You can use a VNC viewer to connect via IP address.\n"
                                   "Port: 5900\n"
                                   "X11 sessions use x11vnc; Wayland sessions use wayvnc.\n"
                                   "X11 and Wayland VNC settings are separate and are not interchangeable.");
    m_mainlayout->addWidget(new TipsLabel(connectTips));
    m_mainlayout->addSpacing(10);
    m_mainlayout->setContentsMargins(0, 0, 0, 0);
    m_mainlayout->setSpacing(10);

    setTitle(tr("VNC Remote"));
    m_widget->setLayout(m_mainlayout);
    setContent(m_widget);
}

void VNCRemote::RestartVNC()
{
    vnc::restart();
}

void dcc::display::vnc::restart()
{
    killVNCServers();

    if (isWaylandSession()) {
        // Rewrite older RSA-AES configs on restart so existing users get the
        // Remmina-compatible scheme without having to set the password again.
        const QString stored = readStoredPassword();
        if (!stored.isEmpty())
            prepareWayvncCredentials(stored);

        QStringList args;
        const QString configPath = homeFile(kWayvncConfigFile);
        if (QFile::exists(configPath)) {
            args << QStringLiteral("-C") << configPath;
        } else {
            // wayvnc defaults to 127.0.0.1; allow remote VNC clients.
            args << QStringLiteral("0.0.0.0") << QStringLiteral("5900");
        }
        QProcess::startDetached(QStringLiteral("/usr/bin/wayvnc"), args);
        return;
    }

    QDBusMessage dbus = QDBusMessage::createMethodCall(CHROOTDBUS_DESTINATION,
                                                       CHROOTDBUS_PATH,
                                                       CHROOTDBUS_INTERFACE,
                                                       "IsInChroot");
    QDBusMessage res = QDBusConnection::sessionBus().call(dbus);
    bool isChroot = false;
    if (res.arguments().count() > 0) {
        isChroot = res.arguments().first().toBool();
    }
    if(QFile::exists(homeFile(kX11PasswordFile))) {
        if (isChroot) {
            // 小小电脑/Chroot 下因为环境限制，不支持 XShm
            // 需要禁用该部分以正确启用 VNC
            system("setsid x11vnc --forever -rfbauth -noshm -capslock ~/.vnc/passwd &");
        }
        else {
            system("setsid x11vnc --forever -rfbauth -capslock ~/.vnc/passwd &");
        }
    }
    else {
        if (isChroot) {
            system("setsid x11vnc --forever -noshm -capslock &");
        }
        else {
            system("setsid x11vnc --forever -capslock &");
        }
    }
}

void VNCRemote::RemovePassword()
{
    vnc::removePassword();
    passwordSettingStatus->setText(tr("Removed"));
}

void dcc::display::vnc::removePassword()
{
    removeVNCPasswordFiles();
    restart();
}

bool dcc::display::vnc::available()
{
    return isWaylandSession()
            ? QFile::exists(QStringLiteral("/usr/bin/wayvnc"))
            : QFile::exists(QStringLiteral("/usr/bin/x11vnc"));
}

QString dcc::display::vnc::backendName()
{
    return isWaylandSession() ? QStringLiteral("wayvnc") : QStringLiteral("x11vnc");
}

QString dcc::display::vnc::userName()
{
    return currentUserName();
}

bool dcc::display::vnc::prepareWayvncCredentials(const QString &password)
{
    if (password.isEmpty() || password.contains(QLatin1Char('\n')) || password.contains(QLatin1Char('\r')))
        return false;

    // RSA-AES makes wayvnc advertise security types 129/5 alongside VNC Auth.
    // Remmina (libvncclient) rejects that list. Relaxing the encryption
    // requirement makes wayvnc use ARD auth (type 30), which Remmina supports.
    // This has the same confidentiality as x11vnc's VNC Auth: none.
    QFile::remove(homeFile(kWayvncKeyFile));
    const QString config = QStringLiteral("address=0.0.0.0\n"
                                          "port=5900\n"
                                          "enable_auth=true\n"
                                          "relax_encryption=true\n"
                                          "username=%1\n"
                                          "password=%2\n")
                               .arg(currentUserName(), password);
    return writePrivateFile(homeFile(kWayvncConfigFile), config.toUtf8());
}

bool dcc::display::vnc::enabled()
{
    return QFile::exists(homeFile(kEnabledFlag));
}

void dcc::display::vnc::setEnabled(bool enabled)
{
    QDir().mkpath(QDir::homePath() + QStringLiteral("/.config/GXDE"));
    if (enabled) {
        QFile file(homeFile(kEnabledFlag));
        file.open(QFile::WriteOnly);
        file.write("Enabled");
        file.close();
        restart();
    } else {
        QFile::remove(homeFile(kEnabledFlag));
        killVNCServers();
    }
}

bool dcc::display::vnc::setPassword(const QString &password, const QString &repeat)
{
    if (password != repeat || password.isEmpty()
            || password.contains(QLatin1Char('\n')) || password.contains(QLatin1Char('\r'))) {
        return false;
    }

    bool primaryOk;
    if (isWaylandSession()) {
        primaryOk = prepareWayvncCredentials(password);
        storeX11Password(password); // best effort for a later X11 login
    } else {
        primaryOk = storeX11Password(password);
        prepareWayvncCredentials(password); // best effort for a later Wayland login
    }
    if (!primaryOk)
        return false;

    // Keep a private copy so switching between X11 and Wayland can recreate
    // the credentials for the other backend.
    if (!writePrivateFile(homeFile(kGXDEPasswordFile), password.toUtf8()))
        return false;

    restart();
    return true;
}

void VNCRemote::SetVNCEnabled()
{
    vnc::setEnabled(m_enableSwitch->checked());
    EnableOptionChange();
}

void VNCRemote::LoadSetting()
{
    m_enableSwitch->setChecked(vnc::enabled());
    EnableOptionChange();
}

void VNCRemote::setModel(DisplayModel *const model)
{

}

void VNCRemote::SetVNCPassword()
{
    if (vnc::setPassword(passwordFirst->text(), passwordAgain->text()))
        passwordSettingStatus->setText(tr("Done"));
    else
        passwordSettingStatus->setText(tr("Setting Error!"));
}

void VNCRemote::EnableOptionChange()
{
    if(m_enableSwitch->checked()) {
        passwordFirst->setEnabled(true);
        passwordAgain->setEnabled(true);
        setPasswordButton->setEnabled(true);
        removePasswordButton->setEnabled(true);
        passwordSettingStatus->setEnabled(true);
    }
    else {
        passwordFirst->setDisabled(true);
        passwordAgain->setDisabled(true);
        setPasswordButton->setDisabled(true);
        removePasswordButton->setDisabled(true);
        passwordSettingStatus->setDisabled(true);
    }
}
