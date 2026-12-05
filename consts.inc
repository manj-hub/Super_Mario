
; Purpose : Screen, tile, key, colour, physics and game-limit constants (EQU only)
; Note    : included by main.asm (single .COM segment, no separate linking)

; CONSTANTS & CONFIGURATION (Appendix A)

SCREEN_W        EQU 320
SCREEN_H        EQU 200
PLAY_H          EQU 192                         ; Bottom 8px reserved black
TILE_SIZE       EQU 16
; ---- Floating block heights (each level has its own raise above the 16 px grid) ----
; Deviation from a pure 16 px grid (see README): bricks / "?" blocks are drawn raised.
; Lower blocks (row 7): FLOAT_DY    = 6  -> bottom 38 px, TOP 54 px above the ground
; Upper ? block (row 4): FLOAT_DY_UP = 12 -> bottom 92 px, TOP 108 px above the ground
;   (38 px of headroom above the bricks for Super Mario, 54 px from brick top to its top)
; The Appendix A.5 jump peaks at 57.75 px (22 frames of GRAVITY from JUMP_VEL), so
; both levels are reachable and can be stood on; Super Mario (32 px) still walks
; under the lower blocks (38 px gap).
FLOAT_DY        EQU 6
FLOAT_DY_UP     EQU 12
ZONE_Y          EQU 84                          ; pixel rows above this belong to the upper level
MAP_COLS        EQU 60
MAP_ROWS        EQU 12
WORLD_W         EQU (MAP_COLS * TILE_SIZE)      ; 960 pixels
MAX_CAM_X       EQU (WORLD_W - SCREEN_W)        ; 640 pixels
VIDEO_SEG       EQU 0A000h

; Game States (Section 5.12 - Indexed Jump Table)
STATE_TITLE     EQU 0
STATE_PLAYING   EQU 1
STATE_PAUSED    EQU 2
STATE_LIFELOST  EQU 3
STATE_WIN       EQU 4
STATE_GAMEOVER  EQU 5
STATE_EXIT      EQU 6
STATE_DYING     EQU 7
STATE_WIN_SEQ   EQU 8

; Scan Codes (Appendix A.3)
KEY_ESC         EQU 01h
KEY_ENTER       EQU 1Ch
KEY_P           EQU 19h
KEY_LSHIFT      EQU 2Ah
KEY_SPACE       EQU 39h
KEY_UP          EQU 48h
KEY_LEFT        EQU 4Bh
KEY_RIGHT       EQU 4Dh
KEY_DOWN        EQU 50h
KEY_X           EQU 2Dh     ; fire a fireball (Fire Mario)
KEY_M           EQU 32h     ; sound on / off

; Tile Codes (Appendix A.2)
T_SKY           EQU 0
T_GROUND        EQU 1
T_BRICK         EQU 2
T_Q_COIN        EQU 3
T_Q_MUSH        EQU 4
T_EMPTY         EQU 5
T_PIPE_TL       EQU 6
T_PIPE_TR       EQU 7
T_PIPE_BL       EQU 8
T_PIPE_BR       EQU 9
T_STAIR         EQU 10
T_COIN          EQU 11
T_FLAG          EQU 12

; VGA Mode 13h Palette Colours
C_BLACK         EQU 0
C_DBLUE         EQU 1       ; Mario Overalls (distinct from sky)
C_GREEN         EQU 2       ; Pipe / Grass
C_RED           EQU 4       ; Mario Hat / Mushroom / Hearts
C_BROWN         EQU 6       ; Ground / Brick / Goomba
C_LGRAY         EQU 7       ; Castle / Shading
C_GRAY          EQU 8       ; Empty block / HUD border
C_BLUE          EQU 9       ; Sky Blue
C_LGREEN        EQU 10      ; Grass / Pipe highlight
C_LRED          EQU 12      ; Brick / Mushroom highlight
C_YELLOW        EQU 14      ; Coin / ? Block / Text
C_WHITE         EQU 15      ; Text / Eyes / Clouds
C_TAN           EQU 42      ; Stair / Skin (Explicitly set in DAC)

