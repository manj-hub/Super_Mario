
; Purpose : Enemy AI, shells, stomp/hurt rules, death and win triggers  [Modules 10, 11]
;           plus Fire Mario fireballs [bonus]
; Note    : included by main.asm (single .COM segment, no separate linking)

; COLLISION & ENEMY PROCEDURES (Modules 10 & 11)

; Name: CheckRectOverlap
; Purpose: Tests whether two axis-aligned bounding boxes overlap (Section 4)
; Inputs: [bp+18]=x1, [bp+16]=y1, [bp+14]=w1, [bp+12]=h1,
;         [bp+10]=x2, [bp+8]=y2,  [bp+6]=w2,  [bp+4]=h2
; Outputs: AL = 1 if overlapping, 0 otherwise
; Registers Changed: AL

CheckRectOverlap:
    push bp
    mov bp, sp
    push bx
    push cx

    ; x1 + w1 <= x2 ?
    mov bx, [bp+18]
    add bx, [bp+14]
    cmp bx, [bp+10]
    jle near .no

    ; x2 + w2 <= x1 ?
    mov bx, [bp+10]
    add bx, [bp+6]
    cmp bx, [bp+18]
    jle near .no

    ; y1 + h1 <= y2 ?
    mov cx, [bp+16]
    add cx, [bp+12]
    cmp cx, [bp+8]
    jle near .no

    ; y2 + h2 <= y1 ?
    mov cx, [bp+8]
    add cx, [bp+4]
    cmp cx, [bp+16]
    jle near .no

    mov al, 1
    jmp .done
.no:
    xor al, al
.done:
    pop cx
    pop bx
    pop bp
    ret 16


; Name: DecideStompOrHurt
; Purpose: Determines if overlapping Mario stomps an enemy (1) or gets hurt (0)
;          using Section 5.6 rule: Mario is falling and previous-frame feet were
;          above the enemy's vertical midpoint (enemy_y + 8)
; Inputs: [bp+4]=enemy_top_y
; Outputs: AL = 1 if stomp, 0 if hurt
; Registers Changed: AL

DecideStompOrHurt:
    push bp
    mov bp, sp
    push bx
    push cx

    cmp word [mario_vy], 0
    jg near .falling
    cmp word [mario_prev_vy], 0
    jle near .hurt

.falling:
    mov cx, 16
    cmp byte [mario_hp], 2
    jb near .calc_prev_feet
    mov cx, 32
.calc_prev_feet:
    mov bx, [mario_prev_y]
    add bx, cx              ; Mario previous feet Y
    mov cx, [bp+4]
    add cx, 8               ; Enemy vertical midpoint (upper half limit)
    cmp bx, cx
    jg near .hurt

    mov al, 1
    jmp .done
.hurt:
    xor al, al
.done:
    pop cx
    pop bx
    pop bp
    ret 2



; Name: UpdateEnemies
; Purpose: Frame step 4 (enemies): activates, moves and drops every enemy record -
;          horizontal move, wall turn, gravity, floor snap, Koopa ledge turn,
;          flat-Goomba timer, despawn (>32px left of the camera or in a pit)
; Inputs: None | Outputs: None | Registers Changed: None

UpdateEnemies:
    push eax
    push bx
    push cx
    push dx
    push di

    xor di, di
    mov cx, MAX_ENEMIES
.loop:
    push cx
    cmp byte [enemies + di + E_TYPE], 0
    je near .next

    ; Despawn if >32px left of camera (Section 5.3 & 5.5)
    mov bx, [enemies + di + E_XPX]
    mov ax, [camera_x]
    sub ax, 32
    cmp bx, ax
    jge near .chk_activate
    mov byte [enemies + di + E_TYPE], 0
    jmp .next

.chk_activate:
    mov ax, [camera_x]
    add ax, SCREEN_W + 16
    cmp bx, ax
    jg near .next
    cmp byte [enemies + di + E_STATE], 0
    jne near .active
    mov byte [enemies + di + E_STATE], 1

.active:
    cmp byte [enemies + di + E_STATE], 2
    je near .stationary_state

    ; Horizontal move: speed (8.8) comes from the record's speed field
    movsx eax, word [enemies + di + E_SPD]
    cmp byte [enemies + di + E_DIR], 0
    jne near .move_r
    neg eax
.move_r:
    add [enemies + di + E_X], eax

    ; Check solid wall at leading edge (mid-height)
    mov ax, [enemies + di + E_XPX]
    cmp byte [enemies + di + E_DIR], 0
    je near .wall_l
    add ax, 15
    jmp .do_wall
