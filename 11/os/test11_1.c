#include "defines.h"
#include "kozos.h"
#include "lib.h"

int test11_1_main(int argc, char *argv[])
{
  char *p;
  int size;

  puts("test11_1 started.\n");

  /* Receive a static area by message */
  puts("test11_1 recv in.\n");
  kz_recv(MSGBOX_ID_MSGBOX1, &size, &p); /* Receive */
  puts("test11_1 recv out.\n");
  puts(p);

  /* Receive a dynamically allocated area by message */
  puts("test11_1 recv in.\n");
  kz_recv(MSGBOX_ID_MSGBOX1, &size, &p); /* Receive */
  puts("test11_1 recv out.\n");
  puts(p);
  kz_kmfree(p); /* Free the memory */

  /* Send a static area by message */
  puts("test11_1 send in.\n");
  kz_send(MSGBOX_ID_MSGBOX2, 15, "static memory\n"); /* Send */
  puts("test11_1 send out.\n");

  /* Send a dynamically allocated area by message */
  p = kz_kmalloc(18); /* Allocate memory */
  strcpy(p, "allocated memory\n");
  puts("test11_1 send in.\n");
  kz_send(MSGBOX_ID_MSGBOX2, 18, p); /* Send */
  puts("test11_1 send out.\n");
  /* The receiver frees the memory, so it is not freed here */

  puts("test11_1 exit.\n");

  return 0;
}
