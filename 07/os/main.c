#include "defines.h"
#include "intr.h"
#include "interrupt.h"
#include "serial.h"
#include "lib.h"

/* Interrupt handler: called for each received character */
static void intr(softvec_type_t type, unsigned long sp)
{
  int c;
  static char buf[32];
  static int len;

  c = getc();

  if (c != '\n') {
    buf[len++] = c;
  } else {
    buf[len++] = '\0';
    if (!strncmp(buf, "echo", 4)) {
      puts(buf + 4);
      puts("\n");
    } else {
      puts("unknown.\n");
    }
    puts("> ");
    len = 0;
  }
}

int main(void)
{
  INTR_DISABLE; /* Disable interrupts */

  puts("kozos boot succeed!\n");

  softvec_setintr(SOFTVEC_TYPE_SERINTR, intr);
  serial_intr_recv_enable(SERIAL_DEFAULT_DEVICE);

  puts("> ");

  INTR_ENABLE; /* Enable interrupts */
  while (1) {
    __asm__ volatile ("wfi"); /* Sleep until an interrupt */
  }

  return 0;
}
