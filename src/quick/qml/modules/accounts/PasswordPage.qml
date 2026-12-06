import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter
import "Password.js" as Password

// Change the password, like dcc::accounts::ModifyPasswordPage.
SubPage {
    id: page

    required property QtObject user
    required property QtObject worker
    readonly property bool hasPassword: user.passwordStatus !== "NP"
    readonly property bool strongCheck: worker.strongPasswordCheck()

    function tr(text) {
        return qsTranslate("dcc::accounts::ModifyPasswordPage", text)
    }

    function check() {
        oldPassword.error = user.passwordStatus === "P" && oldPassword.text === ""
        newPassword.error = newPassword.text === "" || oldPassword.text === newPassword.text
        repeatPassword.error = repeatPassword.text !== newPassword.text
    }

    function submit() {
        check()
        if (oldPassword.text === newPassword.text) {
            newPassword.alert = tr("New password should differ from the current one")
            return
        }
        if ((hasPassword && oldPassword.text === "") || newPassword.text === "" || repeatPassword.text === "")
            return
        if (newPassword.text !== repeatPassword.text)
            return
        worker.setPasswordFor(user, oldPassword.text, newPassword.text)
    }

    title: tr("Password") + " - " + (user.fullname !== "" ? user.fullname : user.name)

    Connections {
        target: page.user

        function onPasswordModifyFinished(exitCode) {
            if (exitCode === 0)
                page.back()
            else
                oldPassword.error = true
        }
    }

    SettingsGroup {
        LineEditItem {
            id: oldPassword

            visible: page.hasPassword
            title: page.tr("Current Password")
            placeholderText: page.tr("Required")
            echoMode: TextInput.Password
            onEditingFinished: {
                oldPassword.alert = ""
                newPassword.alert = ""
                repeatPassword.alert = ""
            }
        }

        LineEditItem {
            id: newPassword

            title: page.tr("New Password")
            placeholderText: page.tr("Required")
            echoMode: TextInput.Password
            onEditingFinished: alert = Password.alertFor(text, page.user.name, page.strongCheck, page.tr)
        }

        LineEditItem {
            id: repeatPassword

            title: page.tr("Repeat Password")
            placeholderText: page.tr("Required")
            echoMode: TextInput.Password
            onEditingFinished: {
                page.check()
                if (newPassword.alert === "")
                    alert = Password.alertFor(text, page.user.name, page.strongCheck, page.tr)
            }
        }
    }

    ButtonRow {
        leftText: page.tr("Cancel")
        rightText: page.tr("Accept")
        onLeftClicked: page.back()
        onRightClicked: page.submit()
    }
}
