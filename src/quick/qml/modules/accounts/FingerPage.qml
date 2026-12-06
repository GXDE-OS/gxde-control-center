import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Enrolled fingerprints, like dcc::accounts::FingerPage.
SubPage {
    id: page

    required property QtObject user
    required property QtObject fingerModel
    required property QtObject fingerWorker
    readonly property var thumbs: {
        fingerModel.thumbsRevision
        return fingerModel.userThumbs(user.name)
    }
    // First finger not enrolled yet.
    readonly property string freeThumb: fingerModel.allThumbs().find(thumb => !thumbs.includes(thumb)) || ""

    function tr(text) {
        return qsTranslate("dcc::accounts::FingerPage", text)
    }

    title: tr("Fingerprint Password")

    Component.onCompleted: fingerWorker.refreshUserEnrollList(user.name)
    Component.onDestruction: fingerWorker.stopEnroll()

    Connections {
        target: page.fingerWorker

        function onRequestShowAddThumb(name, thumb) {
            page.push(addComponent, { userName: name, thumb: thumb })
        }
    }

    SettingsGroup {
        visible: page.thumbs.length > 0
        title: page.freeThumb !== "" ? page.tr("Fingerprint List") : ""

        Repeater {
            model: page.thumbs

            TitleValueItem {
                required property int index

                title: page.tr("Fingerprint") + (index + 1)
            }
        }
    }

    Button {
        visible: page.thumbs.length > 0
        width: parent.width
        text: page.tr("Clear Fingerprint")
        onClicked: page.fingerWorker.cleanEnrollFor(page.user)
    }

    Button {
        visible: page.freeThumb !== ""
        width: parent.width
        text: page.tr("Add Fingerprint")
        onClicked: page.fingerWorker.enrollStart(page.user.name, page.freeThumb)
    }

    TipsLabel {
        text: page.tr("Fingerprint password is used in system login, application authorization and other scenes. Scan the fingerprint when password needed.")
    }

    Component {
        id: addComponent

        AddFingerPage {
            fingerModel: page.fingerModel
            fingerWorker: page.fingerWorker
        }
    }
}
