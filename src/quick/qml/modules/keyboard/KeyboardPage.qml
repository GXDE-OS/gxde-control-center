import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Keyboard and language, like dcc::keyboard::KeyboardWidget.
ModulePage {
    id: page

    readonly property QtObject model: objects.model
    readonly property QtObject worker: objects.worker
    readonly property QtObject shortcutModel: objects.shortcutModel
    readonly property bool wayland: Qt.platform.pluginName.startsWith("wayland")
    // Parts that a build can turn off.
    readonly property bool hasLayouts: typeof worker.onRefreshKBLayout === "function"
    readonly property bool hasLanguage: typeof worker.refreshLang === "function"

    function tr(text) {
        return qsTranslate("dcc::keyboard::KeyboardWidget", text)
    }

    title: tr("Keyboard and Language")

    onPageRequested: name => {
        if (name === "shortcuts")
            push(shortcutsComponent)
        else if (name === "layout" && hasLayouts)
            push(layoutComponent)
        else if (name === "language" && hasLanguage)
            push(languageComponent)
    }

    SettingsGroup {
        SliderItem {
            title: page.tr("Repeat Delay")
            from: 1
            to: 7
            annotations: [page.tr("Short"), "", "", "", "", "", page.tr("Long")]
            value: page.model.repeatDelay
            onMoved: value => page.worker.setRepeatDelay(value)
        }

        SliderItem {
            title: page.tr("Repeat Rate")
            from: 1
            to: 7
            annotations: [page.tr("Slow"), "", "", "", "", "", page.tr("Fast")]
            value: page.model.repeatInterval
            onMoved: value => page.worker.setRepeatInterval(value)
        }

        // Try the repeat settings here.
        SettingsItem {
            implicitHeight: testField.height + 20

            TextField {
                id: testField

                anchors.centerIn: parent
                width: 200
                horizontalAlignment: TextInput.AlignHCenter
                placeholderText: page.tr("Please Test Here")
            }
        }

        SwitchItem {
            visible: !page.wayland
            title: page.tr("Enable Numeric Keyboard")
            checked: page.model.numLock
            onToggled: checked => page.worker.setNumLock(checked)
        }

        SwitchItem {
            visible: !page.wayland
            title: page.tr("Caps Lock Prompt")
            checked: page.model.capsLock
            onToggled: checked => page.worker.setCapsLock(checked)
        }
    }

    SettingsGroup {
        visible: page.hasLayouts

        NextPageItem {
            title: page.tr("Keyboard Layout")
            value: page.model.curLayout || ""
            onClicked: page.push(layoutComponent)
        }
    }

    SettingsGroup {
        visible: page.hasLanguage

        NextPageItem {
            title: page.tr("System Language")
            value: page.model.curLang
            onClicked: page.push(languageComponent)
        }
    }

    SettingsGroup {
        NextPageItem {
            title: page.tr("Shortcuts")
            onClicked: page.push(shortcutsComponent)
        }
    }

    Component {
        id: layoutComponent

        LayoutPage {
            model: page.model
            worker: page.worker
        }
    }

    Component {
        id: languageComponent

        LanguagePage {
            model: page.model
            worker: page.worker
        }
    }

    Component {
        id: shortcutsComponent

        ShortcutsPage {
            shortcutModel: page.shortcutModel
            worker: page.worker
            host: page.host
        }
    }
}
