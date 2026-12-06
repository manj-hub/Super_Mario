
; Purpose : Pause overlay, life-lost, level-complete and game-over screens  [Module 14]
; Note    : included by main.asm (single .COM segment, no separate linking)

; Name: DrawPauseOverlay
; Purpose: Draws the PAUSED text box over the frozen play field
; Inputs: None | Outputs: Frame buffer | Registers Changed: None

DrawPauseOverlay:
    push 88
    push 72
    push 144
    push 48
    push C_BLACK
    call FillRect

    push 136
    push 82
    push str_paused
    push C_YELLOW
    call DrawString

    push 96
    push 100
    push str_resume
    push C_WHITE
    call DrawString
    ret


; Name: RenderLifeLost
; Purpose: Draws the Life Lost screen with the remaining lives
; Inputs: lives | Outputs: Frame buffer | Registers Changed: None

RenderLifeLost:
    push ax
    push C_BLACK
    call ClearBuffer

    push 124
    push 60
    push str_world
    push C_WHITE
    call DrawString

    push 132
    push 88
    push spr_mario_stand
    push 0
    call DrawSprite

    push 156
    push 92
    push str_lives_x
    push C_WHITE
    call DrawString

    push 176
    push 92
    push 0
    movzx ax, byte [lives]
    push ax
    push 1
    push C_YELLOW
    call DrawNumber

    push 120
    push 120
    push str_lives_left
    push C_WHITE
    call DrawString

    pop ax
    ret


; Name: RenderWin
; Purpose: Draws the Level Complete screen: SCORE, COINS, FLAG BONUS, TIME
;          LEFT x 50, TIME BONUS and FINAL SCORE
; Inputs: win_* variables, score | Outputs: Frame buffer | Registers Changed: None

RenderWin:
    push ax
    push C_BLUE
    call ClearBuffer

    push 36
    push 24
    push 248
    push 148
    push C_BLACK
    call FillRect

    push 104
    push 34
    push str_lvl_comp
    push C_YELLOW
    call DrawString

    ; SCORE (before the time bonus)
    push 68
    push 52
    push str_lbl_score
    push C_WHITE
    call DrawString
    push 196
    push 52
    push word [win_score_hi]
    push word [win_score_lo]
    push 6
    push C_YELLOW
    call DrawNumber

    ; COINS
    push 68
    push 66
    push str_lbl_coins
    push C_WHITE
    call DrawString
    push 196
    push 66
    push 0
    movzx ax, byte [coins]
    push ax
    push 2
    push C_YELLOW
    call DrawNumber

    ; FLAG BONUS (kept from the original screen)
    push 68
    push 80
    push str_lbl_flag
    push C_WHITE
    call DrawString
    push 196
    push 80
    push 0
    push word [win_flag_bonus]
    push 4
    push C_YELLOW
    call DrawNumber

    ; TIME LEFT with "N x 50 = bonus"
    push 68
    push 94
    push str_lbl_time
    push C_WHITE
    call DrawString
    push 156
    push 94
    push 0
    push word [level_time]
    push 3
    push C_YELLOW
    call DrawNumber
    push 184
    push 94
    push str_x50
    push C_WHITE
    call DrawString
    push 236
    push 94
    push 0
    push word [win_time_bonus]
    push 5
    push C_YELLOW
    call DrawNumber

    ; TIME BONUS
    push 68
    push 108
    push str_lbl_tbonus
    push C_WHITE
    call DrawString
    push 196
    push 108
    push 0
    push word [win_time_bonus]
    push 5
    push C_YELLOW
    call DrawNumber

    ; FINAL SCORE
    push 68
    push 126
    push str_lbl_fscore
    push C_LGREEN
    call DrawString
    push 196
    push 126
    push word [score_hi]
    push word [score_lo]
    push 6
    push C_WHITE
    call DrawNumber

    push 88
    push 146
    push str_press_ent
    push C_YELLOW
    call DrawString

    pop ax
    ret



; Name: RenderGameOver
; Purpose: Draws the Game Over screen with the final score
; Inputs: score | Outputs: Frame buffer | Registers Changed: None

RenderGameOver:
    push ax
    push C_BLACK
    call ClearBuffer

    push 40
    push 30
    push 240
    push 136
    push C_RED
    call FillRect

    push 124
    push 44
    push str_game_over
    push C_YELLOW
    call DrawString

    push 68
    push 72
    push str_lbl_fscore
    push C_WHITE
    call DrawString
    push 196
    push 72
    push word [score_hi]
    push word [score_lo]
    push 6
    push C_YELLOW
    call DrawNumber

    push 68
    push 92
    push str_lbl_coins
    push C_WHITE
    call DrawString
    push 196
    push 92
    push 0
    movzx ax, byte [coins]
    push ax
    push 2
    push C_YELLOW
    call DrawNumber

    push 68
    push 112
    push str_lbl_time
    push C_WHITE
    call DrawString
    push 196
    push 112
    push 0
    push word [level_time]
    push 3
    push C_YELLOW
    call DrawNumber

    push 68
    push 126
    push str_hi
    push C_YELLOW
    call DrawString
    push 196
    push 126
    push word [hi_hi]
    push word [hi_lo]
    push 6
    push C_YELLOW
    call DrawNumber

    cmp byte [new_hi], 1
    jne near .no_newhi
    push 100
    push 136
    push str_newhi
    push C_YELLOW
    call DrawString
.no_newhi:
    mov ax, str_press_ent
    cmp byte [level_num], 1
    jne near .have_prompt
    mov ax, str_press_next      ; level 1 done: Enter continues with level 2
.have_prompt:
    push 88
    push 148
    push ax
    push C_WHITE
    call DrawString

    pop ax
    ret