.wall_l:
    inc ax
.do_wall:
    mov bx, [enemies + di + E_YPX]
    add bx, 8
    push ax
    push bx
    call GetTileAtPixel
    push ax
    call IsSolidTile
    cmp al, 1
    jne near .gravity_step
    xor byte [enemies + di + E_DIR], 1

.gravity_step:
    add dword [enemies + di + E_Y], ENEMY_FALL
    mov bx, [enemies + di + E_YPX]
    cmp bx, PLAY_H
    jl near .chk_ground
    mov byte [enemies + di + E_TYPE], 0     ; fell into a pit -> remove
    jmp .next

.chk_ground:
    mov ax, [enemies + di + E_XPX]
    add ax, 8
    add bx, 16
    push ax
    push bx
    call GetTileAtPixel
    push ax
    call IsSolidTile
    cmp al, 1
    jne near .next

    ; Snap enemy to floor
    movzx eax, word [enemies + di + E_YPX]
    and eax, 0FFF0h
    shl eax, 8
    mov [enemies + di + E_Y], eax

    ; Walking Koopa turns around at platform ledges (Section 5.5)
    cmp byte [enemies + di + E_TYPE], 2
    jne near .next
    cmp byte [enemies + di + E_STATE], 1
    jne near .next

    mov ax, [enemies + di + E_XPX]
    cmp byte [enemies + di + E_DIR], 0
    je near .ledge_l
    add ax, 15
    jmp .test_ledge
.ledge_l:
    inc ax
.test_ledge:
    mov bx, [enemies + di + E_YPX]
    add bx, 17              ; 1px below feet at leading edge
    push ax
    push bx
    call GetTileAtPixel
    push ax
    call IsSolidTile
    cmp al, 1
    je near .next
    xor byte [enemies + di + E_DIR], 1
    jmp .next

.stationary_state:
    cmp byte [enemies + di + E_TYPE], 1     ; flat Goomba disappears after FLAT_TICKS
    jne near .next
    dec byte [enemies + di + E_TMR]
    jnz near .next
    mov byte [enemies + di + E_TYPE], 0

.next:
    add di, ENEMY_SIZE
    pop cx
    dec cx
    jnz near .loop

    pop di
    pop dx
    pop cx
    pop bx
    pop eax
    ret


; Name: ResolveEnemyHits
; Purpose: Frame step 5 (enemies): enemy-vs-enemy turnarounds / shell kills, then
;          Mario vs enemy: stationary-shell kick, stomp (bounce, points, flatten
;          or shell) and damage (shrink or death request) (Sec 5.5, 5.6)
; Inputs: None | Outputs: None | Registers Changed: None

ResolveEnemyHits:
    push ax
    push bx
    push cx
    push dx
    push di

    xor di, di
    mov cx, MAX_ENEMIES
.loop:
    push cx
    cmp byte [death_req], 0         ; Mario is already dying this frame
    jne near .next
    cmp byte [enemies + di + E_TYPE], 0
    je near .next
    cmp byte [enemies + di + E_STATE], 0
    je near .next
    cmp byte [enemies + di + E_TYPE], 1     ; flattened Goomba never collides
    jne near .chk_enemy_pair
    cmp byte [enemies + di + E_STATE], 2
    je near .next

.chk_enemy_pair:
    cmp byte [enemies + di + E_STATE], 2    ; stationary shell: no enemy-enemy turn
    je near .chk_mario_hit
    push di
    call CheckEnemyCollisions

.chk_mario_hit:
    ; Grace timer for freshly stomped/kicked shell
    cmp byte [enemies + di + E_TMR], 0
    je near .test_overlap
    cmp byte [enemies + di + E_TYPE], 2
    jne near .test_overlap
    dec byte [enemies + di + E_TMR]
    jmp .next

.test_overlap:
    mov dx, 16
    cmp byte [mario_hp], 2
    jb near .ov_call
    mov dx, 32
.ov_call:
    push word [mario_x + 1]
    push word [mario_y + 1]
    push 14
    push dx
    push word [enemies + di + E_XPX]
    push word [enemies + di + E_YPX]
    push 16
    push 16
    call CheckRectOverlap
    cmp al, 1
    jne near .next

    ; Stationary shell kick (Section 5.6: kick away from Mario based on position)
    cmp byte [enemies + di + E_TYPE], 2
    jne near .stomp_or_hurt
    cmp byte [enemies + di + E_STATE], 2
    jne near .stomp_or_hurt

    mov byte [enemies + di + E_STATE], 3
    mov word [enemies + di + E_SPD], SHELL_SPD  ; sliding shell speed
    mov byte [enemies + di + E_TMR], KICK_GRACE
    mov ax, [mario_x + 1]
    mov bx, [enemies + di + E_XPX]
    mov byte [enemies + di + E_DIR], 1  ; Kick right if Mario is left of shell
    cmp ax, bx
    jle near .award_kick
    mov byte [enemies + di + E_DIR], 0  ; Kick left if Mario is right of shell
