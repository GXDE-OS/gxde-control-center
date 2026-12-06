import QtQuick
import QtQuick.Controls.Gxde
import org.gxde.controlcenter

// Enroll one finger, like dcc::accounts::AddFingerPage.
SubPage {
    id: page

    required property QtObject fingerModel
    required property QtObject fingerWorker
    required property string userName
    required property string thumb
    // Same order as FingerModel::EnrollStatus.
    readonly property int status: fingerModel.enrollStatus
    property bool finished: false
    property string tip: tr("Place your finger on the fingerprint reader, swipe upwards, then repeat")

    readonly property var enteringPictures: {
        const list = []
        for (let i = 0; i < 58; ++i)
            list.push("qrc:/accounts/themes/dark/icons/finger/entering/fingerprint_%1.png".arg(String(i).padStart(2, "0")))
        return list
    }
    readonly property var finishedPictures: {
        const list = []
        for (let i = 0; i < 30; ++i)
            list.push("qrc:/accounts/themes/dark/icons/finger/finished/success_%1.png".arg(String(i).padStart(2, "0")))
        return list
    }

    function tr(text) {
        return qsTranslate("dcc::accounts::AddFingerPage", text)
    }

    function onStatus() {
        switch (status) {
        case 0:
            tip = tr("Place your finger on the fingerprint reader, swipe upwards, then repeat")
            break
        case 1:
            finished = false
            view.pictures = enteringPictures
            view.play()
            tip = tr("Identifying fingerprint")
            break
        case 2:
            tip = tr("Failed to identify fingerprint, place your finger on the fingerprint reader, swipe upwards and release")
            break
        case 3:
            finished = true
            view.pictures = finishedPictures
            view.play()
            tip = tr("Added successfully")
            break
        }
    }

    title: tr("Add Fingerprint")

    onStatusChanged: onStatus()
    Component.onCompleted: onStatus()
    Component.onDestruction: fingerWorker.stopEnroll()

    // Picture and tip on a light box, like FingerWidget.
    Rectangle {
        width: parent.width
        height: box.implicitHeight + 20
        radius: 5
        color: Qt.rgba(1, 1, 1, 0.2)

        Column {
            id: box

            y: 10
            width: parent.width
            spacing: 10

            PictureSequence {
                id: view

                anchors.horizontalCenter: parent.horizontalCenter
                pictures: page.enteringPictures
                onPlayEnd: {
                    if (page.finished)
                        pictures = ["qrc:/accounts/themes/dark/icons/finger/finished/success_30.png"]
                    else
                        page.tip = page.tr("Place your finger on the fingerprint reader, swipe upwards, then repeat")
                }
            }

            Label {
                width: parent.width - 40
                anchors.horizontalCenter: parent.horizontalCenter
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                text: page.tip
                color: DccStyle.text
            }
        }
    }

    ButtonRow {
        visible: page.finished
        leftText: page.tr("Re-enter")
        rightText: page.tr("Done")
        onLeftClicked: {
            page.finished = false
            page.fingerWorker.reEnrollStart(page.thumb)
            view.pictures = page.enteringPictures
        }
        onRightClicked: {
            page.fingerWorker.saveEnroll(page.userName)
            page.back()
        }
    }
}
