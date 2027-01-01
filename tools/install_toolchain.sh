# this script will install the tools required to build this project automatically
# we need:
# - clang
# - ninja
# - cmake
# - python3 (and pip, pillow, numpy)
# - glfw
# - Vulkan, shaderc (glslc)
# - doxygen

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
    echo "sorry, i couldn't find a package manager i know how to work with. :("
    echo "you will need to install the required packages manually."
    exit 1
fi
echo "seleced $package_man as package manager."

required_packages="cmake clang++-21 ninja-build python3 pip"

if [ $package_man == "apt-get" ]; then
    required_packages="$required_packages ""libglfw3 libglfw3-dev"
else
    required_packages="$required_packages ""glfw glfw-devel"
fi

echo "-> do you want to build the project with Vulkan? requires glslc and Vulkan [Y/N]"
read resp
if [ $resp == "Y" ] || [ $resp == "y" ]; then
    required_packages="$required_packages ""glslc"
    if [ $package_man == "apt-get" ]; then
        required_packages="$required_packages ""libvulkan1"
    else
        required_packages="$required_packages ""vulkan-headers vulkan-tools vulkan-loader vulkan-validation-layers"
    fi
else
    echo "okay, skipping."
fi

echo "-> do you want to build the documentation? requires doxygen [Y/N]"
read resp
if [ $resp == "Y" ] || [ $resp == "y" ]; then
    required_packages="$required_packages ""doxygen"
else
    echo "okay, skipping."
fi

echo "okay, i am going to install these packages: ${required_packages}"
echo "-> ready to proceed? [Y/N]"
read resp
if [ $resp == "Y" ] || [ $resp == "y" ]; then
    sudo ${package_man} install ${required_packages}
else
    echo "okay, stopping."
fi

echo "okay, i am going to install these python modules: pil, numpy"
echo "-> ready to proceed? [Y/N]"
read resp
if [ $resp == "Y" ] || [ $resp == "y" ]; then
    python3 -m pip install --upgrade Pillow
    python3 -m pip install --upgrade numpy
else
    echo "okay, stopping."
fi

echo "done, your build system is ready to use."