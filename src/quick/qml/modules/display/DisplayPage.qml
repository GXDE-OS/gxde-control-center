import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Display, like dcc::display::DisplayWidget.
ModulePage {
    id: page

    readonly property QtObject model: objects.model
    readonly property QtObject worker: objects.worker
    readonly property QtObject module: objects.module
    readonly property QtObject nightColor: objects.nightColor || null
    readonly property QtObject miracastModel: objects.miracastModel || null
    readonly property QtObject miracastWorker: objects.miracastWorker || null
    readonly property var monitors: model.monitors
    readonly property bool multi: monitors.length > 1
    // Copy and only-one modes turn off scaling per monitor, like
    // setIndividualScalingEnabled().
    property bool scalingWanted: true
    readonly property bool individualScaling: multi && scalingWanted && model.allowEnableMultiScaleRatio

    // Same values as the *_MODE defines in displayworker.h.
    readonly property int customMode: 0
    readonly property int mergeMode: 1
    readonly property int extendMode: 2
    readonly property int singleMode: 3

    function tr(text) {
        return qsTranslate("dcc::display::DisplayWidget", text)
    }

    function modeTr(text) {
        return qsTranslate("DisplayControlModel", text)
    }

    title: tr("Display")

    onPageRequested: name => {
        if (name === "brightness")
            openBrightness()
        else if (name === "resolution" && !multi)
            push(resolutionComponent)
        else if (name === "scaling" && individualScaling)
            push(scalingComponent)
    }

    function openBrightness() {
        worker.updateNightModeStatus()
        if (nightColor)
            nightColor.refresh()
        push(brightnessComponent)
    }

    // Copy, extend or one monitor, like DisplayControlPage.
    SettingsGroup {
        visible: page.multi

        ModeItem {
            title: page.modeTr("Copy")
            description: page.modeTr("Copy the screen contents to one or more screens")
            iconSource: "qrc:/frame/themes/dark/icons/copy_mode.png"
            selected: page.model.displayMode === page.mergeMode
            onClicked: {
                page.scalingWanted = false
                page.worker.duplicateMode()
            }
        }

        ModeItem {
            title: page.modeTr("Extend")
            description: page.modeTr("Extend the screen contents to display different contents on different screens")
            iconSource: "qrc:/frame/themes/dark/icons/extend_mode.png"
            selected: page.model.displayMode === page.extendMode
            onClicked: {
                page.scalingWanted = true
                page.worker.extendMode()
            }
        }

        Repeater {
            model: page.monitors

            ModeItem {
                required property QtObject modelData
                required property int index

                title: page.modeTr("Only Displayed on %1").arg(modelData.name)
                description: page.modeTr("Screen contents are only displayed on %1").arg(modelData.name)
                iconSource: index > 0 ? "qrc:/frame/themes/dark/icons/only2.png"
                                      : "qrc:/frame/themes/dark/icons/only1.png"
                selected: page.model.displayMode === page.singleMode && page.model.primary === modelData.name
                onClicked: {
                    page.scalingWanted = false
                    page.worker.onlyMonitor(modelData.name)
                }
            }
        }
    }

    SettingsGroup {
        ScaleSlider {
            visible: !page.individualScaling
            title: page.tr("Display Scaling")
            scale: page.model.uiScale
            onScaleRequested: scale => page.worker.setUiScale(scale)
        }

        NextPageItem {
            visible: page.individualScaling
            title: page.tr("Scaling Settings")
            onClicked: page.push(scalingComponent)
        }
    }

    SettingsGroup {
        visible: page.worker.vncAvailable()

        NextPageItem {
            title: page.tr("VNC Remote")
            onClicked: page.push(vncComponent)
        }
    }

    SettingsGroup {
        visible: !page.multi

        NextPageItem {
            title: page.tr("Resolution/Rate")
            value: page.model.resolutionText
            onClicked: page.push(resolutionComponent)
        }
    }

    SettingsGroup {
        visible: page.miracastModel !== null && page.miracastModel.linkPaths.length > 0

        Repeater {
            model: page.miracastModel ? page.miracastModel.linkPaths : []

            NextPageItem {
                required property string modelData

                title: page.tr("Wireless Screen Projection")
                onClicked: page.push(miracastComponent, { path: modelData })
            }
        }
    }

    SettingsGroup {
        NextPageItem {
            title: page.tr("Brightness")
            onClicked: page.openBrightness()
        }
    }

    Button {
        visible: !page.multi
        width: parent.width
        text: page.tr("Rotate")
        // The dialog runs its own loop, so leave the click first.
        onClicked: Qt.callLater(page.module.openRotate)
    }

    Button {
        visible: page.multi
        width: parent.width
        text: page.tr("Custom Settings")
        onClicked: {
            page.scalingWanted = true
            if (page.host)
                page.host.holdFrame(true)
            Qt.callLater(() => {
                page.module.openCustomSettings()
                if (page.host)
                    page.host.holdFrame(false)
            })
        }
    }

    Component {
        id: brightnessComponent

        BrightnessPage {
            model: page.model
            worker: page.worker
            nightColor: page.nightColor
        }
    }

    Component {
        id: resolutionComponent

        ResolutionPage {
            model: page.model
            worker: page.worker
            module: page.module
        }
    }

    Component {
        id: scalingComponent

        ScalingPage {
            model: page.model
            worker: page.worker
        }
    }

    Component {
        id: vncComponent

        VncPage {
            worker: page.worker
        }
    }

    Component {
        id: miracastComponent

        MiracastPage {
            miracastModel: page.miracastModel
            miracastWorker: page.miracastWorker
        }
    }
}
