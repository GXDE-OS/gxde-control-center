import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Disconnect or forget a paired device, like dcc::bluetooth::DetailPage.
SubPage {
    id: page

    required property QtObject adapter
    required property QtObject device
    required property QtObject worker

    function tr(text) {
        return qsTranslate("dcc::bluetooth::DetailPage", text)
    }

    title: device ? device.name : ""

    Button {
        width: parent.width
        visible: page.device && page.device.state === 2
        text: page.tr("Disconnect")
        onClicked: {
            page.worker.disconnectFrom(page.device)
            page.back()
        }
    }

    Button {
        width: parent.width
        text: page.tr("Ignore")
        onClicked: {
            page.worker.ignore(page.adapter, page.device)
            page.back()
        }
    }
}
