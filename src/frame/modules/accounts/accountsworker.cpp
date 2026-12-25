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

#include "accountsworker.h"
#include "user.h"
#include "avatarcropdialog.h"

#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QApplication>
#include <QMessageBox>
#include <QPointer>
#include <QUrl>
#include <QUuid>
#include <QDBusConnectionInterface>
#include <QDir>
#include <QtConcurrent>
#include <QFutureWatcher>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <pwd.h>
#include <unistd.h>
#include <libintl.h>
#include <random>
#include <crypt.h>

using namespace dcc::accounts;

const QString AccountsService("com.deepin.daemon.Accounts");
const QString DisplayManagerService("org.freedesktop.DisplayManager");
const QString GxdmService("top.gxde.DisplayManager");
const QString GxdmConfig("/etc/gxdm.conf");
const QString GxdmHelper("/usr/lib/gxde-control-center/gxde-control-center-gxdm-autologin-helper");
const QString CustomAvatarPrefix("/var/lib/AccountsService/icons/local/");

static bool isCustomAvatarUri(const QString &iconPath)
{
    const QUrl url(iconPath);
    if (!url.isLocalFile())
        return false;

    return QDir::cleanPath(url.toLocalFile()).startsWith(CustomAvatarPrefix);
}

static bool sameAvatarUri(const QString &lhs, const QString &rhs)
{
    if (lhs == rhs)
        return true;

    const QUrl left(lhs);
    const QUrl right(rhs);
    if (left.isLocalFile() && right.isLocalFile()) {
        return QDir::cleanPath(QFileInfo(left.toLocalFile()).absoluteFilePath())
            == QDir::cleanPath(QFileInfo(right.toLocalFile()).absoluteFilePath());
    }

    return left == right;
}

void readGxdmConfigUser(const QString &path, QString *autoLoginUser)
{
    QFile configFile(path);
    if (!configFile.open(QIODevice::ReadOnly)) {
        return;
    }

    bool inAutologin = false;
    while (!configFile.atEnd()) {
        QString line = QString::fromUtf8(configFile.readLine()).trimmed();
        line = line.section(QLatin1Char('#'), 0, 0).trimmed();
        if (line.startsWith(QLatin1Char('['))
                && line.endsWith(QLatin1Char(']'))) {
            inAutologin = line.mid(1, line.size() - 2)
                == QStringLiteral("Autologin");
            continue;
        }

        const int separatorPosition = line.indexOf(QLatin1Char('='));
        if (inAutologin && separatorPosition >= 0
                && line.left(separatorPosition).trimmed()
                    == QStringLiteral("User")) {
            *autoLoginUser = line.mid(separatorPosition + 1).trimmed();
        }
    }
}

AccountsWorker::AccountsWorker(UserModel *userList, QObject *parent)
    : QObject(parent)
    , m_accountsInter(new Accounts(AccountsService, "/com/deepin/daemon/Accounts", QDBusConnection::systemBus(), this))
#ifdef DCC_ENABLE_ADDOMAIN
    , m_notifyInter(new Notifications("org.freedesktop.Notifications", "/org/freedesktop/Notifications", QDBusConnection::sessionBus(), this))
#endif
    , m_dmInter(new DisplayManager(DisplayManagerService, "/org/freedesktop/DisplayManager", QDBusConnection::systemBus(), this))
    , m_userModel(userList)
    , m_usingGxdm(QDBusConnection::systemBus().interface()
          && QDBusConnection::systemBus().interface()->isServiceRegistered(GxdmService))
{
    struct passwd *pws;
    pws = getpwuid(getuid());
    m_currentUserName = QString(pws->pw_name);

    connect(m_accountsInter, &Accounts::UserListChanged, this, &AccountsWorker::onUserListChanged, Qt::QueuedConnection);
    connect(m_accountsInter, &Accounts::UserAdded, this, &AccountsWorker::addUser, Qt::QueuedConnection);
    connect(m_accountsInter, &Accounts::UserDeleted, this, &AccountsWorker::removeUser, Qt::QueuedConnection);

    connect(m_dmInter, &DisplayManager::SessionsChanged, this, &AccountsWorker::updateUserOnlineStatus);

    m_accountsInter->setSync(false);
    m_dmInter->setSync(false);
#ifdef DCC_ENABLE_ADDOMAIN
    m_notifyInter->setSync(false);
#endif
    onUserListChanged(m_accountsInter->userList());
    updateUserOnlineStatus(m_dmInter->sessions());
}

