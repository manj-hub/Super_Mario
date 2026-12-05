
; Purpose : Video mode, palette, frame buffer, pixel, rect, sprite and text drawing  [Modules 2, 4, 5, 13]
; Note    : included by main.asm (single .COM segment, no separate linking)

; VIDEO, PALETTE, PIXEL, RECT, SPRITE & TEXT PRIMITIVES (Modules 2, 4, 5, 13)

; Name: SetVideoMode13h
; Purpose: Switches to VGA mode 13h (320x200, 256 colours) with INT 10h
; Inputs: None | Outputs: None | Registers Changed: None

SetVideoMode13h:
    push ax
    mov ax, 0013h
    int 10h
    pop ax
    ret


; Name: SetTextMode
; Purpose: Switches back to 80x25 text mode with INT 10h
; Inputs: None | Outputs: None | Registers Changed: None

SetTextMode:
    push ax
    mov ax, 0003h
    int 10h
    pop ax
    ret


; Name: InitPaletteAndFont
; Purpose: Programs C_TAN (index 42) in VGA DAC and fetches BIOS 8x8 font ptr
; Inputs: None | Outputs: font_seg, font_off | Registers Changed: None

InitPaletteAndFont:
    push ax
    push bx
    push cx
    push dx
    push bp
    push es

    ; Program palette index 42 (C_TAN) to warm tan (R=52, G=38, B=22 in 6-bit DAC)
    mov dx, 03C8h
    mov al, C_TAN
    out dx, al
    inc dx
    mov al, 52
    out dx, al
    mov al, 38
    out dx, al
    mov al, 22
    out dx, al

    ; Get ROM 8x8 font pointer via INT 10h AX=1130h BH=03h -> ES:BP
    mov ax, 1130h
    mov bh, 03h
    int 10h
    mov [font_seg], es
    mov [font_off], bp

    pop es
    pop bp
    pop dx
    pop cx
    pop bx
    pop ax
    ret


; Name: ClearBuffer
; Purpose: Clears top 192 lines with [bp+4] colour, bottom 8 lines with C_BLACK
; Inputs: [bp+4] = colour | Outputs: None | Registers Changed: None

ClearBuffer:
    push bp
    mov bp, sp
    push ax
    push cx
    push di
    push es

    mov es, [buf_seg]
    xor di, di
    mov al, [bp+4]
    mov ah, al
    mov cx, (320 * 192) / 2
    rep stosw

    ; Appendix A.1: Bottom 8 scanlines (y=192..199) strictly black
    xor ax, ax
    mov cx, (320 * 8) / 2
    rep stosw

    pop es
    pop di
    pop cx
    pop ax
    pop bp
    ret 2


; Name: FlipBuffer
; Purpose: Copies 64,000 bytes from off-screen buffer to VGA segment 0A000h
; Inputs: None | Outputs: None | Registers Changed: None

FlipBuffer:
    push ax
    push cx
    push si
    push di
    push ds
    push es

    mov ax, VIDEO_SEG
    mov es, ax
    xor di, di
    mov ds, [buf_seg]
    xor si, si
    mov cx, 32000
    rep movsw

    pop es
    pop ds
    pop di
    pop si
    pop cx
    pop ax
    ret


; Name: PutPixel
; Purpose: Plots a single clipped pixel to off-screen buffer (4-edge clipped)
; Inputs: [bp+8]=x, [bp+6]=y, [bp+4]=colour
; Outputs: None | Registers Changed: None

PutPixel:
    push bp
    mov bp, sp
    push ax
    push bx
    push di
    push es

    mov ax, [bp+8]          ; x (signed check for left/right clipping)
    cmp ax, 0
    jl near .done
    cmp ax, 320
    jge near .done

    mov bx, [bp+6]          ; y (signed check for top/bottom clipping)
    cmp bx, 0
    jl near .done
    cmp bx, 200
    jge near .done

    mov di, bx
    shl di, 6               ; y * 64
    shl bx, 8               ; y * 256
    add di, bx              ; di = y * 320
    add di, ax              ; di = y * 320 + x (strictly left-to-right, never 319-x)

    mov es, [buf_seg]
    mov al, [bp+4]
    mov [es:di], al

