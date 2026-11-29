Super Mario Engine - split project
Build (run from inside this folder, nasm resolves %include relative to cwd):
    nasm -f bin main.asm -o mario.com
Run in DOSBox:  mount c <this folder> / c: / mario.com

main.asm        header, entry point, MainLoop, StateTable, Do* wrappers, %includes
constants.inc   EQUs (screen, tiles, scan codes, colours, physics)
interrupts.inc  Install/RestoreInterrupts, KeyboardISR, TimerISR, WaitTick
video.inc       mode, palette/font, Clear/Flip, PutPixel, FillRect, DrawSprite/Char/String/Number
game_init.inc   NewGame, ResetLevel
states.inc      Update* for every game state
physics.inc     UpdateMarioPhysics, CheckHorizPoint
items_score.inc blocks, coins, AddScore, mushroom
enemies.inc     CheckRectOverlap, stomp logic, enemies, KillMario, TriggerWin
camera_map.inc UpdateCamera, GetTileAtPixel, IsSolidTile
render.inc      DrawBackground + all Render*/Draw* routines
data.inc        strings, sprites, variables, level map (must stay LAST)
