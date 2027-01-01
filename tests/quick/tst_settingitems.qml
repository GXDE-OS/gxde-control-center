import QtQuick
import QtQuick.Controls.Gxde
import QtTest
import org.gxde.controlcenter

Item {
    id: scene
    width: 1100
    height: 1700

    readonly property string longTitle: "在连接外部显示器时自动调整显示模式，并保留当前设置以便下次登录时继续使用 / Automatically adjust the display configuration when connecting an external monitor"
    readonly property string longDescription: "此设置会应用到所有已连接的显示器。请确认完整说明可以换行显示，不会被相邻设置项遮挡，也不会与右侧的开关、选项或滑块重叠。This description must remain fully visible when the window is narrowed or the font size is increased."

    Component { id: switchComponent; SwitchItem {} }
    Component { id: comboComponent; ComboItem { model: ["Automatic", "Manual"]; currentIndex: 0 } }
    Component { id: nextComponent; NextPageItem {} }
    Component { id: valueComponent; TitleValueItem {} }
    Component { id: fileComponent; FileChooseItem {} }
    Component { id: editComponent; LineEditItem {} }
    Component { id: optionComponent; OptionItem {} }
    Component { id: checkComponent; CheckItem {} }
    Component { id: modeComponent; ModeItem {} }
    Component { id: sliderComponent; SliderItem {} }
    Component { id: scaleComponent; ScaleSlider { width: 360 } }
    SignalSpy { id: sliderSpy }
    Component { id: headComponent; SettingsHead {} }
    Component { id: moduleComponent; ModuleHeader { name: "datetime" } }
    Component { id: dateComponent; DateRow {} }
    Component { id: shortcutComponent; ShortcutItem { accels: "<Control>A" } }
    Component { id: groupComponent; SettingsGroup {} }
    Component { id: timezoneComponent; TimezoneItem { zone: ({city: scene.longTitle, offset: 0}) } }
    Component { id: clockComponent; ClockItem {} }
    Component {
        id: deviceComponent
        DeviceItem {
            worker: null
            modelData: QtObject {
                property string name: scene.longTitle
                property bool connecting: false
                property bool paired: true
                property int state: 2
            }
        }
    }
    Component {
        id: themeComponent
        ThemeGroup {
            themeModel: QtObject {
                property string defaultId: scene.longTitle
                property var items: [{id: scene.longTitle, pic: ""}]
            }
        }
    }
    Component {
        id: updateComponent
        UpdateItem {
            modelData: ({id: "application-x-desktop", name: scene.longTitle,
                         version: scene.longDescription, changelog: "Changes",
                         icon: Qt.resolvedUrl("../../src/frame/widgets/themes/dark/icons/select.svg").toString().replace(/^file:\/\//, "")})
        }
    }
    Component {
        id: extraComponent
        OptionItem {
            rowHeight: Math.max(64, labels.implicitHeight + 16)
            rowContent: Column {
                id: labels
                width: parent.width
                anchors.verticalCenter: parent.verticalCenter
                Label { width: parent.width; text: scene.longTitle; wrapMode: Text.Wrap }
                Label { width: parent.width; text: scene.longDescription; wrapMode: Text.Wrap }
            }
            Item { width: parent.width; height: 30; objectName: "extra" }
        }
    }

    Item { id: testArea; width: 420; height: 1600 }

    Rectangle {
        id: gallery
        visible: false
        width: 1100
        height: Math.max(shortRows.height, longRows.height) + 90
        color: "#303844"
        // The control center's translucent settings panel stays dark in
        // both themes; GXTK7 input controls follow the selected theme.

        Row {
            x: 20
            y: 20
            spacing: 20
            Repeater {
                model: ["Short text — unchanged minimum heights", "Long titles / descriptions — same controls"]
                Label { width: 520; text: modelData; color: "white"; font.pixelSize: 20 }
            }
        }
        Column { id: shortRows; x: 20; y: 65; width: 520; spacing: 8 }
        Column { id: longRows; x: 560; y: 65; width: 520; spacing: 8 }
    }

    TestCase {
        id: tests
        name: "SettingItems"
        when: windowShown

        function cases() {
            return [
                { tag: "switch", component: switchComponent, minimum: 36 },
                { tag: "combo", component: comboComponent, minimum: 36 },
                { tag: "next", component: nextComponent, minimum: 36 },
                { tag: "value", component: valueComponent, minimum: 36 },
                { tag: "mode", component: modeComponent, minimum: 70 },
                { tag: "slider", component: sliderComponent, minimum: 93 },
                { tag: "edit", component: editComponent, minimum: 36 },
                { tag: "file", component: fileComponent, minimum: 36 },
                { tag: "option", component: optionComponent, minimum: 36 },
                { tag: "check", component: checkComponent, minimum: 36 },
                { tag: "head", component: headComponent, minimum: 24 },
                { tag: "module", component: moduleComponent, minimum: 36 },
                { tag: "date", component: dateComponent, minimum: 36 },
                { tag: "shortcut", component: shortcutComponent, minimum: 36 }
            ]
        }

        function findText(item, text) {
            if (item.text === text && item.font !== undefined)
                return item
            for (let child of item.children || []) {
                const found = findText(child, text)
                if (found)
                    return found
            }
            return null
        }

        function visibleText(row, text) {
            const label = findText(row, text)
            verify(label !== null, "label exists")
            verify(label.width > 0, "label has positive width")
            verify(!label.truncated, "text is not elided")
            verify(label.contentWidth <= label.width + 1, "text stays inside its width")
            verify(label.contentHeight <= label.height + 1, "text stays inside its height")
            const position = label.mapToItem(row, 0, 0)
            verify(position.x >= 0 && position.x + label.width <= row.width + 1, "label stays inside row horizontally")
            verify(position.y >= 0 && position.y + label.height <= row.height + 1, "label stays inside row vertically")
            return label
        }

        function init() {
            GxdeTheme.isDark = true
            failOnWarning(/.*Binding loop detected.*/)
        }

        function test_short_data() { return cases() }
        function test_short(data) {
            const row = createTemporaryObject(data.component, testArea, { width: 420, title: "Title" })
            verify(row)
            wait(0)
            waitForRendering(testArea)
            compare(row.height, data.minimum)
            visibleText(row, "Title")
        }

        function test_long_data() { return cases() }
        function test_long(data) {
            const row = createTemporaryObject(data.component, testArea, { width: 420, title: scene.longTitle })
            verify(row)
            wait(0)
            waitForRendering(testArea)
            visibleText(row, scene.longTitle)
            // Shrinking, growing, and replacing a translation must all relayout.
            row.width = 300
            wait(0)
            waitForRendering(testArea)
            visibleText(row, scene.longTitle)
            row.width = 600
            wait(0)
            waitForRendering(testArea)
            visibleText(row, scene.longTitle)
            row.title = "Title"
            wait(0)
            waitForRendering(testArea)
            compare(row.height, data.minimum)
        }

        function test_description_data() {
            return [
                {tag: "switch", component: switchComponent, property: "tips"},
                {tag: "mode", component: modeComponent, property: "description"},
                {tag: "next", component: nextComponent, property: "value"},
                {tag: "value", component: valueComponent, property: "value"},
                {tag: "file", component: fileComponent, property: "path"}
            ]
        }
        function test_description(data) {
            const row = createTemporaryObject(data.component, testArea, { width: 320, title: scene.longTitle })
            row[data.property] = scene.longDescription
            wait(0)
            waitForRendering(testArea)
            const title = visibleText(row, scene.longTitle)
            const detail = visibleText(row, scene.longDescription)
            const a = title.mapToItem(row, 0, 0)
            const b = detail.mapToItem(row, 0, 0)
            verify(a.x + title.width <= b.x + 1 || b.x + detail.width <= a.x + 1
                   || a.y + title.height <= b.y + 1 || b.y + detail.height <= a.y + 1,
                   "title and description never overlap")
        }

        function test_largeFont_data() { return cases() }
        function test_largeFont(data) {
            const row = createTemporaryObject(data.component, testArea, { width: 340, title: scene.longTitle })
            const label = findText(row, scene.longTitle)
            label.font.pixelSize = 26
            wait(0)
            waitForRendering(testArea)
            visibleText(row, scene.longTitle)
        }

        function test_optionExtra() {
            const row = createTemporaryObject(extraComponent, testArea, { width: 320 })
            wait(0)
            waitForRendering(testArea)
            const detail = visibleText(row, scene.longDescription)
            const extra = findChild(row, "extra")
            verify(detail.mapToItem(row, 0, detail.height).y <= extra.mapToItem(row, 0, 0).y,
                   "custom row text remains above extra content")
        }

        function test_groupHeader() {
            const group = createTemporaryObject(groupComponent, testArea, {width: 320, title: scene.longTitle, titleBusy: true})
            const row = createTemporaryObject(switchComponent, group, {title: "Following row"})
            wait(0)
            waitForRendering(testArea)
            const label = visibleText(group, scene.longTitle)
            verify(label.mapToItem(group, 0, label.height).y <= row.y, "header never overlaps following row")
        }

        function test_sliderAnnotations() {
            const labels = ["Low sensitivity with precise pointer movement", "Balanced sensitivity for regular use", "High sensitivity for large displays"]
            const row = createTemporaryObject(sliderComponent, testArea, {width: 360, title: scene.longTitle, annotations: labels, valueText: "50%"})
            wait(0)
            waitForRendering(testArea)
            const title = visibleText(row, scene.longTitle)
            let previousRight = 0
            for (let text of labels) {
                const label = visibleText(row, text)
                const position = label.mapToItem(row, 0, 0)
                verify(position.y >= title.y + title.height, "annotations are below title")
                verify(position.x >= previousRight, "annotations do not overlap")
                previousRight = position.x + label.width
            }
        }

        // Drag from the left end to the middle, without letting go.
        function dragToMiddle(row) {
            waitForRendering(row)
            mousePress(row, 42, 42)
            mouseMove(row, 100, 42)
            mouseMove(row, 180, 42)
        }

        function test_scaleSlider_data() {
            return [{tag: "x11", wayland: false}, {tag: "wayland", wayland: true}]
        }

        function test_scaleSlider(data) {
            const row = createTemporaryObject(scaleComponent, testArea, {wayland: data.wayland})
            sliderSpy.target = row
            sliderSpy.signalName = "scaleRequested"
            sliderSpy.clear()
            dragToMiddle(row)
            // Wayland sets the scale only when the mouse lets go.
            compare(sliderSpy.count > 0, !data.wayland)
            mouseRelease(row, 180, 42)
            verify(sliderSpy.count > 0, "scale is requested")
            if (data.wayland)
                compare(sliderSpy.count, 1)
            compare(sliderSpy.signalArguments[sliderSpy.count - 1][0], 2)
        }

        function test_sliderFollowsModel() {
            const row = createTemporaryObject(sliderComponent, testArea, {width: 360, from: 0, to: 10})
            dragToMiddle(row)
            compare(row.sliderValue, 5)
            row.value = 2
            compare(row.sliderValue, 5, "a late answer does not move the handle")
            mouseRelease(row, 180, 42)
            compare(row.sliderValue, 5, "no jump back on release")
            tryCompare(row, "sliderValue", 2, 2000, "then it follows the model")
            row.value = 7
            compare(row.sliderValue, 7)
        }

        function test_moduleCards_data() {
            return [
                {tag: "timezone", component: timezoneComponent},
                {tag: "device", component: deviceComponent},
                {tag: "theme", component: themeComponent},
                {tag: "update", component: updateComponent}
            ]
        }

        function test_moduleCards(data) {
            const row = createTemporaryObject(data.component, testArea, {width: 320})
            verify(row)
            waitForRendering(testArea)
            visibleText(row, scene.longTitle)
            row.width = 520
            waitForRendering(testArea)
            visibleText(row, scene.longTitle)
            if (data.tag === "device") {
                row.modelData.name = "Device"
                waitForRendering(testArea)
                compare(row.height, 36)
                row.modelData.connecting = true
                waitForRendering(testArea)
                compare(row.height, 36)
            }
        }

        function test_clockDate() {
            const row = createTemporaryObject(clockComponent, testArea, {width: 300})
            row.dateText = scene.longDescription
            waitForRendering(testArea)
            visibleText(row, scene.longDescription)
        }

        function test_switchTrailingContent() {
            const row = createTemporaryObject(switchComponent, testArea,
                                               {width: 320, title: scene.longTitle, trailingWidth: 34})
            waitForRendering(testArea)
            const label = visibleText(row, scene.longTitle)
            verify(label.mapToItem(row, label.width, 0).x <= row.width - 90,
                   "title reserves space for the sound preview and switch")
        }

        function test_screenshots() {
            if (screenshotPrefix === "")
                skip("Set DCC_SCREENSHOT_PREFIX to save rendered examples")
            const all = cases()
            for (let theme of ["dark", "light"]) {
                GxdeTheme.isDark = theme === "dark"
                for (let page = 0; page < 2; ++page) {
                    const created = []
                    for (let i = page * 7; i < (page + 1) * 7; ++i) {
                        const data = all[i]
                        for (let longText of [false, true]) {
                            const parent = longText ? longRows : shortRows
                            const row = data.component.createObject(parent, {width: 520, title: longText ? scene.longTitle : data.tag + " — Title"})
                            verify(row)
                            if (data.tag === "mode") row.description = longText ? scene.longDescription + " " + scene.longDescription : "Description"
                            if (data.tag === "switch" && longText) row.tips = scene.longDescription
                            if (data.tag === "slider") row.annotations = ["Low", "Medium", "High"]
                            created.push(row)
                        }
                    }
                    gallery.visible = true
                    waitForRendering(gallery)
                    wait(50)
                    console.log("screenshot", theme, page, "long row heights", created.filter((_, index) => index % 2).map(row => row.height).join(","))
                    grabImage(gallery).save(screenshotPrefix + "-" + theme + "-" + (page + 1) + ".png")
                    for (let row of created) row.destroy()
                    wait(0)
                    gallery.visible = false
                }
            }
        }
    }
}
