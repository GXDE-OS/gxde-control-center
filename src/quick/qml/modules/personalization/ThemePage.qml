import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Window, icon and cursor themes, like dcc::personalization::ThemeWidget.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker

    function tr(text) {
        return qsTranslate("dcc::personalization::ThemeWidget", text)
    }

    title: tr("Theme")
    contentColumn.spacing: 20

    ThemeGroup {
        title: page.tr("Window Theme")
        themeModel: page.model.windowModel
        onSelected: id => page.worker.setDefaultTheme(themeModel, id)
    }

    ThemeGroup {
        title: page.tr("Icon Theme")
        themeModel: page.model.iconModel
        onSelected: id => page.worker.setDefaultTheme(themeModel, id)
    }

    ThemeGroup {
        title: page.tr("Cursor Theme")
        themeModel: page.model.mouseModel
        onSelected: id => page.worker.setDefaultTheme(themeModel, id)
    }
}
