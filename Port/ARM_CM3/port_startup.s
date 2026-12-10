
.syntax unified
.cpu cortex-m3
.thumb

.global port_start_first_task_asm
.global SVC_Handler
.global PendSV_Handler

.extern scheduler_context_switch

/* Start first task */
.section .text.port_start_first_task_asm, "ax", %progbits
.align 2
.thumb_func

port_start_first_task_asm:
    svc #0

1:
    b 1b


/* SVC: restore first task context */
.section .text.SVC_Handler, "ax", %progbits
.align 2
.thumb_func

SVC_Handler:
    /* MSP points to hardware frame containing argument R0 */
    mrs r0, msp
    ldr r0, [r0]

    /* Restore R4-R7 */
    ldmia r0!, {r4-r7}

    /* Restore R8-R11 */
    ldr r1, [r0, #0]
    mov r8, r1
    ldr r1, [r0, #4]
    mov r9, r1
    ldr r1, [r0, #8]
    mov r10, r1
    ldr r1, [r0, #12]
    mov r11, r1
    adds r0, #16

    /* Set PSP to hardware exception frame */
    msr psp, r0

    /* Restore MSP past SVC exception frame */
    mrs r1, msp
    adds r1, #32

    /* Account for optional alignment padding */
    ldr r2, [r1, #-4]
    lsrs r2, r2, #9
    beq 2f
    adds r1, #4

2:
    msr msp, r1

    /* Privileged Thread Mode, use PSP */
    movs r0, #2
    msr CONTROL, r0
    isb

    ldr r0, =0xFFFFFFFD
    mov lr, r0
    bx lr

.align 2
.ltorg


/* PendSV: save and restore task context */
.section .text.PendSV_Handler, "ax", %progbits
.align 2
.thumb_func

PendSV_Handler:
    /* Preserve interrupt mask */
    mrs r2, primask
    cpsid i

    /* Save PRIMASK and EXC_RETURN.
       Two registers = 8 bytes, preserving alignment. */
    push {r2, lr}

    /* Save task software context */
    mrs r0, psp
    stmdb r0!, {r4-r11}

    /* Select next task */
    bl scheduler_context_switch

    /* NULL means unrecoverable scheduler fault */
    cmp r0, #0
    beq 3f

    /* Restore next task context */
    ldmia r0!, {r4-r11}
    msr psp, r0

    /* Restore PRIMASK and EXC_RETURN */
    pop {r2, lr}
    msr primask, r2
    bx lr

3:
    b 3b
