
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

