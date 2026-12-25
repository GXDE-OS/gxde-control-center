import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Pick, add or delete an avatar, like dcc::accounts::ModifyAvatarPage.
SubPage {
    id: page

    required property QtObject user
    required property QtObject worker

    title: user.fullname !== "" ? user.fullname : user.name

    Grid {
        id: grid

        readonly property int cell: width / 4

        width: parent.width
        columns: 4
        rowSpacing: 15
        topPadding: 10

        Repeater {
            model: page.user.avatars

            Item {
                id: cellItem

                required property string modelData
                required property int index
                readonly property bool current: modelData === page.user.currentAvatar
                // Only the last custom avatar can go. The worker switches to a
                // standard avatar first when the custom one is currently in use.
                readonly property bool deletable: index === page.user.avatars.length - 1
                                                  && modelData.startsWith("file:///var/lib/AccountsService/icons/local")

                width: grid.cell
                height: 60

                Item {
                    anchors.centerIn: parent
                    width: 60
                    height: 60

                    Avatar {
                        anchors.fill: parent
                        source: cellItem.modelData
                    }

                    // White ring on the current avatar.
                    Rectangle {
                        anchors.fill: parent
                        visible: cellItem.current
                        radius: width / 2
                        color: "transparent"
                        border.width: 2
                        border.color: "white"
                    }

                    HoverHandler {
                        id: hover
                    }

                    TapHandler {
                        // The delete button is an overlay inside this item. Do
                        // not also select the avatar while the pointer is on it.
                        enabled: !deleteHover.hovered
                        onTapped: page.worker.setAvatarFor(page.user, cellItem.modelData)
                    }

                    IconButton {
                        id: deleteButton
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 5
                        visible: cellItem.deletable && hover.hovered
                        sourceSize: Qt.size(16, 16)
                        normalSource: "qrc:/accounts/themes/common/icons/avator_delete_normal.svg"
                        hoverSource: "qrc:/accounts/themes/common/icons/avator_delete_hover.svg"
                        pressSource: "qrc:/accounts/themes/common/icons/avator_delete_press.svg"
                        onClicked: page.worker.deleteAvatarFor(page.user, cellItem.modelData)

                        HoverHandler {
                            id: deleteHover
                        }
                    }
                }
            }
        }

        Item {
            width: grid.cell
            height: 60

            IconButton {
                anchors.centerIn: parent
                sourceSize: Qt.size(60, 60)
                normalSource: "qrc:/accounts/themes/common/icons/add_avatar_normal.svg"
                hoverSource: "qrc:/accounts/themes/common/icons/add_avatar_hover.svg"
                pressSource: "qrc:/accounts/themes/common/icons/add_avatar_press.svg"
                onClicked: page.worker.addNewAvatarFor(page.user)
            }
        }
    }
}