.award_kick:
    push 400
    call AddScore
    push 400
    push word [enemies + di + E_XPX]
    mov ax, [enemies + di + E_YPX]
    sub ax, 8
    push ax
    call AddPopup
    call SfxStomp
    jmp .next

.stomp_or_hurt:
    push word [enemies + di + E_YPX]
    call DecideStompOrHurt
    cmp al, 1
    jne near .hurt_mario

    ; Stomp success: normal bounce, higher while Space is held (Sec 5.6)
    mov word [mario_vy], STOMP_BOUNCE
    cmp byte [key_table + KEY_SPACE], 1
    jne near .bounce_done
    mov word [mario_vy], STOMP_BOUNCE_HI
.bounce_done:
    call SfxStomp
    call AwardStompPoints
    cmp byte [enemies + di + E_TYPE], 1
    jne near .stomp_koopa
    mov byte [enemies + di + E_STATE], 2    ; Flattened Goomba
    mov byte [enemies + di + E_TMR], FLAT_TICKS
    jmp .next
.stomp_koopa:
    mov byte [enemies + di + E_STATE], 2    ; Stationary shell
    mov byte [enemies + di + E_TMR], KICK_GRACE
    jmp .next

.hurt_mario:
    cmp byte [invuln_timer], 0
    jg near .next
    cmp byte [mario_hp], 2
    jb near .die_now
    mov byte [mario_hp], 1
    call SfxHurt
    add dword [mario_y], (16 << 8)
    mov byte [invuln_timer], INVULN_TICKS
    push ax
    mov ax, [tick_counter]  ; blink for exactly 2 real seconds (timer based)
    add ax, INVULN_TICKS
    mov [invuln_until], ax
    pop ax
    jmp .next
.die_now:
    mov byte [death_req], 1 ; enemy death: handled in step 7 (upward jump animation)
    pop cx
    jmp .done

.next:
    add di, ENEMY_SIZE
    pop cx
    dec cx
    jnz near .loop

.done:
    pop di
    pop dx
    pop cx
    pop bx
    pop ax
    ret




; Name: CheckEnemyCollisions
; Purpose: Handles enemy-vs-enemy turnarounds and sliding shell kills (+500 pts)
; Inputs: [bp+4] = byte offset of the current enemy record (pushed by the caller)
; Outputs: None | Registers Changed: None

CheckEnemyCollisions:
    push bp
    mov bp, sp
    push eax
    push edx
    push bx
    push cx
    push si
    push di

    mov di, [bp+4]          ; current enemy
    xor si, si
    mov cx, MAX_ENEMIES
.loop:
    cmp si, di
    je near .next
    cmp byte [enemies + si + E_TYPE], 0
    je near .next
    cmp byte [enemies + si + E_STATE], 0
    je near .next
    ; Ignore already-flattened Goomba
    cmp byte [enemies + si + E_TYPE], 1
    jne near .check_ov
    cmp byte [enemies + si + E_STATE], 2
    je near .next

.check_ov:
    push word [enemies + di + E_XPX]
    push word [enemies + di + E_YPX]
    push 16
    push 16
    push word [enemies + si + E_XPX]
    push word [enemies + si + E_YPX]
    push 16
    push 16
    call CheckRectOverlap
    cmp al, 1
    jne near .next

    ; If current enemy (DI) is a sliding shell, defeat other enemy (SI) +500 pts
    cmp byte [enemies + di + E_STATE], 3
    jne near .turn_both
    mov byte [enemies + si + E_TYPE], 0
    push 500
    call AddScore
    push 500
    push word [enemies + si + E_XPX]
    mov ax, [enemies + si + E_YPX]
    sub ax, 8
    push ax
    call AddPopup
    call SfxStomp
    jmp .next

