import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Default Applications, like dcc::defapp::DefaultAppsWidget.
ModulePage {
    id: page

    readonly property QtObject model: objects.model
    readonly property QtObject worker: objects.worker

    function tr(text) {
        return qsTranslate("dcc::defapp::DefaultAppsWidget", text)
    }

    title: tr("Default Applications")

    SettingsGroup {
        NextPageItem {
            title: page.tr("Default Applications")
            onClicked: {
                page.worker.onGetListApps()
                page.push(detailComponent)
            }
        }
    }

    Component {
        id: detailComponent

        DefAppDetailPage {
            model: page.model
            worker: page.worker
            host: page.host
        }
    }
}
