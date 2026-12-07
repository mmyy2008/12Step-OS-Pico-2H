#ifndef _INTERRUPT_H_INCLUDED_
#define _INTERRUPT_H_INCLUDED_

/* Symbol defined in the linker script (an array of unknown size) */
extern char softvec[];
#define SOFTVEC_ADDR (softvec)

typedef short softvec_type_t;  /* Software interrupt vector type */

/* Handler type */
typedef void (*softvec_handler_t)(softvec_type_t type, unsigned long sp);

/* Software interrupt vectors */
#define SOFTVECS ((softvec_handler_t *)SOFTVEC_ADDR)

/* Enable / disable interrupts (PRIMASK) */
#define INTR_ENABLE  __asm__ volatile ("cpsie i" ::: "memory")
#define INTR_DISABLE __asm__ volatile ("cpsid i" ::: "memory")

/* Initialize the software interrupt vectors */
int softvec_init(void);

/* Set a software interrupt vector */
int softvec_setintr(softvec_type_t type, softvec_handler_t handler);

/* Common interrupt handler */
void interrupt(softvec_type_t type, unsigned long sp);

#endif
