; ==============================================================================
; CONSTANTS & CONFIGURATION (Appendix A)
; ==============================================================================
SCREEN_W        EQU 320
SCREEN_H        EQU 200
PLAY_H          EQU 192                         ; Bottom 8px reserved black
TILE_SIZE       EQU 16
MAP_COLS        EQU 60
MAP_ROWS        EQU 12
WORLD_W         EQU (MAP_COLS * TILE_SIZE)      ; 960 pixels
MAX_CAM_X       EQU (WORLD_W - SCREEN_W)        ; 640 pixels
VIDEO_SEG       EQU 0A000h

; Game States (Section 5.12 - Indexed Jump Table)
STATE_TITLE     EQU 0
STATE_PLAYING   EQU 1
STATE_PAUSED    EQU 2
STATE_LIFELOST  EQU 3
STATE_WIN       EQU 4
STATE_GAMEOVER  EQU 5
STATE_EXIT      EQU 6
STATE_DYING     EQU 7
STATE_WIN_SEQ   EQU 8

; Scan Codes (Appendix A.3)
KEY_ESC         EQU 01h
KEY_ENTER       EQU 1Ch
KEY_P           EQU 19h
KEY_LSHIFT      EQU 2Ah
KEY_SPACE       EQU 39h
KEY_UP          EQU 48h
KEY_LEFT        EQU 4Bh
KEY_RIGHT       EQU 4Dh
KEY_DOWN        EQU 50h

; Tile Codes (Appendix A.2)
T_SKY           EQU 0
T_GROUND        EQU 1
T_BRICK         EQU 2
T_Q_COIN        EQU 3
T_Q_MUSH        EQU 4
T_EMPTY         EQU 5
T_PIPE_TL       EQU 6
T_PIPE_TR       EQU 7
T_PIPE_BL       EQU 8
T_PIPE_BR       EQU 9
T_STAIR         EQU 10
T_COIN          EQU 11
T_FLAG          EQU 12

; VGA Mode 13h Palette Colours
C_BLACK         EQU 0
C_DBLUE         EQU 1       ; Mario Overalls (distinct from sky)
C_GREEN         EQU 2       ; Pipe / Grass
C_RED           EQU 4       ; Mario Hat / Mushroom / Hearts
C_BROWN         EQU 6       ; Ground / Brick / Goomba
C_LGRAY         EQU 7       ; Castle / Shading
C_GRAY          EQU 8       ; Empty block / HUD border
C_BLUE          EQU 9       ; Sky Blue
C_LGREEN        EQU 10      ; Grass / Pipe highlight
C_LRED          EQU 12      ; Brick / Mushroom highlight
C_YELLOW        EQU 14      ; Coin / ? Block / Text
C_WHITE         EQU 15      ; Text / Eyes / Clouds
C_TAN           EQU 42      ; Stair / Skin (Explicitly set in DAC)

; 8.8 Fixed-Point Physics Constants (Scaled for smooth 18.2 Hz playability)
ACCEL_WALK      EQU 0028h   ; Walk acceleration
ACCEL_BRAKE     EQU 0050h   ; Faster deceleration when pressing opposite dir
FRICTION        EQU 0018h   ; Natural ground friction
MAX_WALK_SPD    EQU 0200h   ; 2.0 px/tick
MAX_RUN_SPD     EQU 0320h   ; 3.125 px/tick
GRAVITY         EQU 0058h   ; Gravity per tick
JUMP_VEL        EQU 0F980h  ; -6.5 px/tick (clears 3-tile pipe & 4-stair easily)
JUMP_CUTOFF     EQU 0FE00h  ; -2.0 px/tick variable jump cutoff
MAX_FALL_SPD    EQU 0480h   ; 4.5 px/tick terminal velocity
STOMP_BOUNCE    EQU 0FC80h  ; -3.5 px/tick bounce
DEATH_JUMP_VEL  EQU 0FA80h  ; ~48px arc upward leap on death

MAX_ENEMIES     EQU 8

; Background (custom DAC colours, indices 64..73)
C_SKY0          EQU 64      ; 8 sky gradient shades: 64..71 (top -> horizon)
C_HILL          EQU 72      ; distant hill body (soft green)
C_HILL2         EQU 73      ; distant hill highlight cap
SKY_BANDS       EQU 8       ; 8 bands x 24 px = 192 px
CLOUD_COUNT     EQU 6
HILL_COUNT      EQU 5


; Cheat / Debug Hotkeys
KEY_1           EQU 02h
KEY_2           EQU 03h
KEY_3           EQU 04h
KEY_4           EQU 05h
KEY_5           EQU 06h
