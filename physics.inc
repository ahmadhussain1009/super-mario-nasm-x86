; ==============================================================================
; MARIO PHYSICS & TILE COLLISION (Modules 9 & 10)
; ==============================================================================
; ------------------------------------------------------------------------------
; Name: UpdateMarioPhysics
; Purpose: Updates Mario velocity, braking, leading-edge horizontal collision,
;          vertical floor/ceiling collision, coin pickup, and flagpole trigger
; Inputs: None | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
UpdateMarioPhysics:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push eax

    ; Record previous frame Y and VY for accurate stomp verification (Sec 5.6)
    mov ax, [mario_y + 1]
    mov [mario_prev_y], ax
    mov ax, [mario_vy]
    mov [mario_prev_vy], ax

    ; Speed cap (Walk vs Run with Left Shift)
    mov cx, MAX_WALK_SPD
    cmp byte [key_table + KEY_LSHIFT], 1
    jne near .horiz_input
    mov cx, MAX_RUN_SPD

.horiz_input:
    mov ax, [mario_vx]
    cmp byte [key_table + KEY_LEFT], 1
    je near .accel_left
    cmp byte [key_table + KEY_RIGHT], 1
    je near .accel_right

    ; Friction toward 0
    cmp ax, 0
    je near .apply_x
    jg near .fric_pos
    add ax, FRICTION
    cmp ax, 0
    jle near .apply_x
    xor ax, ax
    jmp .apply_x
.fric_pos:
    sub ax, FRICTION
    cmp ax, 0
    jge near .apply_x
    xor ax, ax
    jmp .apply_x

.accel_left:
    mov byte [mario_dir], 0
    ; Apply stronger braking if currently moving right (vx > 0)
    cmp ax, 0
    jle near .norm_left
    sub ax, ACCEL_BRAKE
    jmp .clamp_left
.norm_left:
    sub ax, ACCEL_WALK
.clamp_left:
    neg cx
    cmp ax, cx
    jge near .apply_x
    mov ax, cx
    jmp .apply_x

.accel_right:
    mov byte [mario_dir], 1
    ; Apply stronger braking if currently moving left (vx < 0)
    cmp ax, 0
    jge near .norm_right
    add ax, ACCEL_BRAKE
    jmp .clamp_right
.norm_right:
    add ax, ACCEL_WALK
.clamp_right:
    cmp ax, cx
    jle near .apply_x
    mov ax, cx

.apply_x:
    mov [mario_vx], ax
    movsx eax, ax
    add [mario_x], eax

    ; Clamp left camera edge & right world edge
    mov bx, [mario_x + 1]
    cmp bx, [camera_x]
    jge near .chk_right_edge
    movzx eax, word [camera_x]
    shl eax, 8
    mov [mario_x], eax
    mov word [mario_vx], 0
.chk_right_edge:
    mov bx, [mario_x + 1]
    cmp bx, WORLD_W - 16
    jle near .horiz_tile_col
    mov dword [mario_x], (WORLD_W - 16) << 8
    mov word [mario_vx], 0

.horiz_tile_col:
    ; Leading edge X: right edge (x+13) if moving right, left edge (x+2) if left
    mov di, [mario_x + 1]
    add di, 13
    cmp word [mario_vx], 0
    jg near .got_lead_x
    jl near .lead_left
    cmp byte [mario_dir], 1
    je near .got_lead_x
.lead_left:
    mov di, [mario_x + 1]
    add di, 2
.got_lead_x:
    ; Check upper body (y+4) and lower body (y+12, plus y+26 for Super Mario)
    mov dx, [mario_y + 1]
    add dx, 4
    push di
    push dx
    call CheckHorizPoint
    cmp byte [game_state], STATE_PLAYING
    jne near .done_phys

    mov dx, [mario_y + 1]
    add dx, 12
    push di
    push dx
    call CheckHorizPoint
    cmp byte [game_state], STATE_PLAYING
    jne near .done_phys

    cmp byte [mario_hp], 2
    jne near .vert_input
    mov dx, [mario_y + 1]
    add dx, 26
    push di
    push dx
    call CheckHorizPoint
    cmp byte [game_state], STATE_PLAYING
    jne near .done_phys

.vert_input:
    cmp byte [key_table + KEY_SPACE], 1
    jne near .var_jump
    cmp byte [mario_on_ground], 1
    jne near .gravity
    mov word [mario_vy], JUMP_VEL
    mov byte [mario_on_ground], 0
    push ax
    push bx
    mov ax, 2280
    mov bl, 2
    call PlayTone
    pop bx
    pop ax
    jmp .gravity

