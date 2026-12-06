import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Share the screen with x11vnc, like dcc::display::VNCRemote.
SubPage {
    id: page

    required property QtObject worker
    property bool enabledVnc: worker.vncEnabled()
    property string status

    function tr(text) {
        return qsTranslate("dcc::display::VNCRemote", text)
    }

    title: tr("VNC Remote")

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
        text: page.tr("You can use IP address and VNC View to connect.\nPort: 5900\nPower by x11vnc")
    }
}
