# this script will install the tools required to build this project automatically
# we need:
# - clang
# - ninja
# - cmake
# - python3 (and pip, pillow, numpy)
# - glfw
# - Vulkan, shaderc (glslc)
# - doxygen

echo -n "selecting package manager... "
declare -A osInfo;
osInfo[/etc/redhat-release]=yum
osInfo[/etc/arch-release]=pacman
osInfo[/etc/gentoo-release]=emerge
osInfo[/etc/SuSE-release]=zypp
osInfo[/etc/debian_version]=apt-get
osInfo[/etc/alpine-release]=apk

for f in ${!osInfo[@]}
do
    if [[ -f $f ]];then
        echo "chose ${osInfo[$f]}"
    fi
done

echo -n "checking for CMake... "
if command -v cmake >/dev/null 2>&1; then
    echo "  found it."
else
    echo "  not found."
    echo "-> you must install CMake in order to build this project, do you want me to do that for you? [Y/N]"
    read resp
    if [ $resp == "Y" ] || [ $resp == "y" ]; then
        echo "bam"
        # TODO: install cmake using whatever package manager is endemic
    else
        echo "okay, stopping."
        exit 1
    fi
fi

echo -n "checking for clang++... "
if command -v clang++ >/dev/null 2>&1; then
    echo "found it."
else
    echo "not found."
    # TODO: install clang++ using whatever package manager is endemic
fi

echo -n "checking for ninja... "
if command -v ninja >/dev/null 2>&1; then
    echo "  found it."
else
    echo "  not found."
    # TODO: install ninja using whatever package manager is endemic
fi

echo -n "checking for python3... "
if command -v python3 >/dev/null 2>&1; then
    echo "found it."
else
    echo "not found."
    # TODO: install python3 using whatever package manager is endemic
fi

# TODO: check for and install python3 packages (pip, pil, numpy)

# TODO: check for glfw
# TODO: check for vulkan
# TODO: check for shaderc
# TODO: check for doxygen

echo "done, your build system is ready to use."