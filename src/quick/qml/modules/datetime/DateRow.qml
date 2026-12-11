import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// A number with - and + buttons and a unit on the right, like DateWidget.
SettingsItem {
    id: item

    property alias title: unitLabel.text
    property int from: 0
    property int to: 99
    property int value: 0

    signal edited(int value)

    implicitHeight: Math.max(DccStyle.itemHeight, unitLabel.implicitHeight + 16)

    function set(v) {
        v = Math.max(from, Math.min(to, v))
        if (v !== value)
            edited(v)
    }

    IconButton {
        id: reduce

        x: 10
        anchors.verticalCenter: parent.verticalCenter
        sourceSize: Qt.size(24, 22)
        normalSource: "qrc:/datetime/themes/dark/icons/reduce_normal.svg"
        hoverSource: "qrc:/datetime/themes/dark/icons/reduce_hover.svg"
        pressSource: "qrc:/datetime/themes/dark/icons/reduce_press.svg"
        enabled: item.value > item.from
        onClicked: item.set(item.value - 1)
    }

    TextInput {
        anchors.left: reduce.right
        anchors.right: unitLabel.left
        anchors.margins: 10
        anchors.verticalCenter: parent.verticalCenter
        horizontalAlignment: Text.AlignHCenter
        text: item.value
        color: DccStyle.text
        selectByMouse: true
        font.pixelSize: DccStyle.normalSize
        validator: IntValidator {
            bottom: item.from
            top: item.to
        }
        onEditingFinished: item.set(parseInt(text) || item.value)
    }

    Label {
        id: unitLabel

        anchors.right: add.left
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(implicitWidth, parent.width * 0.4)
        wrapMode: Text.Wrap
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
    }

    IconButton {
        id: add

        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        sourceSize: Qt.size(24, 22)
        normalSource: "qrc:/datetime/themes/dark/icons/add_normal.png"
        hoverSource: "qrc:/datetime/themes/dark/icons/add_hover.png"
        pressSource: "qrc:/datetime/themes/dark/icons/add_press.png"
        enabled: item.value < item.to
        onClicked: item.set(item.value + 1)
    }
}
