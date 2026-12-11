import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Group title with an Edit / Cancel link, like dcc::widgets::SettingsHead.
SettingsItem {
    id: item

    property alias title: titleLabel.text
    property bool editing: false
    property bool editEnabled: true

    implicitHeight: Math.max(24, Math.max(titleLabel.implicitHeight, editLabel.implicitHeight) + 4)

    Label {
        id: titleLabel

        x: 20
        width: (editLabel.visible ? editLabel.x - 10 : parent.width - 20) - x
        anchors.verticalCenter: parent.verticalCenter
        wrapMode: Text.Wrap
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
        font.weight: Font.DemiBold
    }

    Label {
        id: editLabel

        anchors.right: parent.right
        anchors.rightMargin: 10
        width: Math.min(implicitWidth, parent.width * 0.4)
        anchors.verticalCenter: parent.verticalCenter
        wrapMode: Text.Wrap
        visible: item.editEnabled
        text: item.editing ? qsTranslate("SettingsHead", "Cancel") : qsTranslate("SettingsHead", "Edit")
        color: DccStyle.link
        font.pixelSize: DccStyle.normalSize

        TapHandler {
            onTapped: item.editing = !item.editing
        }
    }

    onEditEnabledChanged: {
        if (!editEnabled)
            editing = false
    }
}
