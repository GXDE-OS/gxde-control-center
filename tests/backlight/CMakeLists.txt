cmake_minimum_required(VERSION 3.16)

# Also runnable without a compositor, DTK, or access to a real backlight.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(panel-backlight-tests LANGUAGES CXX)
    include(CTest)
endif()
find_package(Qt6 REQUIRED COMPONENTS Core DBus Test)
set(frame "${CMAKE_CURRENT_SOURCE_DIR}/../../src/frame")
add_executable(tst_panelbacklight tst_panelbacklight.cpp
    ${frame}/wayland/panelbacklight.cpp ${frame}/wayland/panelbacklight.h)
set_target_properties(tst_panelbacklight PROPERTIES AUTOMOC ON CXX_STANDARD 17)
target_include_directories(tst_panelbacklight PRIVATE ${frame})
target_link_libraries(tst_panelbacklight PRIVATE Qt6::Core Qt6::DBus Qt6::Test)
add_test(NAME panel-backlight COMMAND tst_panelbacklight)
