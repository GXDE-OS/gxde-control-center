import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Share the screen with x11vnc on X11 or wayvnc on Wayland, like dcc::display::VNCRemote.
SubPage {
    id: page

    required property QtObject worker
    property bool enabledVnc: worker.vncEnabled()
    property string status

    function tr(text) {
        return qsTranslate("dcc::display::VNCRemote", text)
    }

    title: tr("VNC Remote")

    Rectangle {
        width: parent.width
        height: userHintLabel.implicitHeight + 20
        radius: DccStyle.radius
        color: DccStyle.itemBackground
        border.color: DccStyle.link
        border.width: 1

        Label {
            id: userHintLabel
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            leftPadding: 12
            rightPadding: 12
            text: page.tr("Wayland VNC user name: %1").replace("%1", page.worker.vncUserName())
            color: DccStyle.link
            font.pixelSize: DccStyle.normalSize
            font.bold: true
            wrapMode: Text.Wrap
            verticalAlignment: Text.AlignVCenter
        }
    }

    TipsLabel {
        text: page.tr("Connect Password:")
    }

    SettingsGroup {
        SwitchItem {
            title: page.tr("VNC Remote")
            checked: page.enabledVnc
            onToggled: checked => {
                page.worker.setVncEnabled(checked)
                page.enabledVnc = checked
            }
        }
    }

    SettingsGroup {
        enabled: page.enabledVnc

        LineEditItem {
            id: password

            title: page.tr("New Password")
            echoMode: TextInput.Password
        }

        LineEditItem {
            id: repeat

            title: page.tr("Repeat Password")
            echoMode: TextInput.Password
        }
    }

    Button {
        width: parent.width
        enabled: page.enabledVnc
        text: page.tr("Set")
        onClicked: page.status = page.worker.setVncPassword(password.text, repeat.text)
                                 ? page.tr("Done") : page.tr("Setting Error!")
    }

    Button {
        width: parent.width
        enabled: page.enabledVnc
        text: page.tr("Remove Password")
        onClicked: {
            page.worker.removeVncPassword()
            page.status = page.tr("Removed")
        }
    }

    TipsLabel {
        visible: page.status !== ""
        enabled: page.enabledVnc
        text: page.status
    }

    TipsLabel {
        text: page.tr("You can use a VNC viewer to connect via IP address.\nPort: 5900\nX11 sessions use x11vnc; Wayland sessions use wayvnc.\nX11 and Wayland VNC settings are separate and are not interchangeable.")
    }
}
