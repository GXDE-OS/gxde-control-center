import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Set the date and time by hand, like dcc::datetime::DateSettings.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker
    readonly property date now: new Date()
    property int hour: now.getHours()
    property int minute: now.getMinutes()
    property int year: now.getFullYear()
    property int month: now.getMonth() + 1
    property int day: now.getDate()
    readonly property int daysInMonth: new Date(year, month, 0).getDate()

    function tr(text) {
        return qsTranslate("dcc::datetime::DateSettings", text)
    }

    function dateTr(text) {
        return qsTranslate("dcc::datetime::DateWidget", text)
    }

    title: tr("Change Time Settings")

    onDaysInMonthChanged: day = Math.min(day, daysInMonth)

    SettingsGroup {
        ClockItem {
            offset: page.model.currentZoneOffset
        }

        // Hour and minute in big digits, like TimeWidget.
        SettingsItem {
            implicitHeight: 60

            Row {
                anchors.centerIn: parent
                spacing: 4

                SpinBox {
                    width: 90
                    from: 0
                    to: 23
                    value: page.hour
                    editable: true
                    font.pixelSize: 24
                    textFromValue: value => String(value).padStart(2, "0")
                    onValueModified: page.hour = value
                }

                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: ":"
                    color: DccStyle.text
                    font.pixelSize: 24
                }

                SpinBox {
                    width: 90
                    from: 0
                    to: 59
                    value: page.minute
                    editable: true
                    font.pixelSize: 24
                    textFromValue: value => String(value).padStart(2, "0")
                    onValueModified: page.minute = value
                }
            }
        }

        DateRow {
            title: page.dateTr("Year")
            from: 1970
            to: 9999
            value: page.year
            onEdited: value => page.year = value
        }

        DateRow {
            title: page.dateTr("Month")
            from: 1
            to: 12
            value: page.month
            onEdited: value => page.month = value
        }

        DateRow {
            title: page.dateTr("Day")
            from: 1
            to: page.daysInMonth
            value: page.day
            onEdited: value => page.day = value
        }
    }

    ButtonRow {
        leftText: page.tr("Cancel")
        rightText: page.tr("Confirm")
        onLeftClicked: page.back()
        onRightClicked: {
            page.worker.setDatetime(new Date(page.year, page.month - 1, page.day, page.hour, page.minute, 0))
            page.back()
        }
    }
}
