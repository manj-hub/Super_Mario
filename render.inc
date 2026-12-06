
; Purpose : Title, playing-screen rendering: tiles, map, entities and HUD  [Modules 3, 4, 13, 14]
; Note    : included by main.asm (single .COM segment, no separate linking)

; RENDERING ROUTINES (Modules 3, 4, 13, 14)

; Name: RenderTitle
; Purpose: Draws the title screen: banner, title, team lines, START / EXIT
;          menu and a decorative Mario
; Inputs: menu_sel | Outputs: Frame buffer | Registers Changed: None

RenderTitle:
    push ax
    push C_BLUE
    call ClearBuffer

    ; Outer Decorative Border
    push 16
    push 16
    push 288
    push 80
    push C_WHITE
    call FillRect

    ; Inner Title Banner
    push 20
    push 20
    push 280
    push 72
    push C_RED
    call FillRect

    ; Title & Team Text
    push 88
    push 26
    push str_title
    push C_YELLOW
    call DrawString

    push 84
    push 38
    push str_team
    push C_WHITE
    call DrawString

    push 116                ; centred (11 chars * 8 px = 88 px wide)
    push 54
    push str_name1
    push C_LGRAY
    call DrawString

    push 104                ; centred (14 chars * 8 px = 112 px wide)
    push 64
    push str_name2
    push C_LGRAY
    call DrawString

    push 104
    push 74
    push str_name3
    push C_LGRAY
    call DrawString

    ; Menu Box
    push 90
    push 100
    push 140
    push 56
    push C_BLACK
    call FillRect

    ; Selection Highlight Bar
    mov ax, 108
    cmp byte [menu_sel], 0
    je near .draw_hl
    mov ax, 130
.draw_hl:
    push 98
    push ax
    push 124
    push 14
    push C_YELLOW
    call FillRect

    push 120
    push 111
    push str_start
    mov ax, C_WHITE
    cmp byte [menu_sel], 0
    jne near .c1
    mov ax, C_BLACK
.c1:
    push ax
    call DrawString

    push 144
    push 133
    push str_exit
    mov ax, C_WHITE
    cmp byte [menu_sel], 1
    jne near .c2
    mov ax, C_BLACK
.c2:
    push ax
    call DrawString

    ; Ground strip (rows 10..11, grass only on top of row 10)
    push 0
    push 160
    push 320
    push 32
    push C_BROWN
    call FillRect
    push 0
    push 160
    push 320
    push 3
    push C_GREEN
    call FillRect

    ; Saved high score (MARIO.HI)
    push 100
    push 168
    push str_hi
    push C_YELLOW
    call DrawString
    push 180
    push 168
    push word [hi_hi]
    push word [hi_lo]
    push 6
    push C_WHITE
    call DrawNumber

    ; Decorative Mario Sprite on Title Screen
    push 50
    push 144
    push spr_mario_stand
    push 0
    call DrawSprite
    pop ax
    ret


; Name: RenderPlaying
; Purpose: Draws the whole play field: map, castle, mushroom, enemies, Mario
;          and the HUD
; Inputs: None | Outputs: Frame buffer | Registers Changed: None

RenderPlaying:
    push C_BLUE
    call ClearBuffer

    call DrawVisibleMap
    call DrawCastle
    call DrawMushroom
    call DrawEnemies
    call DrawFireballs
    call DrawMario
    call DrawPopups
    call DrawHUD
    ret



; Name: DrawTile
; Purpose: Renders a single 16x16 map tile with distinct pixel art / patterns
; Inputs: [bp+10]=screen_x, [bp+8]=screen_y, [bp+6]=tile_code, [bp+4]=row
; Outputs: None | Registers Changed: None

DrawTile:
    push bp
    mov bp, sp
    push ax
    push bx
    push cx
    push dx

    mov ax, [bp+10]         ; screen_x
    mov bx, [bp+8]          ; screen_y
    mov cl, [bp+6]          ; tile_code

    cmp cl, T_GROUND
    je near .ground
    cmp cl, T_BRICK
    je near .brick
    cmp cl, T_Q_COIN
    je near .qblock
    cmp cl, T_Q_MUSH
    je near .qblock
    cmp cl, T_EMPTY
    je near .empty
    cmp cl, T_STAIR
    je near .stair
    cmp cl, T_COIN
    je near .coin
    cmp cl, T_FLAG
    je near .flag
    cmp cl, T_PIPE_TL
    jl near .done_jmp
    cmp cl, T_PIPE_BR
    jle near .pipe
.done_jmp:
    jmp .done

