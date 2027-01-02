cmake_minimum_required(VERSION 3.27)

# makes sure things end up in a sensible place
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG "${OUTPUT_DIRECTORY}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE "${OUTPUT_DIRECTORY}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_DEBUG "${OUTPUT_DIRECTORY}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE "${OUTPUT_DIRECTORY}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_DEBUG "${OUTPUT_DIRECTORY}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${OUTPUT_DIRECTORY}")

# each of these controls which modules are compiled and available in the binary, if you're not using a particular module (metrics and screenplay are most likely) you can set its flag to False to slim down the build a bit
option(RAIL_ENABLE_MODULE_METRICS
	"Include the metrics module in the build"
	True
)
option(RAIL_ENABLE_MODULE_GRAPHICS
	"Include the graphics module in the build"
	True
)
option(RAIL_ENABLE_MODULE_AUDIO "Include the audio module in the build" True)
option(RAIL_ENABLE_MODULE_INPUT "Include the input module in the build" True)
option(RAIL_ENABLE_MODULE_SCREENPLAY
	"Include the Screenplay parsing module in the build"
	True
)
option(RAIL_ENABLE_MODULE_WIDGETS
	"Include the default widget module in the build"
	True
)
option(RAIL_ENABLE_DEFAULT_RESOURCES
	"Include embedded default resources in the build"
	True
)

# set this to control the graphics backend in use
option(RAIL_VULKAN_BACKEND
	"Use Vulkan for the rendering backend instead of OpenGL"
	True
)
# set this to True if you want to debug the graphics using renderdoc. set it to False if you want proper wayland support, removing flickering, and aspect ratio locking
option(RAIL_GRAPHICS_DEBUG "Enable graphics debugging mode" False)

# set this to True to disable non-fatal assertions entirely
option(RAIL_SAFETY_OFF "Disable non-fatal error checking" False)

# ========================== MAIN LIBRARY TARGET ==================================================================
project(real-gui-kit)

if(RAIL_VULKAN_BACKEND)
	find_package(Vulkan REQUIRED)
endif()

# compiles Vulkan shaders into SPIR-V bytecode
add_custom_command(
	OUTPUT
		${CMAKE_CURRENT_BINARY_DIR}/shader.vert
		${CMAKE_CURRENT_BINARY_DIR}/shader.frag

	COMMENT "Compiling Vulkan shaders...."

	DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/art/shader_vertex.glsl
	DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/art/shader_fragment.glsl

	COMMAND glslc -fshader-stage=vert -O
		${CMAKE_CURRENT_SOURCE_DIR}/art/shader_vertex.glsl -o
		${CMAKE_CURRENT_BINARY_DIR}/shader.vert
	COMMAND glslc -fshader-stage=frag -O
		${CMAKE_CURRENT_SOURCE_DIR}/art/shader_fragment.glsl -o
		${CMAKE_CURRENT_BINARY_DIR}/shader.frag
)

# creates a file 'atlas95.generated.cpp' with binary data of default assets
add_custom_command(
	OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/src/graphics/atlas95.generated.cpp

	COMMENT "Generating embedded assets...."

	COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/tools/binary_export.py -f
		${CMAKE_CURRENT_SOURCE_DIR}/src/graphics/atlas95.generated.cpp -a
		${CMAKE_CURRENT_SOURCE_DIR}/art/atlas95_font.png atlas95_font -g
		${CMAKE_CURRENT_SOURCE_DIR}/art/atlas95_slices.png atlas95_slices -a
		"${CMAKE_CURRENT_SOURCE_DIR}/art/pixel serif 2.png" pserif2_font -i
		"${CMAKE_CURRENT_SOURCE_DIR}/art/blend.png" blend
)

