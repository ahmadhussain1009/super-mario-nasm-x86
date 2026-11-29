; ==============================================================================
; INTERRUPT HANDLERS (Modules 7 & 8)
; ==============================================================================
; ------------------------------------------------------------------------------
; Name: InstallInterrupts
; Purpose: Saves old INT 09h and INT 1Ch vectors and installs custom ISRs
; Inputs: None | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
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

    sti
    pop es
    pop dx
    pop bx
    pop ax
    ret

; ------------------------------------------------------------------------------
; Name: RestoreInterrupts
; Purpose: Restores original BIOS INT 09h and INT 1Ch interrupt vectors
; Inputs: None | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
RestoreInterrupts:
    push ax
    push dx
    push ds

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

; ------------------------------------------------------------------------------
; Name: KeyboardISR
; Purpose: Custom INT 09h handler updating key_table[128] on make/break codes
; Inputs: Port 60h | Outputs: key_table | Registers Changed: None
; ------------------------------------------------------------------------------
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

; ------------------------------------------------------------------------------
; Name: TimerISR & WaitTick
; Purpose: Paces main loop to 18.2 Hz BIOS timer tick
; Inputs: None | Outputs: tick_counter | Registers Changed: None
; ------------------------------------------------------------------------------
TimerISR:
    inc word [cs:tick_counter]
    jmp far [cs:old_int1c_off]

WaitTick:
    push ax
    mov ax, [tick_counter]
.spin:
    cmp ax, [tick_counter]
    je near .spin
    pop ax
    ret

