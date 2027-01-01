cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(control-center-widget-tests LANGUAGES CXX)
    include(CTest)
    find_package(Qt6 REQUIRED COMPONENTS Widgets Test)
    find_package(Dtk2widget REQUIRED)
else()
    find_package(Qt6 REQUIRED COMPONENTS Test)
endif()

set(WIDGETS "${CMAKE_CURRENT_SOURCE_DIR}/../../src/frame/widgets")
add_executable(widget-setting-items-test
    tst_settingitems.cpp
    ${WIDGETS}/settingsitem.cpp
    ${WIDGETS}/settingsgroup.cpp
    ${WIDGETS}/settingsheaderitem.cpp
    ${WIDGETS}/nextpagewidget.cpp
    ${WIDGETS}/nextbutton.cpp
    ${WIDGETS}/translucentframe.cpp
    ${WIDGETS}/labels/normallabel.h
    ${WIDGETS}/labels/smalllabel.h
    ${WIDGETS}/labels/tipslabel.h
    ${WIDGETS}/widgets.qrc
)
set_target_properties(widget-setting-items-test PROPERTIES CXX_STANDARD 17 AUTOMOC ON AUTORCC ON)
target_include_directories(widget-setting-items-test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../src/frame"
    ${DTK2WIDGET_INCLUDE_DIR}
)
target_link_libraries(widget-setting-items-test PRIVATE Qt6::Widgets Qt6::Test Dtk6::Core ${Dtk2widget_LIBRARIES})
add_test(NAME widget-setting-items-geometry COMMAND widget-setting-items-test)
set_tests_properties(widget-setting-items-geometry PROPERTIES TIMEOUT 15)

# This target needs the dcc-common object library from the main build.
# The standalone widgets-test build (CMAKE_SOURCE_DIR == this directory)
# intentionally keeps the lightweight, dependency-free geometry test only.
if(NOT CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    add_executable(display-rotation-test tst_displayrotation.cpp)
    set_target_properties(display-rotation-test PROPERTIES CXX_STANDARD 17 AUTOMOC ON)
    target_link_libraries(display-rotation-test PRIVATE dcc-common Qt6::Test)
    add_test(NAME display-rotation COMMAND display-rotation-test)
    set_tests_properties(display-rotation PROPERTIES TIMEOUT 30)

    add_executable(monitor-dialogs-test tst_monitordialogs.cpp)
    set_target_properties(monitor-dialogs-test PROPERTIES CXX_STANDARD 17 AUTOMOC ON)
    target_link_libraries(monitor-dialogs-test PRIVATE dcc-common Qt6::Test)
    add_test(NAME monitor-dialogs COMMAND monitor-dialogs-test)
    set_tests_properties(monitor-dialogs PROPERTIES TIMEOUT 30)

    add_executable(vnc-credentials-test tst_vnccredentials.cpp)
    set_target_properties(vnc-credentials-test PROPERTIES CXX_STANDARD 17 AUTOMOC ON)
    target_link_libraries(vnc-credentials-test PRIVATE dcc-common Qt6::Test)
    add_test(NAME vnc-wayvnc-credentials COMMAND vnc-credentials-test)
    set_tests_properties(vnc-wayvnc-credentials PROPERTIES TIMEOUT 30)
endif()
