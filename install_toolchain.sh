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
osInfo[/etc/debian_version]=apt-get

package_man=""
for f in ${!osInfo[@]}
do
    if [[ -f $f ]]; then
        package_man=${osInfo[$f]}
        break
    fi
done
if [ $package_man == "" ]; then
    echo "nothing!"
    echo "sorry, i couldn't find a package manager i know how to work with. :("
    echo "you will need to install the required packages manually."
    exit 1
fi
echo "chose $package_man."

required_packages=""

echo -n "checking for CMake... "
if command -v cmake >/dev/null 2>&1; then
    echo "  found it."
else
    echo "  not found."
    echo "-> you must install CMake in order to build this project, do you want me to do that for you? [Y/N]"
    read resp
    if [ $resp == "Y" ] || [ $resp == "y" ]; then
        required_packages="$required_packages ""cmake"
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
    echo "-> you must install clang++ in order to build this project, do you want me to do that for you? [Y/N]"
    read resp
    if [ $resp == "Y" ] || [ $resp == "y" ]; then
        required_packages="$required_packages ""clang++-21"
    else
        echo "okay, stopping."
        exit 1
    fi
fi

echo -n "checking for Ninja... "
if command -v ninja >/dev/null 2>&1; then
    echo "  found it."
else
    echo "  not found."
    echo "-> you must install Ninja in order to build this project, do you want me to do that for you? [Y/N]"
    read resp
    if [ $resp == "Y" ] || [ $resp == "y" ]; then
        required_packages="$required_packages ""ninja-build"
    else
        echo "okay, stopping."
        exit 1
    fi
fi

echo -n "checking for python3... "
if command -v python3 >/dev/null 2>&1; then
    echo "found it."
else
    echo "not found."
    # TODO: install python3 using whatever package manager is endemic
fi

# TODO: check for and install python3 packages (pip, pil, numpy)

if [ $required_packages == "" ]; then
    echo "looks like you have all the required dependencies."
else
    echo "-> okay, these packages need to be installed: ${required_packages}"
    sudo ${package_man} install ${required_packages}
fi

# TODO: check for glfw
# TODO: check for vulkan
# TODO: check for shaderc
# TODO: check for doxygen

echo "done, your build system is ready to use."