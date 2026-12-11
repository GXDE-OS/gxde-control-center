import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Wireless projection on one link, like dcc::display::MiracastPage.
SubPage {
    id: page

    required property QtObject miracastModel
    required property QtObject miracastWorker
    required property string path
    readonly property QtObject device: miracastModel.deviceModel(path)
    readonly property var sinks: device ? device.sinks : []
    // Looking for devices, for one minute at most.
    property bool scanning: false
    // Sink paths we started to connect.
    property var connecting: ({})

    function tr(text) {
        return qsTranslate("dcc::display::MiracastPage", text)
    }

    function refresh() {
        miracastWorker.setLinkScanningFor(path, true)
        scanning = true
        scanTimer.restart()
    }

    title: qsTranslate("dcc::display::DisplayModule", "Wireless Screen Projection")

    Component.onCompleted: {
        if (!device)
            Qt.callLater(back)
    }

    // The link went away.
    Connections {
        target: page.miracastModel

        function onLinksChanged() {
            if (page.miracastModel.linkPaths.indexOf(page.path) < 0)
                page.back()
        }
    }

    Connections {
        target: page.device

        function onAddSink() {
            page.scanning = false
            scanTimer.stop()
        }

        function onSinksChanged() {
            page.connecting = {}
        }
    }

    Timer {
        id: scanTimer

        interval: 60 * 1000
        onTriggered: {
            page.miracastWorker.setLinkScanningFor(page.path, false)
            page.scanning = false
        }
    }

    SettingsGroup {
        SwitchItem {
            title: page.title
            checked: page.device ? page.device.managed : false
            onToggled: checked => {
                page.miracastWorker.setLinkEnabledFor(page.path, checked)
                if (checked) {
                    page.scanning = true
                    scanTimer.restart()
                } else {
                    page.scanning = false
                    scanTimer.stop()
                }
            }
        }
    }

    TipsLabel {
        visible: page.device && !page.device.managed
        text: page.tr("WIFI will be disconnected when screen projection is enabled")
    }

    SettingsGroup {
        visible: page.device && page.device.managed && page.sinks.length > 0 && !page.scanning
        title: page.tr("Device List")

        Repeater {
            model: page.sinks

            SettingsItem {
                id: sinkItem

                required property var modelData

                hoverHighlight: true
                implicitHeight: Math.max(DccStyle.itemHeight, Math.max(nameLabel.implicitHeight, statusLabel.implicitHeight) + 16)

                Label {
                    id: nameLabel

                    x: 20
                    width: parent.width - x - Math.max(100, statusLabel.width + 20)
                    anchors.verticalCenter: parent.verticalCenter
                    wrapMode: Text.Wrap
                    text: sinkItem.modelData.name
                    color: DccStyle.text
                    font.pixelSize: DccStyle.normalSize
                }

                // Connected, or a disconnect button on hover, like
                // ConnectWidget.
                Label {
                    id: statusLabel

                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    width: Math.min(implicitWidth, parent.width * 0.4)
                    anchors.verticalCenter: parent.verticalCenter
                    wrapMode: Text.Wrap
                    visible: sinkItem.modelData.connected && !sinkItem.hovered
                    text: qsTranslate("dcc::widgets::ConnectWidget", "Connected")
                    color: DccStyle.tips
                    font.pixelSize: DccStyle.normalSize
                }

                IconButton {
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    visible: sinkItem.modelData.connected && sinkItem.hovered
                    sourceSize: Qt.size(22, 22)
                    normalSource: "qrc:/display/themes/dark/icons/disconnect.png"
                    hoverSource: "qrc:/display/themes/dark/icons/disconnect_hover.png"
                    pressSource: "qrc:/display/themes/dark/icons/disconnect_press.png"
                    onClicked: page.miracastWorker.disconnectSinkFrom(sinkItem.modelData.path)
                }

                BusyIndicator {
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    width: 22
                    height: 22
                    visible: !sinkItem.modelData.connected && page.connecting[sinkItem.modelData.path] === true
                    running: visible
                }

                TapHandler {
                    enabled: !sinkItem.modelData.connected
                    onTapped: {
                        const map = Object.assign({}, page.connecting)
                        map[sinkItem.modelData.path] = true
                        page.connecting = map
                        page.miracastWorker.connectSinkTo(sinkItem.modelData.path)
                    }
                }
            }
        }
    }

    Button {
        visible: page.device && page.device.managed && page.sinks.length > 0
                 && !page.scanning && !page.device.connected
        width: parent.width
        text: page.tr("Refresh")
        onClicked: page.refresh()
    }

    // Searching, or nothing found, like MiracastNoDeviceWidget.
    Rectangle {
        visible: page.device && page.device.managed && (page.sinks.length === 0 || page.scanning)
        width: parent.width
        height: noDevice.implicitHeight + 50
        radius: 4
        color: Qt.rgba(254 / 255, 254 / 255, 254 / 255, 0.13)

        Column {
            id: noDevice

            y: 30
            width: parent.width
            spacing: 6

            BusyIndicator {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: page.scanning
                running: visible
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: page.scanning ? qsTranslate("dcc::display::MiracastNoDeviceWidget", "Scanning devices, please wait...")
                                    : qsTranslate("dcc::display::MiracastNoDeviceWidget", "No available device found")
                color: DccStyle.text
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !page.scanning
                text: qsTranslate("dcc::display::MiracastNoDeviceWidget", "Refresh")
                onClicked: page.refresh()
            }
        }
    }
}