void AccountsWorker::active()
{
    const QString gxdmUser = m_usingGxdm ? gxdmAutoLoginUser() : QString();
    for (auto it(m_userInters.cbegin()); it != m_userInters.cend(); ++it)
    {
        it.key()->setName(it.value()->userName());
        it.key()->setAutoLogin(m_usingGxdm
            ? it.value()->userName() == gxdmUser
            : it.value()->automaticLogin());
        it.key()->setAvatars(it.value()->iconList());
        it.key()->setCurrentAvatar(it.value()->iconFile());
    }
}

void AccountsWorker::randomUserIcon(User *user)
{
    QDBusPendingCall call = m_accountsInter->RandUserIcon();
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, [=] {
        if (!call.isError()) {
            QDBusReply<QString> reply = call.reply();
            user->setCurrentAvatar(reply.value());
        }
        watcher->deleteLater();
    });
}

void AccountsWorker::createAccount(const User *user)
{
    qDebug() << "create account " << user;
    Q_EMIT requestFrameAutoHide(false);

    QFutureWatcher<CreationResult*> *watcher = new QFutureWatcher<CreationResult*>(this);
    connect(watcher, &QFutureWatcher<CreationResult*>::finished, [this, watcher] {
        CreationResult *result = watcher->result();
        Q_EMIT accountCreationFinished(result);
        Q_EMIT requestFrameAutoHide(true);
        watcher->deleteLater();
    });

    QFuture<CreationResult*> future = QtConcurrent::run([this, user]() -> CreationResult* { return createAccountInternal(user); });
    watcher->setFuture(future);
}

void AccountsWorker::addNewAvatar(User *user)
{
    AccountsUser *userInter = m_userInters[user];
    Q_ASSERT(userInter);

    Q_EMIT requestFrameAutoHide(false);
    QFileDialog fd;
    fd.setNameFilter(tr("Images") + "(*.png *.bmp *.jpg *.jpeg)");
    fd.setFileMode(QFileDialog::ExistingFile);
    fd.setAcceptMode(QFileDialog::AcceptOpen);

    QStringList directory = QStandardPaths::standardLocations(QStandardPaths::PicturesLocation);
    if (!directory.isEmpty())
        fd.setDirectory(directory.first());

    do {
        if (fd.exec() != QFileDialog::Accepted)
            break;

        const QStringList selected = fd.selectedFiles();
        if (selected.isEmpty())
            break;

        AvatarCropDialog crop(selected.first(), QApplication::activeWindow());
        if (!crop.isValid()) {
            QMessageBox::warning(QApplication::activeWindow(),
                                 tr("Invalid image"),
                                 tr("The selected file is not a supported image."));
            break;
        }
        if (crop.exec() != QDialog::Accepted)
            break;

        const QImage image = crop.croppedImage();
        if (image.isNull())
            break;

        const QString tempPath = QDir::temp().filePath(
            QStringLiteral("gxde-control-center-avatar-%1.png")
                .arg(QUuid::createUuid().toString(QUuid::WithoutBraces)));
        if (!image.save(tempPath, "PNG")) {
            QMessageBox::warning(QApplication::activeWindow(),
                                 tr("Unable to save avatar"),
                                 tr("The cropped avatar could not be saved."));
            break;
        }

        QDBusPendingReply<> reply = userInter->SetIconFile(tempPath);
        reply.waitForFinished();
        if (reply.isError())
            qWarning() << "Failed to set user avatar:" << reply.error().message();
        QFile::remove(tempPath);
    } while (false);

    QTimer::singleShot(100, this, [=] { Q_EMIT requestFrameAutoHide(true); });
}

void AccountsWorker::setAvatar(User *user, const QString &iconPath)
{
    AccountsUser *ui = m_userInters[user];
    Q_ASSERT(ui);

    ui->SetIconFile(iconPath);
}

void AccountsWorker::setFullname(User *user, const QString &fullname)
{
    AccountsUser *ui = m_userInters[user];
    Q_ASSERT(ui);

    Q_EMIT requestFrameAutoHide(false);

    QDBusPendingCall call = ui->SetFullName(fullname);
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [=] {
        if (!call.isError()) {
            Q_EMIT accountFullNameChangeFinished();
        }

        Q_EMIT requestFrameAutoHide(true);
        watcher->deleteLater();
    });
}

void AccountsWorker::deleteAccount(User *user, const bool deleteHome)
{
    Q_EMIT requestFrameAutoHide(false);
    m_accountsInter->DeleteUser(user->name(), deleteHome).waitForFinished();
    QTimer::singleShot(100, this, [=] { Q_EMIT requestFrameAutoHide(true); });
}

