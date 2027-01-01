import sys

infile = open(sys.argv[1], "r")
text = ""
text = infile.readline()
text += "\n// build configuration defines added by insert_defines.py at export time\n"

for arg in sys.argv[2:]:
    first_half = arg.split('=')[0]
    second_half = arg.split('=')[1]
    if (second_half.upper() == "ON" or second_half.upper() == "TRUE" or second_half == "1" or second_half.upper() == "YES"):
        second_half = "1"
    else:
        second_half = "0"

    text += "#define " + first_half + " " + second_half + "\n"

while True:
    line = infile.readline()
    if not line:
        break
    text += line

infile.close()
outfile = open(sys.argv[1], "w")
outfile.write(text)
outfile.close()
