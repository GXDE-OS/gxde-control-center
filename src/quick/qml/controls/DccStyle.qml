pragma Singleton

import QtQuick
import org.gxde.controlcenter

// Sizes and colors shared by the settings pages, like the old dark qss.
QtObject {
    // Label sizes from the system font, same table as updateLabelFonts().
    readonly property real pointSize: Qt.application.font.pointSize > 0 ? Qt.application.font.pointSize : 10.5
    readonly property var sizes: {
        if (pointSize <= 8.2)
            return [10, 11, 12]
        if (pointSize <= 9)
            return [11, 12, 16]
        if (pointSize <= 9.75)
            return [11, 13, 15]
        if (pointSize <= 11.25)
            return [12, 15, 18]
        const normal = Math.round(pointSize * 96 / 72)
        return [normal - 2, normal, normal + 4]
    }
    readonly property int smallSize: sizes[0]
    readonly property int normalSize: sizes[1]
    readonly property int largeSize: sizes[2]

    readonly property color text: "white"
    readonly property color tips: Qt.rgba(1, 1, 1, 0.8)
    readonly property color dimText: Qt.rgba(1, 1, 1, 0.6)
    readonly property color itemBackground: Qt.rgba(238 / 255, 238 / 255, 238 / 255, 0.2)
    readonly property color itemHover: Qt.rgba(1, 1, 1, 0.3)
    readonly property color separator: Qt.rgba(1, 1, 1, 0.15)
    readonly property color link: "#01bdff"
    readonly property color warning: "#ff5a5a"

    readonly property int itemHeight: 36
    readonly property int radius: 5
    readonly property string icons: "qrc:/widgets/themes/dark/icons/"
}
