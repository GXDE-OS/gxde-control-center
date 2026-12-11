import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Title, value and an arrow, like dcc::widgets::NextPageWidget.
SettingsItem {
    id: item

    property alias title: titleLabel.text
    property alias value: valueLabel.text
    property alias iconSource: icon.source
    // Spinner instead of the arrow, like LoadingNextPageWidget.
    property bool loading: false
    // Space before the title for a custom item, like an avatar.
    property int leadingWidth: 0
    property alias leading: leadingArea.data

    signal clicked()

    hoverHighlight: true
    implicitHeight: Math.max(DccStyle.itemHeight, Math.max(titleLabel.implicitHeight, valueLabel.implicitHeight) + 16)

    Item {
        id: leadingArea

        x: 20
        width: item.leadingWidth
        height: parent.height
    }

    Image {
        id: icon

        x: 20
        anchors.verticalCenter: parent.verticalCenter
        visible: status === Image.Ready
        sourceSize: Qt.size(16, 16)
    }

    Label {
        id: titleLabel

        x: item.leadingWidth > 0 ? 20 + item.leadingWidth + 10
                                 : icon.visible ? icon.x + icon.width + 8 : 20
        // Reserve space for both labels, even when the value is very long.
        width: Math.min(implicitWidth, (parent.width - x - 50) * (valueLabel.text !== "" ? 0.5 : 1))
        anchors.verticalCenter: parent.verticalCenter
        wrapMode: Text.Wrap
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
    }

    Label {
        id: valueLabel

        anchors.right: arrow.left
        anchors.rightMargin: 5
        anchors.left: titleLabel.right
        anchors.leftMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        horizontalAlignment: Text.AlignRight
        wrapMode: Text.Wrap
        color: DccStyle.tips
        font.pixelSize: DccStyle.smallSize
    }

    Image {
        id: arrow

        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        visible: !item.loading
        sourceSize: Qt.size(16, 16)
        source: DccStyle.icons + "enter_details_"
                + (tapHandler.pressed ? "press" : item.hovered ? "hover" : "normal") + ".svg"
    }

    BusyIndicator {
        anchors.centerIn: arrow
        width: 16
        height: 16
        visible: item.loading
        running: visible
    }

    TapHandler {
        id: tapHandler

        enabled: item.enabled
        onTapped: item.clicked()
    }
}
