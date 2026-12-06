import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Base of each module's main page, like ModuleWidget: a header, then the
// groups with 10 px between them. The panel shows all of them in one column;
// the window shows one at a time and hides the header.
Column {
    id: page

    // Model and worker objects from ModuleInterface::qmlObjects().
    required property var objects
    // The ModuleHost, for holdFrame() and the like.
    property QtObject host
    property string name
    property string title
    property bool headerVisible: true
    // Pushes sub pages: push(component, properties) and pop().
    property var stack
    // The module has data only while it is active.
    property bool active

    // A D-Bus caller or another module asked for a page by name.
    signal pageRequested(string page)

    // Push a sub page from a Component. Returns the page.
    function push(component, properties) {
        return stack ? stack.push(component, properties || {}) : null
    }

    width: parent ? parent.width : 0
    spacing: 10

    ModuleHeader {
        visible: page.headerVisible
        name: page.name
        title: page.title
    }
}
