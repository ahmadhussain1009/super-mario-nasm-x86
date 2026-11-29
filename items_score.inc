; ==============================================================================
; BLOCKS, ITEMS & SCORING (Modules 12 & 13)
; ==============================================================================
; ------------------------------------------------------------------------------
; Name: HitBlockFromBelow
; Purpose: Processes ? blocks and brick breaking when Mario hits from below
; Inputs: [bp+6]=tile_code, [bp+4]=map_index
; Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
HitBlockFromBelow:
    push bp
    mov bp, sp
    push ax
    push bx
    push dx
    push si

    mov al, [bp+6]
    mov si, [bp+4]

    cmp al, T_Q_COIN
    jne near .chk_qmush
    mov byte [working_map + si], T_EMPTY
    call AddCoin
    push 200
    call AddScore
    jmp .done

.chk_qmush:
    cmp al, T_Q_MUSH
    jne near .chk_brick
    mov byte [working_map + si], T_EMPTY
    mov ax, si
    xor dx, dx
    mov bx, MAP_COLS
    div bx
    shl dx, 8               ; col * 16 << 4 (12.4 fixed)
    mov [mush_x], dx
    dec ax
    shl ax, 8               ; (row - 1) * 16 << 4 (12.4 fixed)
    mov [mush_y], ax
    mov word [mush_vx], 0010h
    mov byte [mush_active], 1
    jmp .done

.chk_brick:
    cmp al, T_BRICK
    jne near .done
    cmp byte [mario_hp], 2
    jne near .done
    mov byte [working_map + si], T_SKY
    push 50
    call AddScore

.done:
    pop si
    pop dx
    pop bx
    pop ax
    pop bp
    ret 4

; ------------------------------------------------------------------------------
; Name: CollectMapCoin
; Purpose: Removes coin tile from working_map and increments coins & score
; Inputs: [bp+4]=map_index | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
CollectMapCoin:
    push bp
    mov bp, sp
    push si
    mov si, [bp+4]
    mov byte [working_map + si], T_SKY
    call AddCoin
    push 200
    call AddScore
    pop si
    pop bp
    ret 2

; ------------------------------------------------------------------------------
; Name: AddCoin
; Purpose: Increments coin count; grants 1-UP at 100 coins
; Inputs: None | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
AddCoin:
    push ax
    push bx
    mov ax, 1140
    mov bl, 2
    call PlayTone
    pop bx
    pop ax
    inc byte [coins]
    cmp byte [coins], 100
    jl near .ret
    mov byte [coins], 0
    cmp byte [lives], 99
    jge near .ret
    inc byte [lives]
.ret:
    ret

; ------------------------------------------------------------------------------
; Name: AddScore
; Purpose: Adds 16-bit points to 32-bit score, clamped at 999,999
; Inputs: [bp+4]=points | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
AddScore:
    push bp
    mov bp, sp
    push ax

    mov ax, [bp+4]
    add [score_lo], ax
    adc word [score_hi], 0
    cmp word [score_hi], 000Fh
    jb near .done
    ja near .clamp
    cmp word [score_lo], 423Fh
    jbe near .done
.clamp:
    mov word [score_hi], 000Fh
    mov word [score_lo], 423Fh
.done:
    pop ax
    pop bp
    ret 2

; ------------------------------------------------------------------------------
; Name: UpdateMushroom
; Purpose: Moves mushroom, reverses on walls, despawns in pits or >32px left of
;          camera, and checks collection with Mario (Section 5.9)
; Inputs: None | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
UpdateMushroom:
    push ax
    push bx
    push cx
    push dx
    push si

    cmp byte [mush_active], 1
    jne near .ret

    ; Horizontal move
    mov ax, [mush_vx]
    add [mush_x], ax

    ; Despawn if >32px left of camera
    mov ax, [mush_x]
    shr ax, 4
    mov bx, [camera_x]
    sub bx, 32
    cmp ax, bx
    jge near .chk_wall
    mov byte [mush_active], 0
    jmp .ret

.chk_wall:
    ; Check leading wall edge at mid-height (y+8)
    mov ax, [mush_x]
    shr ax, 4
    cmp word [mush_vx], 0
    jle near .wall_l
    add ax, 15
    jmp .test_wall
.wall_l:
    inc ax
.test_wall:
    mov bx, [mush_y]
    shr bx, 4
    add bx, 8
    push ax
    push bx
    call GetTileAtPixel
    push ax
    call IsSolidTile
    cmp al, 1
    jne near .fall
    neg word [mush_vx]

.fall:
    ; Gravity / floor check
    add word [mush_y], 0020h        ; 2 px/tick fall
    mov bx, [mush_y]
    shr bx, 4
    cmp bx, PLAY_H
    jl near .chk_floor
    mov byte [mush_active], 0       ; Fell into pit -> remove
    jmp .ret

.chk_floor:
    mov ax, [mush_x]
    shr ax, 4
    add ax, 8
    add bx, 16
    push ax
    push bx
    call GetTileAtPixel
    push ax
    call IsSolidTile
    cmp al, 1
    jne near .chk_collect
    mov bx, [mush_y]
    shr bx, 4
    and bx, 0FFF0h
    shl bx, 4
    mov [mush_y], bx

.chk_collect:
    ; Use CheckRectOverlap between Mario and Mushroom
    mov cx, 16
    cmp byte [mario_hp], 2
    jne near .do_ov
    mov cx, 32
.do_ov:
    push word [mario_x + 1]
    push word [mario_y + 1]
    push 14
    push cx
    mov ax, [mush_x]
    shr ax, 4
    push ax
    mov bx, [mush_y]
    shr bx, 4
    push bx
    push 16
    push 16
    call CheckRectOverlap
    cmp al, 1
    jne near .ret

    mov byte [mush_active], 0
    push 1000
    call AddScore
    cmp byte [mario_hp], 2
    je near .ret
    mov byte [mario_hp], 2
    sub dword [mario_y], (16 << 8)
.ret:
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

