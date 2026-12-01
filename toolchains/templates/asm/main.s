// Aster 汇编模板：开 240×150 窗、铺渐变底、写两行字、等 q 退出
// 编译：./build.sh asm main.s demo      入口 main，svc 0 用 x8 传调用号
    .section .text
    .global main
main:
    stp x29, x30, [sp, #-16]!
    mov x29, sp

    // win = WIN_CREATE("ASM 模板", 240, 150)
    mov x0, #1070
    adrp x1, title
    add x1, x1, :lo12:title
    mov x2, #240
    mov x3, #150
    svc #0
    cmp x0, #0
    b.lt fail

    // fb = WIN_MAP(0,0,0)
    mov x0, #1071
    mov x1, #0
    mov x2, #0
    mov x3, #0
    svc #0
    mov x19, x0

    // 渐变底：逐行铺色
    mov x9, #0
row:
    cmp x9, #150
    b.ge text
    mov x10, #0
col:
    cmp x10, #240
    b.ge row_next
    mov x11, #240
    mul x11, x11, x9
    add x11, x11, x10
    lsl x11, x11, #2
    add x11, x19, x11
    mov w12, #0x2233
    movk w12, #0x1a, lsl #16
    str w12, [x11]
    add x10, x10, #1
    b col
row_next:
    add x9, x9, #1
    b row

text:
    mov x0, #1076
    mov x1, #0
    svc #0
    mov x0, #1075
    mov x1, #16
    mov x2, #20
    adrp x3, msg1
    add x3, x3, :lo12:msg1
    svc #0
    mov x0, #1075
    mov x1, #16
    mov x2, #44
    adrp x3, msg2
    add x3, x3, :lo12:msg2
    svc #0
    mov x0, #1072
    mov x1, #0
    mov x2, #0
    mov x3, #0
    svc #0

    sub sp, sp, #32
wait:
    mov x0, #1073
    mov x1, sp
    mov x2, #0
    mov x3, #0
    svc #0
    cmp x0, #3
    b.eq done
    ldr x0, [sp]            // ev[0]
    cmp x0, #1
    b.ne tick
    ldr x1, [sp, #8]        // ev[1] = 键值
    cmp x1, #'q'
    b.eq done
    cmp x1, #27
    b.eq done
tick:
    mov x0, #64
    mov x1, #12
    svc #0
    b wait

done:
    add sp, sp, #32
    mov x0, #1074
    mov x1, #0
    svc #0
    mov x0, #0
fail:
    ldp x29, x30, [sp], #16
    ret

    .section .rodata
title:  .asciz "ASM 模板"
msg1:   .asciz "Aster 汇编模板"
msg2:   .asciz "q 退出"
    .section .note.GNU-stack,"",%progbits
