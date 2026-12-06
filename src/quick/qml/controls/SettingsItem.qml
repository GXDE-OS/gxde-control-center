import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// One row in a SettingsGroup, like dcc::widgets::SettingsItem. The group sets
// head and tail, so only the first and last rows get round corners.
Item {
    id: item

    property bool head: true
    property bool tail: true
    // Lighter background on hover, for rows that react to the mouse.
    property bool hoverHighlight: false
    // Red border, like isErr in the old qss.
    property bool error: false
    property color color: DccStyle.itemBackground
    readonly property bool hovered: hoverHandler.hovered

    implicitWidth: parent ? parent.width : 0
    implicitHeight: DccStyle.itemHeight
    width: implicitWidth
    height: implicitHeight

    HoverHandler {
        id: hoverHandler
    }

    Rectangle {
        id: background

        anchors.fill: parent
        z: -1
        // Square corners where the row touches its neighbors.
        topLeftRadius: item.head ? DccStyle.radius : 0
        topRightRadius: item.head ? DccStyle.radius : 0
        bottomLeftRadius: item.tail ? DccStyle.radius : 0
        bottomRightRadius: item.tail ? DccStyle.radius : 0
        color: item.hoverHighlight && item.hovered && item.enabled ? DccStyle.itemHover : item.color
        border.width: item.error ? 2 : 0
        border.color: "red"
    }
}
