import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Keyboard layouts in use, like dcc::keyboard::KeyboardDetails.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker
    readonly property var layouts: model.userLayouts
    // Bits of kbSwitch, like m_switchCheckItem.
    readonly property var switchKeys: [["Ctrl+Shift", 1], ["Alt+Shift", 2], ["Super+Space", 4]]

    function tr(text) {
        return qsTranslate("dcc::keyboard::KeyboardDetails", text)
    }

    title: tr("Keyboard Layout")

    Component.onCompleted: worker.onRefreshKBLayout()

    SettingsGroup {
        SettingsHead {
            id: layoutHead

            title: page.tr("Keyboard Layout")
            editEnabled: page.layouts.length > 1
        }

        Repeater {
            model: page.layouts

            CheckItem {
                required property var modelData

                title: modelData.name
                checked: modelData.name === page.model.curLayout
                editMode: layoutHead.editing
                onClicked: page.worker.setLayout(modelData.id)
                onRemoveRequested: page.worker.delUserLayout(modelData.name)
            }
        }
    }

    SettingsGroup {
        visible: page.layouts.length > 1

        SettingsHead {
            title: page.tr("Switch Layouts (Multiple)")
            editEnabled: false
        }

        Repeater {
            model: page.switchKeys

            CheckItem {
                required property var modelData

                title: modelData[0]
                checked: (page.model.kbSwitch & modelData[1]) !== 0
                onClicked: page.worker.onSetSwitchKBLayout(page.model.kbSwitch ^ modelData[1])
            }
        }
    }

    Button {
        width: parent.width
        text: page.tr("Add Keyboard Layout")
        onClicked: page.push(chooserComponent)
    }

    Component {
        id: chooserComponent

        LayoutChooserPage {
            worker: page.worker
        }
    }
}
