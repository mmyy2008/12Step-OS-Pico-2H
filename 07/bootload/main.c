#include "defines.h"
#include "board.h"
#include "interrupt.h"
#include "serial.h"
#include "xmodem.h"
#include "elf.h"
#include "lib.h"

static int init(void)
{
  /* Symbols defined in the linker script */
  extern int erodata, data_start, edata, bss_start, ebss;

  /*
   * Initialize the data and BSS areas.
   * Global variables are not initialized until this is done.
   */
  memcpy(&data_start, &erodata, (long)&edata - (long)&data_start);
  memset(&bss_start, 0, (long)&ebss - (long)&bss_start);

  /* Initialize the software interrupt vectors */
  softvec_init();

  board_init();  /* Added: required only on Pico 2 H */

  /* Initialize the serial device */
  serial_init(SERIAL_DEFAULT_DEVICE);

  return 0;
}

/* Hex dump of memory */
static int dump(char *buf, long size)
{
  long i;

  if (size < 0) {
    puts("no data.\n");
    return -1;
  }
  for (i = 0; i < size; i++) {
    putxval(buf[i], 2);
    if ((i & 0xf) == 15) {
      puts("\n");
    } else {
      if ((i & 0xf) == 7) puts(" ");
      puts(" ");
    }
  }
  puts("\n");

  return 0;
}

static void wait()
{
  volatile long i;
  for (i = 0; i < 300000; i++)
    ;
}

int main(void)
{
  static char buf[16];
  static long size = -1;
  static unsigned char *loadbuf = NULL;
  char *entry_point;
  void (*f)(void);
  extern int buffer_start; /* Buffer defined in the linker script */

  INTR_DISABLE; /* Disable interrupts */

  init();

  puts("kzload (kozos boot loader) started.\n");

  while (1) {
    puts("kzload> "); /* Prompt */
    gets(buf); /* Receive a command from the serial port */

    if (!strcmp(buf, "load")) { /* Download a file with XMODEM */
      loadbuf = (char *)(&buffer_start);
      size = xmodem_recv(loadbuf);
      wait(); /* Wait until the transfer program exits and the terminal is back */
      if (size < 0) {
        puts("\nXMODEM receive error!\n");
      } else {
        puts("\nXMODEM receive succeeded.\n");
      }
    } else if (!strcmp(buf, "dump")) { /* Hex dump of memory */
      puts("size: ");
      putxval(size, 0);
      puts("\n");
      dump(loadbuf, size);
    } else if (!strcmp(buf, "run")) { /* Run an ELF file */
      entry_point = elf_load(loadbuf); /* Load (expand) it into memory */
      if (!entry_point) {
        puts("run error!\n");
      } else {
        puts("starting from entry point: ");
        putxval((unsigned long)entry_point, 0);
        puts("\n");
        /* Added for Pico 2 H: make sure the copied code is visible to instruction fetch */
        __asm__ volatile ("dsb\n\tisb" ::: "memory");
        f = (void (*)(void))entry_point;
        f(); /* Hand control to the loaded program */
        /* Never returns here */
      }
    } else {
      puts("unknown.\n");
    }
  }

  return 0;
}
