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

#ifndef KEYBOARDWORK_H
#define KEYBOARDWORK_H

#include <QObject>
#include "indexmodel.h"
#include "shortcutmodel.h"
#include "keyboardmodel.h"
#include "wayland/gxdeinput.h"
#include <com_deepin_daemon_inputdevice_keyboard.h>
#include <com_deepin_daemon_langselector.h>
#include <com_deepin_daemon_keybinding.h>


namespace dcc {
namespace keyboard{
using KeyboardInter = com::deepin::daemon::inputdevice::Keyboard;
using LangSelector = com::deepin::daemon::LangSelector;
using KeybingdingInter = com::deepin::daemon::Keybinding;

class KeyboardWorker : public QObject
{
    Q_OBJECT

public:
    explicit KeyboardWorker(KeyboardModel* model, QObject *parent = 0);
    enum Modifier {
        control = 1,
        super = 2,
        alt = 4,
        shift = 8
    };

    Q_INVOKABLE void resetAll();

    void setShortcutModel(ShortcutModel * model);

    Q_INVOKABLE void refreshShortcut();

#ifndef DCC_DISABLE_LANGUAGE
    Q_INVOKABLE void refreshLang();
#endif

    inline QList<MetaData> getDatas() {return m_metaDatas;}
    inline QList<QString> getLetters() {return m_letters;}

    void modifyShortcutEdit(ShortcutInfo* info);
    Q_INVOKABLE void addCustomShortcut(const QString& name, const QString& command, const QString& accels);
    void modifyCustomShortcut(ShortcutInfo *info);

    void grabScreen();
    bool checkAvaliable(const QString& key);
    void delShortcut(ShortcutInfo *info);

    Q_INVOKABLE void setRepeatDelay(int value);
    Q_INVOKABLE void setRepeatInterval(int value);
    void setModelRepeatDelay(int value);
    void setModelRepeatInterval(int value);

    Q_INVOKABLE void setNumLock(bool value);
    Q_INVOKABLE void setCapsLock(bool value);
    void active();
    void deactive();
    bool keyOccupy(const QStringList &list);

    // For QML: shortcuts are found by id and type.
    // Empty id grabs keys for a shortcut that does not exist yet.
    Q_INVOKABLE void grabKeyFor(const QString &id, int type);
    // replaceId names a shortcut to clear first, when the keys clash.
    Q_INVOKABLE void saveShortcutFor(const QString &id, int type, const QString &accels,
                                     const QString &replaceId = QString(), int replaceType = 0);
    Q_INVOKABLE void saveCustomShortcutFor(const QString &id, int type, const QString &name,
                                           const QString &command, const QString &accels,
                                           const QString &replaceId = QString(), int replaceType = 0);
    Q_INVOKABLE void disableShortcutFor(const QString &id, int type);
    Q_INVOKABLE void deleteShortcutFor(const QString &id, int type);
#ifndef DCC_DISABLE_KBLAYOUT
    // Layouts not added yet: [{key, text, section}], with letter
    // sections in Chinese.
    Q_INVOKABLE QVariantList layoutChoices();
    Q_INVOKABLE QStringList layoutLetters() const { return m_letters; }
#endif

#ifndef DCC_DISABLE_KBLAYOUT
    Q_INVOKABLE void onRefreshKBLayout();
#endif

Q_SIGNALS:
    void KeyEvent(bool in0, const QString &in1);
    void searchChangd(ShortcutInfo* info, const QString& key);
    void removed(const QString &id, int type);
    void requestSetAutoHide(const bool visible);
    void onDatasChanged(QList<MetaData> datas);
    void onLettersChanged(QList<QString> letters);

public Q_SLOTS:
#ifndef DCC_DISABLE_LANGUAGE
    void setLang(const QString& value);
#endif
    void setLayout(const QString& value);
    void addUserLayout(const QString& value);
    void delUserLayout(const QString& value);
    void onRequestShortcut(QDBusPendingCallWatcher* watch);
    void onAdded(const QString&in0, int in1);
    void onDisableShortcut(ShortcutInfo* info);
    void onAddedFinished(QDBusPendingCallWatcher *watch);
    void onLocalListsFinished(QDBusPendingCallWatcher *watch);
    void onSetSwitchKBLayout(int value);
#ifndef DCC_DISABLE_KBLAYOUT
    void onLayoutListsFinished(QDBusPendingCallWatcher *watch);
    void onUserLayout(const QStringList &list);
    void onUserLayoutFinished(QDBusPendingCallWatcher *watch);
    void onCurrentLayout(const QString &value);
    void onCurrentLayoutFinished(QDBusPendingCallWatcher *watch);
    void onPinyin();
    void append(const MetaData& md);
#endif

#ifndef DCC_DISABLE_LANGUAGE
    void onLangSelectorServiceFinished();
#endif

    void onShortcutChanged(const QString &id, int type);
    void onGetShortcutFinished(QDBusPendingCallWatcher *watch);
    void updateKey(ShortcutInfo *info);

    void cleanShortcutSlef(const QString &id, const int type, const QString &shortcut);
    void setNewCustomShortcut(const QString &id, const QString &name, const QString &command, const QString &accles);
    void onConflictShortcutCleanFinished(QDBusPendingCallWatcher *watch);
    void onShortcutCleanFinished(QDBusPendingCallWatcher *watch);
    void onCustomConflictCleanFinished(QDBusPendingCallWatcher *w);

    // key capture result delivered by gxde-wlcom under Wayland
    void onWlcomKeyEvent(bool pressed, const QString &shortcut);
    void onWlcomKeymapGroupChanged(const QString &device, uint group);

private:
    void refreshWaylandLayouts();
    void applyWaylandLayouts();
    void saveWaylandLayouts();

    int converToDBusDelay(int value);
    int converToModelDelay(int value);
    int converToDBusInterval(int value);
    int converToModelInterval(int value);

private:
    QList<MetaData> m_datas;
    QList<MetaData> m_metaDatas;
    QList<QString> m_letters;
    int m_delayValue;
    int m_speedValue;
    KeyboardModel* m_model;
    KeyboardInter* m_keyboardInter;
#ifndef DCC_DISABLE_LANGUAGE
    LangSelector* m_langSelector;
#endif
    KeybingdingInter* m_keybindInter;
    ShortcutModel *m_shortcutModel;
    QStringList m_waylandLayouts;
    GxdeInput::Keymap m_waylandKeymap;
    int m_waylandSwitch = 0;
    int m_waylandGroup = 0;
};
}
}
#endif // KEYBOARDWORK_H
