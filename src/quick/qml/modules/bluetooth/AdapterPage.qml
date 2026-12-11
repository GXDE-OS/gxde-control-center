import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// One adapter and its devices, like dcc::bluetooth::AdapterWidget.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker
    required property QtObject adapter
    readonly property var devices: adapter ? adapter.deviceList : []
    readonly property var myDevices: devices.filter(device => device.paired)
    readonly property var otherDevices: devices.filter(device => !device.paired)

    function tr(text) {
        return qsTranslate("dcc::bluetooth::AdapterWidget", text)
    }

    title: adapter ? adapter.name : ""

    // Look for devices while the page is shown.
    onShownChanged: {
        if (adapter)
            worker.setDiscovering(adapter, shown)
    }
    Component.onCompleted: {
        if (adapter && shown)
            worker.setDiscovering(adapter, true)
    }
    Component.onDestruction: {
        if (adapter)
            worker.setDiscovering(adapter, false)
    }

    // Go back when the adapter goes away.
    Connections {
        target: page.model

        function onAdpaterListChanged() {
            if (page.model.adapterList.indexOf(page.adapter) < 0)
                page.back()
        }
    }

    SettingsGroup {
        // Name, which can be edited, and the power switch, like TitleEdit.
        SettingsItem {
            implicitHeight: Math.max(DccStyle.itemHeight, nameLabel.visible ? nameLabel.implicitHeight + 16 : nameEdit.implicitHeight)

            Label {
                id: nameLabel

                x: 20
                width: Math.min(implicitWidth, parent.width - 120)
                anchors.verticalCenter: parent.verticalCenter
                visible: !nameEdit.visible
                wrapMode: Text.Wrap
                text: page.adapter ? page.adapter.name : ""
                color: DccStyle.text
                font.pixelSize: DccStyle.normalSize
            }

            TextField {
                id: nameEdit

                x: 20
                width: parent.width - 120
                anchors.verticalCenter: parent.verticalCenter
                visible: false
                onEditingFinished: {
                    if (!visible)
                        return
                    visible = false
                    if (text !== "" && text !== page.adapter.name)
                        page.worker.setAdapterAlias(page.adapter, text)
                }
            }

            IconButton {
                anchors.left: nameLabel.right
                anchors.leftMargin: 5
                anchors.verticalCenter: parent.verticalCenter
                visible: nameLabel.visible
                sourceSize: Qt.size(16, 16)
                normalSource: "qrc:/bluetooth/themes/dark/icons/edit_normal.png"
                hoverSource: "qrc:/bluetooth/themes/dark/icons/edit_hover.png"
                pressSource: "qrc:/bluetooth/themes/dark/icons/edit_press.png"
                onClicked: {
                    nameEdit.text = page.adapter.name
                    nameEdit.visible = true
                    nameEdit.forceActiveFocus()
                    nameEdit.selectAll()
                }
            }

            Switch {
                id: powerSwitch

                anchors.right: parent.right
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                checked: page.adapter && page.adapter.powered
                onToggled: {
                    page.worker.setPowered(page.adapter, checked)
                    checked = Qt.binding(() => page.adapter && page.adapter.powered)
                }
            }
        }
    }

    TipsLabel {
        visible: !powerSwitch.checked
        leftPadding: 16
        rightPadding: 10
        color: DccStyle.text
        text: page.tr("Enable bluetooth to find nearby devices (loudspeaker, keyboard, mouse)")
    }

    SettingsGroup {
        visible: powerSwitch.checked && page.myDevices.length > 0
        title: page.tr("My devices")

        Repeater {
            model: page.myDevices

            DeviceItem {
                onDetailClicked: page.push(detailComponent, { device: device })
                worker: page.worker
            }
        }
    }

    SettingsGroup {
        visible: powerSwitch.checked
        title: page.tr("Other devices")
        titleBusy: page.shown

        Repeater {
            model: page.otherDevices

            DeviceItem {
                worker: page.worker
            }
        }
    }

    Component {
        id: detailComponent

        DetailPage {
            adapter: page.adapter
            worker: page.worker
        }
    }
}