.var_jump:
    mov ax, [mario_vy]
    cmp ax, JUMP_CUTOFF
    jge near .gravity
    mov word [mario_vy], JUMP_CUTOFF

.gravity:
    mov ax, [mario_vy]
    add ax, GRAVITY
    cmp ax, MAX_FALL_SPD
    jle near .apply_y
    mov ax, MAX_FALL_SPD
.apply_y:
    mov [mario_vy], ax
    movsx eax, ax
    add [mario_y], eax

    ; Check pit fall (y >= 192)
    mov bx, [mario_y + 1]
    cmp bx, PLAY_H
    jl near .vert_tile_col
    push 1                  ; Pit death (no upward jump)
    call KillMario
    jmp .done_phys

.vert_tile_col:
    mov byte [mario_on_ground], 0
    mov cx, 16
    cmp byte [mario_hp], 2
    jne near .chk_dir_y
    mov cx, 32

.chk_dir_y:
    cmp word [mario_vy], 0
    jl near .moving_up

    ; Moving down: check both left foot (x+3) and right foot (x+12)
    mov bx, [mario_y + 1]
    add bx, cx
    mov ax, [mario_x + 1]
    add ax, 3
    push ax
    push bx
    call GetTileAtPixel
    cmp al, T_COIN
    jne near .f1_flag
    push si
    call CollectMapCoin
    jmp .f2_check
.f1_flag:
    cmp al, T_FLAG
    jne near .f1_solid
    call TriggerWin
    jmp .done_phys
.f1_solid:
    push ax
    call IsSolidTile
    cmp al, 1
    je near .land_on_tile

.f2_check:
    mov ax, [mario_x + 1]
    add ax, 12
    push ax
    push bx
    call GetTileAtPixel
    cmp al, T_COIN
    jne near .f2_flag
    push si
    call CollectMapCoin
    jmp .done_phys
.f2_flag:
    cmp al, T_FLAG
    jne near .f2_solid
    call TriggerWin
    jmp .done_phys
.f2_solid:
    push ax
    call IsSolidTile
    cmp al, 1
    jne near .done_phys

.land_on_tile:
    mov bx, [mario_y + 1]
    add bx, cx
    and bx, 0FFF0h
    sub bx, cx
    movzx eax, bx
    shl eax, 8
    mov [mario_y], eax
    mov word [mario_vy], 0
    mov byte [mario_on_ground], 1
    mov byte [stomp_chain], 0
    jmp .done_phys

.moving_up:
    ; Test head at centre (x + 8, y)
    mov ax, [mario_x + 1]
    add ax, 8
    mov bx, [mario_y + 1]
    push ax
    push bx
    call GetTileAtPixel
    cmp al, T_COIN
    jne near .head_solid
    push si
    call CollectMapCoin
    jmp .done_phys          ; Coin collected, continue without solid head-bonk
.head_solid:
    mov dl, al              ; Save tile code in DL
    push ax
    call IsSolidTile
    cmp al, 1
    jne near .done_phys

    xor dh, dh
    push dx                 ; tile code
    push si                 ; map index
    call HitBlockFromBelow

    mov bx, [mario_y + 1]
    and bx, 0FFF0h
    add bx, 16
    movzx eax, bx
    shl eax, 8
    mov [mario_y], eax
    mov word [mario_vy], 0

.done_phys:
    pop eax
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

; ------------------------------------------------------------------------------
; Name: CheckHorizPoint
; Purpose: Helper for horizontal collision at a specific (x, y) test point
; Inputs: [bp+6]=px, [bp+4]=py | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
CheckHorizPoint:
    push bp
    mov bp, sp
    push ax
    push bx
    push si
    push eax

    push word [bp+6]
    push word [bp+4]
    call GetTileAtPixel
    cmp al, T_COIN
    jne near .chk_flag
    push si
    call CollectMapCoin
    jmp .done
.chk_flag:
    cmp al, T_FLAG
    jne near .chk_solid
    call TriggerWin
    jmp .done
.chk_solid:
    push ax
    call IsSolidTile
    cmp al, 1
    jne near .done

    ; Push Mario back out of the wall
    movsx eax, word [mario_vx]
    sub [mario_x], eax
    mov word [mario_vx], 0

.done:
    pop eax
    pop si
    pop bx
    pop ax
    pop bp
    ret 4

