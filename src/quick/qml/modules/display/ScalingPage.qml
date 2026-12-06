import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Scale per monitor, like dcc::display::ScalingPage.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker

    function tr(text) {
        return qsTranslate("dcc::display::ScalingPage", text)
    }

    title: tr("Display Scaling")

    SettingsGroup {
        Repeater {
            model: page.model.monitors

            ScaleSlider {
                required property QtObject modelData

                title: page.tr("Display scaling for %1").arg(modelData.name)
                scale: modelData.scale
                onScaleRequested: scale => page.worker.setScalingFor(modelData, scale)
            }
        }
    }

    TipsLabel {
        text: page.tr("Some applications in multi-screens may not scale as the settings.")
    }
}
