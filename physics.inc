
; Purpose : Mario movement, physics and tile collision  [Modules 9, 10]
; Note    : included by main.asm (single .COM segment, no separate linking)

; MARIO PHYSICS & TILE COLLISION (Modules 9 & 10)

; Name: UpdateMarioPhysics
; Purpose: Frame step 3: Mario input, velocity, variable jump, leading-edge
;          horizontal collision and vertical floor / ceiling collision. Block
;          hits, flag touch and pit fall are only recorded (bump_req,
;          flag_req, death_req) and handled in the later frame steps
; Inputs: None | Outputs: None | Registers Changed: None

UpdateMarioPhysics:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push eax

    ; Record previous frame Y and VY for accurate stomp verification (Sec 5.6)
    mov ax, [mario_y + 1]
    mov [mario_prev_y], ax
    mov ax, [mario_vy]
    mov [mario_prev_vy], ax

    ; Speed cap (Walk vs Run with Left Shift)
    mov cx, MAX_WALK_SPD
    cmp byte [key_table + KEY_LSHIFT], 1
    jne near .horiz_input
    mov cx, MAX_RUN_SPD

.horiz_input:
    mov ax, [mario_vx]
    cmp byte [key_table + KEY_LEFT], 1
    je near .accel_left
    cmp byte [key_table + KEY_RIGHT], 1
    je near .accel_right

    ; Friction toward 0
    cmp ax, 0
    je near .apply_x
    jg near .fric_pos
    add ax, FRICTION
    cmp ax, 0
    jle near .apply_x
    xor ax, ax
    jmp .apply_x
.fric_pos:
    sub ax, FRICTION
    cmp ax, 0
    jge near .apply_x
    xor ax, ax
    jmp .apply_x

.accel_left:
    mov byte [mario_dir], 0
    ; Apply stronger braking if currently moving right (vx > 0)
    cmp ax, 0
    jle near .norm_left
    sub ax, ACCEL_BRAKE
    jmp .clamp_left
.norm_left:
    sub ax, ACCEL_WALK
.clamp_left:
    neg cx
    cmp ax, cx
    jge near .apply_x
    mov ax, cx
    jmp .apply_x

.accel_right:
    mov byte [mario_dir], 1
    ; Apply stronger braking if currently moving left (vx < 0)
    cmp ax, 0
    jge near .norm_right
    add ax, ACCEL_BRAKE
    jmp .clamp_right
.norm_right:
    add ax, ACCEL_WALK
.clamp_right:
    cmp ax, cx
    jle near .apply_x
    mov ax, cx

.apply_x:
    mov [mario_vx], ax
    movsx eax, ax
    add [mario_x], eax

    ; Clamp left camera edge & right world edge
    mov bx, [mario_x + 1]
    cmp bx, [camera_x]
    jge near .chk_right_edge
    movzx eax, word [camera_x]
    shl eax, 8
    mov [mario_x], eax
    mov word [mario_vx], 0
.chk_right_edge:
    mov bx, [mario_x + 1]
    cmp bx, WORLD_W - 16
    jle near .horiz_tile_col
    mov dword [mario_x], (WORLD_W - 16) << 8
    mov word [mario_vx], 0

.horiz_tile_col:
    ; Leading edge X: right edge (x+13) if moving right, left edge (x+2) if left
    mov di, [mario_x + 1]
    add di, 13
    cmp word [mario_vx], 0
    jg near .got_lead_x
    jl near .lead_left
    cmp byte [mario_dir], 1
    je near .got_lead_x
.lead_left:
    mov di, [mario_x + 1]
    add di, 2
.got_lead_x:
    ; Check upper body (y+4) and lower body (y+12, plus y+26 for Super Mario)
    mov dx, [mario_y + 1]
    add dx, 4
    push di
    push dx
    call CheckHorizPoint
    cmp byte [game_state], STATE_PLAYING
    jne near .done_phys

    mov dx, [mario_y + 1]
    add dx, 12
    push di
    push dx
    call CheckHorizPoint
    cmp byte [game_state], STATE_PLAYING
    jne near .done_phys

    cmp byte [mario_hp], 2
    jb near .vert_input
    mov dx, [mario_y + 1]
    add dx, 26
    push di
    push dx
    call CheckHorizPoint
    cmp byte [game_state], STATE_PLAYING
    jne near .done_phys

.vert_input:
    cmp byte [key_table + KEY_SPACE], 1
    jne near .var_jump
    cmp byte [mario_on_ground], 1
    jne near .gravity
    mov word [mario_vy], JUMP_VEL
    call SfxJump
    mov byte [mario_on_ground], 0
    jmp .gravity

.var_jump:
    ; Variable jump height (Sec 5.2): Space released while rising -> cut the
    ; upward speed to JUMP_CUTOFF. A tap = small hop, holding = full jump.
    mov ax, [mario_vy]
    cmp ax, JUMP_CUTOFF
    jge near .gravity
    mov word [mario_vy], JUMP_CUTOFF

.gravity:
    mov ax, [mario_vy]
    add ax, GRAVITY
    cmp ax, MAX_FALL_SPD
    jle near .apply_y
    mov ax, MAX_FALL_SPD
.apply_y:
    mov [mario_vy], ax
    movsx eax, ax
    add [mario_y], eax

    ; Check pit fall (y >= 192)
    mov bx, [mario_y + 1]
    cmp bx, PLAY_H
    jl near .vert_tile_col
    mov byte [death_req], 2 ; pit death (no upward jump), handled in step 7
    jmp .done_phys

