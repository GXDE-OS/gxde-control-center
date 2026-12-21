import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Night mode, auto brightness and a slider per monitor, like
// dcc::display::BrightnessPage.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker
    // Night mode of FlakeWM or Deepin KWin. It replaces redshift, as both
    // would set the screen gamma.
    property QtObject nightColor: null
    readonly property bool wmNightColor: nightColor !== null && nightColor.available
    readonly property bool nightOn: wmNightColor && nightColor.enabled
    // Color temperature of each monitor. Night mode uses its own value for
    // all monitors while it is on.
    readonly property bool monitorColor: worker.colorTemperatureAvailable()
    // Marks every 500 K from 1000 K to 6500 K, warm on the left.
    readonly property var warmCool: [qsTranslate("NightColorPage", "Warm"), "", "", "", "", "",
                                     "", "", "", "", "", qsTranslate("NightColorPage", "Cool")]
    readonly property bool hasSensor: worker.hasAmbientLightSensor()
    property bool autoBrightness: worker.ambientLightEnabled()

    title: qsTranslate("dcc::display::BrightnessPage", "Brightness")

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
        visible: page.wmNightColor

        SwitchItem {
            title: qsTranslate("NightColorPage", "Night Mode")
            checked: page.wmNightColor && page.nightColor.enabled
            onToggled: checked => page.nightColor.setEnabled(checked)
        }

        // Can be set before night mode is on.
        SliderItem {
            title: qsTranslate("NightColorPage", "Night Color Temperature")
            valueText: "%1K".arg(sliderValue)
            type: "normal"
            from: page.wmNightColor ? page.nightColor.minTemperature : 1000
            to: page.wmNightColor ? page.nightColor.maxTemperature : 6500
            stepSize: 100
            value: page.wmNightColor ? page.nightColor.temperature : 4500
            annotations: page.warmCool
            onMoved: value => page.nightColor.setTemperature(value)
        }
    }

    TipsLabel {
        visible: page.nightOn && page.monitorColor
        text: qsTranslate("NightColorPage", "Night mode is on: all monitors use the night color temperature")
    }

    SettingsGroup {
        visible: page.model.redshiftIsValid && !page.wmNightColor

        SwitchItem {
            enabled: !page.model.redshiftSetting
            title: qsTranslate("dcc::display::BrightnessPage", "Night Shift")
            checked: page.model.isNightMode
            onToggled: checked => page.worker.setNightMode(checked)
        }
    }

    TipsLabel {
        visible: page.model.redshiftIsValid && !page.wmNightColor
        text: qsTranslate("dcc::display::BrightnessPage", "The screen tone will be auto adjusted by help of figuring out your location to protect eyes")
    }

    SettingsGroup {
        visible: page.hasSensor

        SwitchItem {
            title: qsTranslate("dcc::display::BrightnessPage", "Auto Brightness")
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

            SliderItem {
                visible: page.monitorColor
                enabled: !page.nightOn
                title: qsTranslate("NightColorPage", "Color Temperature")
                valueText: "%1K".arg(sliderValue)
                type: "normal"
                from: 1000
                to: 6500
                stepSize: 100
                value: modelData.colorTemperature
                annotations: page.warmCool
                onMoved: value => page.worker.setColorTemperatureFor(modelData, value)
            }
        }
    }
}
