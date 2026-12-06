import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Bluetooth adapters, like dcc::bluetooth::BluetoothWidget.
ModulePage {
    id: page

    readonly property QtObject model: objects.model
    readonly property QtObject worker: objects.worker

    function openAdapter(adapter) {
        page.push(adapterComponent, { adapter: adapter })
    }

    title: qsTranslate("dcc::bluetooth::BluetoothModule", "Bluetooth")

    // Opened from outside, like showPage(): show the first adapter.
    onPageRequested: {
        if (model.adapterList.length > 0)
            openAdapter(model.adapterList[0])
    }

    SettingsGroup {
        Repeater {
            model: page.model.adapterList

            NextPageItem {
                required property QtObject modelData

                title: modelData.name
                onClicked: page.openAdapter(modelData)
            }
        }
    }

    Component {
        id: adapterComponent

        AdapterPage {
            model: page.model
            worker: page.worker
        }
    }
}
