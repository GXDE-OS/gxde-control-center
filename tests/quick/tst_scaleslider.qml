import QtQuick
import QtTest
import org.gxde.controlcenter

Item {
    width: 420
    height: 110

    ScaleSlider { id: row; scale: 2 }
    SignalSpy { id: requests; target: row; signalName: "scaleRequested" }

    TestCase {
        name: "ScaleSlider"
        when: windowShown

        function test_drag_data() {
            return [
                {tag: "lower", deferred: true, target: 1.75},
                {tag: "higher", deferred: true, target: 2.25},
                {tag: "back to start", deferred: true, target: 2},
                {tag: "live", deferred: false, target: 1.75}
            ]
        }

        function test_drag(data) {
            row.scale = 2
            row.applyOnRelease = data.deferred
            requests.clear()
            const slider = findChild(row, "slider")
            const x = slider.width / 2
            const y = slider.height / 2
            const step = (slider.width - 2 * slider.handleInset) / 8
            const end = x + (data.target - 2) * 4 * step
            mousePress(slider, x, y)
            mouseMove(slider, x - step, y, -1, Qt.LeftButton)
            compare(requests.count, data.deferred ? 0 : 1)
            mouseMove(slider, end, y, -1, Qt.LeftButton)
            compare(row.sliderValue, data.target * 100)
            compare(requests.count, data.deferred ? 0 : 1)
            mouseRelease(slider, end, y)
            const expected = data.target === 2 ? 0 : 1
            compare(requests.count, expected)
            if (expected)
                compare(requests.signalArguments[0][0], data.target)

            // A later model update should move the handle without another request.
            row.scale = data.target
            compare(row.sliderValue, data.target * 100)
            compare(requests.count, expected)
        }
    }
}
