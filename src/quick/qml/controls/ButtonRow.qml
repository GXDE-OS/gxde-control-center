import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Two buttons side by side, like ButtonTuple: usually Cancel and OK.
Row {
    id: row

    property alias leftText: leftButton.text
    property alias rightText: rightButton.text
    property alias leftButton: leftButton
    property alias rightButton: rightButton

    signal leftClicked()
    signal rightClicked()

    width: parent ? parent.width : 0
    spacing: 10

    Button {
        id: leftButton

        width: (row.width - row.spacing) / 2
        onClicked: row.leftClicked()
    }

    Button {
        id: rightButton

        width: (row.width - row.spacing) / 2
        onClicked: row.rightClicked()
    }
}
