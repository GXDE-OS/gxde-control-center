import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Group title with an Edit / Cancel link, like dcc::widgets::SettingsHead.
SettingsItem {
    id: item

    property alias title: titleLabel.text
    property bool editing: false
    property bool editEnabled: true

    implicitHeight: 24

    Label {
        id: titleLabel

        x: 20
        height: parent.height
        verticalAlignment: Text.AlignVCenter
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
        font.weight: Font.DemiBold
    }

    Label {
        anchors.right: parent.right
        anchors.rightMargin: 10
        height: parent.height
        verticalAlignment: Text.AlignVCenter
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
