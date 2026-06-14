cmake_minimum_required(VERSION 3.21)
project(W3XToW3D LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# --- Core conversion library (Qt Core for XML parsing, no widgets) -----------
find_package(Qt6 COMPONENTS Core REQUIRED)

add_library(w3xcore STATIC
    src/w3xcore/ChunkTree.cpp
    src/w3xcore/W3xParser.cpp
    src/w3xcore/W3dWriter.cpp
    src/w3xcore/Converter.cpp
)
target_include_directories(w3xcore PUBLIC src/w3xcore)
target_link_libraries(w3xcore PUBLIC Qt6::Core)

# --- Headless CLI converter (used for batch + tests) -------------------------
add_executable(w3x2w3d tools/w3x2w3d.cpp)
target_link_libraries(w3x2w3d PRIVATE w3xcore)

# --- GUI application (Qt6 Widgets) -------------------------------------------
option(W3XTOW3D_BUILD_GUI "Build the Qt GUI application" ON)
if(W3XTOW3D_BUILD_GUI)
    find_package(Qt6 COMPONENTS Widgets QUIET)
    if(Qt6_FOUND)
        qt_standard_project_setup()
        qt_add_executable(W3XToW3D
            src/gui/main.cpp
            src/gui/MainWindow.cpp
        )
        target_include_directories(W3XToW3D PRIVATE src/gui)
        target_link_libraries(W3XToW3D PRIVATE w3xcore Qt6::Widgets)
        set_target_properties(W3XToW3D PROPERTIES WIN32_EXECUTABLE ON)
    else()
        message(WARNING "Qt6 Widgets not found; skipping GUI target.")
    endif()
endif()
