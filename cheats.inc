; ==============================================================================
; CHEAT / DEBUG CONTROLS (Separate Module)
; ==============================================================================
UpdateCheats:
    push ax
    push eax

    cmp byte [cheat_cooldown], 0
    je near .check_keys
    dec byte [cheat_cooldown]
    jmp .done

.check_keys:
    ; [1] Toggle God Mode (Infinite Invulnerability)
    cmp byte [key_table + KEY_1], 1
    jne near .chk_2
    xor byte [god_mode], 1
    mov byte [cheat_cooldown], 8
    jmp .done

.chk_2:
    ; [2] Instant Super Mario (Grow / Shrink)
    cmp byte [key_table + KEY_2], 1
    jne near .chk_3
    mov byte [cheat_cooldown], 8
    cmp byte [mario_hp], 2
    je near .shrink
    mov byte [mario_hp], 2
    sub dword [mario_y], (16 << 8)
    jmp .done
.shrink:
    mov byte [mario_hp], 1
    add dword [mario_y], (16 << 8)
    jmp .done

.chk_3:
    ; [3] +1 Life & +10 Coins
    cmp byte [key_table + KEY_3], 1
    jne near .chk_4
    mov byte [cheat_cooldown], 8
    cmp byte [lives], 99
    jge near .add_c
    inc byte [lives]
.add_c:
    add byte [coins], 10
    jmp .done

.chk_4:
    ; [4] Air Boost / Moon Jump
    cmp byte [key_table + KEY_4], 1
    jne near .chk_5
    mov word [mario_vy], JUMP_VEL
    mov byte [mario_on_ground], 0
    mov byte [cheat_cooldown], 4
    jmp .done

.chk_5:
    ; [5] Instant Win (Trigger Flagpole)
    cmp byte [key_table + KEY_5], 1
    jne near .done
    mov byte [cheat_cooldown], 10
    call TriggerWin

.done:
    cmp byte [god_mode], 1
    jne near .ret
    mov byte [invuln_timer], 10

.ret:
    pop eax
    pop ax
    ret
