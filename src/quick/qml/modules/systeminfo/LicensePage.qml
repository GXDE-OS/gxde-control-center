import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// The GPL text, like dcc::systeminfo::CopyrightWidget.
SubPage {
    id: page

    required property QtObject worker

    title: qsTranslate("dcc::systeminfo::CopyrightWidget", "Edition License")

    // Read the text after the page shows, the body is long.
    Timer {
        interval: 0
        running: true
        onTriggered: {
            titleLabel.text = page.worker.licenseTitle()
            bodyLabel.text = page.worker.licenseBody()
        }
    }

    TipsLabel {
        id: titleLabel

        width: parent.width
        horizontalAlignment: Text.AlignHCenter
    }

    TipsLabel {
        id: bodyLabel

        width: parent.width
    }
}
