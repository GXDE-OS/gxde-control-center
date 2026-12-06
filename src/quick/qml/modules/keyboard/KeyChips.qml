import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter
import "Keys.js" as Keys

// Keys of a shortcut as round chips, like ShortcutKey and KeyLabel.
Row {
    id: row

    property string accels
    property bool hovered: false

    spacing: 5

    Repeater {
        model: Keys.keyList(row.accels)

        Label {
            required property string modelData

            leftPadding: 6
            rightPadding: 6
            topPadding: 2
            bottomPadding: 2
            text: modelData !== "" ? modelData : qsTranslate("KeyLabel", "None")
            color: DccStyle.text
            font.pixelSize: DccStyle.normalSize
            opacity: row.hovered ? 1 : 0.85

            background: Rectangle {
                radius: height / 2
                color: Qt.rgba(1, 1, 1, 0.2)
            }
        }
    }
}
