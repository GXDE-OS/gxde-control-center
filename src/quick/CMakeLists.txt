cmake_minimum_required(VERSION 3.16)

# The QML frontend. Modules still come from dcc-common in src/frame and
# keep the same ModuleInterface and FrameProxyInterface.

set(BIN_NAME gxde-control-center)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2)
find_package(GxdeBerneseQt6 0.1.1 REQUIRED)

qt_standard_project_setup(REQUIRES 6.8)
# Qt 6.8 says the module "is ambiguous" with the extra qmldir files of
# QTP0004 and .js files in the module (QTBUG-133587). Every QML file imports
# the module itself, so they are not needed.
qt_policy(SET QTP0004 OLD)

qt_add_executable(${BIN_NAME}
    main.cpp
)

# Shared controls of the settings pages.
set_source_files_properties(qml/controls/DccStyle.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

file(GLOB_RECURSE PAGE_FILES RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    qml/controls/*.qml qml/controls/*.js qml/modules/*.qml qml/modules/*.js)

qt_add_qml_module(${BIN_NAME}
    URI org.gxde.controlcenter
    VERSION 1.0
    # Code from qmlcachegen uses private Qt API, even with --only-bytecode.
    # Qt compiles the QML at run time and caches it on disk.
    NO_CACHEGEN
    QML_FILES
        qml/Main.qml
        qml/AllSettingsPage.qml
        qml/ContentHeader.qml
        qml/HomePage.qml
        qml/LegacyContentPage.qml
        qml/NavigationBar.qml
        qml/NavigationGrid.qml
        qml/PageStack.qml
        qml/ModulePages.js
        ${PAGE_FILES}
    SOURCES
        controlcenter.cpp
        controlcenter.h
        controlcenteradaptor.cpp
        controlcenteradaptor.h
        gsettingsobject.cpp
        gsettingsobject.h
        homewidgets.cpp
        homewidgets.h
        dbuscaller.cpp
        dbuscaller.h
        qtsupport.h
        themeiconprovider.cpp
        themeiconprovider.h
        timezones.cpp
        timezones.h
        legacywidgetitem.cpp
        legacywidgetitem.h
        modulehost.cpp
        modulehost.h
        userinfo.cpp
        userinfo.h
)

target_link_libraries(${BIN_NAME} PRIVATE
    dcc-common
    Qt6::Quick
    Qt6::QuickControls2
    GxdeBernese::Qt6
)

install(TARGETS ${BIN_NAME} DESTINATION bin)

if (BUILD_TESTING)
    add_subdirectory(${PROJECT_SOURCE_DIR}/tests/quick ${PROJECT_BINARY_DIR}/tests/quick)

    add_test(NAME no-qt-private-api
        COMMAND ${CMAKE_COMMAND}
            -DBINARY=$<TARGET_FILE:${BIN_NAME}>
            -P ${PROJECT_SOURCE_DIR}/tests/check-qt-public.cmake)
    add_test(NAME no-kwindoweffects
        COMMAND ${CMAKE_COMMAND}
            -DBINARY=$<TARGET_FILE:${BIN_NAME}>
            -P ${PROJECT_SOURCE_DIR}/tests/check-no-kwindoweffects.cmake)
endif()
