import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Title and a text field, like LineEditWidget.
SettingsItem {
    id: item

    property alias title: titleLabel.text
    property alias text: field.text
    property alias placeholderText: field.placeholderText
    property alias echoMode: field.echoMode
    property alias readOnly: field.readOnly
    property alias validator: field.validator
    property alias maximumLength: field.maximumLength
    property alias field: field
    property int titleWidth: 110
    // Room right of the field, for a button.
    property int fieldRightMargin: 10
    // Error text under the field, like showAlertMessage().
    property string alert

    signal editingFinished()
    signal textEdited()

    implicitHeight: DccStyle.itemHeight
    error: alert !== ""

    Label {
        id: titleLabel

        x: 20
        width: item.titleWidth
        height: parent.height
        visible: text !== ""
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        color: DccStyle.text
        font.pixelSize: DccStyle.normalSize
    }

    TextField {
        id: field

        x: titleLabel.visible ? titleLabel.x + titleLabel.width + 10 : 20
        width: parent.width - x - item.fieldRightMargin
        anchors.verticalCenter: parent.verticalCenter
        onEditingFinished: item.editingFinished()
        onTextEdited: item.textEdited()

        ToolTip.visible: item.alert !== "" && item.visible
        ToolTip.text: item.alert
    }
}