void AccountsWorker::setAutoLogin(User *user, const bool autoLogin)
{
    AccountsUser *ui = m_userInters[user];
    Q_ASSERT(ui);

    // because this operate need root permission, we must wait for finished and refersh result
    Q_EMIT requestFrameAutoHide(false);

    if (m_usingGxdm) {
        auto *process = new QProcess(this);
        connect(process, &QProcess::errorOccurred, this,
            [this, process](QProcess::ProcessError error) {
                if (error != QProcess::FailedToStart) {
                    return;
                }
                qWarning() << "Failed to start GXDM automatic login helper:"
                           << process->errorString();
                refreshGxdmAutoLoginState();
                Q_EMIT requestFrameAutoHide(true);
                process->deleteLater();
            });
        connect(process, &QProcess::finished, this,
            [this, process](int exitCode, QProcess::ExitStatus exitStatus) {
                if (exitStatus != QProcess::NormalExit || exitCode != 0) {
                    qWarning() << "Failed to configure GXDM automatic login:"
                               << process->readAllStandardError();
                }
                refreshGxdmAutoLoginState();
                Q_EMIT requestFrameAutoHide(true);
                process->deleteLater();
            });

        QStringList args { GxdmHelper, autoLogin ? QStringLiteral("enable")
                                                 : QStringLiteral("disable") };
        if (autoLogin) {
            args << user->name();
        }
        process->start(QStringLiteral("pkexec"), args);
        return;
    }

    QDBusPendingCall call = ui->SetAutomaticLogin(autoLogin);
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [=] {
        if (call.isError()) {
            Q_EMIT user->autoLoginChanged(user->autoLogin());
        }

        Q_EMIT requestFrameAutoHide(true);
        watcher->deleteLater();
    });
}

void AccountsWorker::onUserListChanged(const QStringList &userList)
{
    for (const auto &path : userList)
        if (!m_userModel->contains(path))
            addUser(path);
}

void AccountsWorker::setPassword(User *user, const QString &oldpwd, const QString &passwd)
{
    QProcess process;
    process.setProgram("passwd");
    process.setArguments(QStringList() << user->name());
    process.start();
    if (user->passwordStatus() == NO_PASSWORD) {
        process.write(QString("%1\n%2\n").arg(passwd).arg(passwd).toLatin1());
    } else {
        process.write(QString("%1\n%2\n%3").arg(oldpwd).arg(passwd).arg(passwd).toLatin1());
    }
    process.closeWriteChannel();
    process.waitForFinished();

    qDebug() << Q_FUNC_INFO << process.readAllStandardError() << process.readAllStandardOutput();

    Q_EMIT user->passwordModifyFinished(process.exitCode());
}

void AccountsWorker::deleteUserIcon(User *user, const QString &iconPath)
{
    AccountsUser *userInter = m_userInters[user];
    Q_ASSERT(userInter);

    // Only custom avatars may be removed; standard avatars are shared system
    // files and must not be deleted from the control center.
    if (!isCustomAvatarUri(iconPath)) {
        qWarning() << "Refusing to delete a non-custom avatar:" << iconPath;
        return;
    }

    // The custom avatar also serves as the current avatar after it was picked.
    // Deleting it while in use would leave the account pointing at a missing
    // file, so switch to a standard avatar first and remove the custom record
    // afterwards. This lets the user delete the avatar they just selected
    // without having to pick another avatar first.
    if (sameAvatarUri(iconPath, user->currentAvatar())) {
        QString fallback;
        const QStringList icons = userInter->iconList();
        for (const QString &avatar : icons) {
            if (!sameAvatarUri(avatar, iconPath) && !isCustomAvatarUri(avatar)) {
                fallback = avatar;
                break;
            }
        }

        if (fallback.isEmpty()) {
            qWarning() << "No replacement avatar available before deleting:" << iconPath;
            return;
        }

        const QDBusPendingCall call = userInter->SetIconFile(fallback);
        QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(call, this);
        QPointer<AccountsUser> userGuard(userInter);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [call, userGuard, iconPath, watcher]() {
            if (!userGuard) {
                watcher->deleteLater();
                return;
            }
            if (call.isError()) {
                qWarning() << "Failed to switch away from the custom avatar:"
                           << call.error().message();
            } else {
                QDBusPendingReply<> reply = userGuard->DeleteIconFile(iconPath);
                reply.waitForFinished();
                if (reply.isError()) {
                    qWarning() << "Failed to delete the custom avatar:"
                               << reply.error().message();
                }
            }
            watcher->deleteLater();
        });
        return;
    }

    QDBusPendingReply<> reply = userInter->DeleteIconFile(iconPath);
    reply.waitForFinished();
    if (reply.isError()) {
        qWarning() << "Failed to delete the custom avatar:" << reply.error().message();
    }
}

