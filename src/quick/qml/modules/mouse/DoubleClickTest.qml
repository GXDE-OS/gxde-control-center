import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Double-click test with the animal picture, like DouTestWidget.
SettingsItem {
    id: item

    // The head is down (bow) or up (raise).
    property bool raised: false

    function frames(name, count) {
        const list = []
        for (let i = 1; i < count; ++i)
            list.push("qrc:/mouse/themes/common/double_test/%1/%1_%2.png".arg(name).arg(String(i).padStart(5, "0")))
        return list
    }

    readonly property var raiseHead: frames("raise_head", 38)
    readonly property var bowHead: frames("bow_head", 18)
    readonly property var raiseEars: frames("raise_head_ears", 10)
    readonly property var bowEars: frames("bow_head_ears", 10)

    implicitHeight: column.height + 20

    Column {
        id: column

        x: 20
        y: 10
        width: parent.width - 30
        spacing: 4

        Label {
            width: parent.width
            wrapMode: Text.Wrap
            text: qsTranslate("dcc::mouse::DouTestWidget", "Double-click Test")
            color: DccStyle.text
            font.pixelSize: DccStyle.normalSize
        }

        PictureSequence {
            id: sequence

            anchors.horizontalCenter: parent.horizontalCenter
            width: 128
            height: 76
            fillMode: Image.PreserveAspectFit
            pictures: item.bowEars
            // After a single click, show the still picture of the state.
            onPlayEnd: pictures = item.raised ? item.raiseHead : item.bowHead
        }
    }

    MouseArea {
        anchors.fill: parent
        onPressed: {
            sequence.pictures = item.raised ? item.raiseEars : item.bowEars
            sequence.play()
        }
        onDoubleClicked: {
            sequence.pictures = item.raised ? item.bowHead : item.raiseHead
            item.raised = !item.raised
            sequence.play()
        }
    }
}
