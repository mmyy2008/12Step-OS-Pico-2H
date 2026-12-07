#include "defines.h"
#include "kozos.h"
#include "intr.h"
#include "interrupt.h"
#include "serial.h"
#include "lib.h"
#include "consdrv.h"

#define CONS_BUFFER_SIZE 24

static struct consreg {
  kz_thread_id_t id; /* Thread using the console */
  int index;         /* Serial port number */

  char *send_buf;    /* Send buffer */
  char *recv_buf;    /* Receive buffer */
  int send_len;      /* Amount of data in the send buffer */
  int recv_len;      /* Amount of data in the receive buffer */
} consreg[CONSDRV_DEVICE_NUM];

/*
 * send_char() and send_string() change the send buffer and are not
 * reentrant. When called from a thread, call them with interrupts
 * disabled.
 */

/* Send the first character of the send buffer */
static void send_char(struct consreg *cons)
{
  int i;
  serial_send_byte(cons->index, cons->send_buf[0]);
  cons->send_len--;
  /* The first character has been sent, so shift the rest by one */
  for (i = 0; i < cons->send_len; i++)
    cons->send_buf[i] = cons->send_buf[i + 1];
}

/* Write a string to the send buffer and start sending */
static void send_string(struct consreg *cons, char *str, int len)
{
  int i;
  for (i = 0; i < len; i++) { /* Copy the string to the send buffer */
    if (str[i] == '\n') /* \n -> \r\n */
      cons->send_buf[cons->send_len++] = '\r';
    cons->send_buf[cons->send_len++] = str[i];
  }
  /*
   * If the send interrupt is disabled, sending has not started: start it.
   * If it is enabled, sending is in progress, and the data in the buffer
   * is sent by the send interrupt, so nothing needs to be done.
   */
  if (cons->send_len && !serial_intr_is_send_enable(cons->index)) {
    serial_intr_send_enable(cons->index); /* Enable the send interrupt */
    send_char(cons); /* Start sending */
  }
}

/*
 * The following is called from the interrupt handler, asynchronously.
 * Only call functions that are reentrant, are never called from threads,
 * or are called from threads only with interrupts disabled.
 * It runs in non-task context, so no system calls (use service calls).
 */
static int consdrv_intrproc(struct consreg *cons)
{
  unsigned char c;
  char *p;

  if (serial_is_recv_enable(cons->index)) { /* Receive interrupt */
    c = serial_recv_byte(cons->index);
    if (c == '\r') /* Convert \r -> \n */
      c = '\n';

    send_string(cons, &c, 1); /* Echo back */

    if (cons->id) {
      if (c != '\n') {
	/* Not a newline: keep it in the receive buffer */
	cons->recv_buf[cons->recv_len++] = c;
      } else {
	/*
	 * Enter was pressed: send the buffer to the command thread.
	 * (This is an interrupt handler, so use service calls.)
	 */
	p = kx_kmalloc(CONS_BUFFER_SIZE);
	memcpy(p, cons->recv_buf, cons->recv_len);
	kx_send(MSGBOX_ID_CONSINPUT, cons->recv_len, p);
	cons->recv_len = 0;
      }
    }
  }

  if (serial_is_send_enable(cons->index)) { /* Send interrupt */
    if (!cons->id || !cons->send_len) {
      /* Nothing left to send: stop sending */
      serial_intr_send_disable(cons->index);
    } else {
      /* More data to send: send the next character */
      send_char(cons);
    }
  }

  return 0;
}

/* Interrupt handler */
static void consdrv_intr(void)
{
  int i;
  struct consreg *cons;

  for (i = 0; i < CONSDRV_DEVICE_NUM; i++) {
    cons = &consreg[i];
    if (cons->id) {
      if (serial_is_send_enable(cons->index) ||
	  serial_is_recv_enable(cons->index))
	/* An interrupt is pending: handle it */
	consdrv_intrproc(cons);
    }
  }
}

static int consdrv_init(void)
{
  memset(consreg, 0, sizeof(consreg));
  return 0;
}

/* Handle a request from a thread */
static int consdrv_command(struct consreg *cons, kz_thread_id_t id,
			   int index, int size, char *command)
{
  switch (command[0]) {
  case CONSDRV_CMD_USE: /* Start using the console driver */
    cons->id = id;
    cons->index = command[1] - '0';
    cons->send_buf = kz_kmalloc(CONS_BUFFER_SIZE);
    cons->recv_buf = kz_kmalloc(CONS_BUFFER_SIZE);
    cons->send_len = 0;
    cons->recv_len = 0;
    serial_init(cons->index);
    serial_intr_recv_enable(cons->index); /* Enable the receive interrupt */
    break;

  case CONSDRV_CMD_WRITE: /* Write a string to the console */
    /*
     * send_string() changes the send buffer and is not reentrant,
     * so call it with interrupts disabled.
     */
    INTR_DISABLE;
    send_string(cons, command + 1, size - 1); /* Send the string */
    INTR_ENABLE;
    break;

  default:
    break;
  }

  return 0;
}

int consdrv_main(int argc, char *argv[])
{
  int size, index;
  kz_thread_id_t id;
  char *p;

  consdrv_init();
  kz_setintr(SOFTVEC_TYPE_SERINTR, consdrv_intr); /* Register the interrupt handler */

  while (1) {
    id = kz_recv(MSGBOX_ID_CONSOUTPUT, &size, &p);
    index = p[0] - '0';
    consdrv_command(&consreg[index], id, index, size - 1, p + 1);
    kz_kmfree(p);
  }

  return 0;
}