.ground:
    push ax
    push bx
    push 16
    push 16
    push C_BROWN
    call FillRect
    ; Grass line ONLY on top ground row (row 10), not row 11 (Item A.6)
    cmp word [bp+4], 10
    jne near .ground_detail
    push ax
    push bx
    push 16
    push 3
    push C_GREEN
    call FillRect
.ground_detail:
    push ax
    mov dx, bx
    add dx, 8
    push dx
    push 14
    push 2
    push C_TAN
    call FillRect
    jmp .done

.brick:
    push ax
    push bx
    push 16
    push 16
    push C_BROWN
    call FillRect
    ; Mortar lines
    push ax
    push bx
    push 16
    push 1
    push C_TAN
    call FillRect
    push ax
    mov dx, bx
    add dx, 8
    push dx
    push 16
    push 1
    push C_TAN
    call FillRect
    mov dx, ax
    add dx, 7
    push dx
    push bx
    push 2
    push 8
    push C_TAN
    call FillRect
    mov dx, ax
    add dx, 3
    push dx
    mov dx, bx
    add dx, 8
    push dx
    push 2
    push 8
    push C_TAN
    call FillRect
    jmp .done

.qblock:
    push ax
    push bx
    push 16
    push 16
    push C_YELLOW
    call FillRect
    push ax
    push bx
    push 16
    push 2
    push C_BROWN
    call FillRect
    push ax
    mov dx, bx
    add dx, 14
    push dx
    push 16
    push 2
    push C_BROWN
    call FillRect
    mov dx, ax
    add dx, 4
    push dx
    mov dx, bx
    add dx, 4
    push dx
    push '?'
    push C_BROWN
    call DrawChar
    jmp .done

.empty:
    push ax
    push bx
    push 16
    push 16
    push C_GRAY
    call FillRect
    mov dx, ax
    add dx, 2
    push dx
    mov dx, bx
    add dx, 2
    push dx
    push 12
    push 12
    push C_LGRAY
    call FillRect
    jmp .done

.pipe:
    push ax
    push bx
    push 16
    push 16
    push C_GREEN
    call FillRect
    ; Specular highlight strip
    mov dx, ax
    add dx, 3
    push dx
    push bx
    push 4
    push 16
    push C_LGREEN
    call FillRect
    ; Rim on top pipe tiles
    cmp cl, T_PIPE_TR
    jg near .done
    push ax
    push bx
    push 16
    push 3
    push C_LGREEN
    call FillRect
    jmp .done

.stair:
    push ax
    push bx
    push 16
    push 16
    push C_TAN
    call FillRect
    push ax
    push bx
    push 16
    push 2
    push C_WHITE
    call FillRect
    mov dx, ax
    add dx, 14
    push dx
    push bx
    push 2
    push 16
    push C_BROWN
    call FillRect
    jmp .done

.coin:
    push ax
    push bx
    push spr_coin
    push 0
    call DrawSprite
    jmp .done

.flag:
    ; Flagpole shaft
    mov dx, ax
    add dx, 7
    push dx
    push bx
    push 2
    push 16
    push C_LGREEN
    call FillRect
    ; Flag banner at top row (row 2)
    cmp word [bp+4], 2
    jne near .done
    push ax
    push bx
    push spr_flag
    push 0
    call DrawSprite

.done:
    pop dx
    pop cx
    pop bx
    pop ax
    pop bp
    ret 8




; Name: DrawVisibleMap
; Purpose: Draws the visible map columns; bricks / ? blocks are raised by
;          FLOAT_DY or FLOAT_DY_UP
; Inputs: camera_x, working_map | Outputs: Frame buffer | Registers Changed: None

DrawVisibleMap:
    push ax
    push bx
    push cx
    push dx
    push si

    mov ax, [camera_x]
    mov dx, ax
    shr ax, 4
    and dx, 000Fh
    neg dx

    mov cx, 21
.col_loop:
    push cx
    cmp ax, MAP_COLS
    jge near .next_col

    xor bx, bx
.row_loop:
    cmp bx, MAP_ROWS
    jge near .next_col

    mov si, bx
    imul si, MAP_COLS
    add si, ax
    movzx cx, byte [working_map + si]
    cmp cl, T_SKY
    je near .next_row

    push dx                 ; screen_x
    mov si, bx
    shl si, 4
    cmp cl, T_BRICK
    jl near .tile_y_ok
    cmp cl, T_EMPTY
    jg near .tile_y_ok
    cmp bx, 5
    jle near .up_level
    sub si, FLOAT_DY        ; lower floating tiles are raised
    jmp .tile_y_ok