.turn_both:
    ; Only reverse if SI > DI so a pair turns once per frame
    cmp si, di
    jb near .next
    cmp byte [enemies + si + E_STATE], 3
    je near .next
    ; The enemy on the LEFT walks left and the one on the RIGHT walks right, then
    ; both are pushed apart by the overlap (flipping both blindly made enemies
    ; walking the same way swap directions every frame and "wave" in place).
    mov eax, [enemies + di + E_X]
    mov edx, [enemies + si + E_X]
    cmp eax, edx
    jg near .di_right
    mov byte [enemies + di + E_DIR], 0  ; DI is on the left -> goes left
    mov byte [enemies + si + E_DIR], 1  ; SI is on the right -> goes right
    sub edx, eax                        ; distance (24.8)
    mov eax, 1000h                      ; 16 px
    sub eax, edx                        ; overlap
    jle near .next
    shr eax, 1
    add eax, 80h                        ; half each + 0.5 px margin
    sub [enemies + di + E_X], eax
    add [enemies + si + E_X], eax
    jmp .next
.di_right:
    mov byte [enemies + di + E_DIR], 1  ; DI is on the right -> goes right
    mov byte [enemies + si + E_DIR], 0  ; SI is on the left -> goes left
    sub eax, edx
    mov edx, 1000h
    sub edx, eax
    jle near .next
    shr edx, 1
    add edx, 80h
    add [enemies + di + E_X], edx
    sub [enemies + si + E_X], edx

.next:
    add si, ENEMY_SIZE
    dec cx
    jnz near .loop

    pop di
    pop si
    pop cx
    pop bx
    pop edx
    pop eax
    pop bp
    ret 2


; Name: AwardStompPoints
; Purpose: Awards escalating stomp chain points or 1-UP on 11th+ stomp
; Inputs: None | Outputs: None | Registers Changed: None

AwardStompPoints:
    push ax
    push bx
    xor bx, bx
    mov bl, [stomp_chain]
    cmp bl, 10
    jl near .lookup
    cmp byte [lives], 99
    jge near .inc_chain
    inc byte [lives]
    jmp .inc_chain
.lookup:
    shl bx, 1
    mov ax, [stomp_table + bx]
    push ax
    call AddScore
    push word [stomp_table + bx]    ; pop-up with the points above the stomped enemy
    push word [enemies + di + E_XPX]
    mov ax, [enemies + di + E_YPX]
    sub ax, 8
    push ax
    call AddPopup
.inc_chain:
    inc byte [stomp_chain]
    pop bx
    pop ax
    ret


; Name: KillMario
; Purpose: Initiates STATE_DYING animation (48px leap unless pit death)
; Inputs: [bp+4] = is_pit (1 = pit fall, 0 = enemy/timeout)
; Outputs: None | Registers Changed: None

KillMario:
    push bp
    mov bp, sp
    push ax

    call SfxDeath
    mov al, [bp+4]
    mov [death_is_pit], al
    mov word [mario_vx], 0
    mov word [mario_vy], 0
    cmp al, 1
    je near .set_timer
    mov word [mario_vy], DEATH_JUMP_VEL
.set_timer:
     mov word [state_timer], DEATH_TICKS ; ~1.5 seconds
    mov byte [game_state], STATE_DYING

    pop ax
    pop bp
    ret 2


; Name: TriggerWin
; Purpose: Computes flagpole height bonus (rows 2-3=5000, 4=2000, 5=800,
;          6-7=400, 8+=100) and starts STATE_WIN_SEQ (Sections 5.11, 5.12)
; Inputs: None | Outputs: None | Registers Changed: None

TriggerWin:
    push ax
    push bx

    mov bx, [mario_y + 1]
    add bx, 15              ; feet row = (y_top + height - 1) / 16
    cmp byte [mario_hp], 2
    jb near .feet_row
    add bx, 16              ; Super Mario is 32 px tall
.feet_row:
    shr bx, 4
    mov ax, 5000
    cmp bx, 3
    jle near .award_flag
    mov ax, 2000
    cmp bx, 4
    je near .award_flag
    mov ax, 800
    cmp bx, 5
    je near .award_flag
    mov ax, 400
    cmp bx, 7
    jle near .award_flag
    mov ax, 100

.award_flag:
    mov [win_flag_bonus], ax
    push ax
    call AddScore
    push word [win_flag_bonus]
    call PopupMario
    call SfxWin

    ; Snap Mario onto flagpole column (col 56 = x 896)
    mov dword [mario_x], (896 << 8)
    mov word [mario_vx], 0
    mov word [mario_vy], 0
    mov byte [win_phase], 0
    mov byte [game_state], STATE_WIN_SEQ

    pop bx
    pop ax
    ret






; FIREBALLS (bonus: Fire Mario projectiles that defeat enemies)

