import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// gxde-lock settings, like dcc::personalization::GxlockWidget.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker
    property QtObject host
    property string lockStyle: "classic"
    property string userWallpaper

    function tr(text) {
        return qsTranslate("dcc::personalization::GxlockWidget", text)
    }

    function lock(...args) {
        return DBus.call("top.gxde.Lock", "/top/gxde/Lock", "top.gxde.Lock", ...args)
    }

    // gxde-lock setters reply with a bool.
    function lockOk(...args) {
        const reply = lock(...args)
        return reply.ok && reply.values.length > 0 && reply.values[0] === true
    }

    function lockString(method) {
        const reply = lock(method)
        return reply.ok && reply.values.length > 0 ? String(reply.values[0]) : ""
    }

    function refresh() {
        lockStyle = lockString("LockScreenStyle") === "modern" ? "modern" : "classic"
        // Empty when the user has no wallpaper of their own.
        userWallpaper = lockString("LockWallpaperOverride")
    }

    function setStyle(style) {
        if (lockOk("SetLockScreenStyle", [style], "s"))
            lockStyle = style
        else
            refresh()
    }

    title: tr("Lock screen")

    Component.onCompleted: refresh()

    SettingsGroup {
        title: page.tr("Lock screen style")

        OptionItem {
            title: page.tr("Classic")
            selected: page.lockStyle !== "modern"
            onClicked: page.setStyle("classic")
        }

        OptionItem {
            visible: page.worker.modernLockAvailable()
            title: page.tr("Modern")
            selected: page.lockStyle === "modern"
            onClicked: page.setStyle("modern")
        }
    }

    TipsLabel {
        text: qsTranslate("dcc::personalization::GxlockWidget", "Lock screen wallpaper supports static images and dynamic videos.")
    }

    SettingsGroup {
        title: page.tr("Lock screen wallpaper (current user)")

        FileChooseItem {
            title: page.tr("Choose lock screen wallpaper")
            path: page.userWallpaper
            nameFilters: [qsTranslate("dcc::personalization::GxlockWidget", "Images and videos (*.png *.jpg *.jpeg *.bmp *.gif *.webp *.mp4 *.mkv *.webm *.avi *.mov *.m4v *.mpg *.mpeg *.wmv *.flv *.ts *.3gp *.ogv)")]
            host: page.host
            onChosen: path => page.lockOk("SetLockWallpaperOverride", [path], "s")
        }

        NextPageItem {
            title: page.tr("Restore default lock screen wallpaper")
            onClicked: {
                page.lockOk("ClearLockWallpaperOverride")
                page.refresh()
            }
        }
    }

    SettingsGroup {
        title: page.tr("Lock screen wallpaper (global)")

        FileChooseItem {
            title: page.tr("Change wallpaper")
            nameFilters: [qsTranslate("dcc::personalization::GxlockWidget", "Images and videos (*.png *.jpg *.jpeg *.bmp *.gif *.webp *.mp4 *.mkv *.webm *.avi *.mov *.m4v *.mpg *.mpeg *.wmv *.flv *.ts *.3gp *.ogv)")]
            host: page.host
            onChosen: path => page.lockOk("SetWallpaper", [path], "s")
        }

        NextPageItem {
            title: page.tr("Restore default wallpaper")
            // No global wallpaper: each user falls back to their own.
            onClicked: page.lockOk("ClearWallpaper")
        }
    }

    SettingsGroup {
        title: page.tr("Lock screen mouse cursor (global)")

        NextPageItem {
            title: page.tr("Select mouse cursor")
            onClicked: {
                page.worker.refreshTheme()
                page.push(cursorComponent)
            }
        }
    }

    Component {
        id: cursorComponent

        CursorThemePage {
            title: qsTranslate("dcc::personalization::PersonalizationModule", "Lock screen mouse cursor (global)")
            themeModel: page.model.mouseModel
            service: "top.gxde.Lock"
            path: "/top/gxde/Lock"
        }
    }
}
