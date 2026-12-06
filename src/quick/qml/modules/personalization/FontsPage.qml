import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Font size and fonts, like dcc::personalization::FontsWidget.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker
    readonly property var sizes: ["11px", "12px", "13px", "15px", "16px", "18px", "20px"]

    // Name of the current font, like FontSettingsWidget.
    function fontName(fontModel) {
        const current = fontModel.fontName
        const font = fontModel.fonts.find(font => font.id === current)
        if (font)
            return font.name
        return current + qsTranslate("dcc::personalization::FontSettingsWidget", " (Unsupported font)")
    }

    title: qsTranslate("dcc::personalization::FontsWidget", "Font")

    SettingsGroup {
        SliderItem {
            id: sizeSlider

            title: qsTranslate("dcc::personalization::FontSizeWidget", "Size")
            valueText: page.sizes[Math.round(pressed ? sliderValue : value)] || "12px"
            from: 0
            to: 6
            stepSize: 1
            tickCount: 7
            value: page.model.fontSizeModel.size
            onMoved: value => page.worker.setFontSize(value)
        }
    }

    SettingsGroup {
        NextPageItem {
            title: qsTranslate("dcc::personalization::FontSettingsWidget", "Standard Font")
            value: page.fontName(page.model.standFontModel)
            onClicked: page.push(fontListComponent, {
                title: qsTranslate("dcc::personalization::PersonalizationModule", "Standard Font"),
                fontModel: page.model.standFontModel
            })
        }

        NextPageItem {
            title: qsTranslate("dcc::personalization::FontSettingsWidget", "Monospaced Font")
            value: page.fontName(page.model.monoFontModel)
            onClicked: page.push(fontListComponent, {
                title: qsTranslate("dcc::personalization::PersonalizationModule", "Monospaced Font"),
                fontModel: page.model.monoFontModel
            })
        }
    }

    Component {
        id: fontListComponent

        FontListPage {
            worker: page.worker
        }
    }
}
