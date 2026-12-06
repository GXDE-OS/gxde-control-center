import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Cursor theme for the welcome or lock screen, like
// dcc::personalization::CursorThemePage. The service keeps its own choice,
// so the check mark follows what it accepted, not the desktop theme.
SubPage {
    id: page

    required property QtObject themeModel
    // The service and interface share a name.
    required property string service
    required property string path

    ThemeGroup {
        title: page.title
        themeModel: page.themeModel
        onSelected: id => {
            const reply = DBus.call(page.service, page.path, page.service, "SetCursor", [id], "s")
            if (reply.ok && reply.values.length > 0 && reply.values[0] === true)
                selectedId = id
        }
    }
}
