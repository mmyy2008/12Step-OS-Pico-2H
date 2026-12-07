/*
 * Board init for Pico 2 H (not in the book: the H8 needs none of this)
 *
 *   1. Start the 12MHz crystal (XOSC)
 *   2. clk_ref <- XOSC, clk_sys <- clk_ref, clk_peri <- clk_sys  (all 12MHz)
 *   3. Take IO_BANK0 / PADS_BANK0 / UART0 out of reset
 *   4. Route GP0 = UART0 TX, GP1 = UART0 RX
 *
 *   5. Point VTOR at kzload's vector table (step 7)
 *
 * No PLL is used, to keep step 1 as simple as possible.
 */
#include "defines.h"
#include "rp2350.h"
#include "board.h"

static void xosc_init(void)
{
  /* Startup delay in units of 256 cycles (generous: about 20ms) */
  REG32(XOSC_STARTUP) = 1000;
  REG32(XOSC_CTRL) = XOSC_CTRL_FREQ_RANGE_1_15MHZ | XOSC_CTRL_ENABLE;
  while (!(REG32(XOSC_STATUS) & XOSC_STATUS_STABLE))
    ;
}

static void clocks_init(void)
{
  /* clk_ref <- XOSC (glitchless mux; SELECTED is one-hot) */
  REG32(CLK_REF_CTRL) = CLK_REF_SRC_XOSC;
  while (REG32(CLK_REF_SELECTED) != (1UL << CLK_REF_SRC_XOSC))
    ;

  /* clk_sys <- clk_ref */
  REG32(CLK_SYS_CTRL) = CLK_SYS_SRC_CLK_REF;
  while (REG32(CLK_SYS_SELECTED) != (1UL << CLK_SYS_SRC_CLK_REF))
    ;

  /* clk_peri (feeds the UART) <- clk_sys, then enable */
  REG32(CLK_PERI_CTRL) = 0;
  REG32(CLK_PERI_CTRL) = CLK_PERI_AUXSRC_SYS | CLK_PERI_ENABLE;
}

static void unreset(uint32 bits)
{
  REG32(RESETS_RESET + REG_ALIAS_CLR) = bits;
  while ((REG32(RESETS_RESET_DONE) & bits) != bits)
    ;
}

static void gpio_set_uart(int pin, uint32 pad_extra)
{
  /* Input enable on, output disable off */
  REG32(PADS_GPIO(pin)) = (REG32(PADS_GPIO(pin)) & ~PADS_OD) | PADS_IE | pad_extra;
  REG32(GPIO_CTRL(pin)) = GPIO_FUNC_UART;
  /* Release pad isolation (forget this and nothing comes out of the pin) */
  REG32(PADS_GPIO(pin) + REG_ALIAS_CLR) = PADS_ISO;
}

void board_init(void)
{
  extern void (*vectors[])(void);

  /* Use kzload's vector table for exceptions and interrupts (step 7) */
  REG32(SCB_VTOR) = (uint32)vectors;

  xosc_init();
  clocks_init();
  unreset(RESETS_IO_BANK0 | RESETS_PADS_BANK0 | RESETS_UART0);
  gpio_set_uart(0, 0);         /* GP0: UART0 TX */
  gpio_set_uart(1, PADS_PUE);  /* GP1: UART0 RX (pull-up) */
}
