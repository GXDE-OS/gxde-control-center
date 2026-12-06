import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Ask before deleting a user, like dcc::accounts::RemoveUserDialog.
Dialog {
    id: dialog

    property QtObject user

    signal deleteConfirmed(bool deleteHome)

    function tr(text) {
        return qsTranslate("dcc::accounts::RemoveUserDialog", text)
    }

    anchors.centerIn: Overlay.overlay
    width: 380
    modal: true
    padding: 20

    onOpened: deleteHome.checked = true

    Column {
        width: parent.width
        spacing: 12

        Avatar {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 48
            height: 48
            source: dialog.user ? dialog.user.currentAvatar : ""
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: dialog.tr("Administrator permission required to delete account")
        }

        CheckBox {
            id: deleteHome

            anchors.horizontalCenter: parent.horizontalCenter
            checked: true
            text: dialog.tr("Delete account directory")
        }

        Row {
            width: parent.width
            spacing: 10

            Button {
                width: (parent.width - 10) / 2
                text: dialog.tr("Cancel")
                onClicked: dialog.close()
            }

            Button {
                width: (parent.width - 10) / 2
                text: dialog.tr("Delete")
                onClicked: {
                    dialog.deleteConfirmed(deleteHome.checked)
                    dialog.close()
                }
            }
        }
    }
}
