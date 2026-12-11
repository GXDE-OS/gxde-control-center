import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// One user time zone: city, difference to local time and a small clock,
// like dcc::datetime::TimezoneItem.
SettingsItem {
    id: item

    // name, city and offset in seconds.
    required property var zone
    property bool editing: false
    property string details

    signal removeClicked()

    function tr(text) {
        return qsTranslate("dcc::datetime::TimezoneItem", text)
    }

    function update() {
        const now = new Date()
        const delta = (zone.offset + now.getTimezoneOffset() * 60) / 3600
        let day = tr("Today")
        if (now.getHours() + delta >= 24)
            day = tr("Tomorrow")
        else if (now.getHours() + delta <= 0)
            day = tr("Yesterday")

        const compare = delta > 0 ? tr("%1 hours earlier than local").arg(delta.toFixed(1))
                                  : tr("%1 hours late than local").arg((-delta).toFixed(1))
        details = "%1, %2".arg(day).arg(compare)
    }

    implicitHeight: Math.max(60, column.implicitHeight + 16)

    onZoneChanged: update()
    Component.onCompleted: update()

    Column {
        id: column

        x: 20
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width - 100
        spacing: 1

        Label {
            width: parent.width
            text: item.zone.city
            wrapMode: Text.Wrap
            color: DccStyle.text
            font.pixelSize: DccStyle.normalSize
        }

        Label {
            width: parent.width
            text: item.details
            wrapMode: Text.Wrap
            color: DccStyle.tips
            font.pixelSize: DccStyle.smallSize
        }
    }

    Clock {
        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        width: 48
        height: 48
        visible: !item.editing
        drawTicks: false
        offset: item.zone.offset
    }

    IconButton {
        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        visible: item.editing
        sourceSize: Qt.size(16, 16)
        normalSource: "qrc:/datetime/themes/dark/icons/list_delete_normal.svg"
        hoverSource: "qrc:/datetime/themes/dark/icons/list_delete_hover.svg"
        pressSource: "qrc:/datetime/themes/dark/icons/list_delete_press.svg"
        onClicked: item.removeClicked()
    }

    Timer {
        interval: 60000
        repeat: true
        running: item.visible
        onTriggered: item.update()
    }
}
