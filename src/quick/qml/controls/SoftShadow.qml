import QtQuick
import org.gxde.controlcenter

// A soft shadow under a rectangle. It is RectangularShadow on Qt 6.9 and
// newer; older Qt (GXDE OS 25 has 6.8) does not have it, so there it shows
// the fallback, or nothing.
Item {
    id: shadow

    property real blur: 10
    property real spread: 0
    property real radius: 0
    property color color: Qt.rgba(0, 0, 0, 0.4)
    // Shown on old Qt. It fills this item.
    property Component fallback: null

    // A file of its own, so old Qt never reads the type.
    Loader {
        anchors.fill: parent
        active: Features.rectangularShadow
        source: "SoftShadowEffect.qml"
    }

    Loader {
        anchors.fill: parent
        active: !Features.rectangularShadow && shadow.fallback !== null
        sourceComponent: shadow.fallback
    }
}
