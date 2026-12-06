import QtQuick
import QtQuick.Templates as T
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// A page a module pushes, like ContentWidget: back button and title on top,
// then the content in a scroll view. The window draws its own title, so it
// sets headerVisible to false.
Item {
    id: page

    property string title
    property bool headerVisible: true
    // Same stack object as the module page, so sub pages can push more.
    property var stack
    property alias flickable: flickable
    property alias contentColumn: column
    // Shown and the window is visible.
    readonly property bool shown: visible && Window.visibility !== Window.Hidden
    default property alias body: column.data

    signal backRequested()

    function push(component, properties) {
        return stack ? stack.push(component, properties || {}) : null
    }

    function back() {
        page.backRequested()
        if (stack)
            stack.pop(page)
    }

    ContentHeader {
        id: header

        width: parent.width
        visible: page.headerVisible
        title: page.title
        onBackClicked: page.back()
    }

    Flickable {
        id: flickable

        y: header.visible ? header.height : 8
        width: parent.width - 8
        height: parent.height - y
        contentWidth: width
        contentHeight: column.height
        clip: true
        flickableDirection: Flickable.VerticalFlick
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar { }

        SmoothWheel {
            flickable: flickable
        }

        Column {
            id: column

            width: flickable.width
            topPadding: 10
            bottomPadding: 20
            spacing: 10
        }
    }

    // Mouse back button goes back, like ContentWidget.
    MouseArea {
        anchors.fill: parent
        z: -1
        acceptedButtons: Qt.BackButton
        onReleased: page.back()
    }
}
