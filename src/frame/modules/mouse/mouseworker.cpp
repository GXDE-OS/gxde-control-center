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

#include "dapplication.h"
#include "mouseworker.h"
#include "wayland/gxdeinput.h"
using namespace dcc;
using namespace dcc::mouse;
const QString Service = "com.deepin.daemon.InputDevices";

// gxde-wlcom uses libinput pointer accel speed in [-1, 1] while the control
// center uses a "motion factor" in [0.2, 2.8]; translate between the two.
static double factorFromWlcomSpeed(double speed)
{
    return 1.0 + speed * 1.8;
}

static double wlcomSpeedFromFactor(double factor)
{
    return qBound(-1.0, (factor - 1.0) / 1.8, 1.0);
}

MouseWorker::MouseWorker(MouseModel *model, QObject *parent)
    : QObject(parent)
    , m_dbusMouse(new Mouse(Service, "/com/deepin/daemon/InputDevice/Mouse", QDBusConnection::sessionBus(), this))
    , m_dbusTouchPad(new TouchPad(Service, "/com/deepin/daemon/InputDevice/TouchPad", QDBusConnection::sessionBus(), this))
    , m_dbusTrackPoint(new TrackPoint(Service, "/com/deepin/daemon/InputDevice/Mouse", QDBusConnection::sessionBus(), this))
    , m_dbusDevices(new InputDevices(Service, "/com/deepin/daemon/InputDevices", QDBusConnection::sessionBus(), this))
    , m_model(model)
{
    if (Dtk::Widget::DApplication::isWayland()) {
        m_dbusMouse->setTimeout(1);
        m_dbusTouchPad->setTimeout(1);
        m_dbusTrackPoint->setTimeout(1);
        m_dbusDevices->setTimeout(1);
    }

    connect(m_dbusMouse, &Mouse::ExistChanged, m_model, &MouseModel::setMouseExist);
    connect(m_dbusMouse, &Mouse::LeftHandedChanged, this, &MouseWorker::setLeftHandState);
    connect(m_dbusMouse, &Mouse::NaturalScrollChanged, this, &MouseWorker::setMouseNaturalScrollState);
    connect(m_dbusMouse, &Mouse::DoubleClickChanged, this, &MouseWorker::setDouClick);
    connect(m_dbusMouse, &Mouse::DisableTpadChanged, this, &MouseWorker::setDisTouchPad);
    connect(m_dbusMouse, &Mouse::AdaptiveAccelProfileChanged, this, &MouseWorker::setAccelProfile);
    connect(m_dbusMouse, &Mouse::MotionAccelerationChanged, this, &MouseWorker::setMouseMotionAcceleration);

    connect(m_dbusTouchPad, &TouchPad::ExistChanged, m_model, &MouseModel::setTpadExist);
    connect(m_dbusTouchPad, &TouchPad::NaturalScrollChanged, this, &MouseWorker::setTouchNaturalScrollState);
    connect(m_dbusTouchPad, &TouchPad::DisableIfTypingChanged, this, &MouseWorker::setDisTyping);
    connect(m_dbusTouchPad, &TouchPad::DoubleClickChanged, this, &MouseWorker::setDouClick);
    connect(m_dbusTouchPad, &TouchPad::MotionAccelerationChanged, this, &MouseWorker::setTouchpadMotionAcceleration);
    connect(m_dbusTouchPad, &TouchPad::TapClickChanged, this, &MouseWorker::setTapClick);
    connect(m_dbusTouchPad, &TouchPad::PalmDetectChanged, m_model, &MouseModel::setPalmDetect);
    connect(m_dbusTouchPad, &TouchPad::PalmMinWidthChanged, m_model, &MouseModel::setPalmMinWidth);
    connect(m_dbusTouchPad, &TouchPad::PalmMinZChanged, m_model, &MouseModel::setPalmMinz);

    connect(m_dbusTrackPoint, &TrackPoint::ExistChanged, m_model, &MouseModel::setRedPointExist);
    connect(m_dbusTrackPoint, &TrackPoint::MotionAccelerationChanged, this, &MouseWorker::setTrackPointMotionAcceleration);

    connect(m_dbusDevices, &InputDevices::WheelSpeedChanged, m_model, &MouseModel::setScrollSpeed);

    m_dbusMouse->setSync(false);
    m_dbusTouchPad->setSync(false);
    m_dbusTouchPad->setSync(false);
    m_dbusDevices->setSync(false);
}

