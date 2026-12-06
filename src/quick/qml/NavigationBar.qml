/*
 * Copyright (C) 2026 CharOfString <charofstring.cc>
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

import QtQuick
import QtQuick.Effects
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Module bar on the left of All Settings, like the old NavigationBar.
Item {
    id: bar

    required property ModuleHost moduleHost
    property string currentModule

    signal moduleClicked(string module)

    // One highlight that slides to the checked button. The edge in front
    // moves first and the other one follows, so it stretches on the way.
    Rectangle {
        id: indicator

        readonly property Item button: {
            const index = bar.moduleHost.moduleNames.indexOf(bar.currentModule)
            return repeater.count > 0 && index >= 0 ? repeater.itemAt(index) : null
        }
        readonly property real targetY: button ? column.y + button.y : 0
        property real topEdge: 0
        property real bottomEdge: 0
        property bool down: false
        // No slide the first time, it would come from the top.
        property bool placed: false

        function place() {
            if (!button || !button.visible) {
                placed = false
                return
            }

            down = targetY > topEdge
            if (!placed) {
                topBehavior.enabled = false
                bottomBehavior.enabled = false
            }
            topEdge = targetY
            bottomEdge = targetY + button.height
            topBehavior.enabled = true
            bottomBehavior.enabled = true
            placed = true
        }

        x: 10
        y: topEdge
        width: bar.width - 20
        height: bottomEdge - topEdge
        radius: 4
        visible: placed
        color: Qt.rgba(1, 1, 1, 0.3)

        onTargetYChanged: place()
        onButtonChanged: place()

        Behavior on topEdge {
            id: topBehavior

            NumberAnimation {
                duration: indicator.down ? 300 : 180
                easing.type: Easing.OutCubic
            }
        }

        Behavior on bottomEdge {
            id: bottomBehavior

            NumberAnimation {
                duration: indicator.down ? 180 : 300
                easing.type: Easing.OutCubic
            }
        }
    }

    Column {
        id: column

        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        spacing: 20

        Repeater {
            id: repeater

            model: bar.moduleHost.moduleNames

            delegate: ImageButton {
                id: button

                required property string modelData

                width: bar.width
                height: 34
                visible: !bar.moduleHost.hiddenModules.includes(modelData)
                checked: bar.currentModule === modelData

                // The checked icon fades in over the normal one.
                contentItem: Item {
                    Image {
                        anchors.centerIn: parent
                        opacity: 1 - checkedIcon.opacity
                        source: "qrc:/%1/themes/dark/icons/nav_%1_normal.svg".arg(button.modelData)
                    }

                    Image {
                        id: checkedIcon

                        anchors.centerIn: parent
                        opacity: button.checked ? 1 : 0
                        source: "qrc:/%1/themes/dark/icons/nav_%1.svg".arg(button.modelData)

                        Behavior on opacity {
                            NumberAnimation { duration: 200 }
                        }
                    }
                }

                // Hover only. The checked one is the indicator above.
                // 10 px on each side, like the old qss.
                background: Rectangle {
                    x: 10
                    width: button.width - 20
                    height: button.height
                    radius: 4
                    color: Qt.rgba(1, 1, 1, button.hovered && !button.checked ? 0.15 : 0)

                    Behavior on color {
                        ColorAnimation { duration: 150 }
                    }
                }

                onClicked: bar.moduleClicked(modelData)
                onHoveredChanged: {
                    if (hovered)
                        tip.showFor(button)
                    else if (tip.target === button)
                        tip.close()
                }
            }
        }
    }

    // On hover, show the module name left of the panel. A plain tool tip
    // window: a Popup window grabs the pointer on Wayland, so the button
    // loses hover and the tip closes at once. And Qt does not know where a
    // layer-shell surface is, so a Quick popup moves itself back onto the
    // screen. This window is only placed relative to the panel.
    Window {
        id: tip

        property Item target
        // Room around the bubble for the shadow.
        readonly property int shadowSpace: 20
        // Gap between the arrow and the button.
        readonly property int gap: 2

        function showFor(button) {
            // Moving between buttons: no slide, it would flicker.
            const moving = visible
            // A shown popup can't always move on Wayland, so show it again.
            hide()
            target = button
            label.text = bar.moduleHost.displayName(button.modelData)

            const pos = bar.mapToGlobal(0, button.mapToItem(bar, 0, 0).y)
            x = pos.x - width + shadowSpace - gap
            y = pos.y + (button.height - height) / 2

            showAnimation.stop()
            body.opacity = moving ? 1 : 0
            body.anchors.horizontalCenterOffset = moving ? 0 : -6
            show()
            if (!moving)
                showAnimation.start()
        }

        function close() {
            showAnimation.stop()
            hide()
            target = null
        }

        transientParent: bar.Window.window
        flags: Qt.ToolTip | Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus
        color: "transparent"
        width: bubble.implicitWidth + 2 * shadowSpace
        height: bubble.implicitHeight + 2 * shadowSpace

        Item {
            id: body

            anchors.centerIn: parent
            width: bubble.width
            height: bubble.height

            // Wide and light, under the round part only.
            RectangularShadow {
                x: 0
                y: 2
                width: bubble.width - bubble.arrowHeight
                height: bubble.height
                radius: bubble.radius
                blur: 14
                spread: -2
                color: Qt.rgba(0, 0, 0, 0.35)
            }

            ArrowRectangle {
                id: bubble

                arrowDirection: ArrowRectangle.ArrowRight
                arrowWidth: 12
                arrowHeight: 6
                radius: DccStyle.radius + 1
                margin: 0
                leftPadding: 12
                rightPadding: 12 + arrowHeight
                topPadding: 6
                bottomPadding: 6
                backgroundColor: Qt.rgba(0.13, 0.13, 0.14, 0.94)
                borderColor: Qt.rgba(1, 1, 1, 0.12)

                contentItem: Text {
                    id: label

                    color: DccStyle.text
                    font.pixelSize: DccStyle.normalSize
                    // Gray edges; colored ones look bad on a clear window.
                    renderType: Text.QtRendering
                }
            }
        }

        ParallelAnimation {
            id: showAnimation

            NumberAnimation {
                target: body
                property: "opacity"
                to: 1
                duration: 140
                easing.type: Easing.OutCubic
            }
            NumberAnimation {
                target: body
                property: "anchors.horizontalCenterOffset"
                to: 0
                duration: 180
                easing.type: Easing.OutCubic
            }
        }
    }
}
