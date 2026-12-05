
; Purpose : Camera scrolling and tile lookup helpers  [Modules 3, 6]
; Note    : included by main.asm (single .COM segment, no separate linking)

; CAMERA & MAP HELPERS (Modules 3 & 6)

; Name: UpdateCamera
; Purpose: Scrolls the camera to keep Mario at x=160 on screen, clamped to the
;          level (0..640) and never scrolling back; also keeps Mario inside
;          the left wall
; Inputs: mario_x, camera_x | Outputs: camera_x, mario_x | Registers Changed: None

UpdateCamera:
    push ax
    mov ax, [mario_x + 1]
    sub ax, [camera_x]
    cmp ax, 160
    jle near .ret
    mov ax, [mario_x + 1]
    sub ax, 160
    cmp ax, MAX_CAM_X
    jle near .chk_inc
    mov ax, MAX_CAM_X
.chk_inc:
    cmp ax, [camera_x]
    jle near .ret
    mov [camera_x], ax
.ret:
    pop ax
    ret


; Name: GetTileAtPixel
; Purpose: Returns tile code and working_map index at world pixel (px, py)
; Inputs: [bp+6]=px, [bp+4]=py
; Outputs: AL = tile_code, SI = map_index
; Registers Changed: AL, SI

GetTileAtPixel:
    push bp
    mov bp, sp
    push bx
    push cx
    push dx

    mov cx, [bp+6]          ; px
    mov bx, [bp+4]          ; py
    sar cx, 4               ; col = px / 16
    cmp cx, 0
    jl near .oob
    cmp cx, MAP_COLS
    jge near .oob

    ; 1) Floating tiles (brick / ? / used) are drawn FLOAT_DY px higher than
    ;    their grid cell, so look up the cell at (py + FLOAT_DY) first.
    mov dx, bx
    cmp bx, ZONE_Y
    jl near .up_zone
    add dx, FLOAT_DY
    jmp .zone_done
.up_zone:
    add dx, FLOAT_DY_UP
.zone_done:
    sar dx, 4
    cmp dx, 0
    jl near .normal
    cmp dx, MAP_ROWS
    jge near .normal
    mov si, dx
    imul si, MAP_COLS
    add si, cx
    mov al, [working_map + si]
    cmp al, T_BRICK
    jl near .normal
    cmp al, T_EMPTY
    jle near .done          ; floating tile found at the raised position

.normal:
    ; 2) Normal grid lookup
    sar bx, 4               ; row = py / 16
    cmp bx, 0
    jl near .oob
    cmp bx, MAP_ROWS
    jge near .oob
    mov si, bx
    imul si, MAP_COLS
    add si, cx
    mov al, [working_map + si]
    cmp al, T_BRICK
    jl near .done
    cmp al, T_EMPTY
    jg near .done
    xor al, al              ; floating tile was moved up: its old cell is empty sky
    jmp .done
.oob:
    xor al, al
    xor si, si
.done:
    pop dx
    pop cx
    pop bx
    pop bp
    ret 4


; Name: IsSolidTile
; Purpose: Tells whether a tile code is solid (every code from T_GROUND to
;          T_STAIR: ground, bricks, ? blocks, used blocks, pipes, stairs)
; Inputs: [bp+4] = tile code | Outputs: AL = 1 solid, 0 not solid | Registers Changed: AL

IsSolidTile:
    push bp
    mov bp, sp
    mov al, [bp+4]
    cmp al, T_GROUND
    jl near .no
    cmp al, T_STAIR
    jg near .no
    mov al, 1
    pop bp
    ret 2
.no:
    xor al, al
    pop bp
    ret 2
