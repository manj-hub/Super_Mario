

; Purpose : Keyboard ISR (INT 09h) and timer ISR (INT 1Ch)  [Modules 7, 8]
;           plus PC-speaker sound effects [bonus]
; Note    : included by main.asm (single .COM segment, no separate linking)

; INTERRUPT HANDLERS (Modules 7 & 8)

; Name: InstallInterrupts
; Purpose: Saves old INT 09h and INT 1Ch vectors and installs custom ISRs
; Inputs: None | Outputs: None | Registers Changed: None

InstallInterrupts:
    push ax
    push bx
    push dx
    push es

        cli
mov ax, 3509h
    int 21h
    mov [old_int09_off], bx
    mov [old_int09_seg], es

    mov ax, 351Ch
    int 21h
    mov [old_int1c_off], bx
    mov [old_int1c_seg], es

    push ds
    mov dx, KeyboardISR
    mov ax, 2509h
    int 21h
    mov dx, TimerISR
    mov ax, 251Ch
    int 21h
    pop ds

    mov ax, PIT_DIVISOR
    call SetTimerRate                   ; speed the timer up 

    sti
    pop es
    pop dx
    pop bx
    pop ax
    ret


; Name: SetTimerRate
; Purpose: Reprograms PIT channel 0 so INT 08h/1Ch fires at 1193182/AX Hz
; Inputs: AX = divisor (0 = 65536 = default 18.2 Hz) | Outputs: None
; Registers Changed: None

SetTimerRate:
    push ax
    push bx
    mov bx, ax
    mov al, 36h                         ; channel 0, lo/hi byte, mode 3
    out 43h, al
    mov al, bl
    out 40h, al                         ; low byte
    mov al, bh
    out 40h, al                         ; high byte
    pop bx
    pop ax
    ret


; Name: RestoreInterrupts
; Purpose: Restores original BIOS INT 09h and INT 1Ch interrupt vectors
; Inputs: None | Outputs: None | Registers Changed: None

RestoreInterrupts:
    push ax
    push dx
    push ds

    
    xor ax, ax
    call SetTimerRate                   ; back to the default 18.2 Hz timer

    mov dx, [cs:old_int09_off]
    mov ds, [cs:old_int09_seg]
    mov ax, 2509h
    int 21h

    mov dx, [cs:old_int1c_off]
    mov ds, [cs:old_int1c_seg]
    mov ax, 251Ch
    int 21h

    pop ds
    pop dx
    pop ax
    ret


; Name: KeyboardISR
; Purpose: Custom INT 09h handler updating key_table[128] on make/break codes
; Inputs: Port 60h | Outputs: key_table | Registers Changed: None

KeyboardISR:
    push ax
    push bx
    push ds

    mov ax, cs
    mov ds, ax

    in al, 60h
    cmp al, 0E0h
    je near .eoi

    xor bx, bx
    mov bl, al
    and bx, 007Fh
    test al, 80h
    jnz near .released
    mov byte [key_table + bx], 1
    jmp .eoi
.released:
    mov byte [key_table + bx], 0

.eoi:
    mov al, 20h
    out 20h, al

    pop ds
    pop bx
    pop ax
    iret



; Name: TimerISR & WaitTick
; Purpose: TimerISR counts INT 1Ch ticks (PIT channel 0 is reprogrammed to
;          TICKS_PER_SEC = 30 Hz) and chains to the old handler; WaitTick
;          paces the main loop to one frame per tick
; Inputs: None | Outputs: tick_counter | Registers Changed: None

TimerISR:
    inc word [cs:tick_counter]
    jmp far [cs:old_int1c_off]


; Name: WaitTick
; Purpose: Spins until the timer ISR has incremented tick_counter, so the main
;          loop runs exactly one frame per timer tick
; Inputs: tick_counter | Outputs: None | Registers Changed: None

WaitTick:
    push ax
    mov ax, [tick_counter]
.spin:
    cmp ax, [tick_counter]
    je near .spin
    pop ax
    ret






; PC SPEAKER SOUND EFFECTS (bonus: PIT channel 2)

