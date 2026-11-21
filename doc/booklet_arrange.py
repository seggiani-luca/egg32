from pypdf import PdfReader, PdfWriter, Transformation
from pypdf._page import PageObject
from math import floor

# dimensions
mm = 72 / 25.4
A4_w = 210 * mm
A4_h = 297 * mm
page_w = 105 * mm
page_h = 105 * mm
cols = 2
rows = 2

# precompute transform scale
scale = min(
    A4_w / (cols * page_w),
    A4_h / (rows * page_h)
)

# file paths
in_file = "latex/main.pdf"
out_file = "booklet.pdf"

# read input file
reader = PdfReader(in_file)
writer = PdfWriter()

pages = len(reader.pages)

# adds page to A4 sheet
def add_page(row, col, page, sheet): 
    x = col * page_w * scale
    y = A4_h - (row + 1) * page_h * scale * 1.005

    sheet.merge_transformed_page(
        page,
        Transformation().scale(scale).translate(x, y)
    ) 

# rearrange and merge
beg = 0
end = pages - 1
side = "front"
for start in range(0, pages, cols * rows):
    # create A4 sheet
    sheet = PageObject.create_blank_page(
        width=A4_w,
        height=A4_h
    )

    if side == "front":
        add_page(0, 0, reader.pages[beg + 1], sheet)
        add_page(0, 1, reader.pages[end - 1], sheet)
        
        add_page(1, 0, reader.pages[beg + 3], sheet)
        add_page(1, 1, reader.pages[end - 3], sheet)
        
        side = "rear"
    else:
        add_page(0, 1, reader.pages[beg], sheet)
        add_page(0, 0, reader.pages[end], sheet)
        
        add_page(1, 1, reader.pages[beg + 2], sheet)
        add_page(1, 0, reader.pages[end - 2], sheet)
        
        beg += 4
        end -= 4

        side = "front"

    # add A4 sheet
    writer.add_page(sheet)


# write output file
with open(out_file, "wb") as f:
    writer.write(f)
