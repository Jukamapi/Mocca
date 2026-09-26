add_library(imgui STATIC
    ${CMAKE_SOURCE_DIR}/Mocca/vendor/imgui/imgui.cpp
    ${CMAKE_SOURCE_DIR}/Mocca/vendor/imgui/imgui_draw.cpp
    ${CMAKE_SOURCE_DIR}/Mocca/vendor/imgui/imgui_tables.cpp
    ${CMAKE_SOURCE_DIR}/Mocca/vendor/imgui/imgui_widgets.cpp
    ${CMAKE_SOURCE_DIR}/Mocca/vendor/imgui/imgui_demo.cpp
    ${CMAKE_SOURCE_DIR}/Mocca/vendor/imgui/backends/imgui_impl_sdl2.cpp
    ${CMAKE_SOURCE_DIR}/Mocca/vendor/imgui/backends/imgui_impl_vulkan.cpp
)

target_include_directories(imgui SYSTEM PUBLIC
    ${CMAKE_SOURCE_DIR}/Mocca/vendor/imgui
    ${CMAKE_SOURCE_DIR}/Mocca/vendor/imgui/backends
)

target_link_libraries(imgui PUBLIC
    SDL2::SDL2
    volk
)