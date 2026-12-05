#!/usr/bin/env python3
"""intro.py OUT - the picture the public program opens with: AthbiStudio's logo as it is, and its address in big pixels.

It stands on the logo's own grey (src/game.c fills the window with it and fades it in and out)."""
import os, sys
from PIL import Image
LOGO = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "src", "athbistudio.png")
TEXT, DOT, GAP = "athbistudio.pages.dev", 4, 40
LETTERS = {  # 5 x 9, the last two rows below the line
    "a": "..... ..... .###. ....# .#### #...# .#### ..... .....", "b": "#.... #.... ####. #...# #...# #...# ####. ..... .....", "d": "....# ....# .#### #...# #...# #...# .#### ..... .....",
    "e": "..... ..... .###. #...# ##### #.... .###. ..... .....", "g": "..... ..... .#### #...# #...# #...# .#### ....# .###.", "h": "#.... #.... ####. #...# #...# #...# #...# ..... .....",
    "i": "..#.. ..... .##.. ..#.. ..#.. ..#.. .###. ..... .....", "o": "..... ..... .###. #...# #...# #...# .###. ..... .....", "p": "..... ..... ####. #...# #...# #...# ####. #.... #....",
    "s": "..... ..... .#### #.... .###. ....# ####. ..... .....", "t": ".#... .#... ####. .#... .#... .#..# ..##. ..... .....", "u": "..... ..... #...# #...# #...# #...# .#### ..... .....",
    "v": "..... ..... #...# #...# #...# .#.#. ..#.. ..... .....", ".": "..... ..... ..... ..... ..... .##.. .##.. ..... ....."}


def make(out):
    logo = Image.open(LOGO).convert("RGB")
    wide = (6 * len(TEXT) - 1) * DOT
    im = Image.new("RGB", (max(wide, logo.width), logo.height + GAP + 9 * DOT), logo.getpixel((0, 0)))
    im.paste(logo, ((im.width - logo.width) // 2, 0))
    for i, c in enumerate(TEXT):
        for y, row in enumerate(LETTERS[c].split()):
            for x, on in enumerate(row):
                if on == "#":
                    at = ((im.width - wide) // 2 + (6 * i + x) * DOT, logo.height + GAP + y * DOT)
                    im.paste((255, 255, 255), at + (at[0] + DOT, at[1] + DOT))
    im.save(out)


if __name__ == "__main__": make(sys.argv[1])