; Name: SpeakerSetDiv
; Purpose: Loads PIT channel 2 with the divisor snd_div (tone frequency)
; Inputs: snd_div | Outputs: None | Registers Changed: None

SpeakerSetDiv:
    push ax
    mov ax, [snd_div]
    out 42h, al
    mov al, ah
    out 42h, al
    pop ax
    ret


; Name: SpeakerOn
; Purpose: Programs PIT channel 2 as a square-wave generator with divisor
;          snd_div and connects it to the PC speaker (port 61h bits 0-1)
; Inputs: snd_div | Outputs: None | Registers Changed: None

SpeakerOn:
    push ax
    mov al, 0B6h            ; channel 2, lobyte/hibyte, mode 3 (square wave)
    out 43h, al
    call SpeakerSetDiv
    in al, 61h
    or al, 3
    out 61h, al
    pop ax
    ret


; Name: SpeakerOff
; Purpose: Disconnects the PC speaker
; Inputs: None | Outputs: None | Registers Changed: None

SpeakerOff:
    push ax
    in al, 61h
    and al, 0FCh
    out 61h, al
    pop ax
    ret


; Name: PlaySound
; Purpose: Starts a sound effect: a tone whose divisor changes by a fixed step
;          every frame (pitch sweep) for a number of frames. Ignored when muted.
; Inputs: [bp+8] = start divisor, [bp+6] = divisor step per frame (signed),
;         [bp+4] = number of frames
; Outputs: None | Registers Changed: None

PlaySound:
    push bp
    mov bp, sp
    push ax

    cmp byte [snd_on], 0
    je near .done
    mov ax, [bp+8]
    mov [snd_div], ax
    mov ax, [bp+6]
    mov [snd_step], ax
    mov al, [bp+4]
    mov [snd_frames], al
    call SpeakerOn
.done:
    pop ax
    pop bp
    ret 6


; Name: UpdateSound
; Purpose: Called once per frame by MainLoop: M toggles sound on / off, then the
;          running effect is swept and switched off when its frames are used up
; Inputs: key_table, snd_* | Outputs: speaker | Registers Changed: None

UpdateSound:
    push ax

    cmp byte [key_table + KEY_M], 1
    jne near .chk_snd
    mov byte [key_table + KEY_M], 0
    xor byte [snd_on], 1
    cmp byte [snd_on], 0
    jne near .chk_snd
    mov byte [snd_frames], 0        ; muted: silence at once
    call SpeakerOff
.chk_snd:
    cmp byte [snd_frames], 0
    je near .done
    dec byte [snd_frames]
    jz near .off
    mov ax, [snd_step]
    add [snd_div], ax
    call SpeakerSetDiv
    jmp .done
.off:
    call SpeakerOff
.done:
    pop ax
    ret


; Name: SfxJump / SfxCoin / SfxBreak / SfxStomp / SfxPower / SfxFire / SfxHurt /
;       SfxDeath / SfxWin / SfxHurry
; Purpose: Sound effects (divisor 1193182 / frequency). Each one calls PlaySound
; Inputs: None | Outputs: None | Registers Changed: None

SfxJump:
    push 3000
    push -150
    push 8
    call PlaySound
    ret
SfxCoin:
    push 1500
    push -100
    push 6
    call PlaySound
    ret
SfxBreak:
    push 5000
    push 300
    push 5
    call PlaySound
    ret
SfxStomp:
    push 4000
    push 250
    push 6
    call PlaySound
    ret
SfxPower:
    push 3000
    push -120
    push 12
    call PlaySound
    ret
SfxFire:
    push 2200
    push 100
    push 4
    call PlaySound
    ret
SfxHurt:
    push 2000
    push 150
    push 8
    call PlaySound
    ret
SfxDeath:
    push 2500
    push 90
    push 24
    call PlaySound
    ret
SfxWin:
    push 2000
    push -25
    push 30
    call PlaySound
    ret
SfxHurry:
    push 1600
    push 0
    push 6
    call PlaySound
    ret
