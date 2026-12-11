import QtQuick
import QtQuick.Dialogs
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Title, chosen path and a button that opens a file dialog, like
// dcc::widgets::FileChooseWidget.
SettingsItem {
    id: item

    property alias title: titleLabel.text
    property alias path: pathLabel.text
    // Like "Images (*.png *.jpg)".
    property var nameFilters: []
    // Module host, kept shown while the dialog is open.
    property QtObject host

    signal chosen(string path)

    implicitHeight: Math.max(DccStyle.itemHeight, Math.max(titleLabel.implicitHeight, pathLabel.implicitHeight) + 16)

    Label {
        id: titleLabel

        x: 20
        width: Math.min(140, parent.width * 0.4)
        anchors.verticalCenter: parent.verticalCenter
        wrapMode: Text.Wrap
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
    }

    Label {
        id: pathLabel

        anchors.left: titleLabel.right
        anchors.leftMargin: 5
        anchors.right: button.left
        anchors.rightMargin: 5
        anchors.verticalCenter: parent.verticalCenter
        wrapMode: Text.Wrap
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
    }

    IconButton {
        id: button

        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        sourceSize: Qt.size(24, 24)
        normalSource: "qrc:/keyboard/themes/dark/icons/loadfile_normal.svg"
        hoverSource: "qrc:/keyboard/themes/dark/icons/loadfile_hover.svg"
        pressSource: "qrc:/keyboard/themes/dark/icons/loadfile_press.svg"
        onClicked: {
            if (item.host)
                item.host.holdFrame(true)
            dialog.open()
        }
    }

    FileDialog {
        id: dialog

        nameFilters: item.nameFilters
        onAccepted: {
            if (item.host)
                item.host.holdFrame(false)
            const file = decodeURIComponent(selectedFile.toString().replace(/^file:\/\//, ""))
            item.path = file
            item.chosen(file)
        }
        onRejected: {
            if (item.host)
                item.host.holdFrame(false)
        }
    }
}
