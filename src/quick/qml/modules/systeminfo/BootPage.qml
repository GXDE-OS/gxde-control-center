import QtQuick
import QtQuick.Dialogs
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Grub settings, like dcc::systeminfo::BootWidget.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker
    property QtObject host
    property bool liveInstalled: worker.liveInstalled()
    property bool liveBusy: false

    function tr(text) {
        return qsTranslate("dcc::systeminfo::BootWidget", text)
    }

    function setLive(on) {
        liveBusy = true
        if (on) {
            if (host)
                host.holdFrame(true)
            isoDialog.open()
        } else {
            worker.setLiveImage("")
        }
    }

    title: tr("Boot Menu")

    Connections {
        target: page.worker

        function onLiveFinished(installed) {
            page.liveInstalled = installed
            page.liveBusy = false
        }
    }

    SettingsGroup {
        // Boot entries on the grub background, like GrubBackgroundItem.
        SettingsItem {
            implicitHeight: 187
            clip: true

            Rectangle {
                anchors.fill: parent
                visible: !page.model.themeEnabled || !page.model.backgroundPath
                color: "black"
            }

            Image {
                anchors.fill: parent
                visible: page.model.themeEnabled
                fillMode: Image.PreserveAspectCrop
                cache: false
                asynchronous: true
                source: page.model.backgroundPath ? "file://" + page.model.backgroundPath : ""
            }

            ListView {
                id: entries

                anchors.horizontalCenter: parent.horizontalCenter
                y: 10
                width: 240
                height: parent.height - 20 - (updatingLabel.visible ? updatingLabel.height : 0)
                clip: true

                SmoothWheel {
                    flickable: entries
                }
                model: page.model.entryLists

                delegate: Item {
                    id: entry

                    required property string modelData

                    width: ListView.view.width
                    height: Math.max(30, entryLabel.implicitHeight + 8)

                    Image {
                        id: check

                        anchors.verticalCenter: parent.verticalCenter
                        width: 16
                        height: 16
                        sourceSize: Qt.size(16, 16)
                        visible: entry.modelData === page.model.defaultEntry
                        source: "qrc:/systeminfo/themes/common/icons/select.svg"
                    }

                    Label {
                        id: entryLabel

                        anchors.left: check.right
                        anchors.leftMargin: 6
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        wrapMode: Text.Wrap
                        text: entry.modelData
                        color: "white"
                        font.pixelSize: DccStyle.normalSize
                    }

                    TapHandler {
                        onTapped: page.worker.setDefaultEntry(entry.modelData)
                    }
                }

                ScrollBar.vertical: ScrollBar {}
            }

            TipsLabel {
                id: updatingLabel

                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 10
                visible: page.model.updating
                text: page.tr("Updating...")
            }
        }

        SwitchItem {
            title: page.tr("Startup Delay")
            checked: page.model.bootDelay
            onToggled: checked => page.worker.setBootDelay(checked)
        }

        SwitchItem {
            title: page.tr("Disable Theme")
            checked: page.model.themeDisabled
            onToggled: checked => page.worker.setThemeDisabled(checked)
        }

        SwitchItem {
            visible: page.worker.liveSupported()
            enabled: !page.liveBusy
            title: page.tr("Enable Live Mode")
            checked: page.liveInstalled
            onToggled: checked => page.setLive(checked)
        }
    }

    TipsLabel {
        width: parent.width
        leftPadding: 16
        rightPadding: 10
        text: page.tr("Switch theme on to view it in boot menu")
    }

    FileDialog {
        id: isoDialog

        title: "选择系统安装镜像"
        nameFilters: ["GXDE 系统安装镜像 (*.iso)", "所有文件 (*)"]
        onAccepted: {
            if (page.host)
                page.host.holdFrame(false)
            page.worker.setLiveImage(decodeURIComponent(selectedFile.toString().replace(/^file:\/\//, "")))
        }
        onRejected: {
            if (page.host)
                page.host.holdFrame(false)
            page.liveBusy = false
            // Put the switch back.
            page.liveInstalled = page.worker.liveInstalled()
        }
    }
}
