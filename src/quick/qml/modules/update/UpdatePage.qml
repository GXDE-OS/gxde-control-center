import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Update, like dcc::update::UpdateView.
ModulePage {
    id: page

    readonly property QtObject model: objects.model
    readonly property QtObject worker: objects.worker

    function tr(text) {
        return qsTranslate("dcc::update::UpdateView", text)
    }

    function openUpdates() {
        page.push(updatesComponent)
    }

    title: tr("Update")

    onPageRequested: modulePage => {
        if (modulePage === "available-updates")
            openUpdates()
    }

    SettingsGroup {
        NextPageItem {
            title: page.tr("Update")
            onClicked: page.openUpdates()
        }

        SwitchItem {
            id: notifySwitch

            title: page.tr("Disabled Upgrade Notifications")
            checked: page.worker.upgradeNotificationsDisabled()
            onToggled: checked => {
                page.worker.setUpgradeNotificationsDisabled(checked)
                notifySwitch.checked = page.worker.upgradeNotificationsDisabled()
            }
        }
    }

    Button {
        visible: page.worker.testingGroupAvailable()
        width: parent.width
        text: page.tr("Internal Testing Group Settings")
        onClicked: page.worker.joinTestingGroup()
    }

    Component {
        id: updatesComponent

        UpdateCtrlPage {
            model: page.model
            worker: page.worker
        }
    }
}
