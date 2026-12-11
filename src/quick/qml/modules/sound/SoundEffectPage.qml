import QtQuick
import QtMultimedia
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// System sound effects, like dcc::sound::SoundEffectPage. Click a row to
// hear the effect.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker
    property int playing: -1

    function tr(text) {
        return qsTranslate("dcc::sound::SoundEffectPage", text)
    }

    function play(effect) {
        if (effect.effect === playing)
            return

        sound.stop()
        sound.source = effect.path ? "file://" + effect.path : ""
        sound.play()
        playing = effect.effect
        iconTimer.restart()
    }

    title: tr("Sound Effects")

    SoundEffect {
        id: sound
    }

    // Hide the play icon once the sound ends.
    Timer {
        id: iconTimer

        interval: 1000
        repeat: true
        onTriggered: {
            if (!sound.playing) {
                stop()
                page.playing = -1
            }
        }
    }

    SettingsGroup {
        SwitchItem {
            title: page.tr("System Sound Effect")
            checked: page.model.enableSoundEffect
            onToggled: checked => page.worker.enableAllSoundEffect(checked)
        }
    }

    Item {
        width: 1
        height: 10
    }

    SettingsGroup {
        visible: page.model.enableSoundEffect

        Repeater {
            model: page.model.effects

            SwitchItem {
                required property var modelData

                title: qsTranslate("SoundEffectPage", modelData.name)
                trailingWidth: 34
                checked: modelData.enabled
                onToggled: checked => page.worker.setEffectEnabled(modelData.effect, checked)
                onClicked: page.play(modelData)

                // Moving waves while the effect plays.
                Image {
                    property int frame: 1

                    anchors.right: parent.right
                    anchors.rightMargin: 60
                    anchors.verticalCenter: parent.verticalCenter
                    width: 20
                    height: 20
                    sourceSize: Qt.size(20, 20)
                    visible: page.playing === modelData.effect
                    source: "qrc:/sound/themes/dark/sound_preview_%1.svg".arg(frame)

                    NumberAnimation on frame {
                        running: parent.visible
                        from: 1
                        to: 4
                        duration: 1000
                        loops: Animation.Infinite
                    }
                }
            }
        }
    }
}
