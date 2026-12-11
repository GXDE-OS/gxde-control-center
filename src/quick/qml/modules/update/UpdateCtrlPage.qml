import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Check, download and install updates, like dcc::update::UpdateCtrlWidget.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker

    // Same order as UpdatesStatus in common.h.
    enum Status {
        Checking,
        Updated,
        UpdatesAvailable,
        Downloading,
        DownloadPaused,
        Downloaded,
        Installing,
        UpdateSucceeded,
        UpdateFailed,
        NeedRestart,
        NoNetwork,
        NoSpace,
        DependenciesBroken
    }

    readonly property int status: model.status
    readonly property bool showCheck: status === UpdateCtrlPage.Checking || status === UpdateCtrlPage.Updated
                                      || status === UpdateCtrlPage.NeedRestart
    readonly property bool showResult: status === UpdateCtrlPage.UpdateSucceeded || status === UpdateCtrlPage.UpdateFailed
                                       || status >= UpdateCtrlPage.NoNetwork
    readonly property bool showProgress: status >= UpdateCtrlPage.UpdatesAvailable && status <= UpdateCtrlPage.Installing
    readonly property bool waitDownload: status === UpdateCtrlPage.UpdatesAvailable || status === UpdateCtrlPage.Downloaded
    readonly property int percent: {
        if (status === UpdateCtrlPage.UpdatesAvailable)
            return 0
        if (status === UpdateCtrlPage.Downloaded)
            return 100
        return Math.floor(model.upgradeProgress * 100)
    }
    readonly property var apps: model.appList
    // The "dde" package means a new system edition.
    readonly property bool hasSystem: apps.some(app => app.id === "dde")
    readonly property int appCount: apps.length - (hasSystem ? 1 : 0)

    function tr(text, n) {
        return qsTranslate("dcc::update::UpdateCtrlWidget", text, "", n === undefined ? -1 : n)
    }

    // Like formatCap() in common.h.
    function formatSize(size) {
        const units = ["B", "KB", "MB", "GB", "TB"]
        if (size < 1024)
            return size + units[0]
        let i = 0
        let value = size
        while (value >= 1024 && i < units.length - 1) {
            value /= 1024
            ++i
        }
        return value.toFixed(2) + units[i]
    }

    function progressMessage() {
        switch (status) {
        case UpdateCtrlPage.UpdatesAvailable:
            return tr("Download and install updates")
        case UpdateCtrlPage.Downloading:
            return tr("%1% downloaded (Click to pause)").arg(percent)
        case UpdateCtrlPage.DownloadPaused:
            return tr("%1% downloaded (Click to continue)").arg(percent)
        case UpdateCtrlPage.Downloaded:
            return tr("Install updates")
        case UpdateCtrlPage.Installing:
            return model.upgradeMessage !== "" ? model.upgradeMessage : tr("Updating, please wait...")
        }
        return ""
    }

    function progressClicked() {
        switch (status) {
        case UpdateCtrlPage.UpdatesAvailable:
            worker.downloadAndDistUpgrade()
            break
        case UpdateCtrlPage.Downloading:
            worker.pauseDownload()
            break
        case UpdateCtrlPage.DownloadPaused:
            worker.resumeDownload()
            break
        case UpdateCtrlPage.Downloaded:
            worker.distUpgrade()
            break
        }
    }

    title: tr("Update")

    onShownChanged: worker.setUpdatePageShown(shown)
    Component.onCompleted: worker.setUpdatePageShown(shown)
    Component.onDestruction: worker.setUpdatePageShown(false)

    // Checking, up to date or restart needed, like LoadingItem.
    SettingsGroup {
        visible: page.showCheck

        SettingsItem {
            implicitHeight: Math.max(100, checkColumn.implicitHeight + 20)

            Column {
                id: checkColumn

                width: parent.width - 40
                anchors.centerIn: parent
                spacing: 10

                ProgressBar {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 200
                    visible: page.status === UpdateCtrlPage.Checking
                    from: 0
                    to: 1
                    value: page.model.updateProgress
                }

                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: parent.width
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                    color: DccStyle.text
                    font.pixelSize: DccStyle.normalSize
                    text: {
                        if (page.status === UpdateCtrlPage.Checking)
                            return page.tr("Checking for updates, please wait...")
                        if (page.status === UpdateCtrlPage.NeedRestart)
                            return page.tr("The newest system installed, restart to take effect")
                        return page.tr("Your system is up to date")
                    }
                }
            }
        }
    }

    // Success or failure, like ResultItem.
    SettingsGroup {
        visible: page.showResult

        SettingsItem {
            implicitHeight: resultColumn.implicitHeight + 30

            Column {
                id: resultColumn

                y: 15
                width: parent.width
                spacing: 10

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 50
                    height: 50
                    sourceSize: Qt.size(50, 50)
                    source: page.status === UpdateCtrlPage.UpdateSucceeded
                            ? "qrc:/update/themes/common/icons/success.svg"
                            : "qrc:/update/themes/common/icons/failed.svg"
                }

                Label {
                    width: parent.width - 40
                    anchors.horizontalCenter: parent.horizontalCenter
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    color: DccStyle.text
                    font.pixelSize: DccStyle.normalSize
                    text: {
                        if (page.status === UpdateCtrlPage.NoSpace)
                            return page.tr("Insufficient disk space, unable to update system.")
                        if (page.status === UpdateCtrlPage.DependenciesBroken)
                            return page.tr("Dependency error, failed to detect the updates")
                        if (page.status === UpdateCtrlPage.UpdateSucceeded)
                            return qsTranslate("dcc::update::ResultItem", "Updated successfully")
                        return qsTranslate("dcc::update::ResultItem", "Failed to update")
                    }
                }
            }
        }
    }

    // Log of the failed update.
    SettingsGroup {
        visible: page.status === UpdateCtrlPage.UpdateFailed && page.model.failureMessage !== ""

        SettingsItem {
            implicitHeight: Math.max(180, Math.min(320, logView.contentHeight + 20))

            ScrollView {
                id: logView

                anchors.fill: parent
                anchors.margins: 10

                TextArea {
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.NoWrap
                    font.family: "monospace"
                    text: page.model.failureMessage
                }
            }
        }
    }

    // Progress and action, like DownloadProgressBar.
    Rectangle {
        id: progressBar

        width: parent.width
        height: Math.max(36, progressLabel.implicitHeight + 16)
        visible: page.showProgress
        enabled: !(page.waitDownload && page.model.lowBattery)
        radius: DccStyle.radius
        color: Qt.rgba(0, 0, 0, 0.05)
        border.color: Qt.rgba(1, 1, 1, 0.05)

        Rectangle {
            width: parent.width * page.percent / 100
            height: parent.height
            visible: page.percent > 0
            radius: DccStyle.radius
            color: "#2ca7f8"
            border.color: "#378cfa"
        }

        Label {
            id: progressLabel

            anchors.centerIn: parent
            width: parent.width - 20
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            opacity: progressBar.enabled ? 1 : 0.4
            color: "white"
            font.pixelSize: DccStyle.normalSize
            text: page.progressMessage()
        }

        TapHandler {
            onTapped: page.progressClicked()
        }
    }

    Item {
        width: parent.width
        height: refreshButton.height

        Button {
            id: refreshButton

            anchors.right: parent.right
            enabled: page.status !== UpdateCtrlPage.Checking && page.status !== UpdateCtrlPage.Downloading
                     && page.status !== UpdateCtrlPage.Installing
            text: page.tr("Refresh")
            onClicked: page.worker.checkForUpdates()
        }
    }

    SettingsGroup {
        // Big downloads take long, like UpgradeWarningSize (500 MB).
        visible: page.showProgress && page.model.downloadSize / 1024 / 1024 >= 500

        SettingsItem {
            implicitHeight: warningLabel.implicitHeight + 30

            Label {
                id: warningLabel

                anchors.centerIn: parent
                width: parent.width - 40
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                color: DccStyle.text
                font.pixelSize: DccStyle.normalSize
                text: page.tr("This update may take a long time, please do not shut down or reboot during the process")
            }
        }
    }

    SettingsGroup {
        visible: page.showProgress

        // Count and size, like SummaryItem.
        SettingsItem {
            implicitHeight: Math.max(36 * 3, summaryColumn.implicitHeight + 20)

            Column {
                id: summaryColumn

                anchors.centerIn: parent
                width: parent.width - 40
                spacing: 4

                Label {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    color: DccStyle.text
                    font.pixelSize: DccStyle.normalSize
                    text: {
                        if (!page.hasSystem)
                            return page.tr("%n application update(s) detected", page.appCount)
                        if (page.appCount === 0)
                            return page.tr("New system edition detected")
                        return page.tr("New system edition and %n application update(s) detected", page.appCount)
                    }
                }

                Label {
                    width: parent.width
                    visible: page.model.downloadSize > 0
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    color: DccStyle.tips
                    font.pixelSize: DccStyle.smallSize
                    text: page.tr("Download size: %1").arg(page.formatSize(page.model.downloadSize))
                }
            }
        }

        Repeater {
            model: page.apps

            UpdateItem {}
        }
    }

    TipsLabel {
        visible: page.waitDownload && page.model.lowBattery
        horizontalAlignment: Text.AlignHCenter
        text: page.tr("Your battery is lower than 50%, please plug in to continue")
    }

    TipsLabel {
        visible: page.status === UpdateCtrlPage.UpdateSucceeded && page.model.restartRequired
        horizontalAlignment: Text.AlignHCenter
        text: page.tr("Please restart to use the system and applications properly after updated")
    }

    TipsLabel {
        visible: page.status === UpdateCtrlPage.NoNetwork
        horizontalAlignment: Text.AlignHCenter
        text: page.tr("Network disconnected, please retry after connected")
    }
}