.up_level:
    sub si, FLOAT_DY_UP     ; upper floating tiles are raised
.tile_y_ok:
    push si                 ; screen_y
    push cx                 ; tile_code
    push bx                 ; row
    call DrawTile


.next_row:
    inc bx
    jmp .row_loop

.next_col:
    add dx, 16
    inc ax
    pop cx
    dec cx
    jnz near .col_loop

    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

; Draws the goal castle at world column 57..59 so Mario walks into it on Win

; Name: DrawCastle
; Purpose: Draws the castle at the end of the level
; Inputs: camera_x | Outputs: Frame buffer | Registers Changed: None

DrawCastle:
    push ax
    mov ax, 57 * 16
    sub ax, [camera_x]
    cmp ax, SCREEN_W
    jge near .ret

    ; Castle body
    push ax
    push 112
    push 40
    push 48
    push C_BROWN
    call FillRect

    ; Castle door
    add ax, 14
    push ax
    push 136
    push 12
    push 24
    push C_BLACK
    call FillRect
.ret:
    pop ax
    ret


; Name: DrawMushroom
; Purpose: Draws the mushroom when it is active
; Inputs: mush_x, mush_y | Outputs: Frame buffer | Registers Changed: None

DrawMushroom:
    cmp byte [mush_active], 1
    jne near .ret
    push ax
    push bx
    mov ax, [mush_x + 1]
    sub ax, [camera_x]
    mov bx, [mush_y + 1]
    push ax                 ; x
    push bx                 ; y
    mov ax, spr_mushroom
    cmp byte [mush_type], 1
    jne near .have_sprite
    mov ax, spr_flower      ; fire flower instead of the mushroom
.have_sprite:
    push ax                 ; sprite
    push 0
    call DrawSprite
    pop bx
    pop ax
.ret:
    ret


; Name: DrawEnemies
; Purpose: Draws every active enemy with the sprite of its type and state
;          (flipped when walking left)
; Inputs: enemies, camera_x | Outputs: Frame buffer | Registers Changed: None

DrawEnemies:
    push ax
    push bx
    push cx
    push dx
    push si
    push di

    xor di, di
    mov cx, MAX_ENEMIES
.loop:
    push cx
    mov al, [enemies + di + E_TYPE]
    cmp al, 0
    je near .next
    cmp byte [enemies + di + E_STATE], 0
    je near .next

    mov ax, [enemies + di + E_XPX]
    sub ax, [camera_x]
    cmp ax, -16
    jl near .next
    cmp ax, SCREEN_W
    jg near .next

    mov bx, [enemies + di + E_YPX]

    ; Pick sprite by type and state (Item A.4: Koopa shell has distinct sprite)
    mov si, spr_goomba
    cmp byte [enemies + di + E_TYPE], 2
    je near .is_koopa
    cmp byte [enemies + di + E_STATE], 2
    jne near .draw
    mov si, spr_goomba_flat
    jmp .draw

.is_koopa:
    mov si, spr_koopa
    cmp byte [enemies + di + E_STATE], 1
    je near .draw
    mov si, spr_shell

.draw:
    xor dx, dx
    cmp byte [enemies + di + E_DIR], 0
    jne near .push_call
    mov dx, 1               ; Flip horizontally when facing left
.push_call:
    push ax
    push bx
    push si
    push dx
    call DrawSprite

.next:
    add di, ENEMY_SIZE
    pop cx
    dec cx
    jnz near .loop

    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret


; Name: DrawMario
; Purpose: Draws Mario (small 16x16 or Super 16x32): stand when still, run
;          when moving on the ground, jump in the air; skipped on alternate
;          frames while invulnerable
; Inputs: mario_*, invuln_timer | Outputs: Frame buffer | Registers Changed: None

DrawMario:
    test byte [invuln_timer], 1     ; blink: skip every other frame while invulnerable
    jnz near .ret

    push ax
    push bx
    push dx
    push si

    mov ax, [mario_x + 1]
    sub ax, [camera_x]
    mov bx, [mario_y + 1]

    ; Direction flag: bit 0 = 1 if facing left (mario_dir == 0)
    xor dx, dx
    cmp byte [mario_dir], 0
    jne near .chk_size
    mov dx, 1

.chk_size:
    cmp byte [mario_hp], 2
    jae near .super_mario

    ; Select Small Mario pose (stand / run / jump)
    mov si, spr_mario_stand
    cmp byte [mario_on_ground], 0
    jne near .chk_run
    mov si, spr_mario_jump
    jmp .do_draw
.chk_run:
    cmp word [mario_vx], 0
    je near .do_draw
    test byte [anim_tick], 2
    jz near .do_draw
    mov si, spr_mario_run
    jmp .do_draw

