import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter
import "Keys.js" as Keys

// The keys are taken: replace the other shortcut or type new keys, like
// dcc::keyboard::ShortcutContent.
SubPage {
    id: page

    required property QtObject shortcutModel
    required property QtObject worker
    required property var info
    required property string shortcut

    property string shown: shortcut
    property bool grabbing: false
    property var conflict: findConflict(shortcut)

    function tr(text) {
        return qsTranslate("dcc::keyboard::ShortcutContent", text)
    }

    function findConflict(keys) {
        const found = shortcutModel.conflictFor(keys)
        if (found.id === undefined || (found.id === info.id && found.type === info.type))
            return null
        return found
    }

    function replace() {
        if (info.accels !== shortcut) {
            if (shortcut === "")
                worker.disableShortcutFor(info.id, info.type)
            else
                worker.saveShortcutFor(info.id, info.type, shortcut,
                                       conflict ? conflict.id : "", conflict ? conflict.type : 0)
        }
        back()
    }

    title: tr("Shortcuts")

    // Same steps as ShortcutContent::keyEvent().
    Connections {
        target: page.shortcutModel

        function onKeyEvent(press, keys) {
            if (!page.grabbing || press)
                return
            page.grabbing = false
            if (keys === "") {
                page.conflict = null
                return
            }
            if (keys === "BackSpace" || keys === "Delete") {
                page.shortcut = ""
                page.shown = ""
                page.conflict = null
                return
            }
            page.shortcut = keys
            page.conflict = page.findConflict(keys)
            page.shown = page.conflict ? page.conflict.accels : keys
        }
    }

    SettingsGroup {
        ShortcutItem {
            title: page.info.name
            accels: page.shown
            grabbing: page.grabbing
            onGrabRequested: {
                page.grabbing = true
                page.worker.grabKeyFor("", 0)
            }
        }
    }

    ButtonRow {
        leftText: page.tr("Cancel")
        rightText: page.tr("Replace")
        onLeftClicked: page.back()
        onRightClicked: page.replace()
    }

    TipsLabel {
        visible: page.conflict !== null
        textFormat: Text.RichText
        text: page.conflict ? page.tr("This shortcut conflicts with  %1, click on Replace to make this shortcut effective immediately")
                                  .arg(Keys.conflictName(page.conflict)) : ""
    }
}
