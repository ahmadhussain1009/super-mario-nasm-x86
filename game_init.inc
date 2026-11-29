; ==============================================================================
; GAME INITIALISATION & RESET (Module 15)
; ==============================================================================
NewGame:
    push ax
    mov word [score_lo], 0
    mov word [score_hi], 0
    mov byte [coins], 0
    mov byte [lives], 3
    call ResetLevel
    pop ax
    ret

ResetLevel:
    push ax
    push cx
    push si
    push di
    push es

    push ds
    pop es
    mov si, orig_map
    mov di, working_map
    mov cx, MAP_COLS * MAP_ROWS
    rep movsb

    mov dword [mario_x], (32 << 8)
    mov dword [mario_y], (144 << 8)
    mov word [mario_vx], 0
    mov word [mario_vy], 0
    mov word [mario_prev_y], 144
    mov word [mario_prev_vy], 0
    mov byte [mario_dir], 1
    mov byte [mario_on_ground], 1
    mov byte [mario_hp], 1
    mov byte [invuln_timer], 0
    mov byte [stomp_chain], 0
    mov byte [anim_tick], 0

    mov word [camera_x], 0
    mov word [level_time], 300
    mov byte [sec_ticks], 0
    mov byte [mush_active], 0

    mov si, orig_enemies
    mov di, enemies
    mov cx, MAX_ENEMIES * 8
    rep movsb

    pop es
    pop di
    pop si
    pop cx
    pop ax
    ret

