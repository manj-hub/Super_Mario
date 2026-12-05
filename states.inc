
; Purpose : NewGame/ResetLevel and per-state update routines  [Modules 14, 15]
;           plus saved high score MARIO.HI [bonus]
; Note    : included by main.asm (single .COM segment, no separate linking)

; GAME INITIALISATION & RESET (Module 15)

; Name: NewGame
; Purpose: Starts a new game: lives, score, coins and health reset, then
;          ResetLevel
; Inputs: None | Outputs: Game variables | Registers Changed: None

NewGame:
    push ax
    mov word [score_lo], 0
    mov word [score_hi], 0
    mov byte [coins], 0
    mov byte [lives], 3
    mov byte [level_num], 1
    mov byte [new_hi], 0
    call ResetLevel
    pop ax
    ret


; Name: ResetLevel
; Purpose: Restores the working map and the enemy table from the originals and
;          resets Mario, camera, clock, mushroom and the per-frame request
;          flags
; Inputs: None | Outputs: Level variables | Registers Changed: None

ResetLevel:
    push ax
    push cx
    push si
    push di
    push es

    push ds
    pop es
    mov si, orig_map
    cmp byte [level_num], 2
    jne near .map_chosen
    mov si, orig_map2               ; level 2
.map_chosen:
    mov di, working_map
    mov cx, MAP_COLS * MAP_ROWS
    rep movsb

    mov al, [level_num]             ; HUD shows WORLD 1-<level>
    add al, '0'
    mov [str_h_world_val + 2], al

    mov dword [mario_x], (32 << 8)
    mov dword [mario_y], (144 << 8)
    mov word [mario_vx], 0
    mov word [mario_vy], 0
    mov word [mario_prev_y], 144
    mov word [mario_prev_vy], 0
    mov byte [mario_dir], 1
    mov byte [mario_on_ground], 1
    mov byte [mario_hp], 1
    mov byte [invuln_timer], 0
    mov byte [stomp_chain], 0
    mov byte [anim_tick], 0

    mov word [camera_x], 0
    mov word [level_time], 300
    mov ax, [tick_counter]          ; clock counts timer ticks from level start
    mov [clock_last_tick], ax
    mov byte [mush_active], 0
    mov byte [death_req], 0
    mov byte [flag_req], 0
    mov byte [bump_req], 0

    mov word [fb_active], 0         ; no fireballs, pop-ups or items left over
    mov dword [pop_timer], 0
    mov byte [mush_type], 0
    mov byte [fire_prev], 0

    mov si, orig_enemies
    cmp byte [level_num], 2
    jne near .enemies_chosen
    mov si, orig_enemies2
.enemies_chosen:
    mov di, enemies
    mov cx, MAX_ENEMIES * ENEMY_SIZE
    rep movsb

    pop es
    pop di
    pop si
    pop cx
    pop ax
    ret


; STATE UPDATES (Modules 6, 9, 10, 11, 12, 13, 14)

; Name: UpdateTitle
; Purpose: Title menu input: Up/Down moves the selection, Enter starts the
;          game or exits, Esc exits
; Inputs: key_table | Outputs: game_state, menu_sel | Registers Changed: None

UpdateTitle:
    cmp byte [key_table + KEY_UP], 1
    jne near .chk_down
    mov byte [menu_sel], 0
.chk_down:
    cmp byte [key_table + KEY_DOWN], 1
    jne near .chk_enter
    mov byte [menu_sel], 1
.chk_enter:
    cmp byte [key_table + KEY_ENTER], 1
    jne near .chk_esc
    mov byte [key_table + KEY_ENTER], 0
    cmp byte [menu_sel], 0
    jne near .do_exit
    call NewGame
    mov byte [game_state], STATE_PLAYING
    ret
.do_exit:
    mov byte [game_state], STATE_EXIT
    ret
.chk_esc:
    cmp byte [key_table + KEY_ESC], 1
    jne near .ret
    mov byte [game_state], STATE_EXIT
.ret:
    ret


; Name: UpdatePaused
; Purpose: Paused state: freezes the clock and invulnerability by moving their
;          deadlines forward, P resumes, Esc returns to the menu
; Inputs: key_table, tick_counter | Outputs: game_state | Registers Changed: None

UpdatePaused:
    ; Freeze the clock and the invulnerability blink while paused (Sec 5.12):
    ; push both deadlines forward by the timer ticks that passed in this frame.
    push ax
    mov ax, [tick_counter]
    sub ax, [pause_tick]
    add [clock_last_tick], ax
    add [invuln_until], ax
    mov ax, [tick_counter]
    mov [pause_tick], ax
    pop ax
    cmp byte [key_table + KEY_P], 1
    jne near .chk_esc
    mov byte [key_table + KEY_P], 0
    mov byte [game_state], STATE_PLAYING
    ret
