
; EL2003 - Computer Organization and Assembly Language | Fall 2026
; Project: Super Mario Engine (16-bit Real Mode .COM Executable)
; Target: NASM (-f bin) + DOSBox v0.74-3


; File    : main.asm - entry point, main loop, state table and %include list of all modules
; Build   : (inside src\) nasm -f bin main.asm -o MARIO.COM        Run: MARIO.COM in DOSBox
; Controls: Left/Right = walk, Left Shift = run, Space = jump (tap = hop, hold = full
;           jump; holding Space on a stomp = higher bounce), X = fireball (Fire Mario),
;           P = pause, M = sound on/off, Esc = menu, Up/Down + Enter = menu
; Memory  : the 64000-byte off-screen frame buffer lives in segment CS+1000h, the free
;           64 KB block above the program (no memory resize / allocation is done);
;           it is cleared with REP STOSW and copied to A000h with REP MOVSW.
; Frame   : 30 Hz. Order: 1 timer wait, 2 keys (ISR), 3 Mario, 4 enemies + items,
;           5 collisions, 6 clock + invulnerability, 7 death + flag, 8 camera,
;           9 draw, 10 flip.
; Notes   : (documented deviations)
;           - 386 instructions / registers are used (CPU 386, EAX, movzx/movsx,
;             jcc near); Mario, enemies and the mushroom use 24.8 positions with
;             8.8 velocities.
;           - Bricks and ? blocks are drawn raised off the 16 px grid (FLOAT_DY,
;             FLOAT_DY_UP, ZONE_Y) so that Mario can jump onto them with the
;             Appendix A.5 jump (57.75 px); GetTileAtPixel looks them up.
;           - Extra: Mario can stand on bricks / ? / used blocks; two touching
;             enemies turn apart and are pushed apart; a wall hit stops Mario flush.
;           - Only one mushroom / fire flower can be active at a time.
; Bonus   : - Sound effects on the PC speaker (PIT channel 2): jump, coin, brick, stomp,
;             power-up, fireball, hurt, death, win and a hurry warning (M = mute).
;           - Walking animation (small, Super and Fire Mario).
;           - Second level (WORLD 1-2): ENTER on the Level Complete screen of level 1.
;           - Saved high score in MARIO.HI (4 bytes, current directory), shown on the
;             title and Game Over screens.
;           - Fire flower: a ? mushroom block hit by Super Mario gives a flower; Fire
;             Mario shoots up to 2 bouncing fireballs with X that defeat enemies.
;           - Score pop-ups above the action (stomps, kicks, blocks, power-ups, flag).
;           - Hurry: the TIME in the HUD blinks red below 100 with a warning beep.


BITS 16
CPU 386
ORG 100h

; Constants first (EQU only, no bytes emitted) 
%include "consts.inc"


; ENTRY POINT & STATE MACHINE JUMP TABLE (Module 14)

; Name: start
; Purpose: Program entry: sets up segments and stack, the off-screen buffer
;          segment (CS+1000h), video mode 13h, palette/font, interrupt
;          handlers, then enters MainLoop
; Inputs: None (DOS entry) | Outputs: None (never returns; exits through ExitProgram) | Registers Changed: All (entry point)

start:
    cld
    mov ax, cs
    add ax, 1000h
    mov [buf_seg], ax

    call InstallInterrupts
    call SetVideoMode13h
    call InitPaletteAndFont
    call LoadHighScore              ; saved high score from MARIO.HI (0 if none)

    mov byte [game_state], STATE_TITLE
    mov byte [menu_sel], 0


; Name: MainLoop
; Purpose: Main game loop: waits for one timer tick, then calls the handler of
;          the current game state through StateTable (steps 1, 9 and 10 of the
;          frame order)
; Inputs: None | Outputs: None | Registers Changed: AX, BX (loop never returns)

