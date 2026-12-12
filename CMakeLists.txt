cmake_minimum_required(VERSION 3.27)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG "${OUTPUT_DIRECTORY}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE "${OUTPUT_DIRECTORY}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_DEBUG "${OUTPUT_DIRECTORY}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE "${OUTPUT_DIRECTORY}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_DEBUG "${OUTPUT_DIRECTORY}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${OUTPUT_DIRECTORY}")

# set this to True if you want to debug the graphics using renderdoc. set it to False if you want proper wayland support, removing flickering, and aspect ratio locking
set(RAIL_GRAPHICS_DEBUG False)
# set this to True if you want access to the metrics module, set it to False to slim down the build a bit
set(RAIL_ENABLE_METRICS True)
# set this to True to disable non-fatal assertions entirely
set(RAIL_SAFETY_OFF False)
# set this to control the graphics backend in use
set(RAIL_VULKAN_BACKEND True)

# ========================== MAIN LIBRARY TARGET ==================================================================
project(real-gui-kit)

add_custom_target(rail_shaders ALL
    COMMENT "Compiling shaders...."
    COMMAND glslc -fshader-stage=vert -O ${CMAKE_CURRENT_SOURCE_DIR}/art/shader_vertex.glsl -o ${CMAKE_CURRENT_SOURCE_DIR}/art/shader.vert
    COMMAND glslc -fshader-stage=frag -O ${CMAKE_CURRENT_SOURCE_DIR}/art/shader_fragment.glsl -o ${CMAKE_CURRENT_SOURCE_DIR}/art/shader.frag
)

add_custom_target(rail_embedded ALL
    COMMENT "Generating embedded resources...."
    DEPENDS rail_shaders
    COMMAND ${CMAKE_COMMAND} -E chdir ${CMAKE_CURRENT_SOURCE_DIR}/art python3 reexport.py
)

if(RAIL_VULKAN_BACKEND)
    find_package(Vulkan REQUIRED)
endif()

