#ifndef _RP2350_H_INCLUDED_
#define _RP2350_H_INCLUDED_

/*
 * RP2350 register definitions (only what this project uses)
 *
 * Include "defines.h" before this file (uint32 is defined there).
 * Addresses and bit positions follow the RP2350 datasheet.
 */

/* Access a 32-bit register at the given address */
#define REG32(addr) (*(volatile uint32 *)(addr))

/*
 * Atomic register aliases: add to a peripheral register address.
 * Writing to "address + alias" changes only the bits that are 1.
 */
#define REG_ALIAS_XOR 0x1000UL  /* Flip bits  */
#define REG_ALIAS_SET 0x2000UL  /* Set bits   */
#define REG_ALIAS_CLR 0x3000UL  /* Clear bits */

/* ------------------------------------------------------------------ */
/* Base addresses                                                       */
/* ------------------------------------------------------------------ */
#define CLOCKS_BASE     0x40010000UL
#define RESETS_BASE     0x40020000UL
#define IO_BANK0_BASE   0x40028000UL
#define PADS_BANK0_BASE 0x40038000UL
#define XOSC_BASE       0x40048000UL
#define UART0_BASE      0x40070000UL
#define UART1_BASE      0x40078000UL

/* ------------------------------------------------------------------ */
/* XOSC: crystal oscillator (12MHz on the Pico 2 H)                    */
/* ------------------------------------------------------------------ */
#define XOSC_CTRL    (XOSC_BASE + 0x00)
#define XOSC_STATUS  (XOSC_BASE + 0x04)
#define XOSC_STARTUP (XOSC_BASE + 0x0c)  /* Startup delay, in units of 256 cycles */

#define XOSC_CTRL_FREQ_RANGE_1_15MHZ 0x00000aa0UL     /* bits 11:0 */
#define XOSC_CTRL_ENABLE             (0xfabUL << 12)  /* bits 23:12, magic value */
#define XOSC_STATUS_STABLE           (1UL << 31)

/* ------------------------------------------------------------------ */
/* CLOCKS                                                               */
/* ------------------------------------------------------------------ */
#define CLK_REF_CTRL      (CLOCKS_BASE + 0x30)
#define CLK_REF_SELECTED  (CLOCKS_BASE + 0x38)
#define CLK_SYS_CTRL      (CLOCKS_BASE + 0x3c)
#define CLK_SYS_SELECTED  (CLOCKS_BASE + 0x44)
#define CLK_PERI_CTRL     (CLOCKS_BASE + 0x48)

/* CLK_REF_CTRL.SRC (bits 1:0). SELECTED is one-hot: (1 << SRC) */
#define CLK_REF_SRC_XOSC     2

/* CLK_SYS_CTRL.SRC (bit 0). SELECTED is one-hot: (1 << SRC) */
#define CLK_SYS_SRC_CLK_REF  0

/* CLK_PERI_CTRL */
#define CLK_PERI_AUXSRC_SYS  (0UL << 5)   /* AUXSRC (bits 7:5) = clk_sys */
#define CLK_PERI_ENABLE      (1UL << 11)

/* ------------------------------------------------------------------ */
/* RESETS                                                               */
/* ------------------------------------------------------------------ */
#define RESETS_RESET      (RESETS_BASE + 0x00)
#define RESETS_RESET_DONE (RESETS_BASE + 0x08)

#define RESETS_IO_BANK0   (1UL << 6)
#define RESETS_PADS_BANK0 (1UL << 9)
#define RESETS_UART0      (1UL << 26)
#define RESETS_UART1      (1UL << 27)

/* ------------------------------------------------------------------ */
/* IO_BANK0: pin function select                                        */
/* ------------------------------------------------------------------ */
#define GPIO_CTRL(pin) (IO_BANK0_BASE + 0x04 + 8 * (pin))

#define GPIO_FUNC_UART 2   /* FUNCSEL (bits 4:0): GP0 = UART0 TX, GP1 = UART0 RX */

/* ------------------------------------------------------------------ */
/* PADS_BANK0: pin electrical settings                                  */
/* ------------------------------------------------------------------ */
#define PADS_GPIO(pin) (PADS_BANK0_BASE + 0x04 + 4 * (pin))

#define PADS_PUE (1UL << 3)  /* Pull-up enable */
#define PADS_IE  (1UL << 6)  /* Input enable */
#define PADS_OD  (1UL << 7)  /* Output disable */
#define PADS_ISO (1UL << 8)  /* Pad isolation (new in RP2350, set after reset) */

/* ------------------------------------------------------------------ */
/* Cortex-M33 system registers (PPB, same on every Cortex-M33)          */
/* ------------------------------------------------------------------ */
#define SCB_VTOR      0xe000ed08UL                 /* Vector table offset */
#define NVIC_ISER(n)  (0xe000e100UL + 4 * (n))     /* IRQ set-enable   (write 1) */
#define NVIC_ICER(n)  (0xe000e180UL + 4 * (n))     /* IRQ clear-enable (write 1) */

/* RP2350 IRQ numbers (NVIC inputs) */
#define IRQ_UART0  33
#define IRQ_UART1  34
#define IRQ_NUM    52

#endif
