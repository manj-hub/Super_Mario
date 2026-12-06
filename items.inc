
; Purpose : Block hits, coins, score and mushroom power-up  [Modules 12, 13]
;           plus score pop-ups [bonus]
; Note    : included by main.asm (single .COM segment, no separate linking)

; BLOCKS, ITEMS & SCORING (Modules 12 & 13)

; Name: HitBlockFromBelow
; Purpose: Processes ? blocks and brick breaking when Mario hits from below
; Inputs: [bp+6]=tile_code, [bp+4]=map_index
; Outputs: None | Registers Changed: None

HitBlockFromBelow:
    push bp
    mov bp, sp
    push eax
    push bx
    push edx
    push si

    mov al, [bp+6]
    mov si, [bp+4]

    cmp al, T_Q_COIN
    jne near .chk_qmush
    mov byte [working_map + si], T_EMPTY
    call AddCoin
    push 200
    call AddScore
    push 200
    call PopupMario
    jmp .done

.chk_qmush:
    cmp al, T_Q_MUSH
    jne near .chk_brick
    mov byte [working_map + si], T_EMPTY
    mov ax, si
    xor dx, dx
    mov bx, MAP_COLS
    div bx                  ; AX = row, DX = column
    movzx edx, dx
    shl edx, 12             ; column * 16 px in 24.8 fixed point
    mov [mush_x], edx
    dec ax
    mov bx, FLOAT_DY
    cmp ax, 5
    jge near .spawn_dy
    mov bx, FLOAT_DY_UP
.spawn_dy:
    shl ax, 4               ; (row - 1) * 16 px
    sub ax, bx              ; block is raised by its level's DY
    movzx eax, ax
    shl eax, 8              ; 24.8 fixed point
    mov [mush_y], eax
    mov word [mush_vx], MUSH_SPD
    mov byte [mush_type], 0         ; small Mario: mushroom
    cmp byte [mario_hp], 2
    jb near .spawn_go
    mov byte [mush_type], 1         ; Super / Fire Mario: fire flower (stays on the block)
    mov word [mush_vx], 0
.spawn_go:
    mov byte [mush_active], 1
    jmp .done

.chk_brick:
    cmp al, T_BRICK
    jne near .done
    cmp byte [mario_hp], 2          ; only Super / Fire Mario break a brick (Sec 5.9)
    jb near .done                  ; small Mario: nothing happens, no points
    mov byte [working_map + si], T_SKY
    push 50
    call AddScore
    push 50
    call PopupMario
    call SfxBreak

.done:
    pop si
    pop edx
    pop bx
    pop eax
    pop bp
    ret 4


; Name: CollectMapCoin
; Purpose: Removes coin tile from working_map and increments coins & score
; Inputs: [bp+4]=map_index | Outputs: None | Registers Changed: None

CollectMapCoin:
    push bp
    mov bp, sp
    push si
    mov si, [bp+4]
    mov byte [working_map + si], T_SKY
    call AddCoin
    push 200
    call AddScore
    pop si
    pop bp
    ret 2


; Name: CollectCoinsOverlap
; Purpose: Collects every map coin whose 16x16 cell truly overlaps Mario's
;          rectangle (16 wide, 16 or 32 tall) - works even when standing still
; Inputs: None | Outputs: None | Registers Changed: None

CollectCoinsOverlap:
    push bp
    mov bp, sp
    sub sp, 10              ; [bp-2]=row [bp-4]=last row [bp-8]=last col [bp-10]=first col
    push ax
    push bx
    push cx
    push dx

    mov dx, 16              ; Mario height
    cmp byte [mario_hp], 2
    jb near .have_h
    mov dx, 32
.have_h:
    mov ax, [mario_y + 1]
    mov bx, ax
    add bx, dx
    dec bx
    sar bx, 4               ; last row touched
    sar ax, 4               ; first row touched
    cmp ax, 0
    jge near .r0
    xor ax, ax
.r0:
    cmp bx, MAP_ROWS - 1
    jle near .r1
    mov bx, MAP_ROWS - 1
.r1:
    mov [bp-2], ax
    mov [bp-4], bx

    mov ax, [mario_x + 1]
    mov bx, ax
    add bx, 15
    sar bx, 4               ; last column touched
    sar ax, 4               ; first column touched
    cmp ax, 0
    jge near .c0
    xor ax, ax
.c0:
    cmp bx, MAP_COLS - 1
    jle near .c1
    mov bx, MAP_COLS - 1
.c1:
    mov [bp-10], ax
    mov [bp-8], bx

.row_loop:
    mov ax, [bp-2]
    cmp ax, [bp-4]
    jg near .done
    mov cx, [bp-10]
.col_loop:
    cmp cx, [bp-8]
    jg near .next_row
    mov bx, [bp-2]
    imul bx, MAP_COLS
    add bx, cx              ; map index
    cmp byte [working_map + bx], T_COIN
    jne near .next_col

    push word [mario_x + 1] ; Mario rectangle
    push word [mario_y + 1]
    push 16
    push dx
    mov ax, cx              ; coin cell rectangle
    shl ax, 4
    push ax
    mov ax, [bp-2]
    shl ax, 4
    push ax
    push 16
    push 16
    call CheckRectOverlap
    cmp al, 1
    jne near .next_col

    push cx
    push dx
    push bx
    call CollectMapCoin
    pop dx
    pop cx
.next_col:
    inc cx
    jmp .col_loop
.next_row:
    inc word [bp-2]
    jmp .row_loop

.done:
    pop dx
    pop cx
    pop bx
    pop ax
    mov sp, bp
    pop bp
    ret


; Name: AddCoin
; Purpose: Increments coin count; grants 1-UP at 100 coins
; Inputs: None | Outputs: None | Registers Changed: None

AddCoin:
    call SfxCoin
    inc byte [coins]
    cmp byte [coins], 100
    jl near .ret
    mov byte [coins], 0
    cmp byte [lives], 99
    jge near .ret
    inc byte [lives]
.ret:
    ret


; Name: AddScore
; Purpose: Adds 16-bit points to 32-bit score, clamped at 999,999
; Inputs: [bp+4]=points | Outputs: None | Registers Changed: None

AddScore:
    push bp
    mov bp, sp
    push ax

    mov ax, [bp+4]
    add [score_lo], ax
    adc word [score_hi], 0
    cmp word [score_hi], 000Fh
    jb near .done
    ja near .clamp
    cmp word [score_lo], 423Fh
    jbe near .done
.clamp:
    mov word [score_hi], 000Fh
    mov word [score_lo], 423Fh
.done:
    pop ax
    pop bp
    ret 2

