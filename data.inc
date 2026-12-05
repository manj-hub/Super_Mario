
; Purpose : Runtime variables, key table, enemy table and level map  [Modules 3, 7, 9, 11]
; Note    : included by main.asm (single .COM segment, no separate linking)

; Engine Runtime Variables

buf_seg         dw 0
font_seg        dw 0
font_off        dw 0
old_int09_off   dw 0
old_int09_seg   dw 0
old_int1c_off   dw 0
old_int1c_seg   dw 0
tick_counter    dw 0
anim_tick       db 0

game_state      db 0
menu_sel        db 0
state_timer     dw 0
death_is_pit    db 0
win_phase       db 0
win_flag_bonus  dw 0
win_time_bonus  dw 0
win_score_lo    dw 0                ; score before the time bonus (Level Complete screen)
win_score_hi    dw 0

mario_x         dd 0
mario_y         dd 0
mario_vx        dw 0
mario_vy        dw 0
mario_prev_y    dw 0
mario_prev_vy   dw 0
mario_dir       db 1
mario_on_ground db 1
mario_hp        db 1
invuln_timer    db 0                ; remaining blink time (real timer ticks)
invuln_until    dw 0                ; tick_counter value at which blinking ends
clock_last_tick dw 0                ; tick_counter value of the last whole clock second
pause_tick      dw 0                ; tick_counter value when the pause (or last paused frame) began
stomp_chain     db 0
death_req       db 0                ; set during the frame: 1 = normal death, 2 = pit death
flag_req        db 0                ; set during the frame: Mario touched the flag pole
bump_req        db 0                ; set by Mario physics: a block was hit from below
bump_tile       db 0                ; tile code of that block
bump_idx        dw 0                ; map index of that block
land_float      db 0                ; 1 = Mario is landing on a raised (brick/?) tile

camera_x        dw 0
score_lo        dw 0
score_hi        dw 0
coins           db 0
lives           db 3
level_time      dw 300

mush_active     db 0
mush_x          dd 0                ; 24.8 fixed point
mush_y          dd 0                ; 24.8 fixed point
mush_vx         dw 0                ; 8.8 fixed point

stomp_table     dw 100, 200, 400, 500, 800, 1000, 2000, 4000, 5000, 8000
key_table       times 128 db 0

orig_enemies:                           ; type, state, x(24.8), y(24.8), speed(8.8), dir, timer
    db 1, 0
    dd (12 * 16) << 8, (9 * 16) << 8
    dw GOOMBA_SPD
    db 0, 0
    db 1, 0
    dd (18 * 16) << 8, (9 * 16) << 8
    dw GOOMBA_SPD
    db 0, 0
    db 2, 0
    dd (28 * 16) << 8, (9 * 16) << 8
    dw KOOPA_SPD
    db 0, 0
    db 1, 0
    dd (34 * 16) << 8, (9 * 16) << 8
    dw GOOMBA_SPD
    db 0, 0
    db 2, 0
    dd (44 * 16) << 8, (9 * 16) << 8
    dw KOOPA_SPD
    db 0, 0
    db 1, 0
    dd (48 * 16) << 8, (9 * 16) << 8
    dw GOOMBA_SPD
    db 0, 0
    times (MAX_ENEMIES - 6) * ENEMY_SIZE db 0   ; unused slots

enemies         times (MAX_ENEMIES * ENEMY_SIZE) db 0

; 60 x 12 Level Map (Added early coins in Cols 5-7 so coins are visible on screen 1)
orig_map:
    times 60 db 0                                   ; Row 0: HUD
    times 60 db 0                                   ; Row 1
    db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,12,0,0,0 ; Row 2
    db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,12,0,0,0 ; Row 3
    db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,12,0,0,0 ; Row 4
    db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,12,0,0,0 ; Row 5
    db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,11,11,11,11,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,11,11,11,0,0,0,0,0,0,0,0,0,10,0,0,12,0,0,0 ; Row 6
    db 0,0,0,0,0,0,0,0,0,4,0,0,0,2,3,2,3,2,0,0, 0,0,0,0,0,0,0,0,0,0,2,3,2,0,0,6,7,0,2,2, 2,0,0,0,0,0,2,2,2,0,0,0,10,10,0,0,12,0,0,0 ; Row 7
    db 0,0,0,0,0,11,11,11,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,6,7,0,0,11,11,11,0,0,8,9,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,10,10,10,0,0,12,0,0,0 ; Row 8
    db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,8,9,0,0,0,0,0,0,0,8,9,0,0,0, 0,0,0,0,0,0,0,0,0,0,10,10,10,10,0,0,10,0,0,0 ; Row 9
    db 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 ; Row 10
    db 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 ; Row 11

