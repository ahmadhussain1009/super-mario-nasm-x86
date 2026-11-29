; ==============================================================================
; NON-BLOCKING PC SPEAKER SOUND ENGINE (PIT 8253/8254 Port 42h/43h + Port 61h)
; ==============================================================================
; PlayTone: Starts a non-blocking tone. Inputs: AX = PIT divisor, BL = ticks
PlayTone:
    push ax
    push bx
    mov [snd_timer], bl
    mov bx, ax              ; save 16-bit frequency divisor
    mov al, 0B6h            ; Channel 2, lobyte/hibyte, Mode 3 square wave
    out 43h, al
    mov ax, bx
    out 42h, al             ; send low byte
    mov al, ah
    out 42h, al             ; send high byte
    in al, 61h
    or al, 03h              ; enable speaker gate + data (bits 0 & 1)
    out 61h, al
    pop bx
    pop ax
    ret

; UpdateSound: Called once per frame in UpdatePlaying to auto-stop the tone
UpdateSound:
    cmp byte [snd_timer], 0
    je near .ret
    dec byte [snd_timer]
    jnz near .ret
    call StopSound
.ret:
    ret

; StopSound: Silences PC speaker safely
StopSound:
    push ax
    in al, 61h
    and al, 0FCh            ; clear bits 0 & 1
    out 61h, al
    pop ax
    ret
