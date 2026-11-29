; ==============================================================================
; RENDERING ROUTINES (Modules 3, 4, 13, 14)
; ==============================================================================
; ------------------------------------------------------------------------------
; Name: DrawBackground
; Purpose: Paints a gradient sky (8 bands), slow-moving parallax clouds
;          (camera_x / 4) and distant hills (camera_x / 2) into the back buffer.
;          Called right after ClearBuffer, so the map/sprites draw on top.
; Inputs: None | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
DrawBackground:
    push ax
    push bx
    push cx
    push dx
    push si
    push di

    ; --- 1. Sky gradient: 8 horizontal bands, each 320 x 24 px ---
    xor bx, bx                  ; band index 0..7
    xor dx, dx                  ; y of the current band
.sky_loop:
    push 0                      ; x
    push dx                     ; y
    push 320                    ; w
    push 24                     ; h
    mov ax, bx
    add ax, C_SKY0              ; palette index = 64 + band
    push ax                     ; colour
    call FillRect
    add dx, 24
    inc bx
    cmp bx, SKY_BANDS
    jb near .sky_loop



    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

RenderTitle:
    push C_BLUE
    call ClearBuffer
    call DrawBackground

    ; Outer Decorative Border
    push 16
    push 16
    push 288
    push 80
    push C_WHITE
    call FillRect

    ; Inner Title Banner
    push 20
    push 20
    push 280
    push 72
    push C_RED
    call FillRect

    ; Title & Team Text
    push 88
    push 26
    push str_title
    push C_YELLOW
    call DrawString

    push 84
    push 40
    push str_team
    push C_WHITE
    call DrawString

    push 108
    push 56
    push str_name1
    push C_LGREEN
    call DrawString

    push 116
    push 68
    push str_name2
    push C_LGREEN
    call DrawString

    push 120
    push 80
    push str_name3
    push C_LGREEN
    call DrawString

    ; Menu Box
    push 90
    push 100
    push 140
    push 56
    push C_BLACK
    call FillRect

    ; Selection Highlight Bar
    mov ax, 108
    cmp byte [menu_sel], 0
    je near .draw_hl
    mov ax, 130
.draw_hl:
    push 98
    push ax
    push 124
    push 14
    push C_YELLOW
    call FillRect

    push 120
    push 111
    push str_start
    mov ax, C_WHITE
    cmp byte [menu_sel], 0
    jne near .c1
    mov ax, C_BLACK
.c1:
    push ax
    call DrawString

    push 144
    push 133
    push str_exit
    mov ax, C_WHITE
    cmp byte [menu_sel], 1
    jne near .c2
    mov ax, C_BLACK
.c2:
    push ax
    call DrawString

    ; Ground strip (rows 10..11, grass only on top of row 10)
    push 0
    push 160
    push 320
    push 32
    push C_BROWN
    call FillRect
    push 0
    push 160
    push 320
    push 3
    push C_GREEN
    call FillRect

    ; Decorative Mario Sprite on Title Screen
    push 50
    push 144
    push spr_mario_stand
    push 0
    call DrawSprite
    ret

RenderPlaying:
    push C_BLUE
    call ClearBuffer
    call DrawBackground

    call DrawVisibleMap
    call DrawCastle
    call DrawMushroom
    call DrawEnemies
    call DrawMario
    call DrawHUD
    ret

; ------------------------------------------------------------------------------
; Name: DrawTile
; Purpose: Renders a single 16x16 map tile with distinct pixel art / patterns
; Inputs: [bp+10]=screen_x, [bp+8]=screen_y, [bp+6]=tile_code, [bp+4]=row
; Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
DrawTile:
    push bp
    mov bp, sp
    push ax
    push bx
    push cx
    push dx

    mov ax, [bp+10]         ; screen_x
    mov bx, [bp+8]          ; screen_y
    mov cl, [bp+6]          ; tile_code

    cmp cl, T_GROUND
    je near .ground
    cmp cl, T_BRICK
    je near .brick
    cmp cl, T_Q_COIN
    je near .qblock
    cmp cl, T_Q_MUSH
    je near .qblock
    cmp cl, T_EMPTY
    je near .empty
    cmp cl, T_STAIR
    je near .stair
    cmp cl, T_COIN
    je near .coin
    cmp cl, T_FLAG
    je near .flag
    cmp cl, T_PIPE_TL
    jl near .done_jmp
    cmp cl, T_PIPE_BR
    jle near .pipe
