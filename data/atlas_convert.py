from PIL import Image 

# constants
ATLAS_PATH = "atlas.bmp"
HEADER_PATH = "atlas.h"

# load atlas
atlas = Image.open(ATLAS_PATH).convert("1")
w, h = atlas.size
pixels = atlas.load()
if h % 8 != 0:
    print("Atlas height isn't a multiple of 8")
    exit()

# initialize data
pages = h // 8
size = pages * w
data = bytearray(size)

def data_addr(c, p):
    return c + p * w

# store data
for c in range(0, w):
    for p in range(0, pages):
        for b in range(0, 8):
            if pixels[c, p * 8 + b]:
                data[data_addr(c, p)] |= 1 << b

# write to header
with open("atlas.h", "w") as f:
    f.write(f"#define ATLAS_WIDTH {w}\n")
    f.write(f"#define ATLAS_HEIGHT {h}\n")
    f.write(f"\n#include <stdint.h>\n")
    
    f.write("\nstatic const uint8_t atlas_data[] = {\n")

    for i in range(0, len(data), 16):
        f.write("\t")
        f.write(", ".join(f"0x{b:02X}" for b in data[i:i+16]))
        f.write(",\n")

    f.write("};\n")
