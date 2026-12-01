cmake_minimum_required(VERSION 3.16)
project(ZLoomlit VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Gui DBus)
find_package(X11 REQUIRED)

add_library(zloomlit_core STATIC
    src/AnnotationModel.cpp
    src/HotkeyListener.cpp
    src/LiveZoomOverlay.cpp
    src/PortalBackend.cpp
    src/ScreenRecorder.cpp
    src/SnipOverlay.cpp
    src/TrayController.cpp
    src/ZoomMath.cpp
    src/ZoomOverlay.cpp
)
target_include_directories(zloomlit_core PUBLIC src)
target_link_libraries(zloomlit_core PUBLIC Qt6::Widgets Qt6::Gui Qt6::DBus X11::X11)

add_executable(zloomlit src/main.cpp)
target_link_libraries(zloomlit PRIVATE zloomlit_core)

install(TARGETS zloomlit
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES data/zloomlit.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)

enable_testing()
add_executable(zloomlit_tests tests/ZoomMathTest.cpp)
target_link_libraries(zloomlit_tests PRIVATE zloomlit_core)
add_test(NAME zoommath COMMAND zloomlit_tests)

add_executable(zloomlit_annotation_tests tests/AnnotationTest.cpp)
target_link_libraries(zloomlit_annotation_tests PRIVATE zloomlit_core)
add_test(NAME annotation COMMAND zloomlit_annotation_tests)

add_executable(zloomlit_features_tests tests/FeaturesTest.cpp)
target_link_libraries(zloomlit_features_tests PRIVATE zloomlit_core)
add_test(NAME features COMMAND zloomlit_features_tests)