void AccountsWorker::addUser(const QString &userPath)
{
    AccountsUser *userInter = new AccountsUser(AccountsService, userPath, QDBusConnection::systemBus(), this);
    userInter->setSync(false);

    User *user = new User(this);

    connect(userInter, &AccountsUser::UserNameChanged, user, [=](const QString &name) {
        user->setName(name);
        user->setOnline(m_onlineUsers.contains(name));
        user->setIsCurrentUser(name == m_currentUserName);
#ifdef DCC_ENABLE_ADDOMAIN
        checkADUser();
#endif
    });

    if (!m_usingGxdm) {
        connect(userInter, &AccountsUser::AutomaticLoginChanged, user, &User::setAutoLogin);
    }
    connect(userInter, &AccountsUser::IconListChanged, user, &User::setAvatars);
    connect(userInter, &AccountsUser::IconFileChanged, user, &User::setCurrentAvatar);
    connect(userInter, &AccountsUser::FullNameChanged, user, &User::setFullname);
    connect(userInter, &AccountsUser::NoPasswdLoginChanged, user, &User::setNopasswdLogin);
    connect(userInter, &AccountsUser::PasswordStatusChanged, user, &User::setPasswordStatus);

    user->setName(userInter->userName());
    user->setFullname(userInter->fullName());
    user->setAutoLogin(m_usingGxdm
        ? userInter->userName() == gxdmAutoLoginUser()
        : userInter->automaticLogin());
    user->setAvatars(userInter->iconList());
    user->setCurrentAvatar(userInter->iconFile());
    user->setNopasswdLogin(userInter->noPasswdLogin());
    user->setPasswordStatus(userInter->passwordStatus());

    m_userInters[user] = userInter;
    m_userModel->addUser(userPath, user);
}

QString AccountsWorker::gxdmAutoLoginUser() const
{
    QString autoLoginUser;
    const QStringList configDirs {
        QStringLiteral("/usr/lib/gxdm/gxdm.conf.d"),
        QStringLiteral("/etc/gxdm.conf.d")
    };

    for (const QString &dirPath : configDirs) {
        const QDir dir(dirPath);
        const QStringList files = dir.entryList(
            { QStringLiteral("*.conf") }, QDir::Files, QDir::Name);
        for (const QString &file : files) {
            readGxdmConfigUser(dir.filePath(file), &autoLoginUser);
        }
    }

    readGxdmConfigUser(GxdmConfig, &autoLoginUser);
    return autoLoginUser;
}

void AccountsWorker::refreshGxdmAutoLoginState()
{
    const QString autoLoginUser = gxdmAutoLoginUser();
    for (auto it(m_userInters.cbegin()); it != m_userInters.cend(); ++it) {
        it.key()->setAutoLogin(it.value()->userName() == autoLoginUser);
    }
}

void AccountsWorker::removeUser(const QString &userPath)
{
    for (AccountsUser *userInter : m_userInters.values())
    {
        if (userInter->path() == userPath)
        {
            User *user = m_userInters.key(userInter);
            user->deleteLater();

            m_userInters.remove(user);
            m_userModel->removeUser(userPath);

            return;
        }
    }
}

void AccountsWorker::setNopasswdLogin(User *user, const bool nopasswdLogin)
{
    AccountsUser *userInter = m_userInters[user];
    Q_ASSERT(userInter);

    Q_EMIT requestFrameAutoHide(false);

    QDBusPendingCall call = userInter->EnableNoPasswdLogin(nopasswdLogin);
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [=] {
        if (call.isError()) {
            Q_EMIT user->nopasswdLoginChanged(user->nopasswdLogin());
        }

        Q_EMIT requestFrameAutoHide(true);
        watcher->deleteLater();
    });
}

#ifdef DCC_ENABLE_ADDOMAIN
void AccountsWorker::refreshADDomain()
{
    QProcess *process = new QProcess(this);
    process->start("/opt/pbis/bin/enum-users");

    connect(process, &QProcess::readyReadStandardOutput, this, [=] {
        QRegularExpression re("Name:\\s+(\\w+)");
        QRegularExpressionMatch match = re.match(process->readAll());
        m_userModel->setIsJoinADDomain(match.hasMatch());
    });

    connect(process, static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished), process, &QProcess::deleteLater);
}
#endif

