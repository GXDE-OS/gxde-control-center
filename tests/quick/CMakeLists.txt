cmake_minimum_required(VERSION 3.16)

# Also buildable on its own: the QML geometry tests need no system daemons
# or legacy QWidget development packages.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(control-center-quick-tests LANGUAGES CXX)
    include(CTest)
    find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2 QuickTest)
    qt_standard_project_setup(REQUIRES 6.8)
    qt_policy(SET QTP0004 OLD)
else()
    find_package(Qt6 6.8 REQUIRED COMPONENTS QuickTest)
endif()

set(QML_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../src/quick/qml")
file(GLOB CONTROL_FILES CONFIGURE_DEPENDS "${QML_ROOT}/controls/*.qml" "${QML_ROOT}/controls/*.js")
set(ITEM_FILES
    "${QML_ROOT}/modules/display/ModeItem.qml"
    "${QML_ROOT}/modules/display/ScaleSlider.qml"
    "${QML_ROOT}/modules/keyboard/CheckItem.qml"
    "${QML_ROOT}/modules/keyboard/ShortcutItem.qml"
    "${QML_ROOT}/modules/keyboard/KeyChips.qml"
    "${QML_ROOT}/modules/keyboard/Keys.js"
    "${QML_ROOT}/modules/datetime/DateRow.qml"
    "${QML_ROOT}/modules/datetime/Clock.qml"
    "${QML_ROOT}/modules/datetime/TimezoneItem.qml"
    "${QML_ROOT}/modules/datetime/ClockItem.qml"
    "${QML_ROOT}/modules/bluetooth/DeviceItem.qml"
    "${QML_ROOT}/modules/personalization/ThemeGroup.qml"
    "${QML_ROOT}/modules/update/UpdateItem.qml"
)
foreach(file IN LISTS CONTROL_FILES ITEM_FILES)
    get_filename_component(name "${file}" NAME)
    set_source_files_properties("${file}" PROPERTIES QT_RESOURCE_ALIAS "${name}")
endforeach()
set_source_files_properties("${QML_ROOT}/controls/DccStyle.qml" PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_executable(setting-items-test runner.cpp)
set_target_properties(setting-items-test PROPERTIES CXX_STANDARD 17 AUTOMOC ON AUTORCC ON)
qt_add_qml_module(setting-items-test
    URI org.gxde.controlcenter
    VERSION 1.0
    NO_CACHEGEN
    QML_FILES ${CONTROL_FILES} ${ITEM_FILES}
)
target_sources(setting-items-test PRIVATE
    ../../src/quick/themeiconprovider.cpp
    ../../src/frame/widgets/widgets.qrc
    ../../src/frame/modules/keyboard/keyboard.qrc
    ../../src/frame/modules/datetime/datetime.qrc
)
target_link_libraries(setting-items-test PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::QuickTest)
target_compile_definitions(setting-items-test PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME setting-items-geometry COMMAND setting-items-test)
set_tests_properties(setting-items-geometry PROPERTIES TIMEOUT 30)
