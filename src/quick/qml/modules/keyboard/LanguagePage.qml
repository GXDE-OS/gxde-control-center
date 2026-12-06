import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// System language, like dcc::keyboard::LangWidget.
SubPage {
    id: page

    required property QtObject model
    required property QtObject worker
    readonly property var shown: {
        const text = search.text.toLowerCase()
        return model.langs.filter(lang => text === "" || lang.text.toLowerCase().includes(text))
                          .map(lang => ({ key: lang.key, text: lang.text, section: false }))
    }

    title: qsTranslate("dcc::keyboard::LangWidget", "System Language")

    Component.onCompleted: worker.refreshLang()

    TextField {
        id: search

        width: parent.width
        placeholderText: qsTranslate("SearchInput", "Search")
    }

    IndexList {
        rows: page.shown
        current: page.model.curLang
        onPicked: row => page.worker.setLang(row.key)
    }
}
