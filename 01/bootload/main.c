#include "defines.h"
#include "board.h"
#include "serial.h"
#include "lib.h"

int main(void)
{
  board_init();  /* Added: required only on Pico 2 H */
  serial_init(SERIAL_DEFAULT_DEVICE);

  puts("Hello World!\n");

  while (1)
    ;

  return 0;
}
