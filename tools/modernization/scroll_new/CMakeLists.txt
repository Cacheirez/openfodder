cmake_minimum_required(VERSION 3.20)
project(scroll_nuevo LANGUAGES CXX)
# Deliberately standalone: no engine, SCR60, mixer, private data or shaders.
find_package(SDL3 3.4 CONFIG REQUIRED)
add_executable(scroll_nuevo main.cpp)
target_compile_features(scroll_nuevo PRIVATE cxx_std_17)
target_link_libraries(scroll_nuevo PRIVATE SDL3::SDL3)
if(MSVC)
    target_compile_options(scroll_nuevo PRIVATE /W4 /permissive- /utf-8)
endif()
add_custom_command(TARGET scroll_nuevo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:scroll_nuevo>)
