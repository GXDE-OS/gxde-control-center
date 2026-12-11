import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// One package to update, like dcc::update::UpdateItem.
SettingsItem {
    id: item

    // id, name, icon, version and changelog.
    required property var modelData
    property bool expanded: false
    // Changelog without tags, on one line.
    readonly property string plainLog: modelData.changelog.replace(/<[^>]*>/g, "").replace(/\n/g, "")

    implicitHeight: Math.max(60, info.implicitHeight + 20)

    Image {
        id: icon

        x: 10
        y: info.implicitHeight > 40 ? 10 : (parent.height - height) / 2
        width: 36
        height: 36
        sourceSize: Qt.size(36, 36)
        source: "image://theme/%1?application-x-desktop".arg(item.modelData.icon.startsWith("/")
                                                               ? item.modelData.icon : item.modelData.id)
    }

    Column {
        id: info

        anchors.left: icon.right
        anchors.leftMargin: 10
        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        spacing: 1

        Flow {
            width: parent.width
            spacing: 4

            Label {
                width: Math.min(implicitWidth, parent.width)
                wrapMode: Text.Wrap
                text: item.modelData.name
                color: DccStyle.text
                font.pixelSize: DccStyle.smallSize
            }

            Label {
                width: Math.min(implicitWidth, parent.width)
                wrapMode: Text.Wrap
                text: item.modelData.version
                color: DccStyle.tips
                font.pixelSize: DccStyle.smallSize
            }
        }

        Item {
            width: parent.width
            height: logLabel.implicitHeight

            Label {
                id: logLabel

                width: parent.width - (detailsButton.visible ? detailsButton.width + 6 : 0)
                wrapMode: Text.Wrap
                maximumLineCount: item.expanded ? undefined : 2
                elide: item.expanded ? Text.ElideNone : Text.ElideRight
                textFormat: item.expanded ? Text.RichText : Text.PlainText
                text: item.expanded
                      ? "<style>a { color: #0082FA; }</style>" + item.modelData.changelog.replace(/\n/g, "<br>")
                      : item.plainLog
                color: DccStyle.tips
                font.family: "Noto Mono"
                font.pixelSize: DccStyle.smallSize
                onLinkActivated: link => Qt.openUrlExternally(link)
            }

            Button {
                id: detailsButton

                anchors.right: parent.right
                anchors.bottom: parent.bottom
                visible: !item.expanded && logLabel.truncated
                flat: true
                text: qsTranslate("dcc::update::UpdateItem", "Details")
                onClicked: item.expanded = true
            }
        }
    }
}
