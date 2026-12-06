import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Change the full name, like dcc::accounts::ModifyFullNamePage.
SubPage {
    id: page

    required property QtObject user
    required property QtObject worker

    function tr(text) {
        return qsTranslate("dcc::accounts::ModifyFullNamePage", text)
    }

    title: tr("Fullname Settings")

    Connections {
        target: page.worker

        function onAccountFullNameChangeFinished() {
            page.back()
        }
    }

    SettingsGroup {
        LineEditItem {
            id: fullname

            title: page.tr("Fullname:")
            text: page.user.fullname
        }
    }

    Button {
        width: parent.width
        text: page.tr("OK")
        onClicked: page.worker.setFullnameFor(page.user, fullname.text)
    }
}