.done_jmp:
    jmp .done

.ground:
    push ax
    push bx
    push 16
    push 16
    push C_BROWN
    call FillRect
    ; Grass line ONLY on top ground row (row 10), not row 11 (Item A.6)
    cmp word [bp+4], 10
    jne near .ground_detail
    push ax
    push bx
    push 16
    push 3
    push C_GREEN
    call FillRect
.ground_detail:
    push ax
    mov dx, bx
    add dx, 8
    push dx
    push 14
    push 2
    push C_TAN
    call FillRect
    jmp .done

.brick:
    push ax
    push bx
    push 16
    push 16
    push C_BROWN
    call FillRect
    ; Mortar lines
    push ax
    push bx
    push 16
    push 1
    push C_TAN
    call FillRect
    push ax
    mov dx, bx
    add dx, 8
    push dx
    push 16
    push 1
    push C_TAN
    call FillRect
    mov dx, ax
    add dx, 7
    push dx
    push bx
    push 2
    push 8
    push C_TAN
    call FillRect
    mov dx, ax
    add dx, 3
    push dx
    mov dx, bx
    add dx, 8
    push dx
    push 2
    push 8
    push C_TAN
    call FillRect
    jmp .done

.qblock:
    push ax
    push bx
    push 16
    push 16
    push C_YELLOW
    call FillRect
    push ax
    push bx
    push 16
    push 2
    push C_BROWN
    call FillRect
    push ax
    mov dx, bx
    add dx, 14
    push dx
    push 16
    push 2
    push C_BROWN
    call FillRect
    mov dx, ax
    add dx, 4
    push dx
    mov dx, bx
    add dx, 4
    push dx
    push '?'
    push C_BROWN
    call DrawChar
    jmp .done

.empty:
    push ax
    push bx
    push 16
    push 16
    push C_GRAY
    call FillRect
    mov dx, ax
    add dx, 2
    push dx
    mov dx, bx
    add dx, 2
    push dx
    push 12
    push 12
    push C_LGRAY
    call FillRect
    jmp .done

.pipe:
    push ax
    push bx
    push 16
    push 16
    push C_GREEN
    call FillRect
    ; Specular highlight strip
    mov dx, ax
    add dx, 3
    push dx
    push bx
    push 4
    push 16
    push C_LGREEN
    call FillRect
    ; Rim on top pipe tiles
    cmp cl, T_PIPE_TR
    jg near .done
    push ax
    push bx
    push 16
    push 3
    push C_LGREEN
    call FillRect
    jmp .done

.stair:
    push ax
    push bx
    push 16
    push 16
    push C_TAN
    call FillRect
    push ax
    push bx
    push 16
    push 2
    push C_WHITE
    call FillRect
    mov dx, ax
    add dx, 14
    push dx
    push bx
    push 2
    push 16
    push C_BROWN
    call FillRect
    jmp .done

.coin:
    push ax
    push bx
    push spr_coin
    push 0
    call DrawSprite
    jmp .done

.flag:
    ; Flagpole shaft
    mov dx, ax
    add dx, 7
    push dx
    push bx
    push 2
    push 16
    push C_LGREEN
    call FillRect
    ; Flag banner at top row (row 2)
    cmp word [bp+4], 2
    jne near .done
    push ax
    push bx
    push spr_flag
    push 0
    call DrawSprite

.done:
    pop dx
    pop cx
    pop bx
    pop ax
    pop bp
    ret 8

DrawVisibleMap:
    push ax
    push bx
    push cx
    push dx
    push si

    mov ax, [camera_x]
    mov dx, ax
    shr ax, 4
    and dx, 000Fh
    neg dx

    mov cx, 21
.col_loop:
    push cx
    cmp ax, MAP_COLS
    jge near .next_col

    xor bx, bx
.row_loop:
    cmp bx, MAP_ROWS
    jge near .next_col

    mov si, bx
    imul si, MAP_COLS
    add si, ax
    movzx cx, byte [working_map + si]
    cmp cl, T_SKY
    je near .next_row

    push dx                 ; screen_x
    mov si, bx
    shl si, 4
    push si                 ; screen_y
    push cx                 ; tile_code
    push bx                 ; row
    call DrawTile