working_map     times (MAP_COLS * MAP_ROWS) db 0

orig_map2:                               ; Level 2 (60 x 12 tiles)
    times 60 db 0                                   ; Row 0
    times 60 db 0                                   ; Row 1
    db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,12,0,0,0 ; Row 2
    db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,12,0,0,0 ; Row 3
    db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,12,0,0,0 ; Row 4
    db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,12,0,0,0 ; Row 5
    db 0,0,0,0,0,0,0,0,0,0,0,0,11,11,11,0,0,0,0,0, 0,0,0,0,0,0,0,11,11,11,0,0,0,0,0,0,0,0,0,0, 11,11,11,0,0,0,0,0,0,0,0,0,0,10,0,0,12,0,0,0 ; Row 6
    db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,3,2,3, 6,7,0,0,2,4,2,0,0,0,2,2,2,0,0,0,0,6,7,0, 0,0,0,0,0,2,3,2,0,0,0,0,10,10,0,0,12,0,0,0 ; Row 7
    db 0,0,0,11,11,11,0,6,7,0,0,0,0,0,0,0,0,0,0,0, 8,9,0,0,0,0,0,0,0,0,0,11,11,6,7,0,0,8,9,0, 0,0,0,0,0,0,0,0,0,0,0,10,10,10,0,0,12,0,0,0 ; Row 8
    db 0,0,0,0,0,0,0,8,9,0,0,0,0,0,0,0,0,0,0,0, 8,9,0,0,0,0,0,0,0,0,0,0,0,8,9,0,0,8,9,0, 0,0,0,0,0,0,0,0,0,0,10,10,10,10,0,0,10,0,0,0 ; Row 9
    db 1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,1,1,1,1,1, 1,1,1,1,1,1,1,0,0,0,1,1,1,1,1,1,1,1,1,1, 0,0,0,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1 ; Row 10
    db 1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,1,1,1,1,1, 1,1,1,1,1,1,1,0,0,0,1,1,1,1,1,1,1,1,1,1, 0,0,0,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1 ; Row 11

orig_enemies2:                          ; Level 2: type, state, x(24.8), y(24.8), speed(8.8), dir, timer
    db 1, 0
    dd (10 * 16) << 8, (9 * 16) << 8
    dw GOOMBA_SPD
    db 0, 0
    db 1, 0
    dd (17 * 16) << 8, (9 * 16) << 8
    dw GOOMBA_SPD
    db 0, 0
    db 2, 0
    dd (23 * 16) << 8, (9 * 16) << 8
    dw KOOPA_SPD
    db 0, 0
    db 1, 0
    dd (31 * 16) << 8, (9 * 16) << 8
    dw GOOMBA_SPD
    db 0, 0
    db 2, 0
    dd (36 * 16) << 8, (9 * 16) << 8
    dw KOOPA_SPD
    db 0, 0
    db 1, 0
    dd (44 * 16) << 8, (9 * 16) << 8
    dw GOOMBA_SPD
    db 0, 0
    db 2, 0
    dd (49 * 16) << 8, (9 * 16) << 8
    dw KOOPA_SPD
    db 0, 0
    times (MAX_ENEMIES - 7) * ENEMY_SIZE db 0   ; unused slots

; Bonus features 
level_num       db 1                ; 1 or 2
snd_on          db 1                ; 1 = sound enabled (M toggles)
snd_frames      db 0                ; frames left of the current sound effect
snd_div         dw 0                ; current PIT channel 2 divisor
snd_step        dw 0                ; divisor change per frame (pitch sweep)
hi_lo           dw 0                ; saved high score (hi_lo and hi_hi must stay together:
hi_hi           dw 0                ; they are read from / written to MARIO.HI as 4 bytes)
new_hi          db 0                ; 1 = this game beat the saved high score
hi_name         db 'MARIO.HI', 0
mush_type       db 0                ; 0 = mushroom, 1 = fire flower
fire_prev       db 0                ; Fire key was down in the previous frame
fb_active       times MAX_FIREBALLS db 0
fb_dir          times MAX_FIREBALLS db 0
fb_x            times MAX_FIREBALLS dw 0
fb_y            times MAX_FIREBALLS dd 0    ; 24.8
fb_vy           times MAX_FIREBALLS dw 0    ; 8.8
pop_timer       times MAX_POPUPS db 0
pop_x           times MAX_POPUPS dw 0
pop_y           times MAX_POPUPS dw 0
pop_val         times MAX_POPUPS dw 0
