import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Title and a combo box, like ComboBoxWidget. activated() only comes from
// the user.
SettingsItem {
    id: item

    property alias title: titleLabel.text
    property alias model: combo.model
    property alias textRole: combo.textRole
    property alias valueRole: combo.valueRole
    property int currentIndex: -1
    readonly property alias currentText: combo.currentText

    signal activated(int index)

    implicitHeight: Math.max(DccStyle.itemHeight, titleLabel.implicitHeight + 16, combo.implicitHeight)

    Label {
        id: titleLabel

        x: 20
        width: parent.width / 2 - 30
        anchors.verticalCenter: parent.verticalCenter
        wrapMode: Text.Wrap
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
    }

    ComboBox {
        id: combo

        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(Math.max(implicitWidth, 120), parent.width / 2)
        currentIndex: item.currentIndex
        onActivated: index => {
            item.activated(index)
            currentIndex = Qt.binding(() => item.currentIndex)
        }
    }
}
