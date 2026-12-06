.pragma library

// QML main page of each module. Modules not listed here still use their
// old widget through LegacyWidget.
const pages = {
    "accounts": "modules/accounts/AccountsPage.qml",
    "bluetooth": "modules/bluetooth/BluetoothPage.qml",
    "datetime": "modules/datetime/DatetimePage.qml",
    "defapp": "modules/defapp/DefAppPage.qml",
    "display": "modules/display/DisplayPage.qml",
    "keyboard": "modules/keyboard/KeyboardPage.qml",
    "mouse": "modules/mouse/MousePage.qml",
    "personalization": "modules/personalization/PersonalizationPage.qml",
    "power": "modules/power/PowerPage.qml",
    "sound": "modules/sound/SoundPage.qml",
    "systeminfo": "modules/systeminfo/SystemInfoPage.qml",
    "update": "modules/update/UpdatePage.qml",
    "wacom": "modules/wacom/WacomPage.qml",
}

function pageUrl(name) {
    return pages[name] ? Qt.resolvedUrl(pages[name]) : ""
}
