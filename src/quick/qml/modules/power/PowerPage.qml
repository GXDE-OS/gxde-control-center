import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Power Management, like dcc::power::PowerWidget.
ModulePage {
    id: page

    readonly property QtObject model: objects.model
    readonly property QtObject worker: objects.worker
    readonly property bool hasPowerSave: model.powerSaveMode !== undefined
    readonly property var annotations: ["1m", "5m", "10m", "15m", "30m", "1h", tr("Never")]

    function tr(text) {
        return qsTranslate("dcc::power::PowerWidget", text)
    }

    function delayText(delay) {
        switch (delay) {
        case 1: return tr("1 Minute")
        case 2: return tr("%1 Minutes").arg(5)
        case 3: return tr("%1 Minutes").arg(10)
        case 4: return tr("%1 Minutes").arg(15)
        case 5: return tr("%1 Minutes").arg(30)
        case 6: return tr("1 Hour")
        case 7: return tr("Never")
        default: return tr("%1 Minutes").arg(15)
        }
    }

    title: tr("Power Management")

    SettingsGroup {
        visible: page.hasPowerSave && page.model.haveBettary

        SwitchItem {
            title: page.tr("Power Saving Mode")
            checked: !!page.model.powerSaveMode
            onToggled: checked => page.worker.setEnablePowerSave(checked)
        }

        SwitchItem {
            title: page.tr("Auto Mode Switch")
            checked: !!page.model.autoPowerSaveMode
            onToggled: checked => page.worker.setAutoEnablePowerSave(checked)
        }
    }

    SettingsGroup {
        title: page.tr("Plugged in")

        SliderItem {
            title: page.tr("Lock screen after")
            from: 1
            to: 7
            annotations: page.annotations
            value: page.model.lockDelayOnPower
            valueText: page.delayText(pressed ? sliderValue : value)
            onMoved: value => page.worker.setLockDelayOnPower(value)
        }

        SliderItem {
            title: page.tr("Monitor will suspend after")
            from: 1
            to: 7
            annotations: page.annotations
            value: page.model.screenBlackDelayOnPower
            valueText: page.delayText(pressed ? sliderValue : value)
            onMoved: value => page.worker.setScreenBlackDelayOnPower(value)
        }

        SliderItem {
            title: page.tr("Computer will suspend after")
            from: 1
            to: 7
            annotations: page.annotations
            value: page.model.sleepDelayOnPower
            valueText: page.delayText(pressed ? sliderValue : value)
            onMoved: value => page.worker.setSleepDelayOnPower(value)
        }
    }

    SettingsGroup {
        title: page.tr("On battery")
        visible: page.model.haveBettary

        SliderItem {
            title: page.tr("Lock screen after")
            from: 1
            to: 7
            annotations: page.annotations
            value: page.model.lockDelayOnBattery
            valueText: page.delayText(pressed ? sliderValue : value)
            onMoved: value => page.worker.setLockDelayOnBattery(value)
        }

        SliderItem {
            title: page.tr("Monitor will suspend after")
            from: 1
            to: 7
            annotations: page.annotations
            value: page.model.screenBlackDelayOnBattery
            valueText: page.delayText(pressed ? sliderValue : value)
            onMoved: value => page.worker.setScreenBlackDelayOnBattery(value)
        }

        SliderItem {
            title: page.tr("Computer will suspend after")
            from: 1
            to: 7
            annotations: page.annotations
            value: page.model.sleepDelayOnBattery
            valueText: page.delayText(pressed ? sliderValue : value)
            onMoved: value => page.worker.setSleepDelayOnBattery(value)
        }
    }

    SettingsGroup {
        SwitchItem {
            title: page.tr("Password required to wake up the monitor")
            checked: page.model.screenBlackLock
            onToggled: checked => page.worker.setScreenBlackLock(checked)
        }

        SwitchItem {
            title: page.tr("Password required to wake up the computer")
            checked: page.model.sleepLock
            onToggled: checked => page.worker.setSleepLock(checked)
        }
    }

    SettingsGroup {
        visible: page.model.lidPresent

        SwitchItem {
            title: page.tr("Suspend on lid close")
            checked: page.model.sleepOnLidClose
            onToggled: checked => page.worker.setSleepOnLidClosed(checked)
        }
    }
}