; 8.8 Fixed-Point Physics Constants (Appendix A.5, 30 Hz tick)
; Sizes: tile / small Mario / enemy / coin = 16x16 px, Super Mario = 16 wide x 32 tall.
; Largest per-frame step: jump 5.5 px, fall 4 px, run 2.5 px (< 16 px, so no tunnelling).
ACCEL_WALK      EQU 0020h   ; Walk acceleration
ACCEL_BRAKE     EQU 0040h   ; Deceleration when pressing the opposite direction (2x walk)
FRICTION        EQU 0010h   ; Natural ground friction
MAX_WALK_SPD    EQU 0180h   ; 1.5 px/frame
MAX_RUN_SPD     EQU 0280h   ; 2.5 px/frame
GRAVITY         EQU 0040h   ; Gravity per frame
JUMP_VEL        EQU 0FA80h  ; -5.5 px/frame (full jump peak = 57.75 px)
JUMP_CUTOFF     EQU 0FE00h  ; Space released while rising: clamp upward speed to -2 px/frame
MAX_FALL_SPD    EQU 0400h   ; 4 px/frame terminal velocity
STOMP_BOUNCE    EQU 0FD00h  ; -3 px/frame bounce after a stomp
STOMP_BOUNCE_HI EQU 0FB80h  ; -4.5 px/frame bounce when Space is held
DEATH_JUMP_VEL  EQU 0FB00h  ; -5 px/frame -> death hop of about 48 px (47.5 px)

MAX_ENEMIES     EQU 8

; Enemy record (ENEMY_SIZE = 14 bytes): type, state, x, y, speed, direction, timer
;   x and y are 24.8 fixed point (like Mario): the whole-pixel word is at +1 of the dword.
E_TYPE          EQU 0       ; 0 = empty, 1 = Goomba, 2 = Koopa
E_STATE         EQU 1       ; 0 = inactive, 1 = walking, 2 = flat / stationary shell, 3 = sliding shell
E_X             EQU 2       ; dword 24.8
E_XPX           EQU 3       ; whole-pixel x (word)
E_Y             EQU 6       ; dword 24.8
E_YPX           EQU 7       ; whole-pixel y (word)
E_SPD           EQU 10      ; word 8.8 (px/frame)
E_DIR           EQU 12      ; 0 = left, 1 = right
E_TMR           EQU 13      ; flat / grace timer (frames)
ENEMY_SIZE      EQU 14

; Enemy speeds (8.8 fixed point, Appendix A.5, px per frame @ 30 Hz)
GOOMBA_SPD      EQU 0080h   ; 0.5 px/frame
KOOPA_SPD       EQU 00C0h   ; 0.75 px/frame
SHELL_SPD       EQU 0300h   ; 3.0 px/frame sliding shell
MUSH_SPD        EQU 0100h   ; 1.0 px/frame mushroom walk speed
ENEMY_FALL      EQU 0200h   ; 2 px/frame fall step for enemies and the mushroom
KICK_GRACE      EQU 8       ; frames a kicked / stomped shell ignores Mario


; Game speed / timing (TICKS_PER_SEC: 18 = original, 30 = recommended)
TICKS_PER_SEC   EQU 30                          ; game frames per real second
PIT_DIVISOR     EQU (1193182 / TICKS_PER_SEC)   ; PIT channel 0 reload value
INVULN_TICKS    EQU (2 * TICKS_PER_SEC)         ; 2 s blink after being hurt
LIFELOST_TICKS  EQU (2 * TICKS_PER_SEC)         ; 2 s Life-lost screen
WINWALK_TICKS   EQU TICKS_PER_SEC               ; 1 s walk to the castle (72 px at 2.4 px/frame)
DEATH_TICKS     EQU (TICKS_PER_SEC * 3 / 2)     ; 1.5 s death animation
FLAT_TICKS      EQU TICKS_PER_SEC               ; 1 s flat Goomba

; Bonus features: fireballs, score pop-ups, sound 
MAX_FIREBALLS   EQU 2
FB_SPEED        EQU 4       ; px/frame horizontal
FB_GRAV         EQU 0040h   ; 8.8 gravity of a fireball
FB_BOUNCE       EQU 0FD00h  ; -3 px/frame bounce on the ground
FB_MAXFALL      EQU 0400h
MAX_POPUPS      EQU 4
POPUP_TICKS     EQU 24      ; frames a score pop-up stays on screen