.vert_tile_col:
    mov byte [mario_on_ground], 0
    mov cx, 16
    cmp byte [mario_hp], 2
    jb near .chk_dir_y
    mov cx, 32

.chk_dir_y:
    cmp word [mario_vy], 0
    jl near .moving_up

    ; Moving down: check both left foot (x+3) and right foot (x+12)
    mov bx, [mario_y + 1]
    add bx, cx
    mov ax, [mario_x + 1]
    add ax, 3
    push ax
    push bx
    call GetTileAtPixel
    cmp al, T_COIN
    je near .f2_check       ; coins are collected in step 5 (CollectCoinsOverlap)
.f1_flag:
    cmp al, T_FLAG
    jne near .f1_solid
    mov byte [flag_req], 1  ; flag pole touched: handled in step 7
    jmp .done_phys
.f1_solid:
    mov byte [land_float], 0
    cmp al, T_BRICK
    jl near .f1_chk
    cmp al, T_EMPTY
    jg near .f1_chk
    mov byte [land_float], 1    ; raised brick / ? / used block: Mario can stand on it
.f1_chk:
    push ax
    call IsSolidTile
    cmp al, 1
    je near .land_on_tile

.f2_check:
    mov ax, [mario_x + 1]
    add ax, 12
    push ax
    push bx
    call GetTileAtPixel
    cmp al, T_COIN
    je near .done_phys      ; coins are collected in step 5 (CollectCoinsOverlap)
.f2_flag:
    cmp al, T_FLAG
    jne near .f2_solid
    mov byte [flag_req], 1  ; flag pole touched: handled in step 7
    jmp .done_phys
.f2_solid:
    mov byte [land_float], 0
    cmp al, T_BRICK
    jl near .f2_chk
    cmp al, T_EMPTY
    jg near .f2_chk
    mov byte [land_float], 1
.f2_chk:
    push ax
    call IsSolidTile
    cmp al, 1
    jne near .done_phys

.land_on_tile:
    mov bx, [mario_y + 1]
    add bx, cx
    cmp byte [land_float], 0
    je near .land_grid
    mov dx, FLOAT_DY        ; raised tile: its top is DY above the grid line
    cmp bx, ZONE_Y
    jge near .land_dy
    mov dx, FLOAT_DY_UP
.land_dy:
    add bx, dx
    and bx, 0FFF0h
    sub bx, dx
    jmp .land_set
.land_grid:
    and bx, 0FFF0h
.land_set:
    sub bx, cx
    movzx eax, bx
    shl eax, 8
    mov [mario_y], eax
    mov word [mario_vy], 0
    mov byte [mario_on_ground], 1
    mov byte [stomp_chain], 0
    jmp .done_phys

.moving_up:
    ; Test head at centre (x + 8, y)
    mov ax, [mario_x + 1]
    add ax, 8
    mov bx, [mario_y + 1]
    push ax
    push bx
    call GetTileAtPixel
    cmp al, T_COIN
    je near .done_phys      ; coin tile is not solid (collected in step 5)
.head_solid:
    mov dl, al              ; Save tile code in DL
    push ax
    call IsSolidTile
    cmp al, 1
    jne near .done_phys

    mov [bump_tile], dl     ; block hit from below: handled in step 5
    mov [bump_idx], si
    mov byte [bump_req], 1

    mov bx, [mario_y + 1]
    cmp dl, T_BRICK
    jl near .snap_grid
    cmp dl, T_EMPTY
    jg near .snap_grid
    mov cx, FLOAT_DY        ; raised block: snap head to its real bottom edge
    cmp bx, ZONE_Y
    jge near .bump_dy
    mov cx, FLOAT_DY_UP
.bump_dy:
    add bx, cx
    and bx, 0FFF0h
    add bx, 16
    sub bx, cx
    jmp .snap_done
.snap_grid:
    and bx, 0FFF0h
    add bx, 16
.snap_done:
    movzx eax, bx
    shl eax, 8
    mov [mario_y], eax
    mov word [mario_vy], 0

.done_phys:
    pop eax
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret



; Name: CheckHorizPoint
; Purpose: Helper for horizontal collision at a specific (x, y) test point
; Inputs: [bp+6]=px, [bp+4]=py | Outputs: None | Registers Changed: None

CheckHorizPoint:
    push bp
    mov bp, sp
    push ax
    push bx
    push si
    push eax

    push word [bp+6]
    push word [bp+4]
    call GetTileAtPixel
    cmp al, T_COIN
    je near .done           ; coins are collected in step 5 (CollectCoinsOverlap)
.chk_flag:
    cmp al, T_FLAG
    jne near .chk_solid
    mov byte [flag_req], 1  ; flag pole touched: handled in step 7
    jmp .done
.chk_solid:
    push ax
    call IsSolidTile
    cmp al, 1
    jne near .done

    ; Push Mario out of the wall: snap his leading edge flush against the tile
    ; (at high speed, undoing the whole step would leave a visible gap)
    movsx eax, word [mario_vx]
    cmp eax, 0
    je near .wall_stop
    jl near .snap_left
    movzx eax, word [bp+6]
    and eax, 0FFF0h
    sub eax, 14             ; right edge (x+13) just left of the tile
    jmp .snap_store
.snap_left:
    movzx eax, word [bp+6]
    and eax, 0FFF0h
    add eax, 14             ; left edge (x+2) just right of the tile
.snap_store:
    shl eax, 8
    mov [mario_x], eax
.wall_stop:
    mov word [mario_vx], 0

.done:
    pop eax
    pop si
    pop bx
    pop ax
    pop bp
    ret 4
