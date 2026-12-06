import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Night shift, auto brightness and a slider per monitor, like
// dcc::display::BrightnessPage.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker
    readonly property bool hasSensor: worker.hasAmbientLightSensor()
    property bool autoBrightness: worker.ambientLightEnabled()

    function tr(text) {
        return qsTranslate("dcc::display::BrightnessPage", text)
    }

    title: tr("Brightness")

    // The monitors changed: the sliders are stale.
    Connections {
        target: page.model

        function onMonitorListChanged() {
            page.back()
        }
    }

    // Moving a slider turns auto brightness off, like
    // disableALABrightness().
    Timer {
        id: autoOffTimer

        interval: 500
        onTriggered: {
            if (page.autoBrightness) {
                page.worker.setAmbientLightEnabled(false)
                page.autoBrightness = false
            }
        }
    }

    SettingsGroup {
        visible: page.model.redshiftIsValid

        SwitchItem {
            enabled: !page.model.redshiftSetting
            title: page.tr("Night Shift")
            checked: page.model.isNightMode
            onToggled: checked => page.worker.setNightMode(checked)
        }
    }

    TipsLabel {
        visible: page.model.redshiftIsValid
        text: page.tr("The screen tone will be auto adjusted by help of figuring out your location to protect eyes")
    }

    SettingsGroup {
        visible: page.hasSensor

        SwitchItem {
            title: page.tr("Auto Brightness")
            checked: page.autoBrightness
            onToggled: checked => {
                page.worker.setAmbientLightEnabled(checked)
                page.autoBrightness = checked
            }
        }
    }

    Repeater {
        model: page.model.monitors

        SettingsGroup {
            required property QtObject modelData

            title: modelData.name

            SettingsItem {
                implicitHeight: 46

                Image {
                    id: low

                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    source: "qrc:/display/themes/dark/icons/light_low.png"
                }

                DccSlider {
                    anchors.left: low.right
                    anchors.leftMargin: 5
                    anchors.right: high.left
                    anchors.rightMargin: 5
                    anchors.verticalCenter: parent.verticalCenter
                    from: page.model.minimumBrightnessScale * 1000
                    to: 1000
                    value: modelData.brightness * 1000
                    onMoved: {
                        page.worker.setBrightnessFor(modelData, value / 1000)
                        if (!autoOffTimer.running)
                            autoOffTimer.start()
                    }
                    onPressedChanged: {
                        if (!pressed)
                            value = Qt.binding(() => modelData.brightness * 1000)
                    }
                }

                Image {
                    id: high

                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    source: "qrc:/display/themes/dark/icons/light_high.png"
                }
            }
        }
    }
}
