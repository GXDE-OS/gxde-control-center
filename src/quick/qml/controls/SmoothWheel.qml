import QtQuick
import org.gxde.controlcenter

// Smooth mouse wheel for a Flickable, used by every scrolling page. Put it
// inside the Flickable. A touchpad moves the page directly.
WheelHandler {
    id: handler

    required property Flickable flickable
    // 144 px for one wheel step.
    readonly property real defaultSpeedTime: 1.2
    readonly property real maxSpeedTime: 14
    property real speedTime: defaultSpeedTime
    readonly property bool running: follow.running

    // The user turned the wheel or moved the touchpad.
    signal used()

    function stop() {
        follow.stop()
        speedTime = defaultSpeedTime
    }

    function minY() {
        return flickable.originY
    }

    function maxY() {
        return flickable.originY + Math.max(0, flickable.contentHeight - flickable.height)
    }

    function bound(y) {
        return Math.max(minY(), Math.min(maxY(), y))
    }

    target: null
    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad

    onWheel: event => {
        used()
        flickable.cancelFlick()

        // A touchpad has scroll phases and its own momentum: follow it. A
        // mouse wheel has none, even when it also gives pixels.
        if (event.phase !== Qt.NoScrollPhase) {
            follow.stop()
            flickable.contentY = bound(flickable.contentY - event.pixelDelta.y)
            return
        }

        // Go faster while the wheel keeps turning. Count whole steps (120),
        // as a fine wheel sends many small events.
        const delta = event.angleDelta.y || event.pixelDelta.y
        speedTime = follow.running ? speedTime + 0.02 * Math.abs(delta) / 120 : defaultSpeedTime

        // Move the target. The page follows it frame by frame, so more steps
        // just make it go further, with no jolt.
        const from = follow.running ? follow.target : flickable.contentY
        follow.target = bound(from - delta * Math.min(speedTime, maxSpeedTime))
        follow.start()
    }

    // Each frame the page goes part of the way to the target, fast at first
    // and slower near the end.
    property FrameAnimation follow: FrameAnimation {
        property real target
        // Time to get about 2/3 of the way, in seconds.
        readonly property real lag: 0.22

        onTriggered: {
            const left = target - handler.flickable.contentY
            if (Math.abs(left) < 0.5) {
                handler.flickable.contentY = target
                stop()
                return
            }
            // A long frame must not jump past the target.
            handler.flickable.contentY += left * (1 - Math.exp(-Math.min(frameTime, 0.05) / lag))
        }
    }
}
