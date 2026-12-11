import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// One device, like dcc::bluetooth::DeviceSettingsItem.
SettingsItem {
    id: item

    required property QtObject modelData
    readonly property QtObject device: modelData
    required property QtObject worker
    // Short spin after a click on a connected device.
    property bool clickLoading: false
    // StateAvailable is 1, StateConnected is 2.
    readonly property bool loading: device.connecting || device.state === 1 || clickLoading

    signal detailClicked()

    function tr(text) {
        return qsTranslate("dcc::bluetooth::DeviceSettingsItem", text)
    }

    hoverHighlight: true
    implicitHeight: Math.max(DccStyle.itemHeight, nameLabel.implicitHeight + 16,
                             statusLabel.visible ? statusLabel.implicitHeight + 16 : 0, right.implicitHeight)

    TapHandler {
        onTapped: {
            if (item.device.state !== 2) {
                item.worker.connectTo(item.device)
            } else {
                item.clickLoading = true
                stopTimer.restart()
            }
        }
    }

    Timer {
        id: stopTimer

        interval: 1000
        onTriggered: item.clickLoading = false
    }

    Label {
        id: nameLabel

        x: 20
        width: parent.width - x - right.width - 20
        anchors.verticalCenter: parent.verticalCenter
        wrapMode: Text.Wrap
        text: item.device.name
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
    }

    Row {
        id: right

        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        spacing: 4

        Label {
            id: statusLabel

            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(implicitWidth, item.width * 0.4)
            wrapMode: Text.Wrap
            visible: item.device.paired && !item.loading
            text: item.device.state === 2 ? item.tr("Connected") : item.tr("Not connected")
            color: DccStyle.text
            font.pixelSize: DccStyle.normalSize
        }

        BusyIndicator {
            anchors.verticalCenter: parent.verticalCenter
            width: 24
            height: 24
            visible: item.loading
            running: visible
        }

        IconButton {
            anchors.verticalCenter: parent.verticalCenter
            visible: item.device.paired
            sourceSize: Qt.size(16, 16)
            normalSource: DccStyle.icons + "enter_details_normal.svg"
            hoverSource: DccStyle.icons + "enter_details_hover.svg"
            pressSource: DccStyle.icons + "enter_details_press.svg"
            onClicked: item.detailClicked()
        }
    }
}
