#include "defines.h"
#include "kozos.h"
#include "lib.h"

int test11_2_main(int argc, char *argv[])
{
  char *p;
  int size;

  puts("test11_2 started.\n");

  /* Send a static area by message */
  puts("test11_2 send in.\n");
  kz_send(MSGBOX_ID_MSGBOX1, 15, "static memory\n"); /* Send */
  puts("test11_2 send out.\n");

  /* Send a dynamically allocated area by message */
  p = kz_kmalloc(18); /* Allocate memory */
  strcpy(p, "allocated memory\n");
  puts("test11_2 send in.\n");
  kz_send(MSGBOX_ID_MSGBOX1, 18, p); /* Send */
  puts("test11_2 send out.\n");
  /* The receiver frees the memory, so it is not freed here */

  /* Receive a static area by message */
  puts("test11_2 recv in.\n");
  kz_recv(MSGBOX_ID_MSGBOX2, &size, &p); /* Receive */
  puts("test11_2 recv out.\n");
  puts(p);

  /* Receive a dynamically allocated area by message */
  puts("test11_2 recv in.\n");
  kz_recv(MSGBOX_ID_MSGBOX2, &size, &p); /* Receive */
  puts("test11_2 recv out.\n");
  puts(p);
  kz_kmfree(p); /* Free the memory */

  puts("test11_2 exit.\n");

  return 0;
}