#ifdef DCC_ENABLE_ADDOMAIN
void AccountsWorker::ADDomainHandle(const QString &server, const QString &admin, const QString &password)
{
    const bool isJoin = m_userModel->isJoinADDomain();
    int exitCode = 0;
    if (isJoin) {
        exitCode = QProcess::execute("pkexec", QStringList() << "/opt/pbis/bin/domainjoin-cli" << "leave" << "--disable" << "ssh");
    } else {
        // for safety, restart lwsmd service before join AD Domain
        QProcess::execute("pkexec", QStringList() << "/bin/systemctl" << "restart" << "lwsmd");
        exitCode = QProcess::execute("pkexec", QStringList() << "/opt/pbis/bin/domainjoin-cli" << "join" << "--disable" << "ssh" << server << admin << password);
    }

    QString message;

    if (!exitCode) {
        message = isJoin ? tr("Your host was removed from the domain server successfully")
                         : tr("Your host joins the domain server successfully");

        // Additional operation, need to initialize the user's settings
        if (!isJoin) {
            QProcess::execute("pkexec", QStringList() << "/opt/pbis/bin/config" << "UserDomainPrefix" << "ADS");
            QProcess::execute("pkexec", QStringList() << "/opt/pbis/bin/config" << "LoginShellTemplate" << "/bin/bash");
        }
        // save config
        QFile file("/etc/deepin/dde-session-ui.conf");
        if (file.open(QIODevice::Text | QIODevice::ReadOnly)) {
            qDebug() << file.copy("/tmp/.dde-session-ui.conf");
            QFile tmpFile("/tmp/.dde-session-ui.conf");
            if (tmpFile.open(QIODevice::Text | QIODevice::ReadWrite)) {
                QSettings setting("/tmp/.dde-session-ui.conf", QSettings::IniFormat);
                setting.setValue("loginPromptInput", !isJoin);
                setting.sync();
                QProcess::execute("pkexec", QStringList() << "cp" << "/tmp/.dde-session-ui.conf" << "/etc/deepin/dde-session-ui.conf");
                tmpFile.remove();
            }
        }
    } else {
        message = isJoin ? tr("Your host failed to leave the domain server")
                         : tr("Your host failed to join the domain server");
    }

    m_notifyInter->Notify("", QDateTime::currentMSecsSinceEpoch(), exitCode ? "dialog-warning" : "dialog-ok", tr("AD domain settings"), message, QStringList(), QVariantMap(), 0);
    refreshADDomain();
}
#endif

void AccountsWorker::updateUserOnlineStatus(const QList<QDBusObjectPath> paths)
{
    m_onlineUsers.clear();

    for (const QDBusObjectPath &path : paths) {
        Session tmpSession(DisplayManagerService, path.path(), QDBusConnection::systemBus());
        m_onlineUsers << tmpSession.userName();
    }

    for (User *user : m_userModel->userList()) {
        user->setOnline(m_onlineUsers.contains(user->name()));
    }

#ifdef DCC_ENABLE_ADDOMAIN
    checkADUser();
#endif
}

#ifdef DCC_ENABLE_ADDOMAIN
void AccountsWorker::checkADUser()
{
    // AD User is not in native user list, but session list have it.
    bool isADUser = false;

    QStringList userList;

    for (User *user : m_userModel->userList()) {
        userList << user->name();
    }

    for (const QString &u : m_onlineUsers) {
        if (!userList.contains(u)) {
            isADUser = true;
            break;
        }
    }

    m_userModel->setADUserLogind(isADUser);
}
#endif

