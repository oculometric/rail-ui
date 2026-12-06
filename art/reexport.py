from PIL import Image
import numpy as np
import math

def exportImage(name, data_name):
    print("opening " + name)
    img = Image.open(name)
    a = np.array(img)
    print(img.format)
    print(img.size)
    print(img.mode)

    result = "const size_t rgk::" + data_name + "_size = " + str(int(img.size[0] * img.size[1])) + ";\n"
    result += "const uint32_t rgk::" + data_name + "_data[" + str(img.size[0] * img.size[1]) + "] =\n{\n"

    for y in range(0, img.size[1]):
        for x in range(0, img.size[0]):
            v1 = int(a[y][x][0])
            v2 = int(a[y][x][1])
            v3 = int(a[y][x][2])
            v4 = int(a[y][x][3])

            result += hex(v1 + (v2 * 256) + (v3 * 256 * 256) + (v4 * 256 * 256 * 256)) + ","
        result += "\n"

    result += "};\n"

    return result

def compressImageAlphaBitstream(name, data_name):
    print("opening " + name)
    img = Image.open(name)
    a = np.array(img)
    print(img.format)
    print(img.size)
    print(img.mode)

    unpacked_size = int(img.size[0] * img.size[1] * 4)
    bitstream_length = int(math.ceil((unpacked_size / 4.0) / 32.0))

    result = "const size_t rgk::" + data_name + "_bitstream_length = " + str(bitstream_length) + ";\n"
    result += "const size_t rgk::" + data_name + "_unpacked_size = " + str(unpacked_size) + ";\n"
    result += "const uint32_t rgk::" + data_name + "_bitstream[" + str(bitstream_length) + "] =\n{\n"

    temp = 0
    temp_counter = 0
    for y in range(0, img.size[1]):
        for x in range(0, img.size[0]):
            alpha = int(a[y][x][3])
            if (alpha > 128):
                temp = temp | (1 << temp_counter)
            temp_counter += 1
            if (temp_counter == 32):
                result += hex(temp) + ","
                temp = 0
                temp_counter = 0
        result += "\n"
    if (temp_counter > 0):
        result += hex(temp) + ","

    result += "};\n"

    return result

def compressImageGreyscaleAlphaRLE(name, data_name):
    print("opening " + name)
    img = Image.open(name)
    a = np.array(img)
    print(img.format)
    print(img.size)
    print(img.mode)

    unpacked_size = int(img.size[0] * img.size[1] * 4)

    grey_arr = []
    alpha_arr = []

    current_value = a[0][0][0]
    current_alpha = a[0][0][3]
    current_counter = 0
    current_alpha_counter = 0
    for y in range(0, img.size[1]):
        for x in range(0, img.size[0]):
            if (a[y][x][0] != current_value or current_counter == 255):
                grey_arr.append([current_value, current_counter])
                current_value = a[y][x][0]
                current_counter = 1
            else:
                current_counter += 1

            if (a[y][x][3] != current_alpha or current_alpha_counter == 255):
                alpha_arr.append([current_alpha, current_alpha_counter])
                current_alpha = a[y][x][3]
                current_alpha_counter = 1
            else:
                current_alpha_counter += 1

    grey_arr.append([current_value, current_counter])
    alpha_arr.append([current_alpha, current_alpha_counter])
    
    grey_length = int(math.ceil(len(grey_arr) / 2.0))
    alpha_length = int(math.ceil(len(alpha_arr) / 2.0))

    result = "const size_t rgk::" + data_name + "_grey_length = " + str(grey_length) + ";\n"
    result += "const size_t rgk::" + data_name + "_alpha_length = " + str(alpha_length) + ";\n"
    result += "const size_t rgk::" + data_name + "_unpacked_size = " + str(unpacked_size) + ";\n"
    result += "const uint32_t rgk::" + data_name + "_bitstream[" + str(grey_length + alpha_length) + "] =\n{\n"

    temp = 0
    temp_counter = 0
    for p in grey_arr:
        v = int(p[0]) | int(p[1] << 8)
        temp = temp | (v << (temp_counter * 16))
        temp_counter += 1
        if (temp_counter == 2):
            result += hex(temp) + ","
            temp = 0
            temp_counter = 0
    if (temp_counter > 0):
        result += hex(temp) + ","

    result += "\n"

    temp = 0
    temp_counter = 0
    for p in alpha_arr:
        v = int(p[0]) | int(p[1] << 8)
        temp = temp | (v << (temp_counter * 16))
        temp_counter += 1
        if (temp_counter == 2):
            result += hex(temp) + ","
            temp = 0
            temp_counter = 0
    if (temp_counter > 0):
        result += hex(temp) + ","

    result += "};\n"

    return result

# written while very intoxigated
def writeRawByteData(name, data_name):
    file_temp = open(name, "rb")
    file_numbers = []

    byte = file_temp.read(1)
    offset = 0
    running_number = 0
    while byte != b"":
        running_number = running_number | (list(byte)[0] << (offset * 8))
        offset += 1
        if (offset == 4):
            file_numbers.append(running_number)
            running_number = 0
            offset = 0
        byte = file_temp.read(1)
    if (running_number != 0):
        file_numbers.append(running_number)

    result = "const size_t rgk::" + data_name + "_length = " + str(len(file_numbers)) + ";\n"
    result += "const uint32_t rgk::" + data_name + "[" + str(len(file_numbers)) + "] =\n{\n"
    
    for p in file_numbers:
        result += hex(p) + ","
    result += "\n};\n"

    return result

final = "#include \"embedded_data.hpp\"\n\n#include <stddef.h>\n#include <stdint.h>\n\nusing namespace rgk;\n\n"

final += compressImageAlphaBitstream("atlas95_font.png", "atlas95_font")
final += "\n"
final += compressImageGreyscaleAlphaRLE("atlas95_slices.png", "atlas95_slices")
final += "\n"
final += exportImage("blend.png", "blend")

f = open("../src/graphics/atlas95.generated.cpp", "w")
f.write(final)
f.close()

final = "#include \"embedded_data.hpp\"\n\n#include <stddef.h>\n#include <stdint.h>\n\nusing namespace rgk;\n\n#if RGK_VULKAN_BACKEND\n\n"
final += writeRawByteData("shader.vert", "vertex_shader_blob")
final += "\n"
final += writeRawByteData("shader.frag", "fragment_shader_blob")
final += "\n#endif\n"

f = open("../src/graphics/shader.generated.cpp", "w")
f.write(final)
f.close()
