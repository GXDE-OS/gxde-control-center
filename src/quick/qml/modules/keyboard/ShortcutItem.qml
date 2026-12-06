import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// One shortcut row, like dcc::keyboard::ShortcutItem. Click the keys to
// type new ones.
SettingsItem {
    id: item

    property string title
    property string accels
    // Waiting for keys: show a field in place of the chips.
    property bool grabbing: false
    // Custom shortcuts: edit and delete buttons in place of the chips.
    property bool editMode: false

    signal grabRequested()
    signal editRequested()
    signal removeRequested()

    implicitHeight: Math.max(36, titleLabel.implicitHeight + 4)

    Label {
        id: titleLabel

        x: 20
        width: parent.width - x - 20 - (item.editMode ? 60 : item.grabbing ? field.width : chips.width)
        anchors.verticalCenter: parent.verticalCenter
        wrapMode: Text.Wrap
        text: item.title
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
    }

    IconButton {
        anchors.left: titleLabel.left
        anchors.leftMargin: Math.min(titleLabel.implicitWidth, titleLabel.width) + 4
        anchors.verticalCenter: parent.verticalCenter
        visible: item.editMode
        normalSource: "qrc:/keyboard/themes/common/icons/edit_normal.svg"
        hoverSource: "qrc:/keyboard/themes/common/icons/edit_hover.svg"
        pressSource: "qrc:/keyboard/themes/common/icons/edit_press.svg"
        onClicked: item.editRequested()
    }

    IconButton {
        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        visible: item.editMode
        normalSource: "qrc:/keyboard/themes/dark/icons/list_delete_normal.svg"
        hoverSource: "qrc:/keyboard/themes/dark/icons/list_delete_hover.svg"
        pressSource: "qrc:/keyboard/themes/dark/icons/list_delete_press.svg"
        onClicked: item.removeRequested()
    }

    KeyChips {
        id: chips

        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        visible: !item.editMode && !item.grabbing
        accels: item.accels
        hovered: chipsHover.hovered

        HoverHandler {
            id: chipsHover
        }

        TapHandler {
            onTapped: item.grabRequested()
        }
    }

    TextField {
        id: field

        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        width: 180
        visible: item.grabbing && !item.editMode
        readOnly: true
        placeholderText: qsTranslate("dcc::keyboard::ShortcutItem", "Please enter a new shortcut")
    }
}