.done:
    pop es
    pop di
    pop bx
    pop ax
    pop bp
    ret 6


; Name: FillRect
; Purpose: Draws a solid rectangle clipped on all 4 edges (left/right/top/bottom)
; Inputs: [bp+12]=x, [bp+10]=y, [bp+8]=w, [bp+6]=h, [bp+4]=colour
; Outputs: None | Registers Changed: None

FillRect:
    push bp
    mov bp, sp
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push es

    cld                     ; Ensure direction flag is clear for forward REP STOSB
    mov es, [buf_seg]
    mov dx, [bp+10]         ; y
    mov bx, [bp+6]          ; h
.row_loop:
    cmp bx, 0
    jle near .done
    cmp dx, 0
    jl near .next_row
    cmp dx, 200
    jge near .done

    mov ax, [bp+12]         ; x start
    mov cx, [bp+8]          ; width
    cmp cx, 0
    jle near .next_row

    ; Left edge clipping (x < 0)
    cmp ax, 0
    jge near .chk_right
    add cx, ax              ; reduce width by negative overhang
    xor ax, ax              ; clamp x to 0
.chk_right:
    cmp ax, 320
    jge near .next_row
    ; Right edge clipping (x + w > 320)
    mov si, ax
    add si, cx
    cmp si, 320
    jle near .calc_ofs
    mov cx, 320
    sub cx, ax
.calc_ofs:
    cmp cx, 0
    jle near .next_row

    mov di, dx
    shl di, 6
    mov si, dx
    shl si, 8
    add di, si
    add di, ax              ; di = y * 320 + clipped_x

    mov al, [bp+4]
    rep stosb

.next_row:
    inc dx
    dec bx
    jmp .row_loop

.done:
    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    pop bp
    ret 10




; Name: DrawSprite
; Purpose: Renders an N x M bitmap with index 0 transparency, horizontal flip,
;          and 4-edge clipping (Section 6.2 Module 4)
; Inputs: [bp+10]=x, [bp+8]=y, [bp+6]=bitmap_addr, [bp+4]=flags
;         flags: bit 0 = flip horizontally (1=mirror), bits 8..15 = height (0=>16)
; Outputs: None | Registers Changed: None

DrawSprite:
    push bp
    mov bp, sp
    push ax
    push bx
    push cx
    push dx
    push si
    push di

    mov si, [bp+6]          ; bitmap address
    mov dx, [bp+8]          ; screen y
    mov ax, [bp+4]          ; flags
    mov ch, ah              ; height in CH
    cmp ch, 0
    jne near .got_h
    mov ch, 16
.got_h:

.row_loop:
    cmp ch, 0
    jle near .done

    xor cl, cl              ; col = 0..15
.col_loop:
    cmp cl, 16
    jge near .next_row

    ; Select source pixel (normal or mirrored)
    xor bx, bx
    mov bl, cl
    test word [bp+4], 1
    jz near .fetch_px
    mov bl, 15
    sub bl, cl
.fetch_px:
    mov al, [si + bx]
    cmp al, 0               ; Index 0 is transparent
    je near .next_col

    mov di, [bp+10]         ; base x
    xor ah, ah
    mov al, cl
    add di, ax              ; x + col
    cmp di, 0
    jl near .next_col
    cmp di, SCREEN_W
    jge near .next_col
    cmp dx, 0
    jl near .next_col
    cmp dx, PLAY_H
    jge near .next_col

    xor ah, ah
    mov al, [si + bx]
    push di                 ; x
    push dx                 ; y
    push ax                 ; colour
    call PutPixel

.next_col:
    inc cl
    jmp .col_loop

