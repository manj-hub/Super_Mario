
## Graphics and memory choices
- **Video:** VGA Mode 13h (320 x 200, 256 colours), video segment 0A000h. Colour 42 (tan) is programmed into the VGA DAC; every other colour comes from the default palette.
- **Frame buffer:** the 64,000-byte off-screen buffer lives in segment CS+1000h, the free 64 KB block above the program. No memory resize or allocation call is made. `ClearBuffer` clears it with REP STOSW (the bottom 8 scan lines stay black) and `FlipBuffer` copies it to 0A000h with REP MOVSW once per timer tick, so the picture never flickers.
- **Primitives:** `PutPixel`, `FillRect` and `DrawSprite` take their parameters on the stack and clip on all four screen edges. Colour index 0 is transparent in sprites.
- **Sprites:** one byte per pixel, 16 x 16 (16 x 32 for Super and Fire Mario). `DrawSprite` flags: bit 0 = mirror horizontally, bits 8-15 = height (0 means 16).
- **Text and numbers:** `DrawChar` and `DrawString` use the BIOS 8x8 ROM font. `DrawNumber` converts a 32-bit value to decimal by repeated division by 10, pushing the remainders on the stack and popping them in reverse order.
- **Scrolling tiles:** `DrawVisibleMap` starts at column camera_x / 16 and shifts the picture by -(camera_x mod 16) pixels, so the world scrolls one pixel at a time. Bricks and "?" blocks are drawn raised above the 16-pixel grid (see Deviations).


## Interrupts, timing and physics
- **Keyboard:** `KeyboardISR` replaces INT 09h. It reads port 60h, ignores the E0h prefix byte, and keeps a 128-byte `key_table` (1 = held, bit 7 of the scan code = release), so Left, Right, Shift and Space work together. It sends the end-of-interrupt (OUT 20h, 20h) and ends with IRET.
- **Timer:** `TimerISR` hooks INT 1Ch, increments `tick_counter` and chains to the original handler. PIT channel 0 is reprogrammed to 30 Hz, and `WaitTick` makes the main loop run exactly one frame per tick, so the speed is the same on every PC. The one-second game clock is derived from the tick counter.
- **Vectors:** the old INT 09h and INT 1Ch vectors are saved with INT 21h AH=35h and restored with AH=25h; every exit leaves through `ExitProgram`, which also restores the timer rate and text mode.
- **Sound (bonus):** PC speaker through PIT channel 2 (port 61h); M turns sound on and off.
- **Physics:** Mario's velocity is 8.8 fixed point and his position 24.8 fixed point, using the constants of Appendix A.5 (walk/run limits, friction, gravity, jump, variable jump height, stomp bounce). Horizontal collision uses the leading edge, vertical collision tests feet and head, and block hits, pit falls and the flag are only recorded and handled later in the frame.
- **Camera:** follows Mario once he passes screen x = 160, is clamped to 0..640 and never scrolls back.
- **Scoring:** `AddScore` adds to a 32-bit score (ADD/ADC) and clamps it at 999,999; `AddCoin` gives a life at 100 coins.

## Deviations from the manual
- 386 instructions and 32-bit registers are used (`CPU 386`); positions are 24.8 fixed point, velocities 8.8.
- Bricks and "?" blocks are drawn raised above the 16 px grid (FLOAT_DY, FLOAT_DY_UP, ZONE_Y) so that Mario can jump onto them with the Appendix A.5 jump; `GetTileAtPixel` accounts for this.
- Mario can stand on bricks, "?" blocks and used blocks; touching enemies turn apart and are pushed apart.
- Only one mushroom or fire flower can be active at a time.



## Game states
The game is driven by a state variable and a jump table (`StateTable` in `main.asm`).
- **TITLE:** Up/Down moves the highlight, Enter on START begins the game, Enter on EXIT or Esc leaves to DOS.
- **PLAYING:** runs the frame order of Section 5.13. P pauses, Esc returns to the title, Mario's death goes to DYING and touching the flag goes to WIN SEQUENCE.
- **PAUSED:** everything is frozen and "PAUSED" is drawn over the picture; P resumes, Esc returns to the title.
- **DYING:** death animation (about 1.5 s), then LIFE LOST if lives remain or GAME OVER if not.
- **LIFE LOST:** shows the lives left for about 2 s, resets the level and returns to PLAYING.
- **WIN SEQUENCE:** Mario slides down the pole and walks to the castle, then LEVEL COMPLETE.
- **LEVEL COMPLETE:** shows score, coins and the time bonus (time left x 50); Enter returns to the title (Enter on level 1 can also continue to level 2).
- **GAME OVER:** shows the final score; Enter returns to the title.
- **EXIT:** restores the vectors and the timer rate, returns to text mode and exits to DOS.

## Bonus features
- Sound effects on the PC speaker (jump, coin, brick, stomp, power-up, fireball, hurt, death, win, hurry warning); M = mute.
- Walking animation for Small, Super and Fire Mario.
- Second level (WORLD 1-2).
- Saved high score in MARIO.HI, shown on the title and Game Over screens.
- Fire flower with up to 2 bouncing fireballs (X key).
- Score pop-ups above the action.
- "Hurry": the TIME in the HUD blinks red below 100 with a warning beep.

## Known limitations
- The game was tested in DOSBox only, not on real hardware.
- Only one mushroom or fire flower can be active at a time.
- Only two levels exist and the world name on the HUD is fixed text.
