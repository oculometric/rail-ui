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

    result = "extern constexpr size_t " + data_name + "_size = " + str(int(img.size[0] * img.size[1])) + ";\n"
    result += "extern constexpr uint32_t " + data_name + "_data[" + data_name + "_size] =\n{\n"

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

    result = "extern constexpr size_t " + data_name + "_bitstream_length = " + str(bitstream_length) + ";\n"
    result += "extern constexpr size_t " + data_name + "_unpacked_size = " + str(unpacked_size) + ";\n"
    result += "extern constexpr uint32_t " + data_name + "_bitstream[" + data_name + "_bitstream_length] =\n{\n"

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

    result = "extern constexpr size_t " + data_name + "_grey_length = " + str(grey_length) + ";\n"
    result += "extern constexpr size_t " + data_name + "_alpha_length = " + str(alpha_length) + ";\n"
    result += "extern constexpr size_t " + data_name + "_unpacked_size = " + str(unpacked_size) + ";\n"
    result += "extern constexpr uint32_t " + data_name + "_bitstream[" + data_name + "_grey_length + " + data_name + "_alpha_length] =\n{\n"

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

final = "#include <stddef.h>\n#include <stdint.h>\n\n#if !_WIN32\n#pragma clang diagnostic push\n#pragma clang diagnostic ignored \"-Wmissing-variable-declarations\"\n#endif\n\n"

final += compressImageAlphaBitstream("atlas95_font.png", "atlas95_font")
final += "\n"
final += compressImageGreyscaleAlphaRLE("atlas95_slices.png", "atlas95_slices")
final += "\n"
final += exportImage("blend.png", "blend")
final += "\n#if !_WIN32\n#pragma clang diagnostic pop\n#endif\n"

f = open("../src/graphics/atlas95.generated.cpp", "w")
f.write(final)
f.close()