import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Big clock and the date, like dcc::datetime::ClockItem.
SettingsItem {
    id: item

    property int offset: 0
    property string dateText

    function update() {
        dateText = Qt.locale().toString(new Date(), Locale.LongFormat)
    }

    implicitHeight: 40 + 160 + 20 + dateLabel.implicitHeight + 20

    Component.onCompleted: update()

    Clock {
        y: 40
        anchors.horizontalCenter: parent.horizontalCenter
        width: 160
        height: 160
        offset: item.offset
        autoNightMode: false
    }

    Label {
        id: dateLabel

        y: 220
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width - 40
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        text: item.dateText
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
    }

    Timer {
        interval: 1000
        repeat: true
        running: item.visible
        onTriggered: item.update()
    }
}
