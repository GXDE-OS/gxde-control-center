import QtQuick
import QtQuick.Dialogs
import QtQuick.Controls.Gxde
import org.gxde.controlcenter
import "Keys.js" as Keys

// Add or change a custom shortcut, like dcc::keyboard::CustomContent and
// CustomEdit. info is null when adding.
SubPage {
    id: page

    required property QtObject shortcutModel
    required property QtObject worker
    property QtObject host
    property var info: null
    readonly property bool adding: info === null

    property string accels: adding ? "" : info.accels
    property bool grabbing: false
    property bool holding: false
    // The shortcut that already has these keys, or null.
    property var conflict: null

    function tr(text) {
        return adding ? qsTranslate("dcc::keyboard::CustomContent", text)
                      : qsTranslate("dcc::keyboard::CustomEdit", text)
    }

    function submit() {
        name.error = name.text === ""
        command.error = command.text === ""
        if (name.error || command.error || accels === "")
            return
        if (adding) {
            if (conflict)
                worker.disableShortcutFor(conflict.id, conflict.type)
            worker.addCustomShortcut(name.text, command.text, accels)
        } else {
            worker.saveCustomShortcutFor(info.id, info.type, name.text, command.text, accels,
                                         conflict ? conflict.id : "", conflict ? conflict.type : 0)
        }
        back()
    }

    title: tr("Shortcuts")

    // Same steps as CustomContent::keyEvent() and CustomEdit::keyEvent().
    Connections {
        target: page.shortcutModel

        function onKeyEvent(press, shortcut) {
            if (!page.grabbing)
                return
            if (press) {
                page.holding = true
                page.accels = shortcut
                return
            }
            page.grabbing = false
            page.holding = false
            if (shortcut === "") {
                page.accels = page.adding ? "" : page.info.accels
                page.conflict = null
                return
            }
            if (shortcut === "BackSpace" || shortcut === "Delete") {
                page.accels = ""
                page.conflict = null
                return
            }
            page.accels = shortcut
            const found = page.shortcutModel.conflictFor(shortcut)
            const same = !page.adding && found.id === page.info.id && found.type === page.info.type
            page.conflict = found.id !== undefined && !same ? found : null
        }
    }

    SettingsGroup {
        LineEditItem {
            id: name

            title: page.tr("Name")
            placeholderText: page.tr("Required")
            text: page.adding ? "" : page.info.name
            onTextEdited: error = false
        }

        LineEditItem {
            id: command

            title: page.tr("Command")
            placeholderText: page.tr("Required")
            text: page.adding ? "" : page.info.command
            fieldRightMargin: 36
            onTextEdited: error = false

            IconButton {
                anchors.right: parent.right
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                normalSource: "qrc:/keyboard/themes/dark/icons/loadfile_normal.svg"
                hoverSource: "qrc:/keyboard/themes/dark/icons/loadfile_hover.svg"
                pressSource: "qrc:/keyboard/themes/dark/icons/loadfile_press.svg"
                onClicked: {
                    if (page.host)
                        page.host.holdFrame(true)
                    fileDialog.open()
                }
            }
        }

        // Like CustomItem: click the keys to type new ones.
        ShortcutItem {
            title: qsTranslate("dcc::keyboard::CustomItem", "Shortcuts")
            accels: page.accels
            grabbing: page.grabbing && !page.holding
            onGrabRequested: {
                page.grabbing = true
                page.holding = false
                page.worker.grabKeyFor("", 0)
            }
        }
    }

    TipsLabel {
        visible: page.conflict !== null
        textFormat: Text.RichText
        text: page.conflict ? page.tr("This shortcut conflicts with %1, click on Add to make this shortcut effective immediately")
                                  .arg(Keys.conflictName(page.conflict)) : ""
    }

    ButtonRow {
        leftText: page.tr("Cancel")
        rightText: page.adding ? page.tr("Add") : page.tr("Save")
        onLeftClicked: page.back()
        onRightClicked: page.submit()
    }

    FileDialog {
        id: fileDialog

        title: page.tr("Choose File")
        currentFolder: "file:///usr/bin"
        onAccepted: command.text = decodeURIComponent(selectedFile.toString().replace(/^file:\/\//, ""))
        onVisibleChanged: {
            if (!visible && page.host)
                page.host.holdFrame(false)
        }
    }
}
