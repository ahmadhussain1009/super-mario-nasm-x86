; ==============================================================================
; STATE UPDATES (Modules 6, 9, 10, 11, 12, 13, 14)
; ==============================================================================
UpdateTitle:
    cmp byte [key_table + KEY_UP], 1
    jne near .chk_down
    mov byte [menu_sel], 0
.chk_down:
    cmp byte [key_table + KEY_DOWN], 1
    jne near .chk_enter
    mov byte [menu_sel], 1
.chk_enter:
    cmp byte [key_table + KEY_ENTER], 1
    jne near .chk_esc
    mov byte [key_table + KEY_ENTER], 0
    cmp byte [menu_sel], 0
    jne near .do_exit
    call NewGame
    mov byte [game_state], STATE_PLAYING
    ret
.do_exit:
    mov byte [game_state], STATE_EXIT
    ret
.chk_esc:
    cmp byte [key_table + KEY_ESC], 1
    jne near .ret
    mov byte [game_state], STATE_EXIT
.ret:
    ret

UpdatePaused:
    cmp byte [key_table + KEY_P], 1
    jne near .chk_esc
    mov byte [key_table + KEY_P], 0
    mov byte [game_state], STATE_PLAYING
    ret
.chk_esc:
    cmp byte [key_table + KEY_ESC], 1
    jne near .ret
    mov byte [key_table + KEY_ESC], 0
    mov byte [game_state], STATE_TITLE
.ret:
    ret

UpdateTimerScreen:
    dec word [state_timer]
    cmp word [state_timer], 0
    jg near .ret
    call ResetLevel
    mov byte [game_state], STATE_PLAYING
.ret:
    ret

UpdateEndScreen:
    cmp byte [key_table + KEY_ENTER], 1
    jne near .ret
    mov byte [key_table + KEY_ENTER], 0
    mov byte [game_state], STATE_TITLE
.ret:
    ret

; ------------------------------------------------------------------------------
; Name: UpdateDying
; Purpose: Animates Mario's death jump and collision-free fall (~1.5s), then
;          decrements lives and transitions to Life-Lost or Game Over (Sec 5.8)
; Inputs: None | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
UpdateDying:
    push ax
    push eax

    cmp byte [death_is_pit], 1
    je near .step_timer

    mov ax, [mario_vy]
    add ax, GRAVITY
    cmp ax, MAX_FALL_SPD
    jle near .set_vy
    mov ax, MAX_FALL_SPD
.set_vy:
    mov [mario_vy], ax
    movsx eax, ax
    add [mario_y], eax

.step_timer:
    dec word [state_timer]
    cmp word [state_timer], 0
    jg near .done

    dec byte [lives]
    cmp byte [lives], 0
    jg near .to_lifelost
    mov byte [game_state], STATE_GAMEOVER
    jmp .done
.to_lifelost:
    mov word [state_timer], 36
    mov byte [game_state], STATE_LIFELOST

.done:
    pop eax
    pop ax
    ret

; ------------------------------------------------------------------------------
; Name: UpdateWinSeq
; Purpose: Slides Mario down flagpole (~1s), then walks to castle (~1s), then
;          adds time bonus and opens Level Complete screen (Section 5.11)
; Inputs: None | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
UpdateWinSeq:
    push ax
    push bx
    push dx

    inc byte [anim_tick]
    cmp byte [win_phase], 0
    jne near .walk_castle

    ; Phase 0: Slide down flagpole to top of row 9 base block
    mov ax, [mario_y + 1]
    mov bx, 128             ; 144 - 16 for Small Mario
    cmp byte [mario_hp], 2
    jne near .chk_slide_end
    mov bx, 112             ; 144 - 32 for Super Mario
.chk_slide_end:
    cmp ax, bx
    jge near .start_walk
    add dword [mario_y], (2 << 8)
    jmp .done

.start_walk:
    movzx eax, bx
    shl eax, 8
    mov [mario_y], eax
    mov byte [win_phase], 1
    mov byte [mario_dir], 1
    mov word [state_timer], 22
    jmp .done

.walk_castle:
    ; Phase 1: Walk right toward castle for ~1 second
    add dword [mario_x], (2 << 8)
    call UpdateCamera
    dec word [state_timer]
    cmp word [state_timer], 0
    jg near .done

    ; Calculate and award Time Bonus on transitioning to Level Complete screen
    mov ax, [level_time]
    mov bx, 50
    mul bx
    mov [win_time_bonus], ax
    push ax
    call AddScore
    mov byte [game_state], STATE_WIN

.done:
    pop dx
    pop bx
    pop ax
    ret

UpdatePlaying:
    call UpdateSound
    call UpdateCheats
    cmp byte [key_table + KEY_P], 1
    jne near .chk_esc
    mov byte [key_table + KEY_P], 0
    mov byte [game_state], STATE_PAUSED
    ret
.chk_esc:
    cmp byte [key_table + KEY_ESC], 1
    jne near .step_clock
    mov byte [key_table + KEY_ESC], 0
    mov byte [game_state], STATE_TITLE
    ret

.step_clock:
    inc byte [anim_tick]
    inc byte [sec_ticks]
    cmp byte [sec_ticks], 18
    jl near .step_invuln
    mov byte [sec_ticks], 0
    cmp word [level_time], 0
    je near .time_out
    dec word [level_time]
    jmp .step_invuln
.time_out:
    push 0                  ; Normal death jump on timeout
    call KillMario
    ret

.step_invuln:
    cmp byte [invuln_timer], 0
    je near .move_mario
    dec byte [invuln_timer]

.move_mario:
    call UpdateMarioPhysics
    cmp byte [game_state], STATE_PLAYING
    jne near .ret
    call UpdateMushroom
    call UpdateEnemies
    cmp byte [game_state], STATE_PLAYING
    jne near .ret
    call UpdateCamera
.ret:
    ret

