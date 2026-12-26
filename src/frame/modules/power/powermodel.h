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

#ifndef POWERMODEL_H
#define POWERMODEL_H

#include <QObject>

namespace dcc {
namespace power {

class PowerWorker;
class PowerModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool screenBlackLock READ screenBlackLock NOTIFY screenBlackLockChanged)
    Q_PROPERTY(bool sleepLock READ sleepLock NOTIFY sleepLockChanged)
    Q_PROPERTY(bool lidPresent READ lidPresent NOTIFY lidPresentChanged)
    Q_PROPERTY(bool sleepOnLidClose READ sleepOnLidClose NOTIFY sleepOnLidCloseChanged)
    Q_PROPERTY(int screenBlackDelayOnPower READ screenBlackDelayOnPower NOTIFY screenBlackDelayChangedOnPower)
    Q_PROPERTY(int lockDelayOnPower READ lockDelayOnPower NOTIFY lockDelayChangedOnPower)
    Q_PROPERTY(int sleepDelayOnPower READ sleepDelayOnPower NOTIFY sleepDelayChangedOnPower)
    Q_PROPERTY(int screenBlackDelayOnBattery READ screenBlackDelayOnBattery NOTIFY screenBlackDelayChangedOnBattery)
    Q_PROPERTY(int lockDelayOnBattery READ lockDelayOnBattery NOTIFY lockDelayChangedOnBattery)
    Q_PROPERTY(int sleepDelayOnBattery READ sleepDelayOnBattery NOTIFY sleepDelayChangedOnBattery)
#ifndef DCC_DISABLE_POWERSAVE
    Q_PROPERTY(bool autoPowerSaveMode READ autoPowerSaveMode NOTIFY autoPowerSavingModeChanged)
    Q_PROPERTY(bool powerSaveMode READ powerSaveMode NOTIFY powerSaveModeChanged)
#endif
    Q_PROPERTY(bool haveBettary READ haveBettary NOTIFY haveBettaryChanged)

    friend class PowerWorker;

public:
    explicit PowerModel(QObject *parent = 0);

    inline bool screenBlackLock() const { return m_screenBlackLock; }
    void setScreenBlackLock(const bool lock);

    inline bool sleepLock() const { return m_sleepLock; }
    void setSleepLock(bool sleepLock);

    inline bool lidPresent() const { return m_lidPresent; }
    void setLidPresent(bool lidPresent);

    inline int screenBlackDelayOnPower() const { return m_screenBlackDelayOnPower; }
    void setScreenBlackDelayOnPower(const int screenBlackDelayOnPower);

    inline int lockDelayOnPower() const { return m_lockDelayOnPower; }
    void setLockDelayOnPower(const int lockDelayOnPower);

    inline int sleepDelayOnPower() const { return m_sleepDelayOnPower; }
    void setSleepDelayOnPower(const int sleepDelayOnPower);

    inline int screenBlackDelayOnBattery() const { return m_screenBlackDelayOnBattery; }
    void setScreenBlackDelayOnBattery(const int screenBlackDelayOnBattery);

    inline int lockDelayOnBattery() const { return m_lockDelayOnBattery; }
    void setLockDelayOnBattery(const int lockDelayOnBattery);

    inline int sleepDelayOnBattery() const { return m_sleepDelayOnBattery; }
    void setSleepDelayOnBattery(const int sleepDelayOnBattery);

    inline bool sleepOnLidClose() const { return m_sleepOnLidClose; }
    void setSleepOnLidClose(bool sleepOnLidClose);

#ifndef DCC_DISABLE_POWERSAVE
    inline bool autoPowerSaveMode() const { return m_autoPowerSaveMode; }
    void setAutoPowerSaveMode(bool autoPowerSaveMode);

    inline bool powerSaveMode() const { return m_powerSaveMode; }
    void setPowerSaveMode(bool powerSaveMode);
#endif

    inline bool haveBettary() const { return m_haveBettary; }
    void setHaveBettary(bool haveBettary);

Q_SIGNALS:
    void sleepLockChanged(const bool sleepLock);
    void screenBlackLockChanged(const bool screenBlackLock);
    void lidPresentChanged(const bool lidPresent);
    void sleepOnLidCloseChanged(const bool sleepOnLidClose);
    void screenBlackDelayChangedOnPower(const int screenBlackDelay);
    void lockDelayChangedOnPower(const int lockDelay);
    void sleepDelayChangedOnPower(const int sleepDelay);
    void screenBlackDelayChangedOnBattery(const int screenBlackDelay);
    void lockDelayChangedOnBattery(const int lockDelay);
    void sleepDelayChangedOnBattery(const int sleepDelay);
#ifndef DCC_DISABLE_POWERSAVE
    void autoPowerSavingModeChanged(bool autoPowerSaveMode);
    void powerSaveModeChanged(bool powerSaveMode);
#endif
    void haveBettaryChanged(bool haveBettary);

private:
    bool m_lidPresent;
    bool m_sleepOnLidClose;
    bool m_screenBlackLock;
    bool m_sleepLock;
    int m_screenBlackDelayOnPower;
    int m_lockDelayOnPower;
    int m_sleepDelayOnPower;
    int m_screenBlackDelayOnBattery;
    int m_lockDelayOnBattery;
    int m_sleepDelayOnBattery;
#ifndef DCC_DISABLE_POWERSAVE
    bool m_autoPowerSaveMode;
    bool m_powerSaveMode;
#endif
    bool m_haveBettary;
};

}
}


#endif // POWERMODEL_H
