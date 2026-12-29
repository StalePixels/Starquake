; void cell_send(void): 8 x 8 pixels from cell_from to cell_to, on Layer 2.
; Each index goes through the table at 256 * cell_lut. 0xE3 leaves what is there.
; Keeps IX and IY.
;
; The same in C:
;   void cell_send(void)
;   {
;       const uint8_t *from = cell_from, *lut = (const uint8_t *)(cell_lut << 8);
;       uint8_t *to = cell_to, x, y;
;       for (y = 8; y; --y, to += 248)
;           for (x = 8; x; --x, ++from, ++to)
;               if (*from != 0xE3)
;                   *to = lut[*from];
;   }

SECTION code_user

PUBLIC _cell_send
EXTERN _cell_from, _cell_to, _cell_lut

_cell_send:
    ld hl,(_cell_to)
    ld de,(_cell_from)
    ld a,(_cell_lut)
    ld b,a
    ld a,8
cell_row:
    ex af,af'
    ld a,(de)
    inc de
    cp 0xE3
    jr z,cell_1
    ld c,a
    ld a,(bc)
    ld (hl),a
cell_1:
    inc l
    ld a,(de)
    inc de
    cp 0xE3
    jr z,cell_2
    ld c,a
    ld a,(bc)
    ld (hl),a
cell_2:
    inc l
    ld a,(de)
    inc de
    cp 0xE3
    jr z,cell_3
    ld c,a
    ld a,(bc)
    ld (hl),a
cell_3:
    inc l
    ld a,(de)
    inc de
    cp 0xE3
    jr z,cell_4
    ld c,a
    ld a,(bc)
    ld (hl),a
cell_4:
    inc l
    ld a,(de)
    inc de
    cp 0xE3
    jr z,cell_5
    ld c,a
    ld a,(bc)
    ld (hl),a
cell_5:
    inc l
    ld a,(de)
    inc de
    cp 0xE3
    jr z,cell_6
    ld c,a
    ld a,(bc)
    ld (hl),a
cell_6:
    inc l
    ld a,(de)
    inc de
    cp 0xE3
    jr z,cell_7
    ld c,a
    ld a,(bc)
    ld (hl),a
cell_7:
    inc l
    ld a,(de)
    inc de
    cp 0xE3
    jr z,cell_8
    ld c,a
    ld a,(bc)
    ld (hl),a
cell_8:
    ld a,l
    sub a,7
    ld l,a
    inc h
    ex af,af'
    dec a
    jp nz,cell_row
    ret
