; ==============================================================================
; EL2003 - Computer Organization and Assembly Language | Fall 2026
; Project: Super Mario Engine (16-bit Real Mode .COM Executable)
; Target: NASM (-f bin) + DOSBox v0.74-3
; ==============================================================================

BITS 16
CPU 386
ORG 100h

%include "constants.inc"

; ==============================================================================
; ENTRY POINT & STATE MACHINE JUMP TABLE (Module 14)
; ==============================================================================
start:
    cld
    mov ax, cs
    add ax, 1000h
    mov [buf_seg], ax

    call InstallInterrupts
    call SetVideoMode13h
    call InitPaletteAndFont

    mov byte [game_state], STATE_TITLE
    mov byte [menu_sel], 0

MainLoop:
    movzx bx, byte [game_state]
    cmp bx, STATE_EXIT
    je near ExitProgram
    cmp bx, 8
    ja near ExitProgram

    call WaitTick

    movzx bx, byte [game_state]
    shl bx, 1
    call [StateTable + bx]
    jmp MainLoop

ExitProgram:
    call StopSound
    call RestoreInterrupts
    call SetTextMode
    mov ax, 4C00h
    int 21h

StateTable:
    dw DoTitle              ; 0: STATE_TITLE
    dw DoPlaying            ; 1: STATE_PLAYING
    dw DoPaused             ; 2: STATE_PAUSED
    dw DoLifeLost           ; 3: STATE_LIFELOST
    dw DoWin                ; 4: STATE_WIN
    dw DoGameOver           ; 5: STATE_GAMEOVER
    dw ExitProgram          ; 6: STATE_EXIT
    dw DoDying              ; 7: STATE_DYING
    dw DoWinSeq             ; 8: STATE_WIN_SEQ

; ------------------------------------------------------------------------------
; Name: DoTitle .. DoWinSeq
; Purpose: Per-state dispatch wrappers invoked via StateTable
; Inputs: None | Outputs: None | Registers Changed: None
; ------------------------------------------------------------------------------
DoTitle:
    call UpdateTitle
    call RenderTitle
    call FlipBuffer
    ret

DoPlaying:
    call UpdatePlaying
    call RenderPlaying
    call FlipBuffer
    ret

DoPaused:
    call UpdatePaused
    call RenderPlaying
    call DrawPauseOverlay
    call FlipBuffer
    ret

DoLifeLost:
    call UpdateTimerScreen
    call RenderLifeLost
    call FlipBuffer
    ret

DoWin:
    call UpdateEndScreen
    call RenderWin
    call FlipBuffer
    ret

DoGameOver:
    call UpdateEndScreen
    call RenderGameOver
    call FlipBuffer
    ret

DoDying:
    call UpdateDying
    call RenderPlaying
    call FlipBuffer
    ret

DoWinSeq:
    call UpdateWinSeq
    call RenderPlaying
    call FlipBuffer
    ret


%include "interrupts.inc"
%include "video.inc"
%include "game_init.inc"
%include "states.inc"
%include "physics.inc"
%include "items_score.inc"
%include "enemies.inc"
%include "camera_map.inc"
%include "render.inc"
%include "cheats.inc"
%include "sound.inc"
%include "data.inc"
