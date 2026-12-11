import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Module icon and title on top of a module, like ModuleWidget's header.
Item {
    id: header

    property string name
    property alias title: titleLabel.text

    width: parent ? parent.width : 0
    height: Math.max(36, titleLabel.implicitHeight + 8)

    Image {
        id: icon

        x: 11
        anchors.verticalCenter: parent.verticalCenter
        width: 24
        height: 24
        sourceSize: Qt.size(24, 24)
        source: "qrc:/%1/themes/dark/icons/nav_%1.svg".arg(header.name)
    }

    Label {
        id: titleLabel

        x: icon.x + icon.width + 5
        width: parent.width - x
        anchors.verticalCenter: parent.verticalCenter
        wrapMode: Text.Wrap
        color: DccStyle.text
        font.pixelSize: DccStyle.largeSize
    }
}
