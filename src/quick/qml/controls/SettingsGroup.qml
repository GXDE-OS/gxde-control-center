import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Rows with 1 px between them, like dcc::widgets::SettingsGroup. A title
// adds a header row on top.
Column {
    id: group

    property string title
    // Spinner at the right of the title row.
    property bool titleBusy: false

    width: parent ? parent.width : 0
    spacing: 1

    // Round the corners of the first and last shown row.
    function updateEnds() {
        let first = null
        let last = null
        for (let i = 0; i < children.length; ++i) {
            const child = children[i]
            if (!child.visible || child.head === undefined || child.height <= 0)
                continue
            if (!first)
                first = child
            last = child
        }

        for (let i = 0; i < children.length; ++i) {
            const child = children[i]
            if (child.head === undefined)
                continue
            child.head = child === first
            child.tail = child === last
        }
    }

    onPositioningComplete: updateEnds()

    SettingsItem {
        implicitHeight: Math.max(24, titleLabel.implicitHeight + 4)
        visible: group.title !== ""

        Label {
            id: titleLabel

            x: 20
            width: parent.width - 40 - (spinner.visible ? spinner.width : 0)
            anchors.verticalCenter: parent.verticalCenter
            text: group.title
            wrapMode: Text.Wrap
            color: DccStyle.text
            font.pixelSize: DccStyle.normalSize
            font.weight: Font.DemiBold
        }

        BusyIndicator {
            id: spinner

            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            width: 20
            height: 20
            visible: group.titleBusy
            running: visible
        }
    }
}
