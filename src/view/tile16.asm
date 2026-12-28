; The inner loops of the view. Each keeps IX and IY.

SECTION code_user

PUBLIC _tile16, _tile16_clear, _attributes_out
EXTERN _attributes

; void tile16(uint8_t *to, const uint8_t *from) __z88dk_callee
;
; 16 rows of 16 pixels to Layer 2. In C:
;
;   for (r = 16; r; --r, to += 256, from += 16)
;       memcpy(to, from, 16);
_tile16:
    pop hl
    pop de                      ; to
    ex (sp),hl                  ; from
    ld a,16
tile16_row:
    push de
    REPT 16
    ldi
    ENDR
    pop de
    inc d
    dec a
    jr nz,tile16_row
    ret

; void tile16_clear(uint8_t *to) __z88dk_fastcall
;
; 16 rows of 16 transparent pixels. In C:
;
;   for (r = 16; r; --r, to += 256)
;       memset(to, 0xE3, 16);
_tile16_clear:
    ld a,0xE3
    ld c,16
tile16_clear_row:
    ld e,l
    ld b,16
tile16_clear_pixel:
    ld (hl),a
    inc l
    djnz tile16_clear_pixel
    ld l,e
    inc h
    dec c
    jr nz,tile16_clear_row
    ret

; void attributes_out(void)
;
; All 640 bytes of attributes to the sprites. In C:
;
;   z80_outp(0x303B, 0);
;   for (n = 0; n != 640; ++n)
;       z80_outp(0x0057, attributes[n]);
_attributes_out:
    ld bc,0x303B
    xor a
    out (c),a
    ld hl,_attributes
    ld bc,0x0057
    ld b,128
    otir
    ld a,2
attributes_page:
    otir
    dec a
    jr nz,attributes_page
    ret

; void dots8(uint8_t *p, uint16_t seed) __z88dk_callee
;
; Takes some of the 16 pixels in 8 bytes away. In C:
;
;   for (n = 8; n; --n, ++p) {
;       seed = (uint8_t)(seed * 5 + 77);
;       keep = (seed & 0x80 ? 0xF0 : 0) | (seed & 0x40 ? 0x0F : 0);
;       *p = (*p & keep) | (0x33 & ~keep);
;   }
PUBLIC _dots8
_dots8:
    pop de
    pop hl                      ; p
    pop bc                      ; c = seed
    push de
    ld b,8
dots8_byte:
    ld a,c
    add a,a
    add a,a
    add a,c
    add a,77
    ld c,a
    ld d,0
    rla
    jr nc,dots8_low
    ld d,0xF0
dots8_low:
    rla
    jr nc,dots8_put
    ld a,d
    or 0x0F
    ld d,a
dots8_put:
    ld a,(hl)
    xor 0x33
    and d
    xor 0x33
    ld (hl),a
    inc hl
    djnz dots8_byte
    ret
