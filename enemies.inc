; ==============================================================================
; COLLISION & ENEMY PROCEDURES (Modules 10 & 11)
; ==============================================================================
; ------------------------------------------------------------------------------
; Name: CheckRectOverlap
; Purpose: Tests whether two axis-aligned bounding boxes overlap (Section 4)
; Inputs: [bp+18]=x1, [bp+16]=y1, [bp+14]=w1, [bp+12]=h1,
;         [bp+10]=x2, [bp+8]=y2,  [bp+6]=w2,  [bp+4]=h2
; Outputs: AL = 1 if overlapping, 0 otherwise
; Registers Changed: AL
; ------------------------------------------------------------------------------
CheckRectOverlap:
    push bp
    mov bp, sp
    push bx
    push cx

    ; x1 + w1 <= x2 ?
    mov bx, [bp+18]
    add bx, [bp+14]
    cmp bx, [bp+10]
    jle near .no

    ; x2 + w2 <= x1 ?
    mov bx, [bp+10]
    add bx, [bp+6]
    cmp bx, [bp+18]
    jle near .no

    ; y1 + h1 <= y2 ?
    mov cx, [bp+16]
    add cx, [bp+12]
    cmp cx, [bp+8]
    jle near .no

    ; y2 + h2 <= y1 ?
    mov cx, [bp+8]
    add cx, [bp+4]
    cmp cx, [bp+16]
    jle near .no

    mov al, 1
    jmp .done
.no:
    xor al, al
.done:
    pop cx
    pop bx
    pop bp
    ret 16

; ------------------------------------------------------------------------------
; Name: DecideStompOrHurt
; Purpose: Determines if overlapping Mario stomps an enemy (1) or gets hurt (0)
;          using Section 5.6 rule: Mario is falling and previous-frame feet were
;          above the enemy's vertical midpoint (enemy_y + 8)
; Inputs: [bp+4]=enemy_top_y
; Outputs: AL = 1 if stomp, 0 if hurt
; Registers Changed: AL
; ------------------------------------------------------------------------------
DecideStompOrHurt:
    push bp
    mov bp, sp
    push bx
    push cx

    cmp word [mario_vy], 0
    jg near .falling
    cmp word [mario_prev_vy], 0
    jle near .hurt

.falling:
    mov cx, 16
    cmp byte [mario_hp], 2
    jne near .calc_prev_feet
    mov cx, 32
.calc_prev_feet:
    mov bx, [mario_prev_y]
    add bx, cx              ; Mario previous feet Y
    mov cx, [bp+4]
    add cx, 8               ; Enemy vertical midpoint (upper half limit)
    cmp bx, cx
    jg near .hurt

    mov al, 1
    jmp .done
.hurt:
    xor al, al
.done:
    pop cx
    pop bx
    pop bp
    ret 2

; ------------------------------------------------------------------------------
; Name: UpdateEnemies
; Purpose: Updates all enemy records: activation, despawning (>32px left),
;          gravity, ledge turning (Koopa), enemy-enemy collisions, sliding shell
;          kills (+500), and Mario stomp/kick/damage interactions (Sec 5.5, 5.6)
; Inputs: None | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
UpdateEnemies:
    push ax
    push bx
    push cx
    push dx
    push si
    push di

    xor di, di
    mov cx, MAX_ENEMIES
.loop:
    push cx
    mov al, [enemies + di]
    cmp al, 0
    je near .next_jmp

    ; Despawn if >32px left of camera (Section 5.3 & 5.5)
    mov bx, [enemies + di + 2]
    shr bx, 4
    mov ax, [camera_x]
    sub ax, 32
    cmp bx, ax
    jge near .chk_activate
    mov byte [enemies + di], 0
    jmp .next_jmp

.chk_activate:
    mov ax, [camera_x]
    add ax, SCREEN_W + 16
    cmp bx, ax
    jg near .next_jmp
    cmp byte [enemies + di + 1], 0
    jne near .active
    mov byte [enemies + di + 1], 1

.active:
    cmp byte [enemies + di + 1], 2
    je near .stationary_state

    ; Horizontal speed (12.4 fixed)
    mov dx, 000Ah           ; Goomba speed
    cmp byte [enemies + di], 2
    jne near .chk_slide_spd
    mov dx, 000Eh           ; Koopa speed
.chk_slide_spd:
    cmp byte [enemies + di + 1], 3
    jne near .apply_dir
    mov dx, 0038h           ; Sliding shell speed
.apply_dir:
    cmp byte [enemies + di + 6], 0
    jne near .move_r
    neg dx
.move_r:
    add [enemies + di + 2], dx

    ; Check solid wall at leading edge
    mov ax, [enemies + di + 2]
    shr ax, 4
    cmp byte [enemies + di + 6], 0
    je near .wall_l
    add ax, 15
    jmp .do_wall
.wall_l:
    inc ax
