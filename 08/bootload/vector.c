/*
 * Vector table + IMAGE_DEF block
 *
 * Cortex-M: entry 0 is the initial stack pointer, entry 1 the reset
 * handler, entries 2-15 are system exceptions, and entries 16- are
 * the RP2350's 52 IRQs (entry = 16 + IRQ number).
 */
#include "defines.h"

extern void start(void);         /* Startup */
extern void intr_softerr(void);  /* Software error */
extern void intr_syscall(void);  /* System call */
extern void intr_serintr(void);  /* Serial interrupt */
extern char _bootstack;          /* Defined in ld.scr (end of SRAM) */

void (*vectors[])(void) __attribute__((section(".vectors"), used)) = {
  (void (*)(void))&_bootstack, /*  0: initial SP */
  start,                   /*  1: Reset */
  NULL,                    /*  2: NMI */
  intr_softerr,            /*  3: HardFault */
  intr_softerr,            /*  4: MemManage */
  intr_softerr,            /*  5: BusFault */
  intr_softerr,            /*  6: UsageFault */
  intr_softerr,            /*  7: SecureFault */
  NULL, NULL, NULL,        /*  8-10: reserved */
  intr_syscall,            /* 11: SVCall (svc instruction) */
  NULL, NULL,              /* 12: DebugMonitor, 13: reserved */
  NULL,                    /* 14: PendSV */
  NULL,                    /* 15: SysTick */

  /* IRQ 0-31 */
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
  /* IRQ 32-51 */
  NULL,
  intr_serintr,            /* IRQ 33: UART0 */
  intr_serintr,            /* IRQ 34: UART1 */
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
  NULL,
};

/*
 * IMAGE_DEF block: the RP2350 boot ROM only boots an image that has
 * this marker within the first 4KB of flash.
 * "Secure Arm executable for RP2350" (minimum IMAGE_DEF in the datasheet).
 */
const uint32 image_def[] __attribute__((section(".embedded_block"), used)) = {
  0xffffded3, /* PICOBIN_BLOCK_MARKER_START */
  0x10210142, /* IMAGE_TYPE: EXE | Secure | Arm | RP2350 */
  0x000001ff, /* LAST item, size 1 */
  0x00000000, /* Link to next block: 0 = points to itself */
  0xab123579, /* PICOBIN_BLOCK_MARKER_END */
};
