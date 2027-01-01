# RAIL - Really Awesome Interface Library
the goal of this project is to build a comprehensive but lightweight UI library with minimal dependencies. we aim for it to be versatile without being over-engineered, with a focus on low computational cost, ease of use, and cross-platform-ness.

## Feature Summary
TODO

## Modules
- `context.hpp`: provides core initialisation and management behaviour
- `graphics.hpp`: provides the ability to render graphical elements to the user
- `input.hpp`: provides tools for receiving input events and states from the user
- `widget.hpp`: provides a collection of UI elements extending a highly customisable base, and a hierarchical organisation and layout structure
- `metrics.hpp`: provides tools for monitoring performance and internal statistics
- `audio.hpp`: provides the ability to render audio effects to the user
- `style.hpp`: provides a framework for managing presentation attributes for UI elements, such as visual and auditory parameters
- `vector.hpp`: provides a simple vector math library
- `screenplay.hpp`: provides the ability to deserialise a custom markup language OR binary block into a widget hierarchy

## Usage
### As a prebuilt library
hopefully we will have provided som pre-compiled binaries, in addition to the headers in the `inc` directory, in the Github releases tab.

### Compiling yourself
all of this can now be achieved under Linux (officially tested on Ubuntu and Fedora) via two scripts in the top level directory. first, run `install_toolchain.sh` to install the required tools, then run `build.sh` to build the library in default configuration. you can also run `build.sh --multi` to generate a whole suite of different builds with different configs. under Windows you'll need to figure things out for yourself, though i'd recommend starting with installing MSVC via Visual Studio.

if you want to build it yourself however, you'll need to install a few things first:
- python 3 (and pip, and pillow, and numpy)
- clang or MSVC
- Ninja (preferred, but you can use whatever you want really)
- Vulkan and glslc (optional)
- Doxygen (optional)

before building, you may want to configure the build according to your needs, via the options at the top of `CMakeLists.txt`:
- `RAIL_GRAPHICS_DEBUG`: if `True`, changes some behaviour to allow debugging with RenderDoc. does mean worse integration with Wayland (and may have other side-effects), so keep this disabled unless you actually need it.
- `RAIL_ENABLE_METRICS`: if `True`, enables the metrics module. otherwise, the metrics module will have no actual compiled behaviour and all functions will return dummy values.
- `RAIL_SAFETY_OFF`: if `True`, all non-fatal error checking is compiled out. this will give a performance benefit, but obviously you won't have any help or error checking, potentially leading to hard-to-trace crashes.
- `RAIL_VULKAN_BACKEND`: if `True`, the OpenGL backend is replaced with a high-performance Vulkan backend. if you enable this, you'll need Vulkan and glslc installed, and your target platform will need to support Vulkan.

to build into a pre-compiled binary, you need to navigate to the root directory and run:
```
cmake
    -DCMAKE_BUILD_TYPE:STRING=Release              # can also use Debug, MinSizeRel, RelWithDebInfo
    -DCMAKE_CXX_COMPILER:FILEPATH=/usr/bin/clang++ # can usually be ommitted
    -B bin                                         # build directory
    -G Ninja                                       # build tool, optional
```

```
cmake --build bin --target rail_export             # compiles and packages the library into a ZIP
cmake --build bin --target rail_documentation      # generates HTML documentation using Doxygen
```

### Compiling as part of your own project
this is a little more challenging, and isn't really how the project is meant to be used, at least not right now.

you will need to do a few things to get the project building with your own code:
- specify the `inc` and `lib` directories as include sources for your compiler
- execute the `rail_embedded` cmake target (you can do this in advance, and just use the generated files)
- compile all files in the `src` directory recursively
- link against GLFW
- if you want to use the OpenGL backend, compile `lib/glad.c`
- if you want to use the Vulkan backend, link against the Vulkan shared object library and ensure the Vulkan include directory is available as an include source
- configure the project by providing appropriate compilation defines from the list mentioned above in the 'Compiling yourself' section

## Future plans and current status
see `TODO.md` for a comprehensive list of future plans and tasks.

## Dependencies and sources
the project is built on top of OpenGL or Vulkan for rendering. we use GLFW for window presentation and input polling. we also need some python libraries (numpy and pillow) for processing art files for default resources.
