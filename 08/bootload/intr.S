#include "intr.h"
	.syntax unified
	.cpu cortex-m33
	.thumb

	.section .text

/*
 * Interrupt handler entry and exit.
 *
 * On exception entry the CPU has already pushed r0-r3, r12, lr, pc
 * and xPSR onto the interrupted stack (the thread's stack). Here we
 * push the rest (r4-r11), plus lr, which holds the EXC_RETURN value.
 * r12 is pushed again only to keep the stack 8-byte aligned.
 * Then we switch to the interrupt stack and save the old stack
 * pointer there.
 */
	.macro	INTR_ENTRY_EXIT type
	push	{r4-r12, lr}	/* Save the registers the CPU didn't save */
	mov	r1, sp		/* 2nd argument: interrupted stack pointer */
	ldr	r0, =_intrstack
	mov	sp, r0		/* Use the interrupt stack */
	push	{r0, r1}	/* Save the old stack pointer (r0: padding) */
	movs	r0, #\type	/* 1st argument: software interrupt vector type */
	bl	interrupt	/* Call interrupt() in interrupt.c */
	pop	{r0, r1}
	mov	sp, r1		/* Restore the old stack pointer */
	pop	{r4-r12, lr}	/* Restore the registers */
	bx	lr		/* Return from the exception (lr = EXC_RETURN) */
	.endm

	.global	intr_softerr
	.type	intr_softerr, %function
	.thumb_func
intr_softerr:			/* Software error */
	INTR_ENTRY_EXIT SOFTVEC_TYPE_SOFTERR

	.global	intr_syscall
	.type	intr_syscall, %function
	.thumb_func
intr_syscall:			/* System call */
	INTR_ENTRY_EXIT SOFTVEC_TYPE_SYSCALL

	.global	intr_serintr
	.type	intr_serintr, %function
	.thumb_func
intr_serintr:			/* Serial interrupt */
	INTR_ENTRY_EXIT SOFTVEC_TYPE_SERINTR
