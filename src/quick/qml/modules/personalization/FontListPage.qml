import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Pick a font with search, like dcc::personalization::FontListWidget.
SubPage {
    id: page

    required property QtObject worker
    required property QtObject fontModel
    readonly property var shownFonts: {
        const query = search.text.trim().toLowerCase()
        let fonts = fontModel.fonts
        // Keep the current font in the list even when not supported.
        const current = fontModel.fontName
        if (current !== "" && !fonts.some(font => font.id === current)) {
            fonts = fonts.concat([{
                id: current,
                name: current + tr(" (Unsupported font)"),
                search: current
            }])
        }
        return query === "" ? fonts : fonts.filter(font => font.search.toLowerCase().includes(query))
    }

    function tr(text) {
        return qsTranslate("dcc::personalization::FontListWidget", text)
    }

    TextField {
        id: search

        width: parent.width
        placeholderText: page.tr("Search fonts")
    }

    // A list view of its own: there can be thousands of fonts.
    ListView {
        id: list

        width: parent.width
        height: page.flickable.height - search.height - 40
        clip: true
        spacing: 1
        model: page.shownFonts
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {}

        SmoothWheel {
            flickable: list
        }

        delegate: SettingsItem {
            id: row

            required property var modelData
            required property int index

            width: ListView.view.width
            head: index === 0
            tail: index === list.count - 1
            hoverHighlight: true
            implicitHeight: Math.max(DccStyle.itemHeight, nameLabel.implicitHeight + 16)

            Label {
                id: nameLabel

                x: 20
                width: parent.width - 58
                anchors.verticalCenter: parent.verticalCenter
                wrapMode: Text.Wrap
                text: row.modelData.name
                color: DccStyle.text
                font.family: row.modelData.id
                font.pixelSize: DccStyle.normalSize
            }

            Image {
                anchors.right: parent.right
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                visible: row.modelData.id === page.fontModel.fontName
                sourceSize: Qt.size(16, 16)
                source: DccStyle.icons + "select.svg"
            }

            TapHandler {
                onTapped: page.worker.setDefaultFont(page.fontModel, row.modelData.id)
            }
        }
    }
}
