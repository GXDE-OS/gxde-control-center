import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// A row with a check mark, or a delete button in edit mode, like
// dcc::keyboard::CheckItem.
SettingsItem {
    id: item

    property alias title: titleLabel.text
    property bool checked: false
    property bool editMode: false

    signal clicked()
    signal removeRequested()

    hoverHighlight: true
    implicitHeight: Math.max(DccStyle.itemHeight, titleLabel.implicitHeight + 16)

    Label {
        id: titleLabel

        x: 20
        width: parent.width - x - 46
        anchors.verticalCenter: parent.verticalCenter
        wrapMode: Text.Wrap
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
    }

    Image {
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        visible: item.checked && !item.editMode
        source: DccStyle.icons + "select.svg"
        sourceSize: Qt.size(16, 16)
    }

    IconButton {
        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        // The layout in use can't go.
        visible: item.editMode && !item.checked
        normalSource: "qrc:/keyboard/themes/dark/icons/list_delete_normal.svg"
        hoverSource: "qrc:/keyboard/themes/dark/icons/list_delete_hover.svg"
        pressSource: "qrc:/keyboard/themes/dark/icons/list_delete_press.svg"
        onClicked: item.removeRequested()
    }

    TapHandler {
        enabled: item.enabled && !item.editMode
        onTapped: item.clicked()
    }
}
