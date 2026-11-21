from PIL import Image 

# constants
ATLAS_PATH = "atlas.bmp"

# load atlas
atlas = Image.open(ATLAS_PATH).convert("RGBA")
w, h = atlas.size
if h % 8 != 0:
    print("Atlas height isn't a multiple of 8")
    exit()

s_w = 128
s_h = 64

# create mockup
img = Image.new("RGB", (s_w, s_h), "#000000")

def display_text(x, y, text):
    GLYPH_WIDTH = 8
    GLYPH_HEIGHT = 16
    CHARS_PER_ROW = 32

    for i, char in enumerate(text[:16]):
        c = ord(char)

        if c < 32 or c > 128:
            continue
        c -= 32

        sx = (c % CHARS_PER_ROW) * GLYPH_WIDTH
        sy = (c // CHARS_PER_ROW) * GLYPH_HEIGHT

        glyph = atlas.crop((
            sx, sy,
            sx + GLYPH_WIDTH,
            sy + GLYPH_HEIGHT
        ))

        img.paste(glyph, (x + i * GLYPH_WIDTH, y), glyph)


for i in range(0, 4):
    text = input()
    display_text(0, 16 * i, text)

img.convert("RGB").save("screen.png")
