#ifndef _SERIAL_H_INCLUDED_
#define _SERIAL_H_INCLUDED_

int serial_init(int index);                          /* Initialize device */
int serial_is_send_enable(int index);                /* Ready to send? */
int serial_send_byte(int index, unsigned char b);    /* Send one byte */
int serial_is_recv_enable(int index);                /* Data received? */
unsigned char serial_recv_byte(int index);           /* Receive one byte */

#endif