void MouseWorker::active()
{
    m_dbusMouse->blockSignals(false);
    m_dbusTouchPad->blockSignals(false);
    m_dbusTrackPoint->blockSignals(false);

    init();
}

void MouseWorker::deactive()
{
    m_dbusMouse->blockSignals(true);
    m_dbusTouchPad->blockSignals(true);
    m_dbusTrackPoint->blockSignals(true);
}

void MouseWorker::init()
{
    // Under Wayland the X11 based com.deepin.daemon.InputDevices is disabled,
    // so read the values straight from gxde-wlcom instead.
    if (Dtk::Widget::DApplication::isWayland()) {
        const QStringList mice = GxdeInput::mouseDevices();
        const QStringList tpads = GxdeInput::touchpadDevices();

        m_model->setMouseExist(!mice.isEmpty());
        m_model->setTpadExist(!tpads.isEmpty());
        m_model->setRedPointExist(false);

        bool v = false;
        if (GxdeInput::getLeftHanded(mice + tpads, &v))
            setLeftHandState(v);
        if (GxdeInput::getNaturalScroll(mice, &v))
            setMouseNaturalScrollState(v);
        if (GxdeInput::getNaturalScroll(tpads, &v))
            setTouchNaturalScrollState(v);
        if (GxdeInput::getDisableWhileTyping(tpads, &v))
            setDisTyping(v);
        if (GxdeInput::getTapToClick(tpads, &v))
            setTapClick(v);

        quint32 time = 0;
        if (GxdeInput::getDoubleClickTime(mice + tpads, &time))
            setDouClick(static_cast<int>(time));

        double speed = 0.0;
        if (GxdeInput::getPointerSpeed(mice, &speed))
            setMouseMotionAcceleration(factorFromWlcomSpeed(speed));
        if (GxdeInput::getPointerSpeed(tpads, &speed))
            setTouchpadMotionAcceleration(factorFromWlcomSpeed(speed));

        if (GxdeInput::getAccelProfileAdaptive(mice, &v))
            setAccelProfile(v);

        quint32 sendEventsMode = 0;
        if (GxdeInput::getTouchpadSendEvents(tpads, &sendEventsMode))
            setDisTouchPad(sendEventsMode == 2); // DISABLED_ON_EXTERNAL_MOUSE

        bool mf = false;
        if (GxdeInput::getMouseFinderEnabled(&mf))
            setMouseFinderEnabled(mf);
        return;
    }

    setLeftHandState(m_dbusMouse->leftHanded());
    setMouseNaturalScrollState(m_dbusMouse->naturalScroll());
    setTouchNaturalScrollState(m_dbusTouchPad->naturalScroll());
    setDisTyping(m_dbusTouchPad->disableIfTyping());
    setDisTouchPad(m_dbusMouse->disableTpad());
    setTapClick(m_dbusTouchPad->tapClick());
    setDouClick(m_dbusMouse->doubleClick());
    setAccelProfile(m_dbusMouse->adaptiveAccelProfile());
    setMouseMotionAcceleration(m_dbusMouse->motionAcceleration());
    setTouchpadMotionAcceleration(m_dbusTouchPad->motionAcceleration());
    setTrackPointMotionAcceleration(m_dbusTrackPoint->motionAcceleration());

    m_model->setMouseExist(m_dbusMouse->exist());
    m_model->setTpadExist(m_dbusTouchPad->exist());
    m_model->setRedPointExist(m_dbusTrackPoint->exist());

    m_model->setPalmDetect(m_dbusTouchPad->palmDetect());
    m_model->setPalmMinWidth(m_dbusTouchPad->palmMinWidth());
    m_model->setPalmMinz(m_dbusTouchPad->palmMinZ());

    m_model->setScrollSpeed(m_dbusDevices->wheelSpeed());
}

void MouseWorker::setLeftHandState(const bool state)
{
    m_model->setLeftHandState(state);
}

void MouseWorker::setMouseNaturalScrollState(const bool state)
{
    m_model->setMouseNaturalScroll(state);
}

void MouseWorker::setTouchNaturalScrollState(const bool state)
{
    m_model->setTpadNaturalScroll(state);
}

void MouseWorker::setDisTyping(const bool state)
{
    m_model->setDisIfTyping(state);
}

void MouseWorker::setDisTouchPad(const bool state)
{
    m_model->setDisTpad(state);
}

void MouseWorker::setTapClick(const bool state)
{
    m_model->setTapClick(state);
}

void MouseWorker::setDouClick(const int &value)
{
    m_model->setDoubleSpeed(converToDoubleModel(value));
}