.do_wall:
    mov bx, [enemies + di + 4]
    shr bx, 4
    add bx, 8
    push ax
    push bx
    call GetTileAtPixel
    push ax
    call IsSolidTile
    cmp al, 1
    jne near .gravity_step
    xor byte [enemies + di + 6], 1

.gravity_step:
    ; Apply gravity to enemy Y
    add word [enemies + di + 4], 0020h
    mov bx, [enemies + di + 4]
    shr bx, 4
    cmp bx, PLAY_H
    jl near .chk_ground
    ; Fell into pit -> remove
    mov byte [enemies + di], 0
    jmp .next_jmp

.chk_ground:
    mov ax, [enemies + di + 2]
    shr ax, 4
    add ax, 8
    add bx, 16
    push ax
    push bx
    call GetTileAtPixel
    push ax
    call IsSolidTile
    cmp al, 1
    jne near .chk_other_enemies

    ; Snap enemy to floor
    mov bx, [enemies + di + 4]
    shr bx, 4
    and bx, 0FFF0h
    shl bx, 4
    mov [enemies + di + 4], bx

    ; Walking Koopa turns around at platform ledges (Section 5.5)
    cmp byte [enemies + di], 2
    jne near .chk_other_enemies
    cmp byte [enemies + di + 1], 1
    jne near .chk_other_enemies

    mov ax, [enemies + di + 2]
    shr ax, 4
    cmp byte [enemies + di + 6], 0
    je near .ledge_l
    add ax, 15
    jmp .test_ledge
.ledge_l:
    inc ax
.test_ledge:
    mov bx, [enemies + di + 4]
    shr bx, 4
    add bx, 17              ; 1px below feet at leading edge
    push ax
    push bx
    call GetTileAtPixel
    push ax
    call IsSolidTile
    cmp al, 1
    je near .chk_other_enemies
    xor byte [enemies + di + 6], 1

.chk_other_enemies:
    call CheckEnemyCollisions
    jmp .chk_mario_hit

.stationary_state:
    cmp byte [enemies + di], 1
    jne near .chk_mario_hit
    dec byte [enemies + di + 7]
    jnz near .next_jmp
    mov byte [enemies + di], 0
    jmp .next_jmp

.next_jmp:
    jmp .next

.chk_mario_hit:
    ; Grace timer for freshly stomped/kicked shell
    cmp byte [enemies + di + 7], 0
    je near .test_overlap
    cmp byte [enemies + di], 2
    jne near .test_overlap
    dec byte [enemies + di + 7]
    jmp .next

.test_overlap:
    mov dx, 16
    cmp byte [mario_hp], 2
    jne near .ov_call
    mov dx, 32
.ov_call:
    push word [mario_x + 1]
    push word [mario_y + 1]
    push 14
    push dx
    mov ax, [enemies + di + 2]
    shr ax, 4
    push ax
    mov bx, [enemies + di + 4]
    shr bx, 4
    push bx
    push 16
    push 16
    call CheckRectOverlap
    cmp al, 1
    jne near .next

    ; Stationary shell kick (Section 5.6: kick away from Mario based on position)
    cmp byte [enemies + di], 2
    jne near .stomp_or_hurt
    cmp byte [enemies + di + 1], 2
    jne near .stomp_or_hurt

    mov byte [enemies + di + 1], 3
    mov byte [enemies + di + 7], 6
    mov ax, [mario_x + 1]
    mov bx, [enemies + di + 2]
    shr bx, 4
    mov byte [enemies + di + 6], 1  ; Kick right if Mario is left of shell
    cmp ax, bx
    jle near .award_kick
    mov byte [enemies + di + 6], 0  ; Kick left if Mario is right of shell
.award_kick:
    push 400
    call AddScore
    jmp .next

.stomp_or_hurt:
    mov bx, [enemies + di + 4]
    shr bx, 4
    push bx
    call DecideStompOrHurt
    cmp al, 1
    jne near .hurt_mario

    ; Stomp success!
    mov word [mario_vy], STOMP_BOUNCE
    push ax
    push bx
    mov ax, 4560
    mov bl, 2
    call PlayTone
    pop bx
    pop ax
    call AwardStompPoints
    cmp byte [enemies + di], 1
    jne near .stomp_koopa
    mov byte [enemies + di + 1], 2  ; Flattened Goomba
    mov byte [enemies + di + 7], 18
    jmp .next
.stomp_koopa:
    mov byte [enemies + di + 1], 2  ; Stationary shell
    mov byte [enemies + di + 7], 8
    jmp .next

.hurt_mario:
    cmp byte [invuln_timer], 0
    jg near .next
    cmp byte [mario_hp], 2
    jne near .die_now
    mov byte [mario_hp], 1
    add dword [mario_y], (16 << 8)
    mov byte [invuln_timer], 36
    jmp .next
