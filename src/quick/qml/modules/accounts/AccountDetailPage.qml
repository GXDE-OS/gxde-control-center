import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// One user, like dcc::accounts::AccountsDetailWidget.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker
    required property QtObject fingerModel
    required property QtObject fingerWorker
    required property QtObject user
    property QtObject host

    function tr(text) {
        return qsTranslate("dcc::accounts::AccountsDetailWidget", text)
    }

    title: user.fullname !== "" ? user.fullname : user.name

    Component.onCompleted: fingerWorker.refreshDevice()

    // Go back when the user is removed.
    Connections {
        target: page.model

        function onUsersChanged() {
            if (page.model.users.indexOf(page.user) < 0)
                page.back()
        }
    }

    SettingsGroup {
        NextPageItem {
            title: page.tr("Modify Avatar")
            onClicked: page.push(avatarComponent)
        }

        NextPageItem {
            title: page.tr("Modify Fullname")
            onClicked: page.push(fullnameComponent)
        }

        NextPageItem {
            enabled: page.user.isCurrentUser
            title: page.tr("Modify Password")
            onClicked: page.push(passwordComponent)
        }

        SwitchItem {
            enabled: page.user.isCurrentUser
            title: page.tr("Auto Login")
            checked: page.user.autoLogin
            onToggled: checked => page.worker.setAutoLoginFor(page.user, checked)
        }
    }

    SettingsGroup {
        visible: page.user.isCurrentUser && page.fingerModel.valid

        NextPageItem {
            title: page.tr("Fingerprint Password")
            onClicked: page.push(fingerComponent)
        }
    }

    Button {
        width: parent.width
        enabled: !page.user.online
        text: page.tr("Delete Account")
        onClicked: {
            if (page.host)
                page.host.holdFrame(true)
            removeDialog.open()
        }
    }

    TipsLabel {
        visible: page.user.online
        leftPadding: 16
        rightPadding: 10
        color: DccStyle.text
        text: page.tr("Unable to delete, current user logged in")
    }

    RemoveUserDialog {
        id: removeDialog

        user: page.user
        onDeleteConfirmed: deleteHome => {
            page.worker.deleteAccountFor(page.user, deleteHome)
            page.back()
        }
        onClosed: {
            if (page.host)
                page.host.holdFrame(false)
        }
    }

    Component {
        id: avatarComponent

        AvatarPage {
            user: page.user
            worker: page.worker
        }
    }

    Component {
        id: fullnameComponent

        FullnamePage {
            user: page.user
            worker: page.worker
        }
    }

    Component {
        id: passwordComponent

        PasswordPage {
            user: page.user
            worker: page.worker
        }
    }

    Component {
        id: fingerComponent

        FingerPage {
            user: page.user
            fingerModel: page.fingerModel
            fingerWorker: page.fingerWorker
        }
    }
}