void MouseWorker::setMouseMotionAcceleration(const double &value)
{
    m_model->setMouseMoveSpeed(converToModelMotionAcceleration(value));
}

void MouseWorker::setAccelProfile(const bool state)
{
    m_model->setAccelProfile(state);
}

void MouseWorker::setTouchpadMotionAcceleration(const double &value)
{
    m_model->setTpadMoveSpeed(converToModelMotionAcceleration(value));
}

void MouseWorker::setTrackPointMotionAcceleration(const double &value)
{
    m_model->setRedPointMoveSpeed(converToModelMotionAcceleration(value));
}

void MouseWorker::setPalmDetect(bool palmDetect)
{
    m_dbusTouchPad->setPalmDetect(palmDetect);
}

void MouseWorker::setPalmMinWidth(int palmMinWidth)
{
    m_dbusTouchPad->setPalmMinWidth(palmMinWidth);
}

void MouseWorker::setPalmMinz(int palmMinz)
{
    m_dbusTouchPad->setPalmMinZ(palmMinz);
}

void MouseWorker::setScrollSpeed(int speed)
{
    m_dbusDevices->setWheelSpeed(speed);
}

void MouseWorker::setMouseFinderEnabled(bool enabled)
{
    m_model->setMouseFinderEnabled(enabled);
}

void MouseWorker::onMouseFinderEnabledChanged(const bool state)
{
    if (Dtk::Widget::DApplication::isWayland()) {
        GxdeInput::setMouseFinderEnabled(state);
        bool applied = state;
        if (GxdeInput::getMouseFinderEnabled(&applied)) {
            setMouseFinderEnabled(applied);
        }
        return;
    }
}

void MouseWorker::onDefaultReset()
{
    m_dbusMouse->Reset();
    m_dbusTouchPad->Reset();
    m_dbusTrackPoint->Reset();
}

void MouseWorker::onLeftHandStateChanged(const bool state)
{
    if (Dtk::Widget::DApplication::isWayland()) {
        const QStringList devices = GxdeInput::mouseDevices() + GxdeInput::touchpadDevices();
        GxdeInput::setLeftHanded(devices, state);
        bool applied = state;
        if (GxdeInput::getLeftHanded(devices, &applied)) {
            setLeftHandState(applied);
        }
        return;
    }
    m_dbusMouse->setLeftHanded(state);
    m_dbusTouchPad->setLeftHanded(state);
    m_dbusTrackPoint->setLeftHanded(state);
}

void MouseWorker::onMouseNaturalScrollStateChanged(const bool state)
{
    if (Dtk::Widget::DApplication::isWayland()) {
        const QStringList devices = GxdeInput::mouseDevices();
        GxdeInput::setNaturalScroll(devices, state);
        bool applied = state;
        if (GxdeInput::getNaturalScroll(devices, &applied)) {
            setMouseNaturalScrollState(applied);
        }
        return;
    }
    m_dbusMouse->setNaturalScroll(state);
}

void MouseWorker::onTouchNaturalScrollStateChanged(const bool state)
{
    if (Dtk::Widget::DApplication::isWayland()) {
        const QStringList devices = GxdeInput::touchpadDevices();
        GxdeInput::setNaturalScroll(devices, state);
        bool applied = state;
        if (GxdeInput::getNaturalScroll(devices, &applied)) {
            setTouchNaturalScrollState(applied);
        }
        return;
    }
    m_dbusTouchPad->setNaturalScroll(state);
}

void MouseWorker::onDisTypingChanged(const bool state)
{
    if (Dtk::Widget::DApplication::isWayland()) {
        const QStringList devices = GxdeInput::touchpadDevices();
        GxdeInput::setDisableWhileTyping(devices, state);
        bool applied = state;
        if (GxdeInput::getDisableWhileTyping(devices, &applied)) {
            setDisTyping(applied);
        }
        return;
    }
    m_dbusTouchPad->setDisableIfTyping(state);
}

void MouseWorker::onDisTouchPadChanged(const bool state)
{
    if (Dtk::Widget::DApplication::isWayland()) {
        // 2 = LIBINPUT_CONFIG_SEND_EVENTS_DISABLED_ON_EXTERNAL_MOUSE
        const QStringList devices = GxdeInput::touchpadDevices();
        const quint32 mode = state ? 2 : 0;
        GxdeInput::setTouchpadSendEvents(devices, mode);
        quint32 applied = mode;
        if (GxdeInput::getTouchpadSendEvents(devices, &applied)) {
            setDisTouchPad(applied == 2);
        }
        return;
    }
    m_dbusMouse->setDisableTpad(state);
}

