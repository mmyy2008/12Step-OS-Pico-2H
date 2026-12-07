#include "defines.h"
#include "serial.h"
#include "lib.h"

int main(void)
{
  static char buf[32];

  puts("Hello World!\n");

  while (1) {
    puts("> ");
    gets(buf); /* Read one line from the console */

    if (!strncmp(buf, "echo", 4)) { /* echo command */
      puts(buf + 4);
      puts("\n");
    } else if (!strcmp(buf, "exit")) { /* exit command */
      break;
    } else {
      puts("unknown.\n");
    }
  }

  return 0;
}
