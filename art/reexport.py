from PIL import Image
import numpy as np

name = "font_IBM_VGA"
img = Image.open("font_IBM_VGA.png")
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

result += "};"

print(result)

f = open("generated/" + name + ".hpp", "w")
f.write(result)
f.close()