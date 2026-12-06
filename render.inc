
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

