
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



; Name: UpdateMushroom
; Purpose: Frame step 4 (items): moves the mushroom (8.8 speed, 24.8 position),
;          bounces it off walls, applies gravity and snaps it to the floor
; Inputs: None | Outputs: None | Registers Changed: None

UpdateMushroom:
    push eax
    push bx
    push cx
    push dx

    cmp byte [mush_active], 1
    jne near .ret
    cmp byte [mush_type], 1         ; the fire flower does not move
    je near .ret

    ; Horizontal move
    movsx eax, word [mush_vx]
    add [mush_x], eax

    ; Despawn if >32px left of camera
    mov ax, [mush_x + 1]
    mov bx, [camera_x]
    sub bx, 32
    cmp ax, bx
    jge near .chk_wall
    mov byte [mush_active], 0
    jmp .ret

.chk_wall:
    ; Check leading wall edge at mid-height (y+8)
    mov ax, [mush_x + 1]
    cmp word [mush_vx], 0
    jle near .wall_l
    add ax, 15
    jmp .test_wall
.wall_l:
    inc ax
.test_wall:
    mov bx, [mush_y + 1]
    add bx, 8
    push ax
    push bx
    call GetTileAtPixel
    push ax
    call IsSolidTile
    cmp al, 1
    jne near .fall
    neg word [mush_vx]

.fall:
    ; Gravity / floor check
    add dword [mush_y], ENEMY_FALL  ; 2 px/frame fall
    mov bx, [mush_y + 1]
    cmp bx, PLAY_H
    jl near .chk_floor
    mov byte [mush_active], 0       ; Fell into pit -> remove
    jmp .ret

.chk_floor:
    mov ax, [mush_x + 1]
    add ax, 8
    add bx, 16
    push ax
    push bx
    call GetTileAtPixel
    mov dl, al              ; remember tile code (raised tile or grid tile)
    push ax
    call IsSolidTile
    cmp al, 1
    jne near .ret
    mov bx, [mush_y + 1]
    add bx, 16              ; feet
    cmp dl, T_BRICK
    jl near .m_grid
    cmp dl, T_EMPTY
    jg near .m_grid
    mov cx, FLOAT_DY
    cmp bx, ZONE_Y
    jge near .m_dy
    mov cx, FLOAT_DY_UP
.m_dy:
    add bx, cx
    and bx, 0FFF0h
    sub bx, cx
    jmp .m_set
.m_grid:
    and bx, 0FFF0h
.m_set:
    sub bx, 16
    movzx eax, bx
    shl eax, 8
    mov [mush_y], eax
.ret:
    pop dx
    pop cx
    pop bx
    pop eax
    ret


; Name: CheckMushroomPickup
; Purpose: Frame step 5 (items): Mario touches the mushroom -> +1000 and grow
; Inputs: None | Outputs: None | Registers Changed: None

CheckMushroomPickup:
    push ax
    push cx

    cmp byte [mush_active], 1
    jne near .ret

    mov cx, 16
    cmp byte [mario_hp], 2
    jb near .do_ov
    mov cx, 32
.do_ov:
    push word [mario_x + 1]
    push word [mario_y + 1]
    push 14
    push cx
    push word [mush_x + 1]
    push word [mush_y + 1]
    push 16
    push 16
    call CheckRectOverlap
    cmp al, 1
    jne near .ret

    mov byte [mush_active], 0
    push 1000
    call AddScore
    push 1000
    call PopupMario
    call SfxPower
    cmp byte [mush_type], 1
    je near .flower
    cmp byte [mario_hp], 1          ; mushroom: only small Mario grows
    jne near .ret
    mov byte [mario_hp], 2
    sub dword [mario_y], (16 << 8)
    jmp .ret
.flower:
    cmp byte [mario_hp], 1
    jne near .to_fire
    mov byte [mario_hp], 2          ; small Mario: the flower makes him Super
    sub dword [mario_y], (16 << 8)
    jmp .ret
.to_fire:
    mov byte [mario_hp], 3          ; Super Mario becomes Fire Mario
.ret:
    pop cx
    pop ax
    ret






; SCORE POP-UPS (bonus: floating points above the action)

; Name: AddPopup
; Purpose: Starts a rising score pop-up (uses a free slot, else replaces slot 0)
; Inputs: [bp+8] = points, [bp+6] = world x, [bp+4] = screen y
; Outputs: None | Registers Changed: None

AddPopup:
    push bp
    mov bp, sp
    push ax
    push bx

    xor bx, bx
.find:
    cmp byte [pop_timer + bx], 0
    je near .use
    inc bx
    cmp bx, MAX_POPUPS
    jb near .find
    xor bx, bx              ; all busy: replace the first one
.use:
    mov byte [pop_timer + bx], POPUP_TICKS
    shl bx, 1
    mov ax, [bp+8]
    mov [pop_val + bx], ax
    mov ax, [bp+6]
    mov [pop_x + bx], ax
    mov ax, [bp+4]
    mov [pop_y + bx], ax

    pop bx
    pop ax
    pop bp
    ret 6


; Name: PopupMario
; Purpose: Score pop-up above Mario's head
; Inputs: [bp+4] = points | Outputs: None | Registers Changed: None

PopupMario:
    push bp
    mov bp, sp
    push ax

    push word [bp+4]
    push word [mario_x + 1]
    mov ax, [mario_y + 1]
    sub ax, 10
    push ax
    call AddPopup

    pop ax
    pop bp
    ret 2


; Name: UpdatePopups
; Purpose: Ages the score pop-ups: they float up one pixel every second frame
;          and vanish after POPUP_TICKS frames
; Inputs: None | Outputs: None | Registers Changed: None

UpdatePopups:
    push ax
    push bx

    xor bx, bx
.loop:
    cmp byte [pop_timer + bx], 0
    je near .next
    dec byte [pop_timer + bx]
    mov al, [pop_timer + bx]
    test al, 1
    jnz near .next
    shl bx, 1
    dec word [pop_y + bx]
    shr bx, 1
.next:
    inc bx
    cmp bx, MAX_POPUPS
    jb near .loop

    pop bx
    pop ax
    ret


; Name: DrawPopups
; Purpose: Draws every active score pop-up as a white number above the action
; Inputs: None | Outputs: Frame buffer | Registers Changed: None

DrawPopups:
    push ax
    push bx
    push cx
    push dx

    xor cx, cx                      ; slot
.loop:
    mov bx, cx
    cmp byte [pop_timer + bx], 0
    je near .next
    shl bx, 1
    mov ax, [pop_x + bx]
    sub ax, [camera_x]
    cmp ax, -32
    jl near .next
    cmp ax, SCREEN_W
    jge near .next
    mov dx, [pop_y + bx]
    cmp dx, 16                      ; keep below the HUD strip
    jl near .next
    push ax                         ; x
    push dx                         ; y
    push 0
    push word [pop_val + bx]
    mov ax, 2                       ; digits: 2, 3 or 4
    cmp word [pop_val + bx], 100
    jb near .have_digits
    mov ax, 3
    cmp word [pop_val + bx], 1000
    jb near .have_digits
    mov ax, 4
.have_digits:
    push ax
    push C_WHITE
    call DrawNumber
.next:
    inc cx
    cmp cx, MAX_POPUPS
    jb near .loop

    pop dx
    pop cx
    pop bx
    pop ax
    ret
