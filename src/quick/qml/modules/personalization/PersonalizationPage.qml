import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Personalization, like dcc::personalization::PersonalizationWidget.
ModulePage {
    id: page

    readonly property QtObject model: objects.model
    readonly property QtObject worker: objects.worker
    readonly property bool wayland: model.isWayland()
    // Bumped after a change, to read the panel states again.
    property int revision: 0
    property int radius: model.radius()
    property bool transparencyAvailable: false
    property bool transparencyEnabled: true

    function tr(text) {
        return qsTranslate("dcc::personalization::PersonalizationWidget", text)
    }

    function state(read) {
        revision
        return read()
    }

    function changed() {
        ++revision
    }

    function refreshTransparency() {
        if (page.wayland && page.transparencyAvailable)
            page.transparencyEnabled = page.worker.transparencyEnabled()
    }

    Component.onCompleted: {
        page.transparencyAvailable = page.worker.transparencyAvailable()
        page.refreshTransparency()
    }

    onActiveChanged: {
        if (active) {
            page.transparencyAvailable = page.worker.transparencyAvailable()
            page.refreshTransparency()
        }
    }

    title: tr("Personalization")

    SettingsGroup {
        visible: page.worker.blurAvailable()

        SliderItem {
            title: page.tr("Transparency")
            enabled: !page.wayland || page.transparencyEnabled
            leftIcon: "qrc:/personalization/themes/dark/icons/transparency_low.svg"
            rightIcon: "qrc:/personalization/themes/dark/icons/transparency_high.svg"
            from: 1
            to: 6
            stepSize: 1
            tickCount: 6
            value: page.model.opacityLevel
            onMoved: value => page.worker.setOpacity(value)
        }

        SliderItem {
            title: page.tr("Radius (Logout to apply)")
            valueText: page.radius
            from: 0
            to: 18
            stepSize: 1
            tickCount: 19
            value: page.radius
            onMoved: value => {
                page.model.setRadius(value)
                page.radius = page.model.radius()
            }
        }
    }

    SettingsGroup {
        NextPageItem {
            title: page.tr("Theme")
            onClicked: {
                page.worker.refreshTheme()
                page.push(themeComponent)
            }
        }

        NextPageItem {
            title: page.tr("Font")
            onClicked: {
                page.worker.refreshFont()
                page.push(fontsComponent)
            }
        }

        NextPageItem {
            visible: page.model.isInstallWallpaperChooser()
            title: page.tr("Wallpaper and Screensaver")
            onClicked: page.worker.startWallpaperChooser()
        }

        NextPageItem {
            visible: page.worker.gxwmAvailable()
            title: page.tr("Window manager")
            onClicked: page.push(gxwmComponent)
        }

        NextPageItem {
            visible: page.worker.gxdmAvailable()
            title: page.tr("Display manager")
            onClicked: page.push(gxdmComponent)
        }

        NextPageItem {
            visible: page.worker.gxlockAvailable()
            title: page.tr("Lock screen")
            onClicked: page.push(gxlockComponent)
        }

        SwitchItem {
            visible: page.wayland && page.transparencyAvailable
            title: page.tr("Window Effect")
            checked: page.transparencyEnabled
            onToggled: checked => {
                page.transparencyEnabled = checked
                if (!page.worker.setTransparencyEnabled(checked))
                    page.refreshTransparency()
            }
        }

        SwitchItem {
            visible: !page.wayland
            title: page.tr("Window Effect")
            checked: page.model.is3DWm
            onToggled: page.worker.switchWM()
        }

        SwitchItem {
            id: topPanel

            visible: page.model.isInstallTopPanel()
            title: page.tr("Top Panel")
            checked: page.state(() => page.model.isOpenTopPanel())
            onToggled: checked => {
                page.worker.setTopPanel(checked)
                if (!checked)
                    page.worker.setTopPanelGlobalMenu(false)
                page.changed()
            }
        }

        SwitchItem {
            visible: topPanel.visible && topPanel.checked
            title: page.tr("Top Panel Global Menu")
            checked: page.state(() => page.model.isOpenTopPanelGlobalMenu())
            onToggled: checked => {
                page.worker.setTopPanelGlobalMenu(checked)
                page.changed()
            }
        }

        SwitchItem {
            visible: page.model.isInstallBottomPanel() && !page.wayland
            title: page.tr("Bottom Panel")
            checked: page.state(() => page.model.isOpenBottomPanel())
            onToggled: checked => {
                page.worker.setBottomPanel(checked)
                page.changed()
            }
        }

        SwitchItem {
            visible: page.model.isInstall20Launcher() && !page.wayland
            title: page.tr("Use deepin 20 style launcher")
            checked: page.state(() => page.model.isUse20Launcher())
            onToggled: checked => {
                page.worker.set20Launcher(checked)
                page.changed()
            }
        }

        SwitchItem {
            title: page.tr("Hide DDE Dock")
            checked: page.state(() => page.model.isHideDDEDock())
            onToggled: checked => {
                page.worker.setHideDDEDock(checked)
                page.changed()
            }
        }

        SwitchItem {
            title: page.tr("Dock's Mac Mode")
            checked: page.state(() => page.model.isDockUseMacMode())
            onToggled: checked => {
                page.worker.setDockUseMacMode(checked)
                // Mac mode needs the top panel with its global menu.
                if (checked) {
                    if (!page.model.isOpenTopPanel())
                        page.worker.setTopPanel(true)
                    page.worker.setTopPanelGlobalMenu(true)
                }
                page.changed()
            }
        }

        SwitchItem {
            title: page.tr("Enable Compact mode on DTK5 Apps (Relogin to take effect)")
            checked: page.state(() => page.model.isSizeMode())
            onToggled: checked => {
                page.worker.setSizeMode(checked)
                page.changed()
            }
        }
    }

    Component {
        id: themeComponent

        ThemePage {
            model: page.model
            worker: page.worker
        }
    }

    Component {
        id: fontsComponent

        FontsPage {
            model: page.model
            worker: page.worker
        }
    }

    Component {
        id: gxwmComponent

        GxwmPage {
            worker: page.worker
        }
    }

    Component {
        id: gxdmComponent

        GxdmPage {
            model: page.model
            worker: page.worker
            host: page.host
        }
    }

    Component {
        id: gxlockComponent

        GxlockPage {
            model: page.model
            worker: page.worker
            host: page.host
        }
    }
}
