import QtQuick
import QtQuick.Effects

// Only loaded by SoftShadow on Qt 6.9 and newer. parent is its Loader,
// whose parent is the SoftShadow.
RectangularShadow {
    readonly property Item owner: parent ? parent.parent : null

    blur: owner ? owner.blur : 0
    spread: owner ? owner.spread : 0
    radius: owner ? owner.radius : 0
    color: owner ? owner.color : "transparent"
}