.die_now:
    push 0                  ; Enemy death triggers upward jump animation
    call KillMario
    pop cx
    jmp .done

.next:
    add di, 8
    pop cx
    dec cx
    jnz near .loop

.done:
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

; ------------------------------------------------------------------------------
; Name: CheckEnemyCollisions
; Purpose: Handles enemy-vs-enemy turnarounds and sliding shell kills (+500 pts)
; Inputs: DI = current enemy byte offset (0..56)
; Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
CheckEnemyCollisions:
    push ax
    push bx
    push cx
    push dx
    push si

    xor si, si
    mov cx, MAX_ENEMIES
.loop:
    cmp si, di
    je near .next
    cmp byte [enemies + si], 0
    je near .next
    cmp byte [enemies + si + 1], 0
    je near .next
    ; Ignore already-flattened Goomba
    cmp byte [enemies + si], 1
    jne near .check_ov
    cmp byte [enemies + si + 1], 2
    je near .next

.check_ov:
    mov ax, [enemies + di + 2]
    shr ax, 4
    push ax
    mov bx, [enemies + di + 4]
    shr bx, 4
    push bx
    push 16
    push 16
    mov ax, [enemies + si + 2]
    shr ax, 4
    push ax
    mov bx, [enemies + si + 4]
    shr bx, 4
    push bx
    push 16
    push 16
    call CheckRectOverlap
    cmp al, 1
    jne near .next

    ; If current enemy (DI) is a sliding shell, defeat other enemy (SI) +500 pts
    cmp byte [enemies + di + 1], 3
    jne near .turn_both
    mov byte [enemies + si], 0
    push 500
    call AddScore
    jmp .next

.turn_both:
    ; Only reverse if SI > DI so a pair turns once per frame
    cmp si, di
    jb near .next
    cmp byte [enemies + si + 1], 3
    je near .next
    xor byte [enemies + di + 6], 1
    xor byte [enemies + si + 6], 1

    ; Separate slightly to prevent sticking
    cmp byte [enemies + di + 6], 0
    je near .sep_l
    add word [enemies + di + 2], 0020h
    jmp .next
.sep_l:
    sub word [enemies + di + 2], 0020h

.next:
    add si, 8
    dec cx
    jnz near .loop

    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

; ------------------------------------------------------------------------------
; Name: AwardStompPoints
; Purpose: Awards escalating stomp chain points or 1-UP on 11th+ stomp
; Inputs: None | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
AwardStompPoints:
    push ax
    push bx
    xor bx, bx
    mov bl, [stomp_chain]
    cmp bl, 10
    jl near .lookup
    cmp byte [lives], 99
    jge near .inc_chain
    inc byte [lives]
    jmp .inc_chain
.lookup:
    shl bx, 1
    mov ax, [stomp_table + bx]
    push ax
    call AddScore
.inc_chain:
    inc byte [stomp_chain]
    pop bx
    pop ax
    ret

; ------------------------------------------------------------------------------
; Name: KillMario
; Purpose: Initiates STATE_DYING animation (48px leap unless pit death)
; Inputs: [bp+4] = is_pit (1 = pit fall, 0 = enemy/timeout)
; Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
KillMario:
    push bp
    mov bp, sp
    push ax

    mov al, [bp+4]
    mov [death_is_pit], al
    mov word [mario_vx], 0
    mov word [mario_vy], 0
    cmp al, 1
    je near .set_timer
    mov word [mario_vy], DEATH_JUMP_VEL
.set_timer:
    mov word [state_timer], 28      ; ~1.5 seconds
    push bx
    mov ax, 9121
    mov bl, 8
    call PlayTone
    pop bx
    mov byte [game_state], STATE_DYING

    pop ax
    pop bp
    ret 2

; ------------------------------------------------------------------------------
; Name: TriggerWin
; Purpose: Computes flagpole height bonus (rows 2-3=5000, 4=2000, 5=800,
;          6-7=400, 8+=100) and starts STATE_WIN_SEQ (Sections 5.11, 5.12)
; Inputs: None | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
TriggerWin:
    push ax
    push bx

    mov bx, [mario_y + 1]
    shr bx, 4               ; row = mario_y / 16
    mov ax, 5000
    cmp bx, 3
    jle near .award_flag
    mov ax, 2000
    cmp bx, 4
    je near .award_flag
    mov ax, 800
    cmp bx, 5
    je near .award_flag
    mov ax, 400
    cmp bx, 7
    jle near .award_flag
    mov ax, 100

.award_flag:
    mov [win_flag_bonus], ax
    push ax
    call AddScore

    ; Snap Mario onto flagpole column (col 56 = x 896)
    mov dword [mario_x], (896 << 8)
    mov word [mario_vx], 0
    mov word [mario_vy], 0
    mov byte [win_phase], 0
    mov byte [game_state], STATE_WIN_SEQ

    pop bx
    pop ax
    ret

