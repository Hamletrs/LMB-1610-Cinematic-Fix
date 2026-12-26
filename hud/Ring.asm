; GPL-3.0-or-later. Win64. Self-contained code plus a separate writable page.
; The two jumps preserve the original return address and all stack arguments.
.code
PUBLIC RingStart, RingBind, RingData
ALIGN 16
RingStart LABEL BYTE
    mov qword ptr [lastY], rcx
    jmp qword ptr [setY]
ALIGN 16
RingBind LABEL BYTE
    cmp r8b, 7
    jne pass
    test rcx, rcx
    jz pass
    cmp rcx, qword ptr [lastY]
    jne pass
    mov r10, qword ptr [mapTable]
    cmp qword ptr [rcx-144h], r10
    jne pass
    movss xmm5, dword ptr [rcx]
    subss xmm5, dword ptr [halfGap]
    movss dword ptr [canvasY], xmm5
    lea rcx, canvasY
pass:
    jmp qword ptr [bindValue]
    db (4096 - ($ - RingStart)) dup (0CCh)
RingData LABEL BYTE
setY dq 0
bindValue dq 0
mapTable dq 0
lastY dq 0
halfGap dd 0
canvasY dd 0
END
