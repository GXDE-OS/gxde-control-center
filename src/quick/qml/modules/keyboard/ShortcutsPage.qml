import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter
import "Keys.js" as Keys

// All shortcuts, like dcc::keyboard::ShortcutWidget.
SubPage {
    id: page

    required property QtObject shortcutModel
    required property QtObject worker
    property QtObject host
    readonly property bool wayland: Qt.platform.pluginName.startsWith("wayland")

    // The shortcut waiting for keys, and the keys held so far.
    property var grabInfo: null
    property var preview: null

    // Same values as ShortcutModel::InfoType.
    readonly property int systemType: 0
    readonly property int customType: 1
    readonly property int windowType: 3
    readonly property int workspaceType: 4

    function tr(text) {
        return qsTranslate("dcc::keyboard::ShortcutWidget", text)
    }

    function list(type) {
        shortcutModel.revision
        return shortcutModel.shortcuts(type)
    }

    function grab(info) {
        grabInfo = info
        preview = null
        worker.grabKeyFor(info.id, info.type)
    }

    function stopGrab() {
        grabInfo = null
        preview = null
    }

    function isGrabbing(info) {
        return grabInfo !== null && info.id === grabInfo.id && info.type === grabInfo.type
    }

    readonly property var customList: list(customType)
    readonly property var searchResult: {
        const text = search.text.toLowerCase()
        if (text === "")
            return []
        const all = list(systemType).concat(list(windowType), list(workspaceType), customList)
        return all.filter(info => info.name.toLowerCase().includes(text)
                          || Keys.plusText(info.accels).toLowerCase().includes(text))
    }

    title: tr("Shortcuts")

    Component.onCompleted: worker.refreshShortcut()

    // Same steps as ShortcutWidget::onKeyEvent().
    Connections {
        target: page.shortcutModel

        function onKeyEvent(press, shortcut) {
            const current = page.grabInfo
            if (current === null)
                return
            const conflict = page.shortcutModel.conflictFor(shortcut)
            if (conflict.id === current.id && conflict.type === current.type) {
                page.stopGrab()
                return
            }
            if (press) {
                page.preview = shortcut
                return
            }
            page.stopGrab()
            if (shortcut === "")
                return
            if (shortcut === "BackSpace" || shortcut === "Delete") {
                page.worker.disableShortcutFor(current.id, current.type)
            } else if (conflict.id !== undefined) {
                page.push(conflictComponent, { info: current, shortcut: shortcut })
            } else {
                page.worker.saveShortcutFor(current.id, current.type, shortcut)
            }
        }
    }

    component ShortcutRow: ShortcutItem {
        required property var modelData

        title: modelData.name
        grabbing: page.isGrabbing(modelData) && page.preview === null
        accels: page.isGrabbing(modelData) && page.preview !== null ? page.preview : modelData.accels
        onGrabRequested: page.grab(modelData)
    }

    TextField {
        id: search

        width: parent.width
        placeholderText: qsTranslate("SearchInput", "Search")
    }

    SettingsGroup {
        visible: search.text !== ""

        Repeater {
            model: page.searchResult

            ShortcutRow { }
        }
    }

    SettingsGroup {
        visible: search.text === ""
        title: page.tr("System")

        Repeater {
            model: page.list(page.systemType)

            ShortcutRow { }
        }
    }

    SettingsGroup {
        visible: search.text === ""
        title: page.tr("Window")

        Repeater {
            model: page.list(page.windowType)

            ShortcutRow { }
        }
    }

    SettingsGroup {
        visible: search.text === ""
        title: page.tr("WorkSpace")

        Repeater {
            model: page.list(page.workspaceType)

            ShortcutRow { }
        }
    }

    SettingsGroup {
        visible: search.text === "" && page.customList.length > 0

        SettingsHead {
            id: customHead

            title: page.tr("Custom Shortcut")
        }

        Repeater {
            model: page.customList

            ShortcutRow {
                editMode: customHead.editing
                onEditRequested: {
                    customHead.editing = false
                    page.push(customComponent, { info: modelData })
                }
                onRemoveRequested: page.worker.deleteShortcutFor(modelData.id, modelData.type)
            }
        }
    }

    Button {
        visible: search.text === ""
        width: parent.width
        text: page.tr("Add Custom Shortcut")
        onClicked: page.push(customComponent, { info: null })
    }

    Button {
        visible: search.text === "" && !page.wayland
        width: parent.width
        text: page.tr("Restore Defaults")
        onClicked: page.worker.resetAll()
    }

    Component {
        id: customComponent

        CustomShortcutPage {
            shortcutModel: page.shortcutModel
            worker: page.worker
            host: page.host
        }
    }

    Component {
        id: conflictComponent

        ConflictPage {
            shortcutModel: page.shortcutModel
            worker: page.worker
        }
    }
}
