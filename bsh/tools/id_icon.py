# draws the ID taskbar icon (res/textures/hud/taskbar/taskbar_id.bmp): python3 bsh/tools/id_icon.py <out.bmp>, a 32x32 pixel map as a 24 bit bmp, black is see through
import sys, struct
P = {
    '.': (0, 0, 0),         # see through
    'c': (0, 255, 255),     # cyan outline, as the other icons
    'd': (74, 52, 34),      # card border, dark brown
    'p': (222, 196, 150),   # parchment
    'q': (190, 160, 112),   # parchment shade
    'f': (52, 40, 78),      # portrait frame, deep purple
    'b': (88, 140, 190),    # portrait background
    's': (236, 188, 140),   # skin
    'h': (96, 56, 30),      # hair
    'e': (30, 24, 36),      # eyes
    't': (40, 150, 120),    # tunic, teal
    'l': (120, 96, 70),     # text lines
    'r': (190, 40, 50),     # wax seal
    'R': (240, 90, 80),     # seal shine
}
# the card's inside, 23 wide (columns 4 to 26), its shade column and border added round it
inside = [
"ppppppppppppppppppppppp",
"pffffffffpppppppppppppp",
"pfbbhhhbfpppppppppppppp",
"pfbhhhhhfpplllllllllppp",
"pfbhssshfpppppppppppppp",
"pfbsesesfpplllllllppppp",
"pfbssssbfpppppppppppppp",
"pfbbsssbfpplllllllllllp",
"pfbtttttfpppppppppppppp",
"pftttttttpplllllppppppp",
"pffffffffppppppppppprrp",
"pppppppppppppppppppRRrr",
"pplllllllllppppppprRrrr",
"pppppppppppppppppprrrrr",
]
M = ["." * 32] * 5
M.append("..." + "c" * 26 + "...")
M.append("..c" + "d" * 26 + "c..")
for row in inside:
    assert len(row) == 23, row
    M.append("..cd" + row + "qdc..")
M.append("..cd" + "q" * 19 + "rrrq" + "qdc..")
M.append("..c" + "d" * 26 + "c..")
M.append("..." + "c" * 26 + "...")
while len(M) < 32:
    M.append("." * 32)
for i, r in enumerate(M):
    assert len(r) == 32, (i, len(r))
rows = M
assert len(rows) == 32
w = h = 32
pixels = b''
for y in range(h - 1, -1, -1):          # bmp rows bottom up
    for x in range(w):
        r, g, b = P[rows[y][x]]
        pixels += bytes((b, g, r))
size = 54 + len(pixels)
header = b'BM' + struct.pack('<IHHI', size, 0, 0, 54)
info = struct.pack('<IiiHHIIiiII', 40, w, h, 1, 24, 0, len(pixels), 2834, 2834, 0, 0)
open(sys.argv[1], 'wb').write(header + info + pixels)
