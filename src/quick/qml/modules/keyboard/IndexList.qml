import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// A long list with letter headers, like IndexView and IndexDelegate.
// Rows are {key, text, section}; section rows are headers.
Column {
    id: list

    property var rows: []
    property string current

    signal picked(var row)

    // Top of the header for a letter, in list coordinates, or -1.
    function letterY(letter) {
        for (let i = 0; i < repeater.count; ++i) {
            const row = rows[i]
            if (row.section && row.text === letter)
                return repeater.itemAt(i).y
        }
        return -1
    }

    width: parent ? parent.width : 0

    Repeater {
        id: repeater

        model: list.rows

        Loader {
            required property var modelData
            required property int index

            width: list.width
            sourceComponent: modelData.section ? headerComponent : rowComponent

            Component {
                id: headerComponent

                Label {
                    leftPadding: 20
                    topPadding: 10
                    bottomPadding: 4
                    text: modelData.text
                    color: DccStyle.tips
                    font.pixelSize: DccStyle.normalSize
                    font.weight: Font.DemiBold
                }
            }

            Component {
                id: rowComponent

                OptionItem {
                    // Round corners at the ends of each letter's block.
                    head: index === 0 || list.rows[index - 1].section
                    tail: index === list.rows.length - 1 || list.rows[index + 1].section
                    title: modelData.text
                    selected: modelData.text === list.current
                    onClicked: list.picked(modelData)
                }
            }
        }
    }
}
