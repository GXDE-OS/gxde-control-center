import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Small gray text, like dcc::widgets::TipsLabel.
Label {
    width: parent ? parent.width : implicitWidth
    leftPadding: 20
    rightPadding: 20
    wrapMode: Text.Wrap
    color: DccStyle.tips
    font.pixelSize: DccStyle.smallSize
}
