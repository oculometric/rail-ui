cmake_minimum_required(VERSION 3.27)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG "${OUTPUT_DIRECTORY}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE "${OUTPUT_DIRECTORY}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_DEBUG "${OUTPUT_DIRECTORY}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE "${OUTPUT_DIRECTORY}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_DEBUG "${OUTPUT_DIRECTORY}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${OUTPUT_DIRECTORY}")

# set this to True if you want to debug the graphics using renderdoc. set it to False if you want proper wayland support, removing flickering, and aspect ratio locking
set(RGK_GRAPHICS_DEBUG False)

project(real-gui-kit)

file(GLOB SRC_FILES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/*/*.cpp)

set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
add_library(rgk SHARED ${SRC_FILES} ${CMAKE_CURRENT_SOURCE_DIR}/lib/glad.c ${CMAKE_CURRENT_SOURCE_DIR}/lib/stb_image.cpp)
if(WIN32)
    target_link_libraries(rgk PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib/GLFW/lib-vc2019/glfw3.lib)
else()
    target_link_libraries(rgk PRIVATE glfw pthread)
endif()
target_include_directories(rgk PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/inc)
target_include_directories(rgk PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib)

set_property(GLOBAL PROPERTY LINKER_LANGUAGE CXX)
set_property(TARGET rgk PROPERTY CXX_STANDARD 20)
if(WIN32)
    #set(CMAKE_C_COMPILER "cl.exe")
    #set(CMAKE_CXX_COMPILER "cl.exe")

    add_compile_options("/ZI")
    add_link_options("/DEBUG")
else()
    #set(CMAKE_C_COMPILER "/usr/bin/clang")
    #set(CMAKE_CXX_COMPILER "/usr/bin/clang++")

    add_compile_options("-g")
    add_link_options("-g")
    add_compile_options("-O3")
    add_compile_options("-Wall")
    add_compile_options("-Wextra")
    add_compile_options("-Weverything")
    add_compile_options("-Wno-c++98-compat")
    add_compile_options("-Wno-c++98-c++11-compat-binary-literal")
    add_compile_options("-Wno-c++98-compat-pedantic")
    add_compile_options("-Wno-padded")
    # add_compile_options(
    #     -fno-delete-null-pointer-checks
    #     -Wno-tautological-undefined-compare
    #     -Wno-unused-parameter
    #     -Wno-unused-variable
    #     -Wno-missing-field-initializers
    # )
endif()
if(RGK_GRAPHICS_DEBUG)
    add_definitions(-D RGK_GRAPHICS_DEBUG=1)
endif()

macro(get_file_content filename content_var)
    file(READ ${filename} temporary_var)
    string(REGEX REPLACE "#include *\".+\"\n" "" temporary_var "${temporary_var}")
    string(REGEX REPLACE "#pragma *[^\n]*\n" "" temporary_var "${temporary_var}")
    cmake_path(SET local_path "${filename}")
    cmake_path(RELATIVE_PATH local_path)
    string(APPEND ${content_var} "// =========================================================================================================\n// ${local_path}\n")
    string(APPEND ${content_var} "${temporary_var}\n\n")
endmacro()

set(COMBINED_FILE "/*
 * real-gui-kit UI rendering library.
 * Copyright (C) 2026  cassette costen

 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#if __cplusplus < 202002L
#error RGK requires C++20 to be compiled
#endif

#pragma region RGK_DECLARATIONS

")
set(HDR_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/inc/rgk_fwd.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/inc/vector.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/inc/metrics.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/inc/input.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/inc/graphics.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/inc/audio.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/inc/style.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/inc/widget.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/inc/context.hpp"
)
foreach(file IN LISTS HDR_FILES)
    get_file_content(${file} COMBINED_FILE)
endforeach()
string(APPEND COMBINED_FILE "

#pragma endregion RGK_DECLARATIONS

#pragma region RGK_IMPLEMENTATIONS
#if defined(RGK_IMPLEMENTATION)

")
foreach(file IN LISTS SRC_FILES)
    get_file_content(${file} COMBINED_FILE)
endforeach()
string(APPEND COMBINED_FILE "

#endif
#pragma endregion RGK_IMPLEMENTATIONS
")

file(WRITE "${CMAKE_CURRENT_SOURCE_DIR}/export/rgk_headeronly.hpp" "${COMBINED_FILE}")

if(WIN32)
    set(PLATFORM Windows)
else()
    set(PLATFORM Linux)
endif()
set(TAR_OUTPUT
    "${CMAKE_CURRENT_SOURCE_DIR}/export/rgk_prebuilt_${PLATFORM}.zip"
)

add_custom_target(rgk_export
    DEPENDS rgk
    COMMENT Exporting....
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/staging
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/inc/ ${CMAKE_CURRENT_BINARY_DIR}/staging
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:rgk> ${CMAKE_CURRENT_BINARY_DIR}/staging
    COMMAND ${CMAKE_COMMAND} -E chdir ${CMAKE_CURRENT_BINARY_DIR}/staging ${CMAKE_COMMAND} -E tar cfv ${TAR_OUTPUT} --format=zip .
)

project(sample)

add_executable(sample sample/main.cpp)
target_link_libraries(sample PRIVATE rgk)
set_property(TARGET sample PROPERTY CXX_STANDARD 20)
