import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Modes of the monitor, like dcc::display::ResolutionDetailPage.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker
    required property QtObject module
    // Read again when the mode changes.
    readonly property var options: {
        model.resolutionText
        return worker.resolutionOptions()
    }

    function tr(text) {
        return qsTranslate("dcc::display::ResolutionDetailPage", text)
    }

    title: tr("Resolution/Rate")

    SettingsGroup {
        Repeater {
            model: page.options

            OptionItem {
                required property var modelData

                readonly property string text: "%1×%2+%3Hz".arg(modelData.width).arg(modelData.height)
                                                           .arg(Math.round(modelData.refresh / 1000))

                title: modelData.preferred ? text + page.tr(" (Recommended)") : text
                selected: modelData.current
                onClicked: {
                    if (modelData.current)
                        return
                    const option = modelData
                    // The confirm dialog runs its own loop.
                    Qt.callLater(() => page.module.setResolution(option.mode, option.width,
                                                                 option.height, option.refresh))
                }
            }
        }
    }
}
