import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Pick a layout to add, like dcc::keyboard::KeyboardLayoutWidget.
SubPage {
    id: page

    required property QtObject worker
    readonly property var choices: worker.layoutChoices()
    // Filled by layoutChoices(), so read it after.
    readonly property var letters: {
        choices
        return worker.layoutLetters()
    }
    readonly property var shown: {
        const text = search.text.toLowerCase()
        if (text === "")
            return choices
        return choices.filter(row => !row.section && row.text.toLowerCase().includes(text))
    }

    function tr(text) {
        return qsTranslate("dcc::keyboard::KeyboardLayoutWidget", text)
    }

    title: tr("Add Keyboard Layout")

    TextField {
        id: search

        width: parent.width
        placeholderText: qsTranslate("SearchInput", "Search")
    }

    Item {
        width: parent.width
        height: indexList.height

        IndexList {
            id: indexList

            width: parent.width - (letterBar.visible ? letterBar.width + 4 : 0)
            rows: page.shown
            onPicked: row => {
                page.worker.addUserLayout(row.text)
                page.back()
            }
        }

        // Letters on the right to jump, like IndexFrame. Only in Chinese.
        Column {
            id: letterBar

            anchors.right: parent.right
            y: Math.max(0, page.flickable.contentY - parent.y)
            width: 20
            visible: page.letters.length > 0 && search.text === ""

            Repeater {
                model: page.letters

                Label {
                    required property string modelData

                    width: letterBar.width
                    horizontalAlignment: Text.AlignHCenter
                    text: modelData
                    color: DccStyle.tips
                    font.pixelSize: DccStyle.smallSize

                    TapHandler {
                        onTapped: {
                            const y = indexList.letterY(modelData)
                            if (y >= 0)
                                page.flickable.contentY = Math.min(letterBar.parent.y + y,
                                    Math.max(0, page.flickable.contentHeight - page.flickable.height))
                        }
                    }
                }
            }
        }
    }
}
