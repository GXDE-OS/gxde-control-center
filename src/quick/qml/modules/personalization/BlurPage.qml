import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Window background blur strength, settable in-place instead of opening the
// separate gxde-blur-settings window.
SubPage {
    id: page

    required property QtObject worker
    property int blurStrength: 3
    property int noiseStrength: 0

    function tr(text) {
        return qsTranslate("dcc::personalization::BlurPage", text)
    }

    function refresh() {
        const options = page.worker.blurOptions()
        page.blurStrength = options.blurStrength
        page.noiseStrength = options.noiseStrength
    }

    title: page.tr("Blur settings")

    Component.onCompleted: page.refresh()

    SettingsGroup {
        SliderItem {
            title: page.tr("Blur strength")
            valueText: page.blurStrength
            from: 1
            to: 15
            stepSize: 1
            tickCount: 15
            value: page.blurStrength
            onMoved: value => {
                page.blurStrength = Math.round(value)
                if (!page.worker.setBlurStrength(page.blurStrength))
                    page.refresh()
            }
        }

        SliderItem {
            title: page.tr("Noise strength")
            valueText: page.noiseStrength
            from: 0
            to: 14
            stepSize: 1
            tickCount: 15
            value: page.noiseStrength
            onMoved: value => {
                page.noiseStrength = Math.round(value)
                if (!page.worker.setBlurNoiseStrength(page.noiseStrength))
                    page.refresh()
            }
        }
    }

    Button {
        width: parent.width
        text: page.tr("Restore Defaults")
        onClicked: {
            page.worker.resetBlurOptions()
            page.refresh()
        }
    }
}