.next_row:
    inc bx
    jmp .row_loop

.next_col:
    add dx, 16
    inc ax
    pop cx
    dec cx
    jnz near .col_loop

    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

; Draws the goal castle at world column 57..59 so Mario walks into it on Win
DrawCastle:
    push ax
    mov ax, 57 * 16
    sub ax, [camera_x]
    cmp ax, SCREEN_W
    jge near .ret

    ; Castle body
    push ax
    push 112
    push 40
    push 48
    push C_BROWN
    call FillRect

    ; Castle door
    add ax, 14
    push ax
    push 136
    push 12
    push 24
    push C_BLACK
    call FillRect
.ret:
    pop ax
    ret

DrawMushroom:
    cmp byte [mush_active], 1
    jne near .ret
    push ax
    push bx
    mov ax, [mush_x]
    shr ax, 4
    sub ax, [camera_x]
    mov bx, [mush_y]
    shr bx, 4
    push ax
    push bx
    push spr_mushroom
    push 0
    call DrawSprite
    pop bx
    pop ax
.ret:
    ret

DrawEnemies:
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
    je near .next
    cmp byte [enemies + di + 1], 0
    je near .next

    mov ax, [enemies + di + 2]
    shr ax, 4
    sub ax, [camera_x]
    cmp ax, -16
    jl near .next
    cmp ax, SCREEN_W
    jg near .next

    mov bx, [enemies + di + 4]
    shr bx, 4

    ; Pick sprite by type and state (Item A.4: Koopa shell has distinct sprite)
    mov si, spr_goomba
    cmp byte [enemies + di], 2
    je near .is_koopa
    cmp byte [enemies + di + 1], 2
    jne near .draw
    mov si, spr_goomba_flat
    jmp .draw

.is_koopa:
    mov si, spr_koopa
    cmp byte [enemies + di + 1], 1
    je near .draw
    mov si, spr_shell

.draw:
    xor dx, dx
    cmp byte [enemies + di + 6], 0
    jne near .push_call
    mov dx, 1               ; Flip horizontally when facing left
.push_call:
    push ax
    push bx
    push si
    push dx
    call DrawSprite

.next:
    add di, 8
    pop cx
    dec cx
    jnz near .loop

    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

DrawMario:
    mov al, [invuln_timer]
    test al, 1
    jnz near .ret

    push ax
    push bx
    push dx
    push si

    mov ax, [mario_x + 1]
    sub ax, [camera_x]
    mov bx, [mario_y + 1]

    ; Direction flag: bit 0 = 1 if facing left (mario_dir == 0)
    xor dx, dx
    cmp byte [mario_dir], 0
    jne near .chk_size
    mov dx, 1

.chk_size:
    cmp byte [mario_hp], 2
    je near .super_mario

    ; Select Small Mario pose (stand / run / jump)
    mov si, spr_mario_stand
    cmp byte [mario_on_ground], 0
    jne near .chk_run
    mov si, spr_mario_jump
    jmp .do_draw
.chk_run:
    cmp word [mario_vx], 0
    je near .do_draw
    test byte [anim_tick], 2
    jz near .do_draw
    mov si, spr_mario_run
    jmp .do_draw

.super_mario:
    mov si, spr_super_mario
    or dx, 2000h            ; Height = 32 in high byte of flags

.do_draw:
    push ax
    push bx
    push si
    push dx
    call DrawSprite

    pop si
    pop dx
    pop bx
    pop ax
.ret:
    ret

