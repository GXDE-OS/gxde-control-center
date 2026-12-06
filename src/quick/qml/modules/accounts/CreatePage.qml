import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter
import "Password.js" as Password

// Create a user, like dcc::accounts::CreatePage.
SubPage {
    id: page

    required property QtObject worker
    // A new User with a random avatar.
    property QtObject newUser: worker.newUser()
    readonly property bool strongCheck: worker.strongPasswordCheck()

    function tr(text) {
        return qsTranslate("dcc::accounts::CreatePage", text)
    }

    function clearAlerts() {
        username.alert = ""
        password.alert = ""
        repeatPassword.alert = ""
    }

    function create() {
        clearAlerts()
        if (username.text === "") {
            username.alert = tr("Username can't be empty")
            return
        }
        if (password.text === "") {
            password.alert = tr("Password can't be empty")
            return
        }
        worker.createAccountFor(newUser, username.text, password.text, repeatPassword.text)
    }

    title: tr("New Account")

    Component.onDestruction: worker.releaseUser(newUser)

    Connections {
        target: page.worker

        // Same order as CreationResult::ResultType.
        function onAccountCreationFinished(result) {
            switch (result.type) {
            case 0:
                username.alert = result.message
                break
            case 2:
                repeatPassword.alert = result.message
                break
            case 3:
                console.warn("error encountered creating user:", result.message)
                page.back()
                break
            case 4:
                page.back()
                break
            }
        }
    }

    Avatar {
        anchors.horizontalCenter: parent.horizontalCenter
        width: 90
        height: 90
        source: page.newUser ? page.newUser.currentAvatar : ""
    }

    SettingsGroup {
        LineEditItem {
            id: username

            title: page.tr("Username")
            placeholderText: page.tr("Required")
            // User names are lower case.
            onTextEdited: {
                const lower = text.toLowerCase()
                if (lower !== text) {
                    const pos = field.cursorPosition
                    text = lower
                    field.cursorPosition = pos
                }
                page.clearAlerts()
            }
        }

        LineEditItem {
            id: password

            title: page.tr("Password")
            placeholderText: page.tr("Required")
            echoMode: TextInput.Password
            onTextEdited: page.clearAlerts()
            onEditingFinished: alert = Password.alertFor(text, username.text, page.strongCheck, page.tr)
        }

        LineEditItem {
            id: repeatPassword

            title: page.tr("Repeat password")
            placeholderText: page.tr("Required")
            echoMode: TextInput.Password
            onTextEdited: page.clearAlerts()
            onEditingFinished: {
                if (password.alert === "")
                    alert = Password.alertFor(text, username.text, page.strongCheck, page.tr)
            }
        }
    }

    ButtonRow {
        leftText: page.tr("Cancel")
        rightText: page.tr("Create")
        onLeftClicked: page.back()
        onRightClicked: page.create()
    }
}
