/*
 * Serial driver: H8 SCI -> RP2350 UART (ARM PL011)
 * Same structure and function names as the book.
 */
#include "defines.h"
#include "rp2350.h"
#include "serial.h"

#define SERIAL_DEVICE_NUM 2

#define UART_CLK_HZ 12000000UL  /* clk_peri (see board.c) */
#define UART_BAUD   115200UL    /* The book uses 9600; change here if you like */

struct rp2350_uart {
  volatile uint32 dr;     /* 0x00 data */
  volatile uint32 rsr;    /* 0x04 receive status / error clear */
  volatile uint32 _res0[4];
  volatile uint32 fr;     /* 0x18 flags */
  volatile uint32 _res1;
  volatile uint32 ilpr;   /* 0x20 */
  volatile uint32 ibrd;   /* 0x24 integer baud divisor */
  volatile uint32 fbrd;   /* 0x28 fractional baud divisor */
  volatile uint32 lcr_h;  /* 0x2c line control */
  volatile uint32 cr;     /* 0x30 control */
  volatile uint32 ifls;   /* 0x34 */
  volatile uint32 imsc;   /* 0x38 interrupt mask */
};

#define UART_FR_TXFF  (1UL << 5)  /* TX FIFO full */
#define UART_FR_RXFE  (1UL << 4)  /* RX FIFO empty */
#define UART_LCR_H_WLEN_8 (3UL << 5)
#define UART_LCR_H_FEN    (1UL << 4)
#define UART_CR_UARTEN (1UL << 0)
#define UART_CR_TXE    (1UL << 8)
#define UART_CR_RXE    (1UL << 9)
#define UART_IMSC_RXIM (1UL << 4)  /* Receive interrupt */
#define UART_IMSC_TXIM (1UL << 5)  /* Transmit interrupt */
#define UART_IMSC_RTIM (1UL << 6)  /* Receive timeout interrupt */

static struct {
  volatile struct rp2350_uart *uart;
  int irq;  /* NVIC IRQ number (Pico 2 H) */
} regs[SERIAL_DEVICE_NUM] = {
  { (volatile struct rp2350_uart *)UART0_BASE, IRQ_UART0 },
  { (volatile struct rp2350_uart *)UART1_BASE, IRQ_UART1 },
};

/* Let the UART's IRQ through the NVIC (Pico 2 H) */
static void nvic_enable(int irq)
{
  REG32(NVIC_ISER(irq / 32)) = 1UL << (irq % 32);
}

/* Initialize device */
int serial_init(int index)
{
  volatile struct rp2350_uart *uart = regs[index].uart;

  /* Baud divisor = UART_CLK / (16 * baud), fraction in 1/64 units */
  uint32 div = (8 * UART_CLK_HZ) / UART_BAUD;  /* = divisor * 128 */
  uint32 ibrd = div >> 7;
  uint32 fbrd = ((div & 0x7f) + 1) / 2;

  uart->cr = 0;
  uart->ibrd = ibrd;
  uart->fbrd = fbrd;
  /*
   * 8N1, FIFO off (also latches the divisor).
   * With the FIFO off the UART holds one character, like the H8 SCI:
   * the TX interrupt fires each time that character has been sent.
   * (With the FIFO on, it fires only when the FIFO level crosses the
   * trigger level, which one-character-at-a-time sending never does.)
   */
  uart->lcr_h = UART_LCR_H_WLEN_8;
  uart->imsc = 0;                                   /* No interrupts */
  uart->cr = UART_CR_UARTEN | UART_CR_TXE | UART_CR_RXE;

  return 0;
}

/* Ready to send? */
int serial_is_send_enable(int index)
{
  volatile struct rp2350_uart *uart = regs[index].uart;
  return !(uart->fr & UART_FR_TXFF);
}

/* Send one byte */
int serial_send_byte(int index, unsigned char c)
{
  volatile struct rp2350_uart *uart = regs[index].uart;

  /* Wait until the TX FIFO has room */
  while (!serial_is_send_enable(index))
    ;
  uart->dr = c;

  return 0;
}

/* Data received? */
int serial_is_recv_enable(int index)
{
  volatile struct rp2350_uart *uart = regs[index].uart;
  return !(uart->fr & UART_FR_RXFE);
}

/* Receive one byte */
unsigned char serial_recv_byte(int index)
{
  volatile struct rp2350_uart *uart = regs[index].uart;

  /* Wait until a byte arrives */
  while (!serial_is_recv_enable(index))
    ;

  /* Bits 7:0 are the data; bits 11:8 are error flags. No flag to clear. */
  return uart->dr & 0xff;
}

/* Send interrupt enabled? */
int serial_intr_is_send_enable(int index)
{
  volatile struct rp2350_uart *uart = regs[index].uart;
  return (uart->imsc & UART_IMSC_TXIM) ? 1 : 0;
}

/* Enable send interrupt */
void serial_intr_send_enable(int index)
{
  volatile struct rp2350_uart *uart = regs[index].uart;
  uart->imsc |= UART_IMSC_TXIM;
  nvic_enable(regs[index].irq);
}

/* Disable send interrupt */
void serial_intr_send_disable(int index)
{
  volatile struct rp2350_uart *uart = regs[index].uart;
  uart->imsc &= ~UART_IMSC_TXIM;
}

/* Receive interrupt enabled? */
int serial_intr_is_recv_enable(int index)
{
  volatile struct rp2350_uart *uart = regs[index].uart;
  return (uart->imsc & UART_IMSC_RXIM) ? 1 : 0;
}

/* Enable receive interrupt */
void serial_intr_recv_enable(int index)
{
  volatile struct rp2350_uart *uart = regs[index].uart;
  /* RXIM fires at the FIFO level; RTIM fires for fewer characters after a short pause */
  uart->imsc |= UART_IMSC_RXIM | UART_IMSC_RTIM;
  nvic_enable(regs[index].irq);
}

/* Disable receive interrupt */
void serial_intr_recv_disable(int index)
{
  volatile struct rp2350_uart *uart = regs[index].uart;
  uart->imsc &= ~(UART_IMSC_RXIM | UART_IMSC_RTIM);
}