.next_row:
    add si, 16
    inc dx
    dec ch
    jmp .row_loop

.done:
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    pop bp
    ret 8


; Name: DrawChar
; Purpose: Renders an 8x8 BIOS ROM glyph left-to-right (MSB bit 7 = leftmost px)
; Inputs: [bp+10]=x, [bp+8]=y, [bp+6]=char, [bp+4]=colour
; Outputs: None | Registers Changed: None

DrawChar:
    push bp
    mov bp, sp
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push es

    mov es, [font_seg]
    movzx si, byte [bp+6]
    shl si, 3               ; char * 8 bytes per glyph
    add si, [font_off]

    mov dx, [bp+8]          ; screen y
    mov ch, 8               ; 8 rows
.row:
    mov al, [es:si]         ; fetch row bitmap
    mov di, [bp+10]         ; screen x (starts at left edge of glyph)
    mov cl, 8               ; 8 columns
.col:
    shl al, 1               ; shift MSB (bit 7 = leftmost pixel) into CF
    jnc near .skip_px
    push ax
    push di
    push dx
    movzx ax, byte [bp+4]
    push ax
    call PutPixel
    pop ax
.skip_px:
    inc di                  ; advance x left-to-right (+1)
    dec cl
    jnz near .col

    inc si
    inc dx
    dec ch
    jnz near .row

    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    pop bp
    ret 8


; Name: DrawString
; Purpose: Draws a null-terminated ASCII string onto the off-screen buffer
; Inputs: [bp+10]=x, [bp+8]=y, [bp+6]=str_addr, [bp+4]=colour
; Outputs: None | Registers Changed: None

DrawString:
    push bp
    mov bp, sp
    push ax
    push bx
    push si

    mov bx, [bp+10]         ; x
    mov si, [bp+6]          ; string ptr
.loop:
    movzx ax, byte [si]
    cmp al, 0
    je near .done

    push bx
    push word [bp+8]
    push ax
    push word [bp+4]
    call DrawChar

    add bx, 8
    inc si
    jmp .loop

.done:
    pop si
    pop bx
    pop ax
    pop bp
    ret 8


; Name: DrawNumber
; Purpose: Converts a 32-bit unsigned integer into decimal digits using repeated
;          division by 10, pushing remainders onto the stack and popping in
;          reverse order (Module 13)
; Inputs: [bp+14]=x, [bp+12]=y, [bp+10]=val_hi, [bp+8]=val_lo,
;         [bp+6]=digits, [bp+4]=colour
; Outputs: None | Registers Changed: None

DrawNumber:
    push bp
    mov bp, sp
    push ax
    push bx
    push cx
    push dx
    push si
    push di

    mov dx, [bp+10]         ; high word
    mov ax, [bp+8]          ; low word
    mov cx, [bp+6]          ; total digits to push
    cmp cx, 0
    jle near .done

    mov di, cx              ; save count
    mov bx, 10
.div_loop:
    ; 32-bit safe division by 10 (avoids 16-bit quotient overflow when > 65535)
    push ax
    mov ax, dx
    xor dx, dx
    div bx                  ; AX = high_quot, DX = rem_high
    mov si, ax              ; save high_quot in SI
    pop ax                  ; restore low word
    div bx                  ; DX:AX / 10 -> AX = low_quot, DX = remainder (0..9)
    add dl, '0'
    push dx                 ; push ASCII digit onto stack
    mov dx, si              ; restore high_quot into DX
    dec cx
    jnz near .div_loop

    mov cx, di              ; pop in reverse order and draw left-to-right
    mov bx, [bp+14]         ; current x
.pop_loop:
    pop ax                  ; AL = ASCII digit
    push bx
    push word [bp+12]
    push ax
    push word [bp+4]
    call DrawChar
    add bx, 8
    dec cx
    jnz near .pop_loop

.done:
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    pop bp
    ret 12