void MouseWorker::onTapClick(const bool state)
{
    if (Dtk::Widget::DApplication::isWayland()) {
        const QStringList devices = GxdeInput::touchpadDevices();
        GxdeInput::setTapToClick(devices, state);
        bool applied = state;
        if (GxdeInput::getTapToClick(devices, &applied)) {
            setTapClick(applied);
        }
        return;
    }
    m_dbusTouchPad->setTapClick(state);
}

void MouseWorker::onDouClickChanged(const int &value)
{
    const int time = converToDouble(value);
    if (Dtk::Widget::DApplication::isWayland()) {
        const QStringList devices = GxdeInput::mouseDevices() + GxdeInput::touchpadDevices();
        GxdeInput::setDoubleClickTime(devices, static_cast<quint32>(time));
        quint32 applied = static_cast<quint32>(time);
        if (GxdeInput::getDoubleClickTime(devices, &applied)) {
            setDouClick(static_cast<int>(applied));
        }
        return;
    }
    m_dbusMouse->setDoubleClick(time);
    m_dbusTouchPad->setDoubleClick(time);
}

void MouseWorker::onMouseMotionAccelerationChanged(const int &value)
{
    const double factor = converToMotionAcceleration(value);
    if (Dtk::Widget::DApplication::isWayland()) {
        const QStringList devices = GxdeInput::mouseDevices();
        const double speed = wlcomSpeedFromFactor(factor);
        GxdeInput::setPointerSpeed(devices, speed);
        double applied = speed;
        if (GxdeInput::getPointerSpeed(devices, &applied)) {
            setMouseMotionAcceleration(factorFromWlcomSpeed(applied));
        }
        return;
    }
    m_dbusMouse->setMotionAcceleration(factor);
}

void MouseWorker::onAccelProfileChanged(const bool state)
{
    if (Dtk::Widget::DApplication::isWayland()) {
        const QStringList devices = GxdeInput::mouseDevices();
        GxdeInput::setAccelProfileAdaptive(devices, state);
        bool applied = state;
        if (GxdeInput::getAccelProfileAdaptive(devices, &applied)) {
            setAccelProfile(applied);
        }
        return;
    }
    m_dbusMouse->setAdaptiveAccelProfile(state);
}

void MouseWorker::onTouchpadMotionAccelerationChanged(const int &value)
{
    const double factor = converToMotionAcceleration(value);
    if (Dtk::Widget::DApplication::isWayland()) {
        const QStringList devices = GxdeInput::touchpadDevices();
        const double speed = wlcomSpeedFromFactor(factor);
        GxdeInput::setPointerSpeed(devices, speed);
        double applied = speed;
        if (GxdeInput::getPointerSpeed(devices, &applied)) {
            setTouchpadMotionAcceleration(factorFromWlcomSpeed(applied));
        }
        return;
    }
    m_dbusTouchPad->setMotionAcceleration(factor);
}

void MouseWorker::onTrackPointMotionAccelerationChanged(const int &value)
{
    if (Dtk::Widget::DApplication::isWayland()) {
        // gxde-wlcom does not expose trackpoints separately; skip.
        return;
    }
    m_dbusTrackPoint->setMotionAcceleration(converToMotionAcceleration(value));
}

int MouseWorker::converToDouble(int value)
{
    return 800 - value * 100;
}

int MouseWorker::converToDoubleModel(int value)
{
    return (800 - value) / 100;
}
//conver slider value to real value
double MouseWorker::converToMotionAcceleration(int value)
{
    switch (value) {
    case 0:
        return 2.8;
    case 1:
        return 2.3;
    case 2:
        return 1.6;
    case 3:
        return 1.0;
    case 4:
        return 0.6;
    case 5:
        return 0.3;
    case 6:
        return 0.2;
    default:
        return 1.0;
    }
}
//conver real value to slider value
int MouseWorker::converToModelMotionAcceleration(double value)
{
    if (value <= 0.2) {
        return 6;
    } else if (value <= 0.3) {
        return 5;
    } else if (value <= 0.6) {
        return 4;
    } else if (value <= 1.0) {
        return 3;
    } else if (value <= 1.6) {
        return 2;
    } else if (value <= 2.3) {
        return 1;
    } else if (value <= 3.2) {
        return 0;
    } else {
        return 3;
    }
}
