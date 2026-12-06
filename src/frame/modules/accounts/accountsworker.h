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

#ifndef ACCOUNTSWORKER_H
#define ACCOUNTSWORKER_H

#include <QObject>

#include <com_deepin_daemon_accounts.h>
#include <com_deepin_daemon_accounts_user.h>
#include <org_freedesktop_displaymanager.h>
#include <org_freedesktop_displaymanager_session.h>

#ifdef DCC_ENABLE_ADDOMAIN
#include <org_freedesktop_notifications.h>
#endif

#include "user.h"
#include "usermodel.h"
#include "creationresult.h"

using Accounts = com::deepin::daemon::Accounts;
using AccountsUser = com::deepin::daemon::accounts::User;
using CreationResult = dcc::accounts::CreationResult;

using DisplayManager = org::freedesktop::DisplayManager;
using Session = org::freedesktop::displaymanager::Session;

#ifdef DCC_ENABLE_ADDOMAIN
using Notifications = org::freedesktop::Notifications;
#endif

namespace dcc {
namespace accounts {

class AccountsWorker : public QObject
{
    Q_OBJECT

public:
    explicit AccountsWorker(UserModel * userList, QObject *parent = 0);

    void active();

Q_SIGNALS:
    void requestFrameAutoHide(const bool autoHide) const;
    void accountCreationFinished(CreationResult *result) const;
    void accountFullNameChangeFinished() const;

public Q_SLOTS:
    void randomUserIcon(User *user);
    void createAccount(const User *user);

    void addNewAvatar(User *user);
    void setAvatar(User *user, const QString &iconPath);
    void setFullname(User *user, const QString &fullname);
    void deleteAccount(User *user, const bool deleteHome);
    void setAutoLogin(User *user, const bool autoLogin);
    void onUserListChanged(const QStringList &userList);
    void setPassword(User *user, const QString &oldpwd, const QString &passwd);
    void deleteUserIcon(User *user, const QString &iconPath);
    void setNopasswdLogin(User *user, const bool nopasswdLogin);

#ifdef DCC_ENABLE_ADDOMAIN
    void refreshADDomain();
    void ADDomainHandle(const QString &server, const QString &admin, const QString &password);
#endif
    void addUser(const QString &userPath);
    void removeUser(const QString &userPath);

public:
    // For QML, which passes users as QObject.
    Q_INVOKABLE void setAvatarFor(QObject *user, const QString &iconPath);
    Q_INVOKABLE void addNewAvatarFor(QObject *user);
    Q_INVOKABLE void deleteAvatarFor(QObject *user, const QString &iconPath);
    Q_INVOKABLE void setFullnameFor(QObject *user, const QString &fullname);
    Q_INVOKABLE void deleteAccountFor(QObject *user, bool deleteHome);
    Q_INVOKABLE void setAutoLoginFor(QObject *user, bool autoLogin);
    Q_INVOKABLE void setPasswordFor(QObject *user, const QString &oldpwd, const QString &passwd);
    // A new user with a random avatar, for the create page.
    Q_INVOKABLE QObject *newUser();
    Q_INVOKABLE void createAccountFor(QObject *user, const QString &name,
                                      const QString &password, const QString &repeatPassword);
    Q_INVOKABLE void releaseUser(QObject *user);
    // STRONG_PASSWORD in /etc/deepin/gxde-control-center.conf.
    Q_INVOKABLE bool strongPasswordCheck() const;

private Q_SLOTS:
    void updateUserOnlineStatus(const QList<QDBusObjectPath> paths);

#ifdef DCC_ENABLE_ADDOMAIN
    void checkADUser();
#endif

private:
    AccountsUser *userInter(const QString &userName) const;
    CreationResult *createAccountInternal(const User *user);
    QString cryptUserPassword(const QString &password);
    QString gxdmAutoLoginUser() const;
    void refreshGxdmAutoLoginState();

private:
    Accounts *m_accountsInter;
#ifdef DCC_ENABLE_ADDOMAIN
    Notifications *m_notifyInter;
#endif
    QSet<QString> m_userSet;
    QMap<User *, AccountsUser *> m_userInters;
    QString m_currentUserName;
    DisplayManager *m_dmInter;
    QStringList m_onlineUsers;
    UserModel *m_userModel;
    bool m_usingGxdm;
};

}   // namespace accounts
}   // namespace dcc

#endif // ACCOUNTSWORKER_H
