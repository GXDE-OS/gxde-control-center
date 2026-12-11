import QtQuick
import QtCore
import QtQuick.Dialogs
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// The apps of each category, like dcc::defapp::DefAppViewer.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker
    property QtObject host
    // Category to add a desktop file to.
    property string addMime

    readonly property var names: ["Webpage", "Mail", "Text", "Music", "Video", "Picture", "Terminal", "File Manager"]

    function tr(text) {
        return qsTranslate("dcc::defapp::DefAppViewer", text)
    }

    title: tr("Default Applications")
    contentColumn.spacing: 20

    Repeater {
        model: page.model.categories()

        // One category, like DefCategoryWidget.
        SettingsGroup {
            id: group

            required property QtObject modelData
            required property int index
            // New apps go on top, like insertItem(1, ...) before.
            readonly property var apps: modelData.apps.slice().reverse()
            readonly property bool hasUserApps: apps.some(app => app.isUser)

            SettingsHead {
                id: categoryHead

                title: page.tr(page.names[group.index])
                editEnabled: group.hasUserApps
            }

            Repeater {
                model: group.apps

                // One app, like OptionWidget.
                SettingsItem {
                    id: row

                    required property var modelData
                    readonly property bool isDefault: modelData.id === group.modelData.defaultId

                    hoverHighlight: true
                    implicitHeight: Math.max(DccStyle.itemHeight, nameLabel.implicitHeight + 16)

                    Image {
                        id: icon

                        x: 10
                        anchors.verticalCenter: parent.verticalCenter
                        width: 16
                        height: 16
                        sourceSize: Qt.size(16, 16)
                        source: "image://theme/%1?application-x-desktop".arg(row.modelData.icon)
                    }

                    Label {
                        id: nameLabel

                        x: icon.x + icon.width + 14
                        width: parent.width - x - 40
                        anchors.verticalCenter: parent.verticalCenter
                        wrapMode: Text.Wrap
                        textFormat: Text.PlainText
                        text: row.modelData.name + " (" + row.modelData.exec + ")"
                        color: DccStyle.text
                        font.pixelSize: DccStyle.normalSize
                    }

                    Image {
                        anchors.right: parent.right
                        anchors.rightMargin: 10
                        anchors.verticalCenter: parent.verticalCenter
                        visible: row.isDefault && !(categoryHead.editing && row.modelData.isUser)
                        source: "qrc:/defapp/icons/select.png"
                    }

                    TapHandler {
                        onTapped: {
                            if (!(categoryHead.editing && row.modelData.isUser))
                                page.worker.setDefaultAppById(group.modelData, row.modelData.id, row.modelData.isUser)
                        }
                    }

                    IconButton {
                        anchors.right: parent.right
                        anchors.rightMargin: 10
                        anchors.verticalCenter: parent.verticalCenter
                        visible: categoryHead.editing && row.modelData.isUser
                        sourceSize: Qt.size(17, 17)
                        normalSource: "qrc:/defapp/icons/list_delete_normal.png"
                        hoverSource: "qrc:/defapp/icons/list_delete_hover.png"
                        pressSource: "qrc:/defapp/icons/list_delete_press.png"
                        onClicked: page.worker.deleteUserAppById(group.modelData, row.modelData.id)
                    }
                }
            }

            // Add a desktop file, like DefCategoryAddWidget.
            SettingsItem {
                implicitHeight: Math.max(DccStyle.itemHeight, addLabel.implicitHeight + 16)

                Label {
                    id: addLabel

                    x: 41
                    width: parent.width - x - 10
                    wrapMode: Text.Wrap
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTranslate("dcc::defapp::DefCategoryAddWidget", "Add")
                    color: addTap.pressed ? DccStyle.link : DccStyle.text
                    font.pixelSize: DccStyle.normalSize

                    TapHandler {
                        id: addTap

                        onTapped: {
                            page.addMime = group.modelData.name
                            if (page.host)
                                page.host.holdFrame(true)
                            fileDialog.open()
                        }
                    }
                }
            }
        }
    }

    FileDialog {
        id: fileDialog

        title: qsTranslate("dcc::defapp::DefCategoryAddWidget", "Open Desktop file")
        currentFolder: StandardPaths.writableLocation(StandardPaths.HomeLocation)
        onAccepted: {
            page.worker.createFileFromPath(page.addMime, decodeURIComponent(selectedFile.toString().replace(/^file:\/\//, "")))
            if (page.host)
                page.host.holdFrame(false)
        }
        onRejected: {
            if (page.host)
                page.host.holdFrame(false)
        }
    }
}
