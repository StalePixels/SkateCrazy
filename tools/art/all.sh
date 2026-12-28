#!/bin/sh
# Paints every picture, and makes the palettes and the masks. PYTHON needs Pillow.
cd "$(dirname "$0")/../.." || exit 1
P=${PYTHON:-python3}
for g in "font icons" figures level1 level2 level3 level4 screens; do $P tools/art/paint.py $g || exit 1 & done; wait
$P tools/art/scenes.py && $P tools/masks.py palette world art/font/letters.png && $P tools/masks.py palette sprites art/figures/skate0.png || exit 1
$P tools/masks.py palette ending art/ending/screen.png && $P tools/masks.py palette loading art/loading/screen.png || exit 1
$P tools/masks.py make && $P tools/masks.py check
