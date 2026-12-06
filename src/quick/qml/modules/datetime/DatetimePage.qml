import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Time and Date, like dcc::datetime::Datetime.
ModulePage {
    id: page

    readonly property QtObject model: objects.model
    readonly property QtObject worker: objects.worker
    readonly property bool hasTimezone: model.systemTimeZoneId !== undefined
    // User zones other than the system zone.
    readonly property var otherZones: model.userZones.filter(zone => zone.name !== Timezones.currentZone()
                                                             && zone.name !== model.systemTimeZoneId)
    property TimezoneChooser chooser: null

    function tr(text) {
        return qsTranslate("dcc::datetime::Datetime", text)
    }

    function openChooser(add) {
        if (!chooser)
            chooser = chooserComponent.createObject(page)
        if (chooser.visible)
            return

        page.host.holdFrame(true)
        chooser.addZone = add
        chooser.markZone(add ? "" : Timezones.currentZone())
        chooser.show()
        chooser.raise()
        chooser.requestActivate()
    }

    title: tr("Time and Date")

    Component.onDestruction: {
        if (chooser && chooser.visible)
            page.host.holdFrame(false)
    }

    SettingsGroup {
        ClockItem {
            offset: page.model.currentZoneOffset
        }

        NextPageItem {
            visible: page.hasTimezone
            title: page.tr("Change System Timezone")
            value: page.hasTimezone ? Timezones.localName(page.model.systemTimeZoneId) : ""
            onClicked: page.openChooser(false)
        }
    }

    SettingsGroup {
        SwitchItem {
            title: page.tr("Auto-Sync")
            checked: page.model.ntp
            onToggled: checked => page.worker.setNTP(checked)
        }

        NextPageItem {
            title: page.tr("Time Settings")
            onClicked: page.push(dateSettingsComponent)
        }
    }

    SettingsGroup {
        visible: page.hasTimezone && page.otherZones.length > 0

        SettingsHead {
            id: zoneHead

            title: page.tr("Timezone List")
        }

        Repeater {
            model: page.otherZones

            TimezoneItem {
                required property var modelData

                zone: modelData
                editing: zoneHead.editing
                onRemoveClicked: page.worker.removeUserTimeZoneByName(modelData.name)
            }
        }
    }

    Button {
        visible: page.hasTimezone
        width: parent.width
        text: page.tr("Add Timezone")
        onClicked: page.openChooser(true)
    }

    Component {
        id: dateSettingsComponent

        DateSettingsPage {
            model: page.model
            worker: page.worker
        }
    }

    Component {
        id: chooserComponent

        TimezoneChooser {
            onConfirmed: zone => {
                if (addZone)
                    page.worker.addUserTimeZone(zone)
                else
                    page.worker.setTimezone(zone)
            }
            onVisibleChanged: {
                if (!visible)
                    page.host.holdFrame(false)
            }
        }
    }
}
