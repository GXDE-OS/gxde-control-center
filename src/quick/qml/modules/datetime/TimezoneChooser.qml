import QtQuick
import QtQuick.Window
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Pick a time zone on the world map or by search, like TimeZoneChooser.
Window {
    id: chooser

    property bool addZone: false
    property string zone
    // Zones to pick from after a click near several of them.
    property var choices: []
    property point clickPoint

    signal confirmed(string zone)

    function tr(text) {
        return qsTranslate("dcc::datetime::TimeZoneChooser", text)
    }

    function markZone(id) {
        zone = id
        choices = []
        search.text = ""
    }

    function cancel() {
        close()
    }

    // Same size as before: the screen without the panel and the dock.
    width: Math.max(600, Screen.desktopAvailableWidth - 360 - 40)
    height: Math.max(500, Screen.desktopAvailableHeight - 70 - 40)
    x: (Screen.width - width) / 2
    y: (Screen.height - height) / 2
    flags: Qt.Dialog | Qt.FramelessWindowHint
    modality: Qt.ApplicationModal
    color: "transparent"
    title: addZone ? tr("Add Timezone") : tr("Change Timezone")

    Rectangle {
        anchors.fill: parent
        radius: 4
        color: Qt.rgba(0, 0, 0, 0.85)
        border.color: Qt.rgba(1, 1, 1, 0.1)
    }

    Shortcut {
        sequences: [StandardKey.Cancel]
        onActivated: chooser.cancel()
    }

    ToolButton {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 6
        text: "✕"
        onClicked: chooser.cancel()
    }

    Column {
        anchors.centerIn: parent
        spacing: 40

        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: chooser.title
            color: "white"
            font.pixelSize: 21
        }

        TextField {
            id: search

            anchors.horizontalCenter: parent.horizontalCenter
            width: 250
            placeholderText: qsTranslate("SearchInput", "Search")
            onAccepted: {
                const id = Timezones.findZone(text)
                if (id !== "")
                    chooser.markZone(id)
            }

            // Matching zones under the search field.
            Popup {
                y: search.height + 1
                width: search.width
                height: Math.min(list.contentHeight, 240) + 2
                visible: search.activeFocus && list.count > 0
                padding: 1

                ListView {
                    id: list

                    anchors.fill: parent
                    clip: true
                    model: Timezones.search(search.text)

                    SmoothWheel {
                        flickable: list
                    }

                    delegate: ItemDelegate {
                        required property var modelData

                        width: ListView.view.width
                        text: modelData.name
                        onClicked: {
                            chooser.markZone(modelData.zone)
                            search.focus = false
                        }
                    }
                }
            }
        }

        // The world map. Click to pick the nearest zone.
        Image {
            id: map

            readonly property real scale: Math.max(978 / Math.min(978, chooser.width - 40),
                                                   500 / Math.min(500, chooser.height - 40 - 82 - 120 - 30 - 40))
            width: 978 / scale
            height: 500 / scale
            source: "qrc:/timezone_dialog/images/timezone_map_big.png"
            sourceSize: Qt.size(width * Screen.devicePixelRatio, height * Screen.devicePixelRatio)

            readonly property var position: chooser.zone !== "" ? Timezones.position(chooser.zone) : ({})
            readonly property bool marked: position.x !== undefined

            MouseArea {
                anchors.fill: parent
                onClicked: mouse => {
                    const zones = Timezones.nearest(mouse.x, mouse.y, map.width, map.height)
                    if (zones.length === 1) {
                        chooser.markZone(zones[0])
                        return
                    }
                    chooser.clickPoint = Qt.point(mouse.x, mouse.y)
                    chooser.choices = zones
                    zoneMenu.popup(map, mouse.x, mouse.y - 10)
                }
            }

            Image {
                visible: map.marked || zoneMenu.visible
                x: (zoneMenu.visible ? chooser.clickPoint.x : map.position.x * map.width) - width / 2
                y: (zoneMenu.visible ? chooser.clickPoint.y : map.position.y * map.height) - height / 2
                source: "qrc:/timezone_dialog/images/indicator_active.png"
            }

            // Name of the zone above the dot, like TooltipPin.
            Rectangle {
                visible: map.marked && !zoneMenu.visible
                x: map.position.x * map.width - width / 2
                y: map.position.y * map.height - height - 8
                width: Math.max(60, pinLabel.implicitWidth + 20)
                height: 30
                radius: 4
                color: "white"

                Label {
                    id: pinLabel

                    anchors.centerIn: parent
                    text: chooser.zone !== "" ? Timezones.localName(chooser.zone) : ""
                    color: "black"
                }
            }

            Menu {
                id: zoneMenu

                Repeater {
                    model: chooser.choices

                    MenuItem {
                        required property string modelData

                        text: Timezones.localName(modelData)
                        onTriggered: chooser.markZone(modelData)
                    }
                }
            }
        }

        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 10

            Button {
                width: 250
                text: chooser.tr("Cancel")
                onClicked: chooser.cancel()
            }

            Button {
                width: 250
                text: chooser.tr("Confirm")
                enabled: chooser.zone !== ""
                onClicked: {
                    chooser.confirmed(chooser.zone)
                    chooser.close()
                }
            }
        }
    }
}
