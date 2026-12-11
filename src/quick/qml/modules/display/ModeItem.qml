import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Icon, title and description with a check mark, like
// DisplayItemDelegate.
SettingsItem {
    id: item

    property alias title: titleLabel.text
    property alias description: descriptionLabel.text
    property alias iconSource: icon.source
    property bool selected: false

    signal clicked()

    hoverHighlight: true
    implicitHeight: Math.max(70, column.implicitHeight + 16, icon.height + 16)

    Image {
        id: icon

        x: 20
        anchors.verticalCenter: parent.verticalCenter
    }

    Column {
        id: column

        x: icon.x + icon.width + 15
        width: parent.width - x - 46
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
            id: descriptionLabel

            width: parent.width
            wrapMode: Text.Wrap
            color: DccStyle.tips
            font.pixelSize: DccStyle.smallSize
        }
    }

    Image {
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        visible: item.selected
        source: DccStyle.icons + "select.svg"
        sourceSize: Qt.size(16, 16)
    }

    TapHandler {
        enabled: item.enabled
        onTapped: item.clicked()
    }
}
