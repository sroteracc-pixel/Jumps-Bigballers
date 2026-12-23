cmake_minimum_required(VERSION 3.18)
project(jxmps_bb_menu LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Android NDK toolchain should set these
# Build with:
#   mkdir build && cd build
#   cmake .. -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake \
#            -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29
#   make -j$(nproc)

# ImGui sources (download imgui and place in deps/imgui/)
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/deps/imgui)
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

# Our sources
set(MENU_SOURCES
    src/main.cpp
    src/hooks.cpp
    src/menu_renderer.cpp
)

add_library(jxmps_menu SHARED
    ${MENU_SOURCES}
    ${IMGUI_SOURCES}
)

target_include_directories(jxmps_menu PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

target_link_libraries(jxmps_menu
    android
    log
    dl
    EGL
    GLESv3
)

# Strip for release
set_target_properties(jxmps_menu PROPERTIES
    LINK_FLAGS "-Wl,--gc-sections"
)

# Output name
set_target_properties(jxmps_menu PROPERTIES
    OUTPUT_NAME "jxmps_menu"
    PREFIX "lib"
    SUFFIX ".so"
)
