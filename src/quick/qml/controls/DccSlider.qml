import QtQuick
import QtQuick.Shapes
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// A slider drawn like the DTK2 style of the old frontend: a white fill left
// of the handle and a white handle. type is like DCCSlider::SliderType:
// "normal" has a round knob, "vernier" a pin over the marks, "progress" no
// handle.
// Set modelValue, not value. The slider follows it, but keeps the user's value
// during a drag and for a short time after it, because the daemons answer late.
Slider {
    id: control

    property real modelValue
    property string type: "normal"
    // Half the handle width. The handle center goes from here to
    // width - handleInset, and the marks of SliderItem use the same range.
    readonly property real handleInset: 7
    // Top of the 2 px groove.
    readonly property real grooveY: 10
    readonly property real handleCenter: handleInset + visualPosition * (availableWidth - 2 * handleInset)

    implicitHeight: 22
    padding: 0
    opacity: enabled ? 1 : 0.4
    value: modelValue

    signal dragFinished(real value)

    onPressedChanged: {
        if (pressed) {
            followTimer.stop()
            // Drop the binding, so late answers do not pull the handle back.
            value = value
        } else {
            followTimer.restart()
            dragFinished(value)
        }
    }

    Timer {
        id: followTimer

        interval: 500
        onTriggered: control.value = Qt.binding(() => control.modelValue)
    }

    handle: Item {
        x: control.leftPadding + control.handleCenter - width / 2
        y: control.topPadding
        width: 14
        height: 22
        visible: control.type !== "progress"

        // Round knob, 14 px.
        Rectangle {
            visible: control.type === "normal"
            y: control.grooveY + 1 - height / 2
            width: 14
            height: 14
            radius: 7
            color: "white"
        }

        // Pin: a body over the groove and a point down to the marks.
        Shape {
            visible: control.type === "vernier"
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                fillColor: "white"
                strokeWidth: -1
                startX: 1
                startY: 1

                PathLine { x: 13; y: 1 }
                PathArc { x: 14; y: 2; radiusX: 1; radiusY: 1 }
                PathLine { x: 14; y: 11.5 }
                PathLine { x: 7; y: 20.5 }
                PathLine { x: 0; y: 11.5 }
                PathLine { x: 0; y: 2 }
                PathArc { x: 1; y: 1; radiusX: 1; radiusY: 1 }
            }
        }
    }

    background: Item {
        x: control.leftPadding
        y: control.topPadding
        implicitWidth: 84
        implicitHeight: 22
        width: control.availableWidth
        height: control.availableHeight

        // Groove ends a little past the end positions of the handle.
        Rectangle {
            x: control.handleInset - 3
            y: control.grooveY
            width: parent.width - 2 * x
            height: 2
            radius: 1
            color: Qt.rgba(1, 1, 1, 0.2)
        }

        Rectangle {
            x: control.handleInset - 3
            y: control.grooveY
            width: Math.max(0, control.handleCenter - x)
            height: 2
            radius: 1
            color: "white"
        }
    }
}
