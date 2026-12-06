/*
 * Copyright (C) 2026 CharOfString <charofstring.cc>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

import QtQuick
import org.gxde.controlcenter
import "ModulePages.js" as ModulePages

// All Settings, like the old SettingsWidget: module widgets in a column.
// The nav bar follows the module at the top while scrolling. When scrolling
// stops, visible modules are made active.
Item {
    id: page

    required property ModuleHost moduleHost
    required property ControlCenter controlCenter
    // Pushes the sub pages of QML modules.
    property var stack

    // Module checked in the nav bar. The first one by default, like before.
    property string currentModule: moduleHost.moduleNames.length > 0 ? moduleHost.moduleNames[0] : ""
    // Module and page to show once the module is loaded.
    property string pendingModule
    property string pendingPage
    property var activeModules: ({})

    signal backRequested()

    function moduleItem(name) {
        for (let i = 0; i < repeater.count; ++i) {
            const item = repeater.itemAt(i)
            if (item && item.name === name)
                return item
        }
        return null
    }

    function maxContentY() {
        return Math.max(0, flickable.contentHeight - flickable.height)
    }

    function stopScroll() {
        wheelHandler.speedTime = wheelHandler.defaultSpeedTime
        scrollAnimation.stop()
        wheelAnimation.stop()
        flickable.cancelFlick()
    }

    function scrollTo(y, animation) {
        const value = Math.min(maxContentY(), y)
        if (animation) {
            scrollAnimation.from = flickable.contentY
            scrollAnimation.to = value
            scrollAnimation.start()
        } else {
            flickable.contentY = value
        }
    }

    function ensureModuleVisible(name, animation) {
        const item = moduleItem(name)
        if (!item)
            return

        scrollTo(item.y, animation)
        // After the scroll, which may have picked another module.
        currentModule = name
    }

    function showModulePage(module, modulePage, animation) {
        stopScroll()
        refreshDelay.interval = animation ? scrollAnimation.duration : 1
        refreshDelay.restart()

        if (!moduleHost.isReady(module)) {
            pendingModule = module
            pendingPage = modulePage
            return
        }

        ensureModuleVisible(module, animation)
        if (modulePage !== "")
            moduleHost.showPage(module, modulePage)
    }

    // Check the module at the top of the view in the nav bar. At the end of
    // the list, the last module on screen, as it can't reach the top.
    function followScroll() {
        const top = flickable.contentY
        const bottom = top + flickable.height
        const atEnd = top >= maxContentY() - 1
        // A module counts once its title is near the top.
        const line = top + 40
        let name = ""

        for (let i = 0; i < repeater.count; ++i) {
            const item = repeater.itemAt(i)
            if (!item || !item.visible || item.height <= 0)
                continue
            if (atEnd ? item.y < bottom : item.y <= line)
                name = item.name
        }

        if (name)
            currentModule = name
    }

    // Make visible modules active, others inactive, and update the nav bar.
    function refreshNavigation() {
        const top = flickable.contentY
        const bottom = top + flickable.height
        let firstActive = ""
        let currentActive = false

        for (let i = 0; i < repeater.count; ++i) {
            const item = repeater.itemAt(i)
            if (!item)
                continue

            const shown = item.visible && item.height > 0
            const active = shown && item.y < bottom && item.y + item.height > top
            if (!firstActive && shown && item.y >= top)
                firstActive = item.name
            if (item.name === currentModule)
                currentActive = active

            if (activeModules[item.name] !== active) {
                activeModules[item.name] = active
                item.active = active
                moduleHost.setModuleActive(item.name, active)
            }
        }

        if (currentActive)
            return

        if (!firstActive) {
            for (const name in activeModules) {
                if (activeModules[name]) {
                    firstActive = name
                    break
                }
            }
        }

        if (firstActive)
            currentModule = firstActive
    }

    ContentHeader {
        id: header

        width: parent.width
        title: qsTranslate("SettingsWidget", "All Settings")
        backVisible: page.controlCenter.mainPageEnabled
        onBackClicked: page.backRequested()
    }

    Flickable {
        id: flickable

        y: header.height
        width: parent.width - 8
        height: parent.height - y
        contentWidth: width
        contentHeight: column.height
        clip: true
        flickableDirection: Flickable.VerticalFlick

        // Stop the smooth scroll when the user drags.
        onMovementStarted: {
            scrollAnimation.stop()
            wheelAnimation.stop()
        }
        onContentYChanged: {
            // Not while going to a module picked in the nav bar.
            if (!scrollAnimation.running)
                page.followScroll()
            // Modules turn on and off once scrolling stops, as that can
            // take a few ms each.
            refreshTimer.restart()
        }

        Column {
            id: column

            width: flickable.width
            topPadding: 10
            bottomPadding: 20
            spacing: 30

            Repeater {
                id: repeater

                model: page.moduleHost

                // QML page when the module has one, else its old widget.
                delegate: Item {
                    id: moduleItem

                    required property var model
                    readonly property string name: model.name
                    readonly property string url: Object.keys(model.objects).length > 0
                                                  ? ModulePages.pageUrl(name) : ""
                    readonly property Item content: loader.item
                    property bool active: false

                    width: column.width
                    height: content ? content.height : 0
                    visible: url !== "" ? !page.moduleHost.hiddenModules.includes(name)
                                        : (content !== null && content.widgetVisible)

                    Loader {
                        id: loader

                        width: parent.width
                        onLoaded: {
                            if (moduleItem.url !== "")
                                item.active = Qt.binding(() => moduleItem.active)
                        }
                    }

                    Component {
                        id: legacyComponent

                        LegacyWidget {
                            height: implicitHeight
                            widget: moduleItem.model.widget
                        }
                    }

                    Component.onCompleted: {
                        if (url === "") {
                            loader.sourceComponent = legacyComponent
                            return
                        }

                        loader.setSource(url, {
                            objects: model.objects,
                            name: name,
                            title: page.moduleHost.displayName(name),
                            host: page.moduleHost,
                            stack: page.stack,
                        })
                    }
                }
            }
        }

        // Wheel events the widgets do not use scroll smoothly, like before.
        WheelHandler {
            id: wheelHandler

            // 144 px for one wheel step.
            readonly property real defaultSpeedTime: 1.2
            readonly property real maxSpeedTime: 14
            property real speedTime: defaultSpeedTime

            target: null
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad

            onWheel: event => {
                scrollAnimation.stop()

                // A touchpad has scroll phases and its own momentum:
                // follow it. A mouse wheel has none, even when it also
                // gives pixels.
                if (event.phase !== Qt.NoScrollPhase) {
                    wheelAnimation.stop()
                    flickable.contentY = Math.max(0, Math.min(page.maxContentY(),
                        flickable.contentY - event.pixelDelta.y))
                    return
                }

                // Go faster while the wheel keeps turning. Count whole
                // steps (120), as a fine wheel sends many small events.
                const delta = event.angleDelta.y || event.pixelDelta.y
                const running = wheelAnimation.running
                speedTime = running ? speedTime + 0.02 * Math.abs(delta) / 120 : defaultSpeedTime

                // Move the target. The page follows it frame by frame, so
                // more steps just make it go further, with no jolt.
                const from = running ? wheelAnimation.target : flickable.contentY
                wheelAnimation.target = Math.max(0, Math.min(page.maxContentY(),
                    from - delta * Math.min(speedTime, maxSpeedTime)))
                wheelAnimation.start()
            }
        }
    }

    NumberAnimation {
        id: scrollAnimation

        target: flickable
        property: "contentY"
        duration: 450
        easing.type: Easing.OutCubic
    }

    // Wheel scrolling: each frame the page goes part of the way to the
    // target, fast at first and slower near the end.
    FrameAnimation {
        id: wheelAnimation

        property real target
        // Time to get about 2/3 of the way, in seconds.
        readonly property real lag: 0.22

        onTriggered: {
            const left = target - flickable.contentY
            if (Math.abs(left) < 0.5) {
                flickable.contentY = target
                stop()
                return
            }
            // A long frame must not jump past the target.
            flickable.contentY += left * (1 - Math.exp(-Math.min(frameTime, 0.05) / lag))
        }
    }

    // Refresh 500 ms after scrolling stops, not on every step.
    Timer {
        id: refreshTimer

        interval: 500
        onTriggered: {
            if (!page.visible)
                return

            if (flickable.moving) {
                restart()
                return
            }

            page.stopScroll()
            page.refreshNavigation()
        }
    }

    Timer {
        id: refreshDelay

        onTriggered: refreshTimer.restart()
    }

    // Show the waiting module again once it is loaded.
    Timer {
        id: pendingTimer

        interval: 10
        onTriggered: page.showModulePage(page.pendingModule, page.pendingPage, false)
    }

    Connections {
        target: page.moduleHost

        function onPageRequested(name, modulePage) {
            const item = page.moduleItem(name)
            if (item && item.content && item.url !== "")
                item.content.pageRequested(modulePage)
        }
        function onModuleReady(name) {
            if (page.moduleHost.allReady()) {
                refreshTimer.restart()
                if (page.pendingPage === "")
                    pendingTimer.restart()
            }

            if (name === page.pendingModule)
                pendingTimer.restart()
        }
    }

    // Mouse back button goes back.
    MouseArea {
        anchors.fill: parent
        z: -1
        acceptedButtons: Qt.BackButton
        onReleased: page.backRequested()
    }
}
