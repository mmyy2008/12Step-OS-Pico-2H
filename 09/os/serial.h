#ifndef _SERIAL_H_INCLUDED_
#define _SERIAL_H_INCLUDED_

int serial_init(int index);                          /* Initialize device */
int serial_is_send_enable(int index);                /* Ready to send? */
int serial_send_byte(int index, unsigned char b);    /* Send one byte */
int serial_is_recv_enable(int index);                /* Data received? */
unsigned char serial_recv_byte(int index);           /* Receive one byte */
int serial_intr_is_send_enable(int index);           /* Send interrupt enabled? */
void serial_intr_send_enable(int index);             /* Enable send interrupt */
void serial_intr_send_disable(int index);            /* Disable send interrupt */
int serial_intr_is_recv_enable(int index);           /* Receive interrupt enabled? */
void serial_intr_recv_enable(int index);             /* Enable receive interrupt */
void serial_intr_recv_disable(int index);            /* Disable receive interrupt */

#endif
