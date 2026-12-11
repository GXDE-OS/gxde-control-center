import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Title on the left and a value on the right, like TitleValueItem.
SettingsItem {
    id: item

    property alias title: titleLabel.text
    property alias value: valueLabel.text
    property bool selectable: false

    implicitHeight: Math.max(DccStyle.itemHeight, Math.max(titleLabel.implicitHeight, valueLabel.implicitHeight) + 16)

    Label {
        id: titleLabel

        x: 20
        width: Math.min(implicitWidth, parent.width * 0.4)
        anchors.verticalCenter: parent.verticalCenter
        wrapMode: Text.Wrap
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
    }

    TextEdit {
        id: valueLabel

        anchors.left: titleLabel.right
        anchors.leftMargin: 10
        anchors.right: parent.right
        anchors.rightMargin: 20
        anchors.verticalCenter: parent.verticalCenter
        horizontalAlignment: Text.AlignRight
        wrapMode: Text.Wrap
        readOnly: true
        selectByMouse: item.selectable
        activeFocusOnPress: item.selectable
        color: DccStyle.tips
        selectionColor: GxdePalette.highlight
        font.pixelSize: DccStyle.normalSize
    }
}
