import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// User list, like dcc::accounts::AccountsWidget.
ModulePage {
    id: page

    readonly property QtObject model: objects.model
    readonly property QtObject worker: objects.worker
    readonly property QtObject fingerModel: objects.fingerModel
    readonly property QtObject fingerWorker: objects.fingerWorker
    // AD domain support is built in.
    readonly property bool hasDomain: model.isJoinADDomain !== undefined

    function tr(text) {
        return qsTranslate("dcc::accounts::AccountsWidget", text)
    }

    function openUser(user) {
        page.push(detailComponent, { user: user })
    }

    title: tr("Accounts")

    // Opened with a user name, like showPage().
    onPageRequested: name => {
        const user = model.users.find(user => user.name === name)
        if (user)
            openUser(user)
        else
            console.warn("user not found", name)
    }

    onActiveChanged: {
        if (active && hasDomain)
            worker.refreshADDomain()
    }

    SettingsGroup {
        Repeater {
            model: page.model.users

            // Like UserOptionItem.
            NextPageItem {
                required property QtObject modelData

                title: modelData.fullname !== "" ? modelData.fullname : modelData.name
                leadingWidth: 24
                onClicked: page.openUser(modelData)

                leading: Avatar {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 24
                    height: 24
                    source: modelData.currentAvatar
                }
            }
        }
    }

    Button {
        width: parent.width
        text: page.tr("Create Account")
        onClicked: page.push(createComponent)
    }

    Button {
        visible: page.hasDomain
        enabled: !page.model.isADUserLogind
        width: parent.width
        text: page.model.isJoinADDomain ? page.tr("Leave domain") : page.tr("Join domain")
        onClicked: {
            if (page.model.isJoinADDomain) {
                page.worker.ADDomainHandle("", "", "")
                return
            }
            page.host.holdFrame(true)
            domainDialog.open()
        }
    }

    DomainDialog {
        id: domainDialog

        onSubmitted: (server, admin, password) => page.worker.ADDomainHandle(server, admin, password)
        onClosed: page.host.holdFrame(false)
    }

    Component {
        id: detailComponent

        AccountDetailPage {
            model: page.model
            worker: page.worker
            fingerModel: page.fingerModel
            fingerWorker: page.fingerWorker
            host: page.host
        }
    }

    Component {
        id: createComponent

        CreatePage {
            worker: page.worker
        }
    }
}
