	.syntax unified
	.cpu cortex-m33
	.thumb

	.section .text
	.global	start
	.type	start, %function
	.thumb_func
start:
	ldr	r0, =_stack
	mov	sp, r0
	bl	main
1:	b	1b
