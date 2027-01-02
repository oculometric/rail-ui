if [ "$1" == "--multi" ]; then
    rm -fr export

    cmake --fresh -B bin -G Ninja -DCMAKE_BUILD_TYPE:STRING=MinSizeRel -DCMAKE_C_COMPILER:FILEPATH=/usr/bin/clang -DCMAKE_CXX_COMPILER:FILEPATH=/usr/bin/clang++ -DRAIL_ENABLE_MODULE_METRICS:BOOL=OFF -DRAIL_ENABLE_MODULE_SCREENPLAY:BOOL=OFF -DRAIL_ENABLE_DEFAULT_RESOURCES:BOOL=OFF
    cmake --build bin --target rail_export
    for f in export/rail-ui_*_MinSizeRel.zip; do
        mv "$f" "${f%_MinSizeRel.zip}_Minimal.zip"
    done

    cmake --fresh -B bin -G Ninja -DCMAKE_BUILD_TYPE:STRING=MinSizeRel -DCMAKE_C_COMPILER:FILEPATH=/usr/bin/clang -DCMAKE_CXX_COMPILER:FILEPATH=/usr/bin/clang++ -DRAIL_ENABLE_MODULE_METRICS:BOOL=OFF -DRAIL_ENABLE_MODULE_SCREENPLAY:BOOL=OFF -DRAIL_ENABLE_DEFAULT_RESOURCES:BOOL=OFF -DRAIL_ENABLE_MODULE_AUDIO:BOOL=OFF -DRAIL_ENABLE_MODULE_GRAPHICS:BOOL=OFF -DRAIL_ENABLE_MODULE_INPUT:BOOL=OFF -DRAIL_ENABLE_MODULE_WIDGETS:BOOL=OFF
    cmake --build bin --target rail_export
    for f in export/rail-ui_*_MinSizeRel.zip; do
        mv "$f" "${f%_MinSizeRel.zip}_GimmeACheeseWithNothin.zip"
    done

    cmake --fresh -B bin -G Ninja -DCMAKE_BUILD_TYPE:STRING=Debug -DCMAKE_C_COMPILER:FILEPATH=/usr/bin/clang -DCMAKE_CXX_COMPILER:FILEPATH=/usr/bin/clang++ -DRAIL_GRAPHICS_DEBUG:BOOL=OFF
    cmake --build bin --target rail_export
    for f in export/rail-ui_*_Debug.zip; do
        mv "$f" "${f%_Debug.zip}_DebugGraphics.zip"
    done

    cmake --fresh -B bin -G Ninja -DCMAKE_BUILD_TYPE:STRING=Release -DCMAKE_C_COMPILER:FILEPATH=/usr/bin/clang -DCMAKE_CXX_COMPILER:FILEPATH=/usr/bin/clang++ -DRAIL_VULKAN_BACKEND:BOOL=OFF
    cmake --build bin --target rail_export
    for f in export/rail-ui_*_Release.zip; do
        mv "$f" "${f%_Release.zip}_ReleaseOpenGL.zip"
    done

    cmake --fresh -B bin -G Ninja -DCMAKE_BUILD_TYPE:STRING=Debug -DCMAKE_C_COMPILER:FILEPATH=/usr/bin/clang -DCMAKE_CXX_COMPILER:FILEPATH=/usr/bin/clang++
    cmake --build bin --target rail_export

    cmake -B bin -G Ninja -DCMAKE_BUILD_TYPE:STRING=Release -DCMAKE_C_COMPILER:FILEPATH=/usr/bin/clang -DCMAKE_CXX_COMPILER:FILEPATH=/usr/bin/clang++
    cmake --build bin --target rail_export
else
    cmake -B bin -G Ninja -DCMAKE_BUILD_TYPE:STRING=Release -DCMAKE_C_COMPILER:FILEPATH=/usr/bin/clang -DCMAKE_CXX_COMPILER:FILEPATH=/usr/bin/clang++
    cmake --build bin --target all
fi
