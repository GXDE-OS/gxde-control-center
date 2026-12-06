import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter
import "../../controls/OnScreen.js" as OnScreen

// Sound, like dcc::sound::SoundWidget.
ModulePage {
    id: page

    readonly property QtObject model: objects.model
    readonly property QtObject worker: objects.worker
    readonly property bool hasFeedback: model.microphoneFeedback !== undefined
    // The meter keeps the microphone busy, so only run it while the user
    // can see the feedback slider.
    property bool feedbackOnScreen: false

    function tr(text) {
        return qsTranslate("dcc::sound::SoundWidget", text)
    }

    function setFeedbackOnScreen(onScreen) {
        if (feedbackOnScreen === onScreen)
            return
        feedbackOnScreen = onScreen
        worker.setFeedbackControlVisible(onScreen)
    }

    title: tr("Sound")

    Component.onDestruction: setFeedbackOnScreen(false)

    GSettings {
        id: audioSettings

        schema: "com.deepin.dde.audio"
    }

    SettingsGroup {
        SwitchItem {
            title: page.tr("Speaker")
            checked: page.model.speakerOn
            onToggled: checked => page.worker.switchSpeaker(checked)
        }

        SliderItem {
            visible: page.model.speakerOn
            title: page.tr("Output Volume")
            type: "normal"
            leftIcon: "qrc:/sound/themes/dark/volume-low.png"
            rightIcon: "qrc:/sound/themes/dark/volume-high.png"
            from: 0
            to: {
                audioSettings.revision
                const max = audioSettings.value("output-volume-max")
                return Math.min(max === undefined ? 100 : max, 150)
            }
            value: Math.round(page.model.speakerVolume * 100)
            onMoved: value => page.worker.setSinkVolume(value / 100)
        }

        SliderItem {
            visible: page.model.speakerOn
            title: page.tr("Left/Right Balance")
            leftIcon: "qrc:/sound/themes/dark/balance-left.png"
            rightIcon: "qrc:/sound/themes/dark/balance-right.png"
            from: -100
            to: 100
            tickCount: 3
            value: Math.round(page.model.speakerBalance * 100)
            onMoved: value => page.worker.setSinkBalance(value / 100)
        }
    }

    SettingsGroup {
        SwitchItem {
            title: page.tr("Microphone")
            checked: page.model.microphoneOn
            onToggled: checked => page.worker.switchMicrophone(checked)
        }

        SliderItem {
            visible: page.model.microphoneOn
            title: page.tr("Input Volume")
            type: "normal"
            leftIcon: "qrc:/sound/themes/dark/volume-low.png"
            rightIcon: "qrc:/sound/themes/dark/volume-high.png"
            from: 0
            to: 150
            value: Math.round(page.model.microphoneVolume * 100)
            onMoved: value => page.worker.setSourceVolume(value / 100)
        }

        SliderItem {
            id: feedbackSlider

            visible: page.hasFeedback && page.model.microphoneOn
            title: page.tr("Feedback Volume")
            leftIcon: "qrc:/sound/themes/dark/volume-feedback-low.png"
            rightIcon: "qrc:/sound/themes/dark/volume-feedback-high.png"
            from: 0
            to: 100
            progress: true
            value: page.hasFeedback ? Math.round(page.model.microphoneFeedback * 100) : 0
        }
    }

    SettingsGroup {
        NextPageItem {
            title: page.tr("Advanced")
            onClicked: page.push(advancedComponent)
        }
    }

    SettingsGroup {
        NextPageItem {
            title: page.tr("Sound Effects")
            onClicked: {
                page.worker.refreshSoundEffect()
                page.push(effectComponent)
            }
        }
    }

    // Check often whether the feedback slider is on screen. It must stay on
    // screen a short while first, because pages move while they load.
    Timer {
        interval: 300
        repeat: true
        running: page.hasFeedback && page.active
        onRunningChanged: {
            if (!running)
                page.setFeedbackOnScreen(false)
        }
        onTriggered: {
            const onScreen = OnScreen.itemOnScreen(feedbackSlider, page.Window.window)
            if (!onScreen)
                page.setFeedbackOnScreen(false)
            else if (seen)
                page.setFeedbackOnScreen(true)
            seen = onScreen
        }

        property bool seen: false
    }

    Component {
        id: advancedComponent

        AdvancedPage {
            model: page.model
            worker: page.worker
        }
    }

    Component {
        id: effectComponent

        SoundEffectPage {
            model: page.model
            worker: page.worker
        }
    }
}
