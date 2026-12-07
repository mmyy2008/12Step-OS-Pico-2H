#include "defines.h"
#include "kozos.h"
#include "interrupt.h"
#include "lib.h"

kz_thread_id_t test09_1_id;
kz_thread_id_t test09_2_id;
kz_thread_id_t test09_3_id;

/* Start the system tasks and user threads */
static int start_threads(int argc, char *argv[])
{
  test09_1_id = kz_run(test09_1_main, "test09_1", 1, 0x100, 0, NULL);
  test09_2_id = kz_run(test09_2_main, "test09_2", 2, 0x100, 0, NULL);
  test09_3_id = kz_run(test09_3_main, "test09_3", 3, 0x100, 0, NULL);

  kz_chpri(15); /* Lowest priority: become the idle thread */
  INTR_ENABLE; /* Enable interrupts */
  while (1) {
    __asm__ volatile ("wfi"); /* Sleep until an interrupt */
  }

  return 0;
}

int main(void)
{
  INTR_DISABLE; /* Disable interrupts */

  puts("kozos boot succeed!\n");

  /* Start the OS */
  kz_start(start_threads, "idle", 0, 0x100, 0, NULL);
  /* Never returns here */

  return 0;
}
