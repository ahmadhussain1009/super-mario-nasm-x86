; ==============================================================================
; CAMERA & MAP HELPERS (Modules 3 & 6)
; ==============================================================================
UpdateCamera:
    push ax
    mov ax, [mario_x + 1]
    sub ax, [camera_x]
    cmp ax, 160
    jle near .ret
    mov ax, [mario_x + 1]
    sub ax, 160
    cmp ax, MAX_CAM_X
    jle near .chk_inc
    mov ax, MAX_CAM_X
.chk_inc:
    cmp ax, [camera_x]
    jle near .ret
    mov [camera_x], ax
.ret:
    pop ax
    ret

; ------------------------------------------------------------------------------
; Name: GetTileAtPixel
; Purpose: Returns tile code and working_map index at world pixel (px, py)
; Inputs: [bp+6]=px, [bp+4]=py
; Outputs: AL = tile_code, SI = map_index
; Registers Changed: AL, SI
; ------------------------------------------------------------------------------
GetTileAtPixel:
    push bp
    mov bp, sp
    push bx
    push cx

    mov cx, [bp+6]          ; px
    mov bx, [bp+4]          ; py
    sar cx, 4               ; col = px / 16
    sar bx, 4               ; row = py / 16
    cmp cx, 0
    jl near .oob
    cmp cx, MAP_COLS
    jge near .oob
    cmp bx, 0
    jl near .oob
    cmp bx, MAP_ROWS
    jge near .oob

    mov si, bx
    imul si, MAP_COLS
    add si, cx
    mov al, [working_map + si]
    jmp .done
.oob:
    xor al, al
    xor si, si
.done:
    pop cx
    pop bx
    pop bp
    ret 4

; ------------------------------------------------------------------------------
; Name: IsSolidTile
; Purpose: Checks if a tile code is solid (T_GROUND..T_STAIR)
; Inputs: [bp+4]=tile_code
; Outputs: AL = 1 if solid, 0 otherwise
; Registers Changed: AL
; ------------------------------------------------------------------------------
IsSolidTile:
    push bp
    mov bp, sp
    mov al, [bp+4]
    cmp al, T_GROUND
    jl near .no
    cmp al, T_STAIR
    jg near .no
    mov al, 1
    pop bp
    ret 2
.no:
    xor al, al
    pop bp
    ret 2

