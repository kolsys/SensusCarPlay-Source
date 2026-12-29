@ guard.s - the helper's way in, and the way back out of a fault (see helper.c).
@ Ported from SensusAndroidAutoPlus by aaayd (GPL-3.0).
    .syntax unified
    .text

@ the loader calls a DLL with (module, reason, reserved), in ARM code, as it starts a program: see ihu/openihu/crt/entry.s
    .globl hud_arm_entry
    .p2align 2
hud_arm_entry:
    .word 0xE92D4010        @ push {r4, lr}
    .word 0xE59FC008        @ ldr  r12, [pc, #8]
    .word 0xE38CC001        @ orr  r12, r12, #1    (Thumb bit)
    .word 0xE12FFF3C        @ blx  r12
    .word 0xE8BD8010        @ pop  {r4, pc}
    .word hud_entry

@ int guarded(u32 *slot, void (*fn)(void *), void *arg): 0, or 1 if there was a fault in it. on_fault goes on at guarded_back, with
@ sp = *slot, r4 = slot and r0 = 1
    .thumb
    .globl guarded
    .p2align 2
    .thumb_func
guarded:
    push  {r4-r11, lr}
    sub   sp, sp, #4
    vpush {d8-d15}
    mov   r4, r0
    mov   r3, sp
    str   r3, [r4]
    mov   r0, r2
    blx   r1
    movs  r0, #0
    .globl guarded_back
    .thumb_func
guarded_back:
    movs  r1, #0
    str   r1, [r4]
    vpop  {d8-d15}
    add   sp, sp, #4
    pop   {r4-r11, pc}