.super_mario:
    or dx, 2000h            ; Height = 32 in high byte of flags
    mov si, spr_super_mario
    cmp byte [mario_on_ground], 0
    jne near .super_chk_run
    mov si, spr_super_jump  ; in the air
    jmp .do_draw
.super_chk_run:
    cmp word [mario_vx], 0
    je near .do_draw        ; standing still
    test byte [anim_tick], 2
    jz near .do_draw
    mov si, spr_super_run   ; moving on the ground

.do_draw:
    cmp byte [mario_hp], 3
    jne near .size_known
    add si, spr_fire_stand - spr_super_mario     ; Fire Mario: same pose, white / red colours
.size_known:
    push ax
    push bx
    push si
    push dx
    call DrawSprite

    pop si
    pop dx
    pop bx
    pop ax
.ret:
    ret




; Name: DrawHUD
; Purpose: Renders top 16px HUD bar with SCORE (6d), COINS (x+2d), WORLD 1-1,
;          TIME (3d), LIVES (x+1d), and health hearts (Section 5.14)
; Inputs: None | Outputs: None | Registers Changed: None

DrawHUD:
    push ax
    push bx

    push 0
    push 0
    push 320
    push 16
    push C_BLACK
    call FillRect

    ; Labels (row 0..7) with the values underneath (row 8..15) inside the 16 px strip
    push 4
    push 0
    push str_h_score
    push C_LGRAY
    call DrawString
    push 4
    push 8
    push word [score_hi]
    push word [score_lo]
    push 6
    push C_WHITE
    call DrawNumber

    push 64
    push 0
    push str_h_coins
    push C_YELLOW
    call DrawString
    push 64
    push 8
    push str_lives_x        ; "x" + 2 digits
    push C_YELLOW
    call DrawString
    push 72
    push 8
    push 0
    movzx ax, byte [coins]
    push ax
    push 2
    push C_WHITE
    call DrawNumber

    push 112
    push 0
    push str_h_world
    push C_LGRAY
    call DrawString
    push 112
    push 8
    push str_h_world_val
    push C_WHITE
    call DrawString

    mov ax, C_YELLOW                ; TIME label / value
    mov bx, C_WHITE
    cmp word [level_time], 100      ; "hurry": below 100 the time blinks red
    jae near .time_cols
    test byte [anim_tick], 8
    jz near .time_cols
    mov ax, C_LRED
    mov bx, C_LRED
.time_cols:
    push 168
    push 0
    push str_h_time
    push ax
    call DrawString
    push 168
    push 8
    push 0
    push word [level_time]
    push 3
    push bx
    call DrawNumber

    push 216
    push 0
    push str_h_lives
    push C_LRED
    call DrawString
    push 216
    push 8
    push str_lives_x
    push C_LRED
    call DrawString
    push 224
    push 8
    push 0
    movzx ax, byte [lives]
    push ax
    push 1
    push C_WHITE
    call DrawNumber

    ; HEALTH: two heart icons (filled / empty)
    push 264
    push 0
    push str_h_health
    push C_LRED
    call DrawString
    push 264
    push 8
    push 1                  ; first heart is always filled
    call DrawHeart
    xor ax, ax
    cmp byte [mario_hp], 2
    jb near .h2
    mov ax, 1
.h2:
    push 276
    push 8
    push ax
    call DrawHeart

    pop bx
    pop ax
    ret


; Name: DrawHeart
; Purpose: Draws an 8x8 heart icon (filled or outline) from a bit-mask table
; Inputs: [bp+8]=x, [bp+6]=y, [bp+4]=1 filled / 0 empty
; Outputs: None | Registers Changed: None

DrawHeart:
    push bp
    mov bp, sp
    push ax
    push bx
    push cx
    push dx
    push si

    mov si, heart_full
    cmp word [bp+4], 0
    jne near .rows
    mov si, heart_empty
.rows:
    xor dx, dx              ; row 0..7
.row_loop:
    mov ah, [si]            ; bit mask of this row (bit 7 = leftmost pixel)
    inc si
    xor bx, bx              ; column 0..7
.col_loop:
    test ah, 80h
    jz near .skip
    mov cx, [bp+8]
    add cx, bx
    push cx
    mov cx, [bp+6]
    add cx, dx
    push cx
    push C_RED
    call PutPixel
.skip:
    shl ah, 1
    inc bx
    cmp bx, 8
    jl near .col_loop
    inc dx
    cmp dx, 8
    jl near .row_loop

    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    pop bp
    ret 6
