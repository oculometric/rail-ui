from PIL import Image
import numpy as np
import math
import sys

def exportImage(name, data_name):
    print("    adding " + name)
    img = Image.open(name)
    a = np.array(img)

    result = "const size_t rail::" + data_name + "_size = " + str(int(img.size[0] * img.size[1])) + ";\n"
    result += "const uint32_t rail::" + data_name + "_data[" + str(img.size[0] * img.size[1]) + "] =\n{\n"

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
    print("    adding " + name)
    img = Image.open(name)
    a = np.array(img)

    unpacked_size = int(img.size[0] * img.size[1] * 4)
    bitstream_length = int(math.ceil((unpacked_size / 4.0) / 32.0))

    result = "const size_t rail::" + data_name + "_bitstream_length = " + str(bitstream_length) + ";\n"
    result += "const size_t rail::" + data_name + "_unpacked_size = " + str(unpacked_size) + ";\n"
    result += "const uint32_t rail::" + data_name + "_bitstream[" + str(bitstream_length) + "] =\n{\n"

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
    print("    adding " + name)
    img = Image.open(name)
    a = np.array(img)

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

    result = "const size_t rail::" + data_name + "_grey_length = " + str(grey_length) + ";\n"
    result += "const size_t rail::" + data_name + "_alpha_length = " + str(alpha_length) + ";\n"
    result += "const size_t rail::" + data_name + "_unpacked_size = " + str(unpacked_size) + ";\n"
    result += "const uint32_t rail::" + data_name + "_bitstream[" + str(grey_length + alpha_length) + "] =\n{\n"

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
    print("    adding " + name)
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

    result = "const size_t rail::" + data_name + "_length = " + str(len(file_numbers)) + ";\n"
    result += "const uint32_t rail::" + data_name + "[" + str(len(file_numbers)) + "] =\n{\n"
    
    for p in file_numbers:
        result += hex(p) + ","
    result += "\n};\n"

    return result

# 0 - doing nothing (nothing open)
# 1 - waiting for output file name
# 2 - file is open and ready for input
# 3 - waiting for input file name
# 4 - waiting for data name
current_state = 0
next_import_name = ""
current_file = 0
next_import_type = ""
working_text = ""
vulkan_only = False
for arg in sys.argv[1:]:
    if (arg == "-f"):
        # terminate current file, start new file
        if (current_state == 2):
            if (vulkan_only):
                working_text += "#endif\n"
            current_file.write(working_text)
            current_file.close()
            working_text = ""
            vulkan_only = False
        elif (current_state == 0):
            vulkan_only = False
            current_state = 1
        else:
            print("invalid arguments!")
            exit(-1)
    elif (arg == "-fv"):
            # terminate current file, start new file
            if (current_state == 2):
                if (vulkan_only):
                    working_text += "#endif\n"
                current_file.write(working_text)
                current_file.close()
                working_text = ""
                vulkan_only = True
            elif (current_state == 0):
                vulkan_only = True
                current_state = 1
            else:
                print("invalid arguments!")
                exit(-1)
    elif (arg == "-r"):
        # set next-import to be raw
        if (current_state == 2):
            current_state = 3
            next_import_type = "r"
        else:
            print("invalid arguments!")
            exit(-1)
    elif (arg == "-a"):
        # set next-import to be alpha bitstream
        if (current_state == 2):
            current_state = 3
            next_import_type = "a"
        else:
            print("invalid arguments!")
            exit(-1)
    elif (arg == "-g"):
        # set next-import to be greyscale alpha rle
        if (current_state == 2):
            current_state = 3
            next_import_type = "g"
        else:
            print("invalid arguments!")
            exit(-1)
    elif (arg == "-i"):
        # set next-import to be image
        if (current_state == 2):
            current_state = 3
            next_import_type = "i"
        else:
            print("invalid arguments!")
            exit(-1)
    else:
        # depending on state, this is either the output file name, input file name, or the data name
        if (current_state == 1):
            current_file = open(arg, "w")
            working_text = "#include \"embedded_data.hpp\"\n\n#include <stddef.h>\n#include <stdint.h>\n\nusing namespace rail;\n\n"
            if (vulkan_only):
                working_text += "#if RAIL_VULKAN_BACKEND && RAIL_ENABLE_GRAPHICS\n\n"
            current_state = 2
        elif (current_state == 3):
            next_import_name = arg
            current_state = 4
        elif (current_state == 4):
            if (next_import_type == "r"):
                working_text += writeRawByteData(next_import_name, arg)
                working_text += "\n"
            elif (next_import_type == "a"):
                working_text += compressImageAlphaBitstream(next_import_name, arg)
                working_text += "\n"
            elif (next_import_type == "g"):
                working_text += compressImageGreyscaleAlphaRLE(next_import_name, arg)
                working_text += "\n"
            elif (next_import_type == "i"):
                working_text += exportImage(next_import_name, arg)
                working_text += "\n"
            current_state = 2
        else:
            print("invalid arguments!")
            exit(-1)

if (current_state == 2):
    if (vulkan_only):
        working_text += "#endif\n"
    current_file.write(working_text)
    current_file.close()
else:
    print("invalid arguments!")
    exit(-1)