CreationResult *AccountsWorker::createAccountInternal(const User *user)
{
    CreationResult *result = new CreationResult;

    // validate username
    QDBusPendingReply<bool, QString, int> reply = m_accountsInter->IsUsernameValid(user->name());
    reply.waitForFinished();
    if (reply.isError()) {
        result->setType(CreationResult::UserNameError);
        result->setMessage(reply.error().message());

        return result;
    }
    bool validation = reply.argumentAt(0).toBool();
    if (!validation) {
        result->setType(CreationResult::UserNameError);
        result->setMessage(dgettext("dde-daemon", reply.argumentAt(1).toString().toUtf8().data()));
        return result;
    }

    // validate password
    if (user->password() != user->repeatPassword()) {
        result->setType(CreationResult::PasswordMatchError);
        result->setMessage(tr("Password not match"));
        return result;
    }

    // default FullName is empty string
    QDBusObjectPath path = m_accountsInter->CreateUser(user->name(), QString(), 1);
    const QString userPath = path.path();
    if (userPath.isEmpty() || userPath.isNull()) {
        result->setType(CreationResult::UnknownError);
        result->setMessage("no method call result on CreateUser");
        return result;
    }

    AccountsUser *userDBus = new AccountsUser("com.deepin.daemon.Accounts", userPath, QDBusConnection::systemBus(), this);
    if (!userDBus->isValid()) {
        result->setType(CreationResult::UnknownError);
        result->setMessage("user dbus is still not valid.");

        return result;
    }

    //TODO(hualet): better to check all the call results.
    bool sifResult = !userDBus->SetIconFile(user->currentAvatar()).isError();
    bool spResult = !userDBus->SetPassword(cryptUserPassword(user->password())).isError();

    if (!sifResult || !spResult) {
        result->setType(CreationResult::UnknownError);
        if (!sifResult) result->setMessage("set icon file for new created user failed.");
        if (!spResult) result->setMessage("set password for new created user failed");

        return result;
    }

    return result;
}

QString AccountsWorker::cryptUserPassword(const QString &password)
{
    /*
        NOTE(kirigaya): Password is a combination of salt and crypt function.
        slat is begin with $6$, 16 byte of random values, at the end of $.
        crypt function will return encrypted values.
     */

    const QString seedchars("./0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz");
    char salt[] = "$6$................$";

    std::random_device r;
    std::default_random_engine e1(r());
    std::uniform_int_distribution<int> uniform_dist(0, seedchars.size());

    // Random access to a character in a restricted list
    for (int i = 0; i != 16; i++) {
        salt[3 + i] = seedchars.at(uniform_dist(e1)).toLatin1();
    }

#ifdef QT_DEBUG
    qDebug() << crypt(password.toUtf8().data(), salt);
#endif

    return crypt(password.toUtf8().data(), salt);
}

namespace {
dcc::accounts::User *toUser(QObject *object)
{
    return qobject_cast<dcc::accounts::User *>(object);
}
}

void dcc::accounts::AccountsWorker::setAvatarFor(QObject *user, const QString &iconPath)
{
    if (User *u = toUser(user))
        setAvatar(u, iconPath);
}

void dcc::accounts::AccountsWorker::addNewAvatarFor(QObject *user)
{
    if (User *u = toUser(user))
        addNewAvatar(u);
}

void dcc::accounts::AccountsWorker::deleteAvatarFor(QObject *user, const QString &iconPath)
{
    if (User *u = toUser(user))
        deleteUserIcon(u, iconPath);
}

void dcc::accounts::AccountsWorker::setFullnameFor(QObject *user, const QString &fullname)
{
    if (User *u = toUser(user))
        setFullname(u, fullname);
}

void dcc::accounts::AccountsWorker::deleteAccountFor(QObject *user, bool deleteHome)
{
    if (User *u = toUser(user))
        deleteAccount(u, deleteHome);
}

void dcc::accounts::AccountsWorker::setAutoLoginFor(QObject *user, bool autoLogin)
{
    if (User *u = toUser(user))
        setAutoLogin(u, autoLogin);
}

void dcc::accounts::AccountsWorker::setPasswordFor(QObject *user, const QString &oldpwd, const QString &passwd)
{
    if (User *u = toUser(user))
        setPassword(u, oldpwd, passwd);
}

QObject *dcc::accounts::AccountsWorker::newUser()
{
    User *user = new User(this);
    randomUserIcon(user);
    return user;
}

void dcc::accounts::AccountsWorker::createAccountFor(QObject *user, const QString &name,
                                                     const QString &password, const QString &repeatPassword)
{
    User *u = toUser(user);
    if (!u)
        return;
    u->setName(name);
    u->setPassword(password);
    u->setRepeatPassword(repeatPassword);
    createAccount(u);
}

void dcc::accounts::AccountsWorker::releaseUser(QObject *user)
{
    if (User *u = toUser(user))
        u->deleteLater();
}

bool dcc::accounts::AccountsWorker::strongPasswordCheck() const
{
    QSettings setting("/etc/deepin/gxde-control-center.conf", QSettings::IniFormat);
    setting.beginGroup("Password");
    return setting.value("STRONG_PASSWORD", false).toBool();
}
