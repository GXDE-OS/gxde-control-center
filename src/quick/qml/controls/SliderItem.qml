import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Title, value text and a slider with marks and labels under it, like
// dcc::widgets::TitledSliderItem. moved() only comes from the user.
SettingsItem {
    id: item

    property alias title: titleLabel.text
    property alias valueText: valueLabel.text
    property alias from: slider.from
    property alias to: slider.to
    property alias stepSize: slider.stepSize
    property real value
    // Labels under the marks. One mark per label.
    property var annotations: []
    // Marks under the groove, spread evenly.
    property int tickCount: annotations.length
    // A level meter: no handle and no input, like DCCSlider::Progress.
    property bool progress: false
    // "vernier" or "normal", like DCCSlider::SliderType. Most old sliders
    // were vernier.
    property string type: "vernier"
    property url leftIcon
    property url rightIcon
    readonly property alias pressed: slider.pressed
    readonly property alias sliderValue: slider.value

    signal moved(real value)
    signal released(real finalValue)

    hoverHighlight: true
    // 93 px like the old item, which kept room for labels even without them.
    implicitHeight: Math.max(93, content.y + content.height + 10)

    Label {
        id: titleLabel

        x: 20
        y: 10
        width: parent.width - 40 - (valueLabel.text !== "" ? valueLabel.width + 10 : 0)
        wrapMode: Text.Wrap
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
    }

    Label {
        id: valueLabel

        anchors.right: parent.right
        anchors.rightMargin: 20
        y: 10
        width: Math.min(implicitWidth, parent.width * 0.4)
        horizontalAlignment: Text.AlignRight
        wrapMode: Text.Wrap
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
    }

    Item {
        id: content

        x: 20
        // Keep the usual groove position, but move it below wrapped titles.
        y: Math.max(42 - slider.grooveY, titleLabel.y + Math.max(titleLabel.height, valueLabel.height) + 4)
        width: parent.width - 40
        // Marks hang 11 px under the groove and are 7 px long, like DTK2.
        readonly property real tickTop: slider.grooveY + 2 + 9
        readonly property real marksBottom: item.tickCount > 0 ? tickTop + 7 : slider.height

        height: annotationRow.visible ? annotationRow.y + annotationRow.height : marksBottom

        Image {
            id: left

            y: slider.grooveY + 1 - height / 2
            visible: status === Image.Ready
            source: item.leftIcon
        }

        Image {
            id: right

            anchors.right: parent.right
            y: slider.grooveY + 1 - height / 2
            visible: status === Image.Ready
            source: item.rightIcon
        }

        DccSlider {
            id: slider
            objectName: "slider"

            // The old slider sat 14 px in from the icons or the item edge.
            x: (left.visible ? left.width : 0) + 14
            width: parent.width - x - (right.visible ? right.width : 0) - 14
            stepSize: 1
            snapMode: Slider.SnapAlways
            type: item.progress ? "progress" : item.type
            value: item.value
            onMoved: item.moved(value)
            onPressedChanged: {
                if (!pressed) {
                    // Capture the drag result before restoring the model binding.
                    item.released(value)
                    value = Qt.binding(() => item.value)
                }
            }
        }

        // Eat the input of a level meter.
        MouseArea {
            anchors.fill: slider
            visible: item.progress
            acceptedButtons: Qt.AllButtons
            onWheel: wheel => wheel.accepted = true
        }

        // Tick marks under the groove.
        Repeater {
            id: tickRepeater

            model: item.tickCount

            Rectangle {
                required property int index

                x: slider.x + slider.handleInset
                   + (slider.width - 2 * slider.handleInset) * index / Math.max(1, tickRepeater.count - 1)
                y: content.tickTop
                width: 1
                height: 7
                color: Qt.rgba(1, 1, 1, 0.6)
            }
        }

        Item {
            id: annotationRow

            x: slider.x
            y: content.tickTop + 19
            width: slider.width
            height: Math.max(DccStyle.smallSize + 4, childrenRect.height)
            visible: item.annotations.length > 0

            Repeater {
                model: item.annotations

                Label {
                    required property int index
                    required property string modelData

                    readonly property real center: slider.handleInset
                        + (annotationRow.width - 2 * slider.handleInset) * index / Math.max(1, item.annotations.length - 1)
                    // Each label owns the space up to the neighboring marks'
                    // midpoints. End labels may also use the row padding.
                    readonly property real halfStep: (annotationRow.width - 2 * slider.handleInset)
                        / Math.max(1, item.annotations.length - 1) / 2
                    readonly property real leftEdge: index === 0 ? -annotationRow.x - content.x + 4 : center - halfStep
                    readonly property real rightEdge: index === item.annotations.length - 1
                        ? item.width - content.x - annotationRow.x - 4 : center + halfStep
                    width: Math.min(implicitWidth, rightEdge - leftEdge - 4)
                    x: Math.max(leftEdge, Math.min(center - width / 2, rightEdge - width))
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                    text: modelData
                    color: DccStyle.tips
                    font.pixelSize: DccStyle.smallSize
                }
            }
        }
    }
}
