	.syntax unified
	.cpu cortex-m33
	.thumb

	.section .text
	.global	start
	.type	start, %function
	.thumb_func
start:
	ldr	r0, =_bootstack	/* Use the boot stack */
	mov	sp, r0
	bl	main
1:	b	1b

/*
 * Thread dispatch: dispatch(&context)
 *
 * context->sp points to the thread's stack, which holds
 *   r4-r12, lr(EXC_RETURN)            pushed by intr.S
 *   r0-r3, r12, lr, pc, xPSR          pushed by the CPU
 */
	.global	dispatch
	.type	dispatch, %function
	.thumb_func
dispatch:
	ldr	r0, [r0]	/* r0 = the thread's stack pointer */
	mrs	r1, ipsr	/* Exception number (0 = thread mode) */
	cbz	r1, 1f
	mov	sp, r0
	pop	{r4-r12, lr}	/* Restore the registers saved by intr.S */
	bx	lr		/* Return from the exception: the CPU restores the rest */

	/*
	 * First dispatch from kz_start(): we are in thread mode, so
	 * "bx EXC_RETURN" does not work. Restore the frame by hand.
	 */
1:	mov	sp, r0
	pop	{r4-r11}
	add	sp, sp, #8	/* Skip r12 and EXC_RETURN */
	ldr	r12, [sp, #24]	/* PC from the CPU's frame */
	orr	r12, r12, #1	/* Thumb bit */
	pop	{r0-r3}
	add	sp, sp, #4	/* Skip r12 */
	pop	{lr}
	add	sp, sp, #8	/* Skip pc and xPSR */
	cpsie	i		/* Enable interrupts (needed for svc) */
	bx	r12