; ------------------------------------------------------------------------------
; Name: DrawHUD
; Purpose: Renders top 16px HUD bar with SCORE (6d), COINS (x+2d), WORLD 1-1,
;          TIME (3d), LIVES (x+1d), and health hearts (Section 5.14)
; Inputs: None | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
DrawHUD:
    push ax

    push 0
    push 0
    push 320
    push 16
    push C_BLACK
    call FillRect

    ; SCORE (6 digits)
    push 4
    push 4
    push word [score_hi]
    push word [score_lo]
    push 6
    push C_WHITE
    call DrawNumber

    ; COINS (x + 2 digits)
    push 64
    push 4
    push str_coin_x
    push C_YELLOW
    call DrawString

    push 80
    push 4
    push 0
    movzx ax, byte [coins]
    push ax
    push 2
    push C_WHITE
    call DrawNumber

    ; WORLD 1-1
    push 112
    push 4
    push str_world
    push C_WHITE
    call DrawString

    ; TIME (3 digits)
    push 196
    push 4
    push str_time_lbl
    push C_YELLOW
    call DrawString

    push 216
    push 4
    push 0
    push word [level_time]
    push 3
    push C_WHITE
    call DrawNumber

    ; LIVES (x + 1 digit)
    push 252
    push 4
    push str_lives_x
    push C_RED
    call DrawString

    push 268
    push 4
    push 0
    movzx ax, byte [lives]
    push ax
    push 1
    push C_WHITE
    call DrawNumber

    ; 2 HP Hearts at far right
    push 288
    push 4
    push 10
    push 8
    push C_RED
    call FillRect

    mov ax, C_GRAY
    cmp byte [mario_hp], 2
    jne near .h2
    mov ax, C_RED
.h2:
    push 302
    push 4
    push 10
    push 8
    push ax
    call FillRect

    pop ax
    ret

DrawPauseOverlay:
    push 88
    push 72
    push 144
    push 48
    push C_BLACK
    call FillRect

    push 136
    push 82
    push str_paused
    push C_YELLOW
    call DrawString

    push 96
    push 100
    push str_resume
    push C_WHITE
    call DrawString
    ret

RenderLifeLost:
    push ax
    push C_BLACK
    call ClearBuffer

    push 124
    push 60
    push str_world
    push C_WHITE
    call DrawString

    push 132
    push 88
    push spr_mario_stand
    push 0
    call DrawSprite

    push 156
    push 92
    push str_lives_x
    push C_WHITE
    call DrawString

    push 176
    push 92
    push 0
    movzx ax, byte [lives]
    push ax
    push 1
    push C_YELLOW
    call DrawNumber

    push 120
    push 120
    push str_lives_left
    push C_WHITE
    call DrawString

    pop ax
    ret

RenderWin:
    push ax
    push C_BLUE
    call ClearBuffer

    push 36
    push 24
    push 248
    push 148
    push C_BLACK
    call FillRect

    push 104
    push 34
    push str_lvl_comp
    push C_YELLOW
    call DrawString

    push 68
    push 58
    push str_lbl_flag
    push C_WHITE
    call DrawString
    push 196
    push 58
    push 0
    push word [win_flag_bonus]
    push 4
    push C_YELLOW
    call DrawNumber

    push 68
    push 76
    push str_lbl_coins
    push C_WHITE
    call DrawString
    push 196
    push 76
    push 0
    movzx ax, byte [coins]
    push ax
    push 2
    push C_YELLOW
    call DrawNumber

    push 68
    push 94
    push str_lbl_tbonus
    push C_WHITE
    call DrawString
    push 196
    push 94
    push 0
    push word [win_time_bonus]
    push 5
    push C_YELLOW
    call DrawNumber

    push 68
    push 116
    push str_lbl_fscore
    push C_LGREEN
    call DrawString
    push 196
    push 116
    push word [score_hi]
    push word [score_lo]
    push 6
    push C_WHITE
    call DrawNumber

    push 88
    push 146
    push str_press_ent
    push C_YELLOW
    call DrawString

    pop ax
    ret

RenderGameOver:
    push ax
    push C_BLACK
    call ClearBuffer

    push 40
    push 30
    push 240
    push 136
    push C_RED
    call FillRect

    push 124
    push 44
    push str_game_over
    push C_YELLOW
    call DrawString

    push 68
    push 72
    push str_lbl_fscore
    push C_WHITE
    call DrawString
    push 196
    push 72
    push word [score_hi]
    push word [score_lo]
    push 6
    push C_YELLOW
    call DrawNumber

    push 68
    push 92
    push str_lbl_coins
    push C_WHITE
    call DrawString
    push 196
    push 92
    push 0
    movzx ax, byte [coins]
    push ax
    push 2
    push C_YELLOW
    call DrawNumber

    push 68
    push 112
    push str_lbl_time
    push C_WHITE
    call DrawString
    push 196
    push 112
    push 0
    push word [level_time]
    push 3
    push C_YELLOW
    call DrawNumber

    push 88
    push 140
    push str_press_ent
    push C_WHITE
    call DrawString

    pop ax
    ret

