import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Themes of one kind with a preview each, like dcc::personalization::Theme.
SettingsGroup {
    id: group

    required property QtObject themeModel
    // Shown as selected, defaults to the model's.
    property string selectedId: themeModel.defaultId

    signal selected(string id)

    Repeater {
        model: group.themeModel.items

        // Like dcc::widgets::ThemeItem.
        SettingsItem {
            id: row

            required property var modelData

            hoverHighlight: true
            implicitHeight: preview.y + preview.height + 10

            Label {
                id: nameLabel

                x: 20
                y: 10
                width: parent.width - 66
                height: Math.max(20, implicitHeight)
                wrapMode: Text.Wrap
                verticalAlignment: Text.AlignVCenter
                text: row.modelData.id === "deepin"
                      ? "deepin (" + qsTranslate("dcc::personalization::Theme", "Default") + ")"
                      : row.modelData.id
                color: DccStyle.text
                font.pixelSize: DccStyle.normalSize
            }

            Image {
                anchors.right: parent.right
                anchors.rightMargin: 10
                y: 12
                visible: row.modelData.id === group.selectedId
                sourceSize: Qt.size(16, 16)
                source: DccStyle.icons + "select.svg"
            }

            // Preview with round corners, like ThemeItemPic.
            Rectangle {
                id: preview

                anchors.horizontalCenter: parent.horizontalCenter
                y: nameLabel.y + nameLabel.height + 6
                width: Math.min(320, parent.width - 40)
                height: 70
                radius: 5
                color: "transparent"
                clip: true

                Image {
                    anchors.fill: parent
                    source: row.modelData.pic ? "file://" + row.modelData.pic : ""
                    asynchronous: true
                }
            }

            TapHandler {
                onTapped: group.selected(row.modelData.id)
            }
        }
    }
}
