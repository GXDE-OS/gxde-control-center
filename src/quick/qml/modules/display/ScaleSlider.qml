import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Scale from 1.0 to 3.0 in steps of 0.25, like the scale slider of
// DisplayWidget. On Wayland the scale is set when the mouse lets go.
SliderItem {
    id: item

    property real scale: 1
    property bool applyOnRelease: Qt.platform.pluginName.startsWith("wayland")

    signal scaleRequested(real scale)

    from: 100
    to: 300
    stepSize: 25
    annotations: ["1.0", "1.25", "1.5", "1.75", "2.0", "2.25", "2.5", "2.75", "3.0"]
    value: Math.max(1, scale) * 100
    // "1", "1.25", like QString::number() in the old page.
    valueText: String(sliderValue / 100)

    onMoved: value => {
        if (!applyOnRelease)
            scaleRequested(value / 100)
    }
    onReleased: finalValue => {
        if (applyOnRelease && finalValue !== value)
            scaleRequested(finalValue / 100)
    }
}
