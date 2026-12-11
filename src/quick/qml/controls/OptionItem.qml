import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// A row you can pick, with a check mark when picked, like OptionItem.
SettingsItem {
    id: item

    property alias title: titleLabel.text
    property bool selected
    property alias iconSource: icon.source
    // Extra content under the title row, like setContentWidget().
    default property alias content: extra.data
    // Items in the title row in place of the title, like setTitleWidget().
    property alias rowContent: rowArea.data
    property int rowHeight: Math.max(DccStyle.itemHeight, titleLabel.implicitHeight + 16)

    signal clicked()

    hoverHighlight: true
    implicitHeight: rowHeight + extra.childrenRect.height

    Image {
        id: icon

        x: 20
        y: (item.rowHeight - height) / 2
        visible: status === Image.Ready
        sourceSize: Qt.size(16, 16)
    }

    Label {
        id: titleLabel

        x: icon.visible ? icon.x + icon.width + 8 : 20
        width: parent.width - x - 46
        y: (item.rowHeight - height) / 2
        wrapMode: Text.Wrap
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
    }

    Image {
        anchors.right: parent.right
        anchors.rightMargin: 14
        y: (item.rowHeight - height) / 2
        visible: item.selected
        source: DccStyle.icons + "select.svg"
        sourceSize: Qt.size(16, 16)
    }

    Item {
        id: rowArea

        x: titleLabel.x
        width: parent.width - x - 46
        height: item.rowHeight
    }

    Item {
        id: extra

        y: item.rowHeight
        width: parent.width
        height: childrenRect.height
    }

    TapHandler {
        enabled: item.enabled
        onTapped: item.clicked()
    }
}
