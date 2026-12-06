import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Mouse and Touchpad, like dcc::mouse::MouseWidget.
ModulePage {
    id: page

    readonly property QtObject model: objects.model
    readonly property QtObject worker: objects.worker
    readonly property var speedNames: [tr("Slow"), "", "", "", "", "", tr("Fast")]
    readonly property bool touchpadShown: model.tpadExist && !(model.mouseExist && model.disTpad)

    function tr(text) {
        return qsTranslate("dcc::mouse::MouseWidget", text)
    }

    function palmTr(text) {
        return qsTranslate("dcc::mouse::PalmDetectSetting", text)
    }

    title: tr("Mouse and Touchpad")

    SettingsGroup {
        SwitchItem {
            title: page.tr("Left Hand")
            checked: page.model.leftHandState
            onToggled: checked => page.worker.onLeftHandStateChanged(checked)
        }

        SwitchItem {
            visible: page.model.tpadExist
            title: page.tr("Disable the touchpad while typing")
            checked: page.model.disIfTyping
            onToggled: checked => page.worker.onDisTypingChanged(checked)
        }

        SliderItem {
            title: page.tr("Scroll Speed")
            from: 1
            to: 10
            annotations: ["1", "2", "3", "4", "5", "6", "7", "8", "9", "10"]
            value: page.model.scrollSpeed
            onMoved: value => page.worker.setScrollSpeed(value)
        }

        SliderItem {
            title: page.tr("Double-click Speed")
            from: 0
            to: 6
            annotations: page.speedNames
            value: page.model.doubleSpeed
            onMoved: value => page.worker.onDouClickChanged(value)
        }

        DoubleClickTest { }
    }

    SettingsGroup {
        title: page.tr("Mouse")
        visible: page.model.mouseExist

        SliderItem {
            title: page.tr("Pointer Speed")
            from: 0
            to: 6
            annotations: page.speedNames
            value: page.model.mouseMoveSpeed
            onMoved: value => page.worker.onMouseMotionAccelerationChanged(value)
        }

        SwitchItem {
            title: page.tr("Mouse Acceleration")
            checked: page.model.accelProfile
            onToggled: checked => page.worker.onAccelProfileChanged(checked)
        }

        SwitchItem {
            title: page.tr("Natural Scrolling")
            checked: page.model.mouseNaturalScroll
            onToggled: checked => page.worker.onMouseNaturalScrollStateChanged(checked)
        }

        SwitchItem {
            // Only works on Wayland.
            visible: Qt.platform.pluginName.startsWith("wayland")
            title: page.tr("Enlarge the Pointer when shaking the mouse")
            checked: page.model.mouseFinderEnabled
            onToggled: checked => page.worker.onMouseFinderEnabledChanged(checked)
        }
    }

    SettingsGroup {
        title: page.tr("TouchPad")
        visible: page.touchpadShown

        SliderItem {
            title: page.tr("Pointer Speed")
            from: 0
            to: 6
            annotations: page.speedNames
            value: page.model.tpadMoveSpeed
            onMoved: value => page.worker.onTouchpadMotionAccelerationChanged(value)
        }

        SwitchItem {
            title: page.tr("Tap to Click")
            checked: page.model.tapclick
            onToggled: checked => page.worker.onTapClick(checked)
        }

        SwitchItem {
            title: page.tr("Natural Scrolling")
            checked: page.model.tpadNaturalScroll
            onToggled: checked => page.worker.onTouchNaturalScrollStateChanged(checked)
        }
    }

    // Palm detect, like PalmDetectSetting.
    Column {
        width: parent.width
        visible: page.touchpadShown

        SettingsGroup {
            SwitchItem {
                title: page.palmTr("Palm Detect")
                checked: page.model.palmDetect
                onToggled: checked => page.worker.setPalmDetect(checked)
            }
        }

        TipsLabel {
            leftPadding: 16
            rightPadding: 10
            topPadding: 5
            bottomPadding: 5
            text: page.palmTr("Please disable the option if touchpad doesn't work after enabled")
        }

        SettingsGroup {
            visible: page.model.palmDetect

            SliderItem {
                title: page.palmTr("Minimum contact surface")
                from: 1
                to: 10
                annotations: ["1", "2", "3", "4", "5", "6", "7", "8", "9", "10"]
                value: page.model.palmMinWidth
                onMoved: value => page.worker.setPalmMinWidth(value)
            }

            SliderItem {
                title: page.palmTr("Minimum pressure value")
                from: 0
                to: 5
                annotations: ["100", "120", "140", "160", "180", "200"]
                value: (page.model.palmMinz - 100) / 20
                onMoved: value => page.worker.setPalmMinz(value * 20 + 100)
            }
        }
    }

    SettingsGroup {
        title: page.tr("TrackPoint")
        visible: page.model.redPointExist

        SliderItem {
            title: page.tr("Pointer Speed")
            from: 0
            to: 6
            annotations: page.speedNames
            value: page.model.redPointMoveSpeed
            onMoved: value => page.worker.onTrackPointMotionAccelerationChanged(value)
        }
    }
}
