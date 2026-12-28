; sp.py asset: data/scenes.bin
; symbol: scenes_bin
; Written by sp.py asset add. Remove it with: sp.py asset remove scenes_bin scenes
; scenes_bin is the first byte of data/scenes.bin; scenes_bin_size is its length in bytes.

SECTION BANK_19

PUBLIC _scenes_bin
PUBLIC _scenes_bin_size

_scenes_bin:
    BINARY "../../data/scenes.bin"
_scenes_bin_end:

_scenes_bin_size:
    defw _scenes_bin_end - _scenes_bin
