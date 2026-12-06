import QtQuick
import org.gxde.controlcenter

// Picture button with normal, hover and press pictures. Unlike ImageButton
// it sets sourceSize, which SVG pictures need to stay sharp after a scale
// change.
Image {
    id: button

    property url normalSource
    property url hoverSource
    property url pressSource
    property url disabledSource
    readonly property alias hovered: mouse.containsMouse
    readonly property alias pressed: mouse.pressed

    signal clicked()

    sourceSize: Qt.size(16, 16)
    source: {
        if (!enabled && disabledSource.toString())
            return disabledSource
        if (mouse.pressed && pressSource.toString())
            return pressSource
        if (mouse.containsMouse && hoverSource.toString())
            return hoverSource
        return normalSource
    }

    MouseArea {
        id: mouse

        anchors.fill: parent
        hoverEnabled: true
        onClicked: button.clicked()
    }
}
