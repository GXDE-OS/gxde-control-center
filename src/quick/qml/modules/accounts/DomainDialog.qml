import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Join an AD domain, like dcc::accounts::ADDialog.
Dialog {
    id: dialog

    signal submitted(string server, string admin, string password)

    function tr(text) {
        return qsTranslate("dcc::accounts::ADDialog", text)
    }

    anchors.centerIn: Overlay.overlay
    width: 360
    modal: true
    padding: 20

    onOpened: {
        server.text = ""
        admin.text = ""
        password.text = ""
        tried = false
        server.forceActiveFocus()
    }

    property bool tried: false

    Column {
        width: parent.width
        spacing: 10

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            sourceSize: Qt.size(64, 64)
            source: "qrc:/accounts/themes/dark/icons/default_avatar.svg"
        }

        TextField {
            id: server

            width: parent.width
            placeholderText: dialog.tr("Domain Server")
        }

        TextField {
            id: admin

            width: parent.width
            placeholderText: dialog.tr("Admin account")
        }

        TextField {
            id: password

            width: parent.width
            echoMode: TextInput.Password
            placeholderText: dialog.tr("Password")
        }

        Label {
            width: parent.width
            visible: dialog.tried && (server.text === "" || admin.text === "" || password.text === "")
            horizontalAlignment: Text.AlignHCenter
            color: DccStyle.warning
            text: "* " + dialog.tr("Domain Server") + " / " + dialog.tr("Admin account") + " / " + dialog.tr("Password")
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
                text: dialog.tr("Join domain")
                highlighted: true
                onClicked: {
                    dialog.tried = true
                    if (server.text === "" || admin.text === "" || password.text === "")
                        return
                    dialog.submitted(server.text, admin.text, password.text)
                    dialog.close()
                }
            }
        }
    }
}
