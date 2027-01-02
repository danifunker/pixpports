/* ffi_arm.S: the calls and closures of libffi for 32-bit ARM Windows, for clang's assembler: what
   libffi-3.8.3/src/arm/sysv_msvc_arm32.S (for armasm) does, with a chain of compares for its jump tables. Thumb-2 only:
   Windows runs no ARM code. Each part has a made-up start before its entry, so that exceptions unwind through it */
#define LIBFFI_ASM
#include "internal.h"
    .syntax unified
    .thumb
    .text

    .macro FAKE name
    .p2align 3
    .def \name\()_fake; .scl 3; .type 32; .endef
    .thumb_func
\name\()_fake:
    .seh_proc \name\()_fake
    .endm
    .macro ENTRY name
    .globl \name
    .def \name; .scl 2; .type 32; .endef
    .thumb_func
\name:
    .endm

/* ffi_call_VFP(stack, frame, fn, vfp_used): frame is { fp, lr, rvalue, type, closure } */
    FAKE ffi_call_VFP
    push.w {r11, lr}
    .seh_save_regs_w {r11, lr}
    .seh_endprologue
    ENTRY ffi_call_VFP
    cmp r3, #3
    bgt 1f
    vldr d0, [r0]
    b 2f
1:  vldm r0, {d0-d7}
2:  add r0, r0, #64
    b.w ffi_call_SYSV
    .seh_endproc

/* ffi_call_SYSV(stack, frame, fn) */
    FAKE ffi_call_SYSV
    push.w {r11, lr}
    .seh_save_regs_w {r11, lr}
    mov r11, sp
    .seh_save_sp r11
    .seh_endprologue
    ENTRY ffi_call_SYSV
    stm.w r1, {r11, lr}
    mov r11, r1
    mov sp, r0
    mov lr, r2
    ldr.w r12, [r11, #16]
    pop.w {r0-r3}
    blx lr
    ldr.w r2, [r11, #8]
    ldr.w r3, [r11, #12]
    mov sp, r11
    cmp r3, #ARM_TYPE_INT
    beq 4f
    cmp r3, #ARM_TYPE_INT64
    beq 3f
    cmp r3, #ARM_TYPE_VFP_S
    beq 0f
    cmp r3, #ARM_TYPE_VFP_D
    beq 1f
    cmp r3, #ARM_TYPE_VFP_N
    beq 2f
    pop.w {r11, pc}
0:  vstr s0, [r2]
    pop.w {r11, pc}
1:  vstr d0, [r2]
    pop.w {r11, pc}
2:  vstm r2, {d0-d3}
    pop.w {r11, pc}
3:  str r1, [r2, #4]
4:  str r0, [r2]
    pop.w {r11, pc}
    .seh_endproc

/* The closures: the trampoline leaves the address of the closure in r12 (16 bytes of code, then cif, fun, user_data).
   ffi_closure_inner_*(cif, fun, user_data, frame) gets { vfp_space[64], result[32], the arguments: r0-r3 and the
   caller's stack } and gives the type of the result */
    .macro CLOSURE name, inner, vfp
    .p2align 3
    ENTRY \name
    .seh_proc \name
    push {r0-r3}
    .seh_stackalloc 16
    sub sp, sp, #96
    .seh_stackalloc 96
    push.w {r11, lr}
    .seh_save_regs_w {r11, lr}
    .seh_endprologue
    add r3, sp, #8
    .if \vfp
    vstm r3, {d0-d7}
    .endif
    ldr.w r0, [r12, #16]
    ldr.w r1, [r12, #20]
    ldr.w r2, [r12, #24]
    bl \inner
    add r2, sp, #72
    cmp r0, #ARM_TYPE_INT
    beq 4f
    cmp r0, #ARM_TYPE_INT64
    beq 3f
    cmp r0, #ARM_TYPE_VFP_S
    beq 0f
    cmp r0, #ARM_TYPE_VFP_D
    beq 1f
    cmp r0, #ARM_TYPE_VFP_N
    bne 5f
    vldm r2, {d0-d3}
    b 5f
0:  vldr s0, [r2]
    b 5f
1:  vldr d0, [r2]
    b 5f
3:  ldr r1, [r2, #4]
4:  ldr r0, [r2]
5:  pop.w {r11, lr}
    add sp, sp, #112
    bx lr
    .seh_endproc
    .endm

    CLOSURE ffi_closure_SYSV, ffi_closure_inner_SYSV, 0
    CLOSURE ffi_closure_VFP, ffi_closure_inner_VFP, 1

/* (closures of Go: not here) */
    ENTRY ffi_go_closure_SYSV
    ENTRY ffi_go_closure_VFP
    udf #0

/* (copied to each closure, whose fourth word is the function to go to) */
    .p2align 3
    ENTRY ffi_arm_trampoline
    subw r12, pc, #4
    ldr.w pc, [pc, #4]
    .long 0, 0
