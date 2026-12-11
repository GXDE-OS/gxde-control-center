import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Title and a switch, like dcc::widgets::SwitchWidget. The title wraps.
// toggled() only comes from the user, so setting checked from the model
// does not call back into the worker.
SettingsItem {
    id: item

    property alias title: titleLabel.text
    property bool checked
    // Optional small text under the title.
    property string tips
    // Additional content beside the switch, such as a sound preview icon.
    property real trailingWidth: 0

    signal toggled(bool checked)
    // Click on the row, not on the switch.
    signal clicked()

    hoverHighlight: true
    implicitHeight: Math.max(DccStyle.itemHeight, column.implicitHeight + 16)

    MouseArea {
        anchors.fill: parent
        onClicked: item.clicked()
    }

    Column {
        id: column

        x: 20
        width: parent.width - x - switchButton.width - 20 - item.trailingWidth
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2

        Label {
            id: titleLabel

            width: parent.width
            wrapMode: Text.Wrap
            color: DccStyle.text
            font.pixelSize: DccStyle.normalSize
        }

        Label {
            width: parent.width
            visible: item.tips !== ""
            text: item.tips
            wrapMode: Text.Wrap
            color: DccStyle.tips
            font.pixelSize: DccStyle.smallSize
        }
    }

    Switch {
        id: switchButton

        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        checked: item.checked
        onToggled: {
            item.toggled(checked)
            // Go back to the model value until the model says otherwise.
            checked = Qt.binding(() => item.checked)
        }
    }
}
