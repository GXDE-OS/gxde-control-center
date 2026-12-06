import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// System Information, like dcc::systeminfo::SystemInfoWidget.
ModulePage {
    id: page

    readonly property QtObject model: objects.model
    readonly property QtObject worker: objects.worker
    readonly property bool hasGrub: model.entryLists !== undefined
    readonly property bool showDistro: model.distroid !== "" && model.distroid !== "Deepin"

    function tr(text) {
        return qsTranslate("dcc::systeminfo::SystemInfoWidget", text)
    }

    title: tr("System Information")

    SettingsGroup {
        // Logo and copyright, like LogoItem.
        SettingsItem {
            implicitHeight: logoColumn.implicitHeight + 45

            Column {
                id: logoColumn

                y: 25
                width: parent.width
                spacing: 15

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    source: page.worker.logo()
                }

                Label {
                    width: parent.width - 20
                    anchors.horizontalCenter: parent.horizontalCenter
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: page.worker.copyright()
                    color: DccStyle.tips
                    font.pixelSize: DccStyle.smallSize
                }
            }
        }

        TitleValueItem {
            visible: page.showDistro
            title: page.tr("Distribution:")
            value: page.model.distroid
            selectable: true
        }

        TitleValueItem {
            visible: page.showDistro
            title: page.tr("Distribution Release:")
            value: page.model.distroid.toLowerCase() === "arch" && page.model.distrover.toLowerCase() === "rolling"
                   ? page.tr("rolling") : page.model.distrover
            selectable: true
        }

        TitleValueItem {
            title: page.tr("Edition:")
            value: page.model.version
            selectable: true
        }

        TitleValueItem {
            title: page.tr("Type:")
            value: page.tr("%1Bit").arg(page.model.type)
            selectable: true
        }

        TitleValueItem {
            title: page.tr("Processor:")
            value: page.model.processor
            selectable: true
        }

        TitleValueItem {
            title: page.tr("Memory:")
            value: page.model.memory
            selectable: true
        }

        TitleValueItem {
            title: page.tr("Disk:")
            value: page.model.disk
            selectable: true
        }

        TitleValueItem {
            title: page.tr("Kernel:")
            value: page.model.kernelVersion
            selectable: true
        }

        TitleValueItem {
            title: page.tr("Session:")
            value: page.model.xdgSessionType
            selectable: true
        }

        NextPageItem {
            title: page.tr("System website")
            onClicked: page.worker.openWebsite()
        }
    }

    SettingsGroup {
        NextPageItem {
            title: page.tr("Edition License")
            onClicked: page.push(licenseComponent)
        }
    }

    SettingsGroup {
        visible: page.hasGrub

        NextPageItem {
            title: page.tr("Boot Menu")
            onClicked: {
                page.worker.loadGrubSettings()
                page.push(bootComponent)
            }
        }
    }

    Component {
        id: licenseComponent

        LicensePage {
            worker: page.worker
        }
    }

    Component {
        id: bootComponent

        BootPage {
            model: page.model
            worker: page.worker
            host: page.host
        }
    }
}
