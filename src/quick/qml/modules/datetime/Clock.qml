import QtQuick
import org.gxde.controlcenter

// Round clock face, like dcc::datetime::Clock. offset is the UTC offset of
// the zone in seconds.
Canvas {
    id: clock

    property int offset: 0
    property bool drawTicks: true
    property bool autoNightMode: true

    function zoneTime() {
        const now = new Date()
        return new Date(now.getTime() + now.getTimezoneOffset() * 60000 + offset * 1000)
    }

    onOffsetChanged: requestPaint()

    onPaint: {
        const ctx = getContext("2d")
        const time = zoneTime()
        const hour = time.getHours()
        const minute = time.getMinutes()
        const r = Math.min(width, height) / 2
        const night = !(6 < hour && hour < 18)

        ctx.reset()
        ctx.fillStyle = night && autoNightMode ? "black" : "white"
        ctx.beginPath()
        ctx.arc(width / 2, height / 2, r, 0, 2 * Math.PI)
        ctx.fill()

        if (drawTicks) {
            ctx.fillStyle = "black"
            ctx.font = "%1px sans-serif".arg(Math.round(r / 6))
            ctx.textAlign = "center"
            ctx.textBaseline = "middle"
            const inner = r - 15
            for (let i = 1; i <= 12; ++i) {
                const a = (90 - 30 * i) * Math.PI / 180
                ctx.fillText(String(i), width / 2 + inner * Math.cos(a), height / 2 - inner * Math.sin(a))
            }
        }

        function hand(angle, length, color, lineWidth) {
            ctx.save()
            ctx.translate(width / 2, height / 2)
            ctx.rotate(angle * Math.PI / 180)
            ctx.strokeStyle = color
            ctx.lineWidth = lineWidth
            ctx.beginPath()
            ctx.moveTo(0, 0)
            ctx.lineTo(0, -length)
            ctx.stroke()
            ctx.restore()
        }

        hand(hour * 30 + minute / 2, r * 0.5, "#07c5fb", 3)
        hand(minute * 6, r * 0.65, "#f97676", 2)
    }

    Timer {
        interval: 1000
        repeat: true
        running: clock.visible
        onTriggered: clock.requestPaint()
    }
}
