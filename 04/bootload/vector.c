/*
 * Vector table + IMAGE_DEF block
 *
 * H8: vectors[] is an array of handler addresses starting at address 0.
 * Cortex-M: word 0 is the initial stack pointer, word 1 the reset handler.
 * The RP2350 boot ROM loads SP and PC from here.
 */
#include "defines.h"

extern void start(void);
extern char _stack;        /* Defined in ld.scr (end of SRAM) */

void (*vectors[])(void) __attribute__((section(".vectors"), used)) = {
  (void (*)(void))&_stack,   /* 0: initial SP (end of SRAM) */
  start,                   /* 1: Reset */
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
