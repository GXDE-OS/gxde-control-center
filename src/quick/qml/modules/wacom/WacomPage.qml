import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Wacom, like dcc::wacom::WacomWidget.
ModulePage {
    id: page

    readonly property QtObject model: objects.model
    readonly property QtObject worker: objects.worker
    readonly property QtObject base: objects.base

    function tr(text) {
        return qsTranslate("dcc::wacom::WacomWidget", text)
    }

    title: tr("Wacom")

    SettingsGroup {
        NextPageItem {
            title: page.tr("Mode")
            value: page.model.cursorMode ? page.tr("Mouse") : page.tr("Pen")
            onClicked: page.push(modeComponent, { title: page.tr("Mode") })
        }
    }

    SettingsGroup {
        visible: !page.model.cursorMode

        SliderItem {
            title: qsTranslate("dcc::wacom::WacomSettings", "Pressure Sensitivity")
            from: 1
            to: 7
            annotations: [qsTranslate("dcc::wacom::WacomSettings", "Light"), "", "", "", "", "",
                          qsTranslate("dcc::wacom::WacomSettings", "Heavy")]
            value: page.base.pressureValue
            onMoved: value => page.worker.onPressureSensitiveChanged(value)
        }
    }

    Component {
        id: modeComponent

        // Pen or mouse, like WacomModePage.
        SubPage {
            id: modePage

            function pick(mouse) {
                page.worker.setCursorMode(mouse)
                modePage.back()
            }

            SettingsGroup {
                OptionItem {
                    title: qsTranslate("dcc::wacom::WacomModePage", "Pen")
                    selected: !page.model.cursorMode
                    onClicked: modePage.pick(false)
                }

                OptionItem {
                    title: qsTranslate("dcc::wacom::WacomModePage", "Mouse")
                    selected: page.model.cursorMode
                    onClicked: modePage.pick(true)
                }
            }
        }
    }
}
