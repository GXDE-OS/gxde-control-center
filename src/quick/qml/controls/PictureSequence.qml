import QtQuick
import org.gxde.controlcenter

// Plays a list of pictures once, like DPictureSequenceView.
Image {
    id: view

    property var pictures: []
    property int frame: 0
    property alias interval: timer.interval

    signal playEnd()

    function play() {
        frame = 0
        timer.restart()
    }

    source: pictures.length > 0 ? pictures[Math.min(frame, pictures.length - 1)] : ""
    onPicturesChanged: frame = 0

    Timer {
        id: timer

        interval: 33
        repeat: true
        onTriggered: {
            if (view.frame + 1 >= view.pictures.length) {
                stop()
                view.playEnd()
                return
            }
            ++view.frame
        }
    }
}