# find source files
file(GLOB SRC_FILES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/*/*.cpp)
if(NOT RAIL_VULKAN_BACKEND)
    string(APPEND SRC_FILES ";${CMAKE_CURRENT_SOURCE_DIR}/lib/glad.c")
endif()

# export source files as a shared object library
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
add_library(rail SHARED ${SRC_FILES})

add_dependencies(rail rail_embedded)

# import libraries (glfw and pthread)
# TODO: move glfw outside the project (as a dependency) so we're not pulling the glfw lib along with us all the time
if(WIN32)
    target_link_libraries(rail PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib/GLFW/lib-vc2019/glfw3.lib)
    if(RAIL_VULKAN_BACKEND)
        target_link_libraries(rail PRIVATE Vulkan::Vulkan)
    endif()
else()
    target_link_libraries(rail PRIVATE glfw pthread)
    if(RAIL_VULKAN_BACKEND)
        target_link_libraries(rail PRIVATE Vulkan::Vulkan)
    endif()
endif()

# add header dirs (ours and the library dir)
target_include_directories(rail PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/inc)
target_include_directories(rail PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib)
if(RAIL_VULKAN_BACKEND)
    target_include_directories(rail PRIVATE ${Vulkan_INCLUDE_DIRS})
endif()

# we are using C++20
# TODO: do we need to? we could get by with C++11 for better compat
set_property(GLOBAL PROPERTY LINKER_LANGUAGE CXX)
set_property(TARGET rail PROPERTY CXX_STANDARD 20)

# add compile options (debug symbols on, all warnings on)
if(WIN32)
    target_compile_options(rail PRIVATE "/ZI")
    target_link_options(rail PRIVATE "/DEBUG")
    target_compile_options(rail PRIVATE
        "/Wall"
        "/wd4100"
        "/wd5045"
        "/wd4514"
        "/wd4820"
        "/wd4946"
        "/wd4582"
        "/wd4625"
        "/wd5026"
        "/wd4626"
        "/wd5027"
        "/wd4464"
        "/wd4189"
        "/wd4868"
    )
else()
    target_compile_options(rail PRIVATE "-g")
    target_link_options(rail PRIVATE "-g")
    target_compile_options(rail PRIVATE
        "-Wall"
        "-Wextra"
        "-Weverything"
        "-Wno-c++98-compat"
        "-Wno-c++98-c++11-compat-binary-literal"
        "-Wno-c++98-compat-pedantic"
        "-Wno-padded"
        "-Wno-unused-parameter"
        "-Wno-covered-switch-default"
        "-Wno-unsafe-buffer-usage"
        "-Wno-undef"
    )

    # add wanring suppression for libraries
    target_compile_options(rail PRIVATE "--warning-suppression-mappings=${CMAKE_SOURCE_DIR}/suppression_mappings.txt")
endif()

# add a compile define if we're in graphics debugging mode
if(RAIL_GRAPHICS_DEBUG)
    target_compile_definitions(rail PRIVATE RAIL_GRAPHICS_DEBUG=1)
else()
    target_compile_definitions(rail PRIVATE RAIL_GRAPHICS_DEBUG=0)
endif()
if(RAIL_ENABLE_METRICS)
    target_compile_definitions(rail PRIVATE RAIL_ENABLE_METRICS=1)
else()
    target_compile_definitions(rail PRIVATE RAIL_ENABLE_METRICS=0)
endif()
if(RAIL_SAFETY_OFF)
    target_compile_definitions(rail PRIVATE RAIL_SAFETY_OFF=1)
else()
    target_compile_definitions(rail PRIVATE RAIL_SAFETY_OFF=0)
endif()
if(RAIL_VULKAN_BACKEND)
    target_compile_definitions(rail PRIVATE RAIL_VULKAN_BACKEND=1)
else()
    target_compile_definitions(rail PRIVATE RAIL_VULKAN_BACKEND=0)
endif()

if(False)
    # macro(get_file_content filename content_var)
    #     file(READ ${filename} temporary_var)
    #     string(REGEX REPLACE "#include *\".+\"\n" "" temporary_var "${temporary_var}")
    #     string(REGEX REPLACE "#pragma *[^\n]*\n\n" "" temporary_var "${temporary_var}")
    #     cmake_path(SET local_path "${filename}")
    #     cmake_path(RELATIVE_PATH local_path)
    #     string(APPEND ${content_var} "// =========================================================================================================\n// ${local_path}\n")
    #     string(APPEND ${content_var} "${temporary_var}\n\n")
    # endmacro()

    # set(COMBINED_FILE "/*
    #  * real-gui-kit UI rendering library.
    #  * Copyright (C) 2026  cassette costen

    #  * This program is free software: you can redistribute it and/or modify
    #  * it under the terms of the GNU General Public License as published by
    #  * the Free Software Foundation, either version 3 of the License, or
    #  * (at your option) any later version.

    #  * This program is distributed in the hope that it will be useful,
    #  * but WITHOUT ANY WARRANTY; without even the implied warranty of
    #  * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    #  * GNU General Public License for more details.

    #  * You should have received a copy of the GNU General Public License
    #  * along with this program.  If not, see <https://www.gnu.org/licenses/>.
    #  */

    # #if __cplusplus < 202002L
    # #error RAIL requires C++20 to be compiled
    # #endif

    # #pragma region RAIL_DECLARATIONS

    # ")
    # set(HDR_FILES
    #     "${CMAKE_CURRENT_SOURCE_DIR}/inc/rail_fwd.hpp"
    #     "${CMAKE_CURRENT_SOURCE_DIR}/inc/vector.hpp"
    #     "${CMAKE_CURRENT_SOURCE_DIR}/inc/metrics.hpp"
    #     "${CMAKE_CURRENT_SOURCE_DIR}/inc/input.hpp"
    #     "${CMAKE_CURRENT_SOURCE_DIR}/inc/graphics.hpp"
    #     "${CMAKE_CURRENT_SOURCE_DIR}/inc/audio.hpp"
    #     "${CMAKE_CURRENT_SOURCE_DIR}/inc/style.hpp"
    #     "${CMAKE_CURRENT_SOURCE_DIR}/inc/widget.hpp"
    #     "${CMAKE_CURRENT_SOURCE_DIR}/inc/context.hpp"
    # )
    # foreach(file IN LISTS HDR_FILES)
    #     get_file_content(${file} COMBINED_FILE)
    # endforeach()
    # string(APPEND COMBINED_FILE "

    # #pragma endregion RAIL_DECLARATIONS

    # #pragma region RAIL_IMPLEMENTATIONS
    # #if defined(RAIL_IMPLEMENTATION)

    # ")
    # foreach(file IN LISTS SRC_FILES)
    #     get_file_content(${file} COMBINED_FILE)
    # endforeach()
    # string(APPEND COMBINED_FILE "

    # #endif
    # #pragma endregion RAIL_IMPLEMENTATIONS
    # ")

    # file(WRITE "${CMAKE_CURRENT_SOURCE_DIR}/export/rail_headeronly.hpp" "${COMBINED_FILE}")
endif()

# name of our prebuilt target depends on the platform
if(WIN32)
    set(PLATFORM Windows)
else()
    set(PLATFORM Linux)
endif()
set(TAR_OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/export/rail_prebuilt_${PLATFORM}.zip)

# add an extra target for exporting the library to a zip file (a release generator essentially)
add_custom_target(rail_export
    DEPENDS rail
    COMMENT Exporting....
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_SOURCE_DIR}/export
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/staging
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/inc/ ${CMAKE_CURRENT_BINARY_DIR}/staging
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:rail> ${CMAKE_CURRENT_BINARY_DIR}/staging
    COMMAND ${CMAKE_COMMAND} -E chdir ${CMAKE_CURRENT_BINARY_DIR}/staging ${CMAKE_COMMAND} -E tar cfv ${TAR_OUTPUT} --format=zip .
)

add_custom_target(rail_documentation
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT Generating docs....
    COMMAND doxygen
)

# ========================== SAMPLE PROJECT TARGET ================================================================
project(sample)

add_executable(sample sample/main.cpp)
target_link_libraries(sample PRIVATE rail)
