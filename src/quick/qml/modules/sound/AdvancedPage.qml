import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Output and input ports, like dcc::sound::AdvancedPage.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker

    function tr(text) {
        return qsTranslate("dcc::sound::AdvancedPage", text)
    }

    title: tr("Advanced")

    Repeater {
        // 1 is output, 2 is input.
        model: [1, 2]

        SettingsGroup {
            id: group

            required property int modelData

            title: modelData === 1 ? page.tr("Output") : page.tr("Input")

            Repeater {
                model: page.model.portList.filter(port => port.direction === group.modelData)

                // Port name and card name, like PortItem.
                OptionItem {
                    required property QtObject modelData

                    rowHeight: 64
                    selected: modelData.isActive
                    onClicked: page.worker.selectPort(modelData)

                    rowContent: Column {
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width

                        Label {
                            width: parent.width
                            text: modelData.name
                            elide: Text.ElideRight
                            color: DccStyle.text
                            font.pixelSize: DccStyle.normalSize
                        }

                        Label {
                            width: parent.width
                            text: modelData.cardName
                            elide: Text.ElideRight
                            color: DccStyle.text
                            font.pixelSize: DccStyle.normalSize
                        }
                    }
                }
            }
        }
    }
}