MainLoop:
    movzx bx, byte [game_state]
    cmp bx, STATE_EXIT
    je near ExitProgram
    cmp bx, 8
    ja near ExitProgram

    call WaitTick
    call UpdateSound                ; sound effect sweep / M = mute

    movzx bx, byte [game_state]
    shl bx, 1
    call [StateTable + bx]
    jmp MainLoop


; Name: ExitProgram
; Purpose: Restores the keyboard / timer vectors and the PIT rate, returns to
;          text mode and terminates to DOS (INT 21h AH=4Ch)
; Inputs: None | Outputs: None (does not return) | Registers Changed: AX

ExitProgram:
    call SaveHighScore              ; keep a new high score even when quitting from a game
    call SpeakerOff
    call RestoreInterrupts
    call SetTextMode
    mov ax, 4C00h
    int 21h

StateTable:
    dw DoTitle              ; 0: STATE_TITLE
    dw DoPlaying            ; 1: STATE_PLAYING
    dw DoPaused             ; 2: STATE_PAUSED
    dw DoLifeLost           ; 3: STATE_LIFELOST
    dw DoWin                ; 4: STATE_WIN
    dw DoGameOver           ; 5: STATE_GAMEOVER
    dw ExitProgram          ; 6: STATE_EXIT
    dw DoDying              ; 7: STATE_DYING
    dw DoWinSeq             ; 8: STATE_WIN_SEQ


; Name: DoTitle
; Purpose: State wrapper for STATE_TITLE: update, render, flip
; Inputs: None | Outputs: None | Registers Changed: None

DoTitle:
    call UpdateTitle
    call RenderTitle
    call FlipBuffer
    ret


; Name: DoPlaying
; Purpose: State wrapper for STATE_PLAYING: update, render, flip
; Inputs: None | Outputs: None | Registers Changed: None

DoPlaying:
    call UpdatePlaying
    call RenderPlaying
    call FlipBuffer
    ret


; Name: DoPaused
; Purpose: State wrapper for STATE_PAUSED: update, render world plus overlay,
;          flip
; Inputs: None | Outputs: None | Registers Changed: None

DoPaused:
    call UpdatePaused
    call RenderPlaying
    call DrawPauseOverlay
    call FlipBuffer
    ret


; Name: DoLifeLost
; Purpose: State wrapper for STATE_LIFELOST: timer screen update, render, flip
; Inputs: None | Outputs: None | Registers Changed: None

DoLifeLost:
    call UpdateTimerScreen
    call RenderLifeLost
    call FlipBuffer
    ret


; Name: DoWin
; Purpose: State wrapper for STATE_WIN (Level Complete screen): update,
;          render, flip
; Inputs: None | Outputs: None | Registers Changed: None

DoWin:
    call UpdateEndScreen
    call RenderWin
    call FlipBuffer
    ret


; Name: DoGameOver
; Purpose: State wrapper for STATE_GAMEOVER: update, render, flip
; Inputs: None | Outputs: None | Registers Changed: None

DoGameOver:
    call UpdateEndScreen
    call RenderGameOver
    call FlipBuffer
    ret


; Name: DoDying
; Purpose: State wrapper for STATE_DYING: death animation update, render, flip
; Inputs: None | Outputs: None | Registers Changed: None

DoDying:
    call UpdateDying
    call RenderPlaying
    call FlipBuffer
    ret


; Name: DoWinSeq
; Purpose: State wrapper for STATE_WIN_SEQ (pole slide and castle walk):
;          update, render, flip
; Inputs: None | Outputs: None | Registers Changed: None

DoWinSeq:
    call UpdateWinSeq
    call RenderPlaying
    call FlipBuffer
    ret



; MODULE FILES - all code is included before any data
; (the .COM is one segment, so execution must never fall into data)

%include "isr.inc"
%include "graphics.inc"
%include "states.inc"
%include "physics.inc"
%include "items.inc"
%include "enemies.inc"
%include "camera.inc"
%include "render.inc"
%include "screens.inc"

; Data last, so execution can never fall into it 
%include "assets.inc"
%include "data.inc"
