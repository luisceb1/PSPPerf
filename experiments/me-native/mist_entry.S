/* SPDX-License-Identifier: MIT */
/* Explicit callback epilogue for the MIST ABI. meMistFinish does not
 * return normally: it jumps to the firmware handler continuation.
 * Do not depend on GCC sibling-call optimization to unwind our frame.
 * The pinned firmware ABI still requires independent hardware review. */
    .text
    .align 2
    .set noreorder
    .globl pspperf_mist_worker
    .type pspperf_mist_worker,@function
    .ent pspperf_mist_worker
pspperf_mist_worker:
    addiu $sp,$sp,-32
    sw $ra,28($sp)
    jal pspperf_mist_compute
    nop
    lw $ra,28($sp)
    j meMistFinish
    addiu $sp,$sp,32
    .end pspperf_mist_worker
    .size pspperf_mist_worker,.-pspperf_mist_worker
