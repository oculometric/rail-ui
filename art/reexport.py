from PIL import Image
import numpy as np

def exportImage(name):
    print("opening " + name + ".png")

    img = Image.open(name + ".png")
    a = np.array(img)

    print(img.format)
    print(img.size)
    print(img.mode)

    result = "static unsigned char " + name + "_data[" + str(int(img.size[0] * img.size[1] * 4)) + "] =\n{\n"

    current_chunk = ""

    for y in range(0, img.size[1]):
        for x in range(0, img.size[0]):
            result += str(int(a[y][x][0])) + ", ";
            result += str(int(a[y][x][1])) + ", ";
            result += str(int(a[y][x][2])) + ", ";
            result += str(int(a[y][x][3])) + ", ";
        result += "\n"

    result += "};\n"

    output = "generated/" + name + ".hpp";
    print("writing " + output)

    f = open(output, "w")
    f.write(result)
    f.close()

exportImage("font_IBM_VGA")
exportImage("slice_a")
exportImage("slice_b")
exportImage("slice_c")
exportImage("icon")
exportImage("adelphe_floreal_regular")
exportImage("adelphe_floreal_bold")
exportImage("roboto_mono_regular")
exportImage("roboto_mono_bold")
exportImage("line")