# creates a file 'shader.generated.cpp' with binary data of compiled Vulkan shaders
add_custom_command(
	OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/src/graphics/shader.generated.cpp
	COMMENT "Generating embedded shaders...."

	DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/shader.vert
	DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/shader.frag

	COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/tools/binary_export.py -fv
		${CMAKE_CURRENT_SOURCE_DIR}/src/graphics/shader.generated.cpp -r
		${CMAKE_CURRENT_BINARY_DIR}/shader.vert vertex_shader_blob -r
		${CMAKE_CURRENT_BINARY_DIR}/shader.frag fragment_shader_blob
)

# find source files
file(GLOB SRC_FILES
	${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/src/*/*.cpp
)
if(RAIL_VULKAN_BACKEND)
else()
	list(REMOVE_ITEM SRC_FILES
		"${CMAKE_CURRENT_SOURCE_DIR}/src/graphics/shader.generated.cpp"
	)
	string(APPEND SRC_FILES ";${CMAKE_CURRENT_SOURCE_DIR}/lib/glad.c")
endif()
if(RAIL_ENABLE_DEFAULT_RESOURCES)
else()
	list(REMOVE_ITEM SRC_FILES
		"${CMAKE_CURRENT_SOURCE_DIR}/src/graphics/atlas95.generated.cpp"
	)
endif()

# export source files as a shared object library
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
add_library(rail SHARED ${SRC_FILES})

# import libraries and headers
# TODO: move glfw outside the project (as a dependency) so we're not pulling the glfw lib along with us all the time
target_include_directories(rail
	PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/inc
		${CMAKE_CURRENT_SOURCE_DIR}/lib
)
if(WIN32)
	target_link_libraries(rail
		PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib/GLFW/lib-vc2019/glfw3.lib
	)
	if(RAIL_VULKAN_BACKEND)
		target_link_libraries(rail PRIVATE Vulkan::Vulkan)
		target_include_directories(rail PRIVATE ${Vulkan_INCLUDE_DIRS})
	endif()
else()
	target_link_libraries(rail PRIVATE glfw pthread)
	if(RAIL_VULKAN_BACKEND)
		target_link_libraries(rail PRIVATE Vulkan::Vulkan)
		target_include_directories(rail PRIVATE ${Vulkan_INCLUDE_DIRS})
	endif()
endif()

# we are using C++20
set_property(TARGET rail PROPERTY LINKER_LANGUAGE CXX)
set_property(TARGET rail PROPERTY CXX_STANDARD 20)

# add compile options (debug symbols on, all warnings on)
if(WIN32)
	target_compile_options(rail
		PRIVATE
			"/Zi"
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
	target_link_options(rail PRIVATE "/DEBUG")
else()
	target_compile_options(rail
		PRIVATE
			"-g"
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
			"--warning-suppression-mappings=${CMAKE_CURRENT_SOURCE_DIR}/tools/suppression_mappings.txt"
	)
	target_link_options(rail PRIVATE "-g")
endif()

# add a compile defines
add_compile_definitions(RAIL_VULKAN_BACKEND=$<BOOL:${RAIL_VULKAN_BACKEND}>
	RAIL_GRAPHICS_DEBUG=$<BOOL:${RAIL_GRAPHICS_DEBUG}>
	RAIL_SAFETY_OFF=$<BOOL:${RAIL_SAFETY_OFF}>
	RAIL_ENABLE_METRICS=$<BOOL:${RAIL_ENABLE_MODULE_METRICS}>
	RAIL_ENABLE_GRAPHICS=$<BOOL:${RAIL_ENABLE_MODULE_GRAPHICS}>
	RAIL_ENABLE_AUDIO=$<BOOL:${RAIL_ENABLE_MODULE_AUDIO}>
	RAIL_ENABLE_INPUT=$<BOOL:${RAIL_ENABLE_MODULE_INPUT}>
	RAIL_ENABLE_SCREENPLAY=$<BOOL:${RAIL_ENABLE_MODULE_SCREENPLAY}>
	RAIL_ENABLE_WIDGETS=$<BOOL:${RAIL_ENABLE_MODULE_WIDGETS}>
	RAIL_ENABLE_DEFAULT_RESOURCES=$<BOOL:${RAIL_ENABLE_DEFAULT_RESOURCES}>
)

# removes debug symbols
if(${CMAKE_BUILD_TYPE} STREQUAL MinSizeRel)
	add_custom_target(remove_debug
		COMMENT "Stripping debug..."

		DEPENDS rail

		COMMAND strip -x $<TARGET_FILE:rail>
		COMMAND strip -g $<TARGET_FILE:rail>
		COMMAND strip -s $<TARGET_FILE:rail>
	)
else()
	add_custom_target(remove_debug
	)
endif()

# add an extra target for exporting the library to a zip file (a release generator essentially)
add_custom_target(rail_export
	COMMENT "Generating build package..."

	DEPENDS rail
	DEPENDS remove_debug

	COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/staging
	COMMAND
		${CMAKE_COMMAND}
		-E
		copy_directory
		${CMAKE_CURRENT_SOURCE_DIR}/inc/
		${CMAKE_CURRENT_BINARY_DIR}/staging

	COMMAND
		python3
		${CMAKE_CURRENT_SOURCE_DIR}/tools/insert_defines.py
		${CMAKE_CURRENT_BINARY_DIR}/staging/rail_fwd.hpp
		RAIL_ENABLE_DEFAULT_RESOURCES=${RAIL_ENABLE_DEFAULT_RESOURCES}
		RAIL_ENABLE_AUDIO=${RAIL_ENABLE_MODULE_AUDIO}
		RAIL_ENABLE_GRAPHICS=${RAIL_ENABLE_MODULE_GRAPHICS}
		RAIL_ENABLE_INPUT=${RAIL_ENABLE_MODULE_INPUT}
		RAIL_ENABLE_METRICS=${RAIL_ENABLE_MODULE_METRICS}
		RAIL_ENABLE_SCREENPLAY=${RAIL_ENABLE_MODULE_SCREENPLAY}
		RAIL_ENABLE_WIDGETS=${RAIL_ENABLE_MODULE_WIDGETS}
		RAIL_GRAPHICS_DEBUG=${RAIL_GRAPHICS_DEBUG}
		RAIL_SAFETY_OFF=${RAIL_SAFETY_OFF}
		RAIL_VULKAN_BACKEND=${RAIL_VULKAN_BACKEND}

	COMMAND
		${CMAKE_COMMAND}
		-E
		copy
		$<TARGET_FILE:rail>
		${CMAKE_CURRENT_BINARY_DIR}/staging

	COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_SOURCE_DIR}/export
	COMMAND
		${CMAKE_COMMAND}
		-E
		chdir
		${CMAKE_CURRENT_BINARY_DIR}/staging
		${CMAKE_COMMAND}
		-E
		tar
		cf
		${CMAKE_CURRENT_SOURCE_DIR}/export/rail-ui_$<PLATFORM_ID>_${CMAKE_HOST_SYSTEM_PROCESSOR}_$<CONFIG>.zip
		--format=zip
		.

	COMMAND ${CMAKE_COMMAND} -E rm -r ${CMAKE_CURRENT_BINARY_DIR}/staging
)

add_custom_target(rail_documentation
	COMMENT "Generating docs...."

	COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_SOURCE_DIR}/export
	COMMAND ${CMAKE_COMMAND} -E chdir ${CMAKE_CURRENT_SOURCE_DIR} doxygen
	COMMAND ${CMAKE_COMMAND} -E chdir ${CMAKE_CURRENT_SOURCE_DIR}/.doc
		${CMAKE_COMMAND} -E tar cfv
		${CMAKE_CURRENT_SOURCE_DIR}/export/rail_documentation.zip --format=zip html
)

# ========================== SAMPLE PROJECT TARGET ================================================================
project(sample)

add_executable(sample sample/main.cpp)
target_link_libraries(sample PRIVATE rail)
target_link_options(sample
	PRIVATE
		"-Wl,-R,$ORIGIN"
		"-Wl,--enable-new-dtags"
)