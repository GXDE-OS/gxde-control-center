import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// gxde-wm settings over D-Bus, like dcc::personalization::GxwmWidget.
SubPage {
    id: page

    required property QtObject worker
    property bool minButton: true
    property bool maxButton: true
    property bool closeButton: true
    // 0 is zoom, 1 is magic lamp.
    property int minimizeEffect: 0
    property bool forceRoundCorner: false
    property bool excludeLayerShell: false

    function tr(text) {
        return qsTranslate("dcc::personalization::GxwmWidget", text)
    }

    function buttons(...args) {
        return DBus.call("top.gxde.Wlcom.WindowBtn", "/top/gxde/Wlcom/WindowBtn",
                         "top.gxde.Wlcom.WindowBtn", ...args)
    }

    function corner(...args) {
        return DBus.call("top.gxde.Wlcom.WindowCorner", "/top/gxde/Wlcom/WindowCorner",
                         "top.gxde.Wlcom.WindowCorner", ...args)
    }

    function view(...args) {
        return DBus.call("com.kylin.Wlcom", "/com/kylin/Wlcom/View", "com.kylin.Wlcom.View", ...args)
    }

    function refresh() {
        let reply = buttons("GetGtkDecorationButtons")
        if (reply.ok && reply.values.length === 3) {
            minButton = reply.values[0]
            maxButton = reply.values[1]
            closeButton = reply.values[2]
        }
        reply = view("GetMinimizeEffect")
        if (reply.ok && reply.values.length > 0)
            minimizeEffect = reply.values[0]
        reply = corner("GetForceRoundCorner")
        if (reply.ok && reply.values.length > 0)
            forceRoundCorner = reply.values[0]
        reply = corner("GetForceRoundCornerExcludeLayerShell")
        if (reply.ok && reply.values.length > 0)
            excludeLayerShell = reply.values[0]
    }

    function setButtons(min, max, close) {
        minButton = min
        maxButton = max
        closeButton = close
        if (!buttons("SetGtkDecorationButtons", [min, max, close], "bbb").ok)
            refresh()
    }

    function setMinimizeEffect(effect) {
        minimizeEffect = effect
        if (!view("SetMinimizeEffect", [effect], "u").ok)
            refresh()
    }

    title: tr("Window manager")

    Component.onCompleted: refresh()

    SettingsGroup {
        title: page.tr("GTK title bar buttons")

        SwitchItem {
            title: page.tr("Minimize button")
            checked: page.minButton
            onToggled: checked => page.setButtons(checked, page.maxButton, page.closeButton)
        }

        SwitchItem {
            title: page.tr("Maximize button")
            checked: page.maxButton
            onToggled: checked => page.setButtons(page.minButton, checked, page.closeButton)
        }

        SwitchItem {
            title: page.tr("Close button")
            checked: page.closeButton
            onToggled: checked => page.setButtons(page.minButton, page.maxButton, checked)
        }
    }

    SettingsGroup {
        title: page.tr("Minimize animation")

        OptionItem {
            title: page.tr("Zoom")
            selected: page.minimizeEffect !== 1
            onClicked: page.setMinimizeEffect(0)
        }

        OptionItem {
            title: page.tr("Magic lamp")
            selected: page.minimizeEffect === 1
            onClicked: page.setMinimizeEffect(1)
        }
    }

    SettingsGroup {
        title: page.tr("Window effects")
        visible: page.worker.blurSettingsAvailable()

        NextPageItem {
            title: page.tr("Blur settings")
            onClicked: page.push(blurComponent)
        }
    }

    SettingsGroup {
        title: page.tr("Experimental features")

        SettingsItem {
            implicitHeight: warning.implicitHeight + 8

            TipsLabel {
                id: warning

                anchors.verticalCenter: parent.verticalCenter
                text: page.tr("Do not touch the settings below unless you know what you are doing")
            }
        }

        SwitchItem {
            title: page.tr("Force clipping of rounded corners (unstable)")
            checked: page.forceRoundCorner
            onToggled: checked => {
                page.forceRoundCorner = checked
                if (!page.corner("SetForceRoundCorner", [checked], "b").ok)
                    page.refresh()
            }
        }

        SwitchItem {
            enabled: page.forceRoundCorner
            title: page.tr("Exclude layer-shell surfaces (top bar, Dock, control center, etc.)")
            checked: page.excludeLayerShell
            onToggled: checked => {
                page.excludeLayerShell = checked
                if (!page.corner("SetForceRoundCornerExcludeLayerShell", [checked], "b").ok)
                    page.refresh()
            }
        }
    }

    Component {
        id: blurComponent

        BlurPage {
            worker: page.worker
        }
    }
}
