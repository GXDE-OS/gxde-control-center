import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// gxdm welcome screen settings, like dcc::personalization::GxdmWidget.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker
    property QtObject host
    property bool x11Greeter: false

    function tr(text) {
        return qsTranslate("dcc::personalization::GxdmWidget", text)
    }

    function dm(...args) {
        return DBus.call("top.gxde.DisplayManager", "/top/gxde/DisplayManager",
                         "top.gxde.DisplayManager", ...args)
    }

    function refresh() {
        const reply = dm("GreeterDisplayServer")
        if (reply.ok && reply.values.length > 0)
            x11Greeter = reply.values[0] === "x11"
    }

    title: tr("Display manager")

    Component.onCompleted: refresh()

    SettingsGroup {
        title: page.tr("Welcome screen wallpaper (global)")

        FileChooseItem {
            title: page.tr("Change wallpaper")
            nameFilters: [page.tr("Images (*.png *.jpg *.jpeg *.bmp)")]
            host: page.host
            onChosen: path => page.dm("SetWallpaper", [path], "s")
        }

        NextPageItem {
            title: page.tr("Restore default wallpaper")
            // Single user follows their lock screen wallpaper, many users
            // get the default login wallpaper.
            onClicked: page.dm("ClearWallpaper")
        }
    }

    SettingsGroup {
        title: page.tr("Welcome screen mouse cursor (global)")

        NextPageItem {
            title: page.tr("Select mouse cursor")
            onClicked: {
                page.worker.refreshTheme()
                page.push(cursorComponent)
            }
        }
    }

    SettingsGroup {
        title: page.tr("Experimental features")

        SettingsItem {
            implicitHeight: warning.implicitHeight + 8

            TipsLabel {
                id: warning

                anchors.verticalCenter: parent.verticalCenter
                leftPadding: 4
                rightPadding: 4
                text: page.tr("Do not touch the settings below unless you know what you are doing")
            }
        }

        SwitchItem {
            title: page.tr("Switch to the X11 welcome screen frontend (restart required)")
            checked: page.x11Greeter
            onToggled: checked => {
                page.x11Greeter = checked
                if (!page.dm("SetGreeterDisplayServer", [checked ? "x11" : "wayland"], "s").ok)
                    page.refresh()
            }
        }
    }

    Component {
        id: cursorComponent

        CursorThemePage {
            title: qsTranslate("dcc::personalization::PersonalizationModule", "Welcome screen mouse cursor (global)")
            themeModel: page.model.mouseModel
            service: "top.gxde.DisplayManager"
            path: "/top/gxde/DisplayManager"
        }
    }
}
