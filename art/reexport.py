from PIL import Image
import numpy as np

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

    #output = name;
    #print("writing " + output)

    #f = open(output, "w")
    #f.write(result)
    #f.close()

final = "#include <stddef.h>\n#include <stdint.h>\n\n"

final += exportImage("atlas95_font.png", "atlas95_font")
final += "\n"
final += exportImage("atlas95_slices.png", "atlas95_slices")

f = open("../src/atlas95.generated.cpp", "w")
f.write(final)
f.close()