.chk_esc:
    cmp byte [key_table + KEY_ESC], 1
    jne near .ret
    mov byte [key_table + KEY_ESC], 0
    call SaveHighScore
    mov byte [game_state], STATE_TITLE
.ret:
    ret


; Name: UpdateTimerScreen
; Purpose: Counts down the Life Lost screen timer, then restarts the level
;          (ResetLevel) and returns to STATE_PLAYING
; Inputs: state_timer | Outputs: game_state | Registers Changed: None

UpdateTimerScreen:
    dec word [state_timer]
    cmp word [state_timer], 0
    jg near .ret
    call ResetLevel
    mov byte [game_state], STATE_PLAYING
.ret:
    ret


; Name: UpdateEndScreen
; Purpose: Level Complete / Game Over screens: Enter returns to the title menu,
;          or starts level 2 after finishing level 1
; Inputs: key_table | Outputs: game_state | Registers Changed: None

UpdateEndScreen:
    cmp byte [key_table + KEY_ENTER], 1
    jne near .ret
    mov byte [key_table + KEY_ENTER], 0
    cmp byte [game_state], STATE_WIN        ; Level Complete (not Game Over)?
    jne near .to_title
    cmp byte [level_num], 1
    jne near .to_title
    ; Level 1 finished: go on to level 2, keeping score, coins, lives and power-up
    push ax
    mov al, [mario_hp]
    mov byte [level_num], 2
    call ResetLevel
    mov [mario_hp], al
    cmp al, 2
    jb near .grown
    sub dword [mario_y], (16 << 8)          ; Super / Fire Mario is 32 px tall
.grown:
    pop ax
    mov byte [game_state], STATE_PLAYING
    ret
.to_title:
    mov byte [game_state], STATE_TITLE
.ret:
    ret



; Name: UpdateDying
; Purpose: Animates Mario's death jump and collision-free fall (~1.5s), then
;          decrements lives and transitions to Life-Lost or Game Over (Sec 5.8)
; Inputs: None | Outputs: None | Registers Changed: None

UpdateDying:
    push ax
    push eax

    cmp byte [death_is_pit], 1
    je near .step_timer

    mov ax, [mario_vy]
    add ax, GRAVITY
    cmp ax, MAX_FALL_SPD
    jle near .set_vy
    mov ax, MAX_FALL_SPD
.set_vy:
    mov [mario_vy], ax
    movsx eax, ax
    add [mario_y], eax

.step_timer:
    dec word [state_timer]
    cmp word [state_timer], 0
    jg near .done

    dec byte [lives]
    cmp byte [lives], 0
    jg near .to_lifelost
    call SaveHighScore
    mov byte [game_state], STATE_GAMEOVER
    jmp .done
.to_lifelost:
    mov word [state_timer], LIFELOST_TICKS
    mov byte [game_state], STATE_LIFELOST

.done:
    pop eax
    pop ax
    ret


; Name: UpdateWinSeq
; Purpose: Slides Mario down flagpole (~1s), then walks to castle (~1s), then
;          adds time bonus and opens Level Complete screen (Section 5.11)
; Inputs: None | Outputs: None | Registers Changed: None

UpdateWinSeq:
    push eax
    push bx
    push dx

    inc byte [anim_tick]
    cmp byte [win_phase], 0
    jne near .walk_castle

    ; Phase 0: Slide down flagpole to top of row 9 base block
    mov ax, [mario_y + 1]
    mov bx, 128             ; 144 - 16 for Small Mario
    cmp byte [mario_hp], 2
    jb near .chk_slide_end
    mov bx, 112             ; 144 - 32 for Super Mario
.chk_slide_end:
    cmp ax, bx
    jge near .start_walk
    add dword [mario_y], (4 << 8)   ; pole slide: 4 px/frame (about 1 s)
    jmp .done

.start_walk:
    movzx eax, bx
    shl eax, 8
    mov [mario_y], eax
    mov byte [win_phase], 1
    mov byte [mario_dir], 1
    mov word [state_timer], WINWALK_TICKS
    jmp .done

.walk_castle:
    ; Phase 1: Walk right toward castle for ~1 second
    add dword [mario_x], 0266h        ; walk to castle: 2.4 px/frame x 30 = 72 px (1 s)
    call UpdateCamera
    dec word [state_timer]
    cmp word [state_timer], 0
    jg near .done

    ; Calculate and award Time Bonus on transitioning to Level Complete screen
    mov ax, [score_lo]
    mov [win_score_lo], ax  ; remember SCORE before the bonus
    mov ax, [score_hi]
    mov [win_score_hi], ax
    mov ax, [level_time]
    mov bx, 50
    mul bx
    mov [win_time_bonus], ax
    push ax
    call AddScore
    call SaveHighScore
    mov byte [game_state], STATE_WIN

.done:
    pop dx
    pop bx
    pop eax
    ret

