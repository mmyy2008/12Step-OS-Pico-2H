# 12Step-OS-Pico-2H
Porting the sample OS from "12ステップで作る組み込みOS自作入門" (KOZOS) from the H8/3069F to the Raspberry Pi Pico 2 H (RP2350), built on macOS.

# Build Tools (macOS)
```sh
brew install --cask gcc-arm-embedded   
brew install picotool                  
brew install minicom lrzsz      
```

| Package | Purpose |
|---|---|
| `gcc-arm-embedded` | Official Arm GNU Toolchain (`arm-none-eabi-gcc`) |
| `picotool` | ELF-to-UF2 conversion and flashing |
| `minicom`, `lrzsz` | Serial terminal and XMODEM transfer (replacing kermit used in the book) |

# Pico 2 H Memory Map

<img width="1100" height="966" alt="image" src="https://github.com/user-attachments/assets/ebc22d76-58dc-4aca-a645-06adf9b9d033" />

On the RP2350 (Arm mode), the ROM, flash, SRAM, and peripherals all share a single 32-bit address space. The Pico 2 H has far more memory than the H8/3069F:

| | H8/3069F (book) | Pico 2 H |
|---|---|---|
| ROM | 512KB internal flash | 4MB external flash (XIP) |
| RAM | 16KB internal | 520KB |

Thanks to **XIP (Execute In Place)**, code runs directly from flash without being copied to RAM. This lets the port keep almost the same structure as the book:

- **Bootloader (kzload):** Placed in flash at `0x1000_0000`, starting with the vector table and the IMAGE_DEF block.
- **OS:** Received over XMODEM as an ELF file, then loaded into SRAM from `0x2000_0000` and executed.
- **SRAM layout (from step 4 onward):** kzload keeps its own variables and stack near the end of SRAM so they don't overlap the OS load area, the same idea as the RAM split in the book's linker script (`ld.scr`).

# Hardware Test Status

<img width="1570" height="1042" alt="S__5324829" src="https://github.com/user-attachments/assets/ee53ed36-c4f7-4b42-8697-8a724160e9bc" />

All steps were run on a Raspberry Pi Pico 2 H, built with Arm GNU Toolchain 15.3.rel2 on macOS, with a CH340 USB-serial adapter and minicom 2.11.1.

| Step | Result |
|---|---|
| 1–6 | Output matches the README |
| 7 | Works. The first command after `run` may print `unknown.` (see [Known issues](#known-issues)) |
| 8–11 | Output matches the README (step 10: addresses differ by toolchain, offsets match) |
| 12 | Works (`echo` and `unknown.` through the console driver and command threads). Part of the boot message is lost (see [Known issues](#known-issues)) |

## Known issues

- **First command after `run` may be `unknown.` (step 7):** a stray byte left in the UART receive FIFO is added to the front of the first command line. Type the command again and it works. Step 12 does not have this problem, because the console driver's `serial_init()` turns the FIFO off, which also empties it.
- **Step 12 prints `kozos bootcommand>`:** `kozos boot succeed!` is still in the UART transmit FIFO when the console driver calls `serial_init()`, which stops the UART and turns the FIFO off, so the rest of the message is thrown away. The OS works normally after that.

# Practical Notes for macOS

- **Find the adapter:** `ls /dev/cu.*`. A CH340 adapter appears as `/dev/cu.usbserial-1110` or similar. If nothing appears, check that macOS sees the adapter with `ioreg -p IOUSB -l -w0 | grep -E '"USB Product Name"|"idVendor"'` (CH340 = idVendor `6790`).
- **minicom command key is Meta, not Ctrl-A:** Homebrew's minicom shows `Meta-Z for help`. Press **esc**, release it, then press the command letter: **esc, S** to send a file, **esc, X** to quit, **esc, O** for settings.
- **Two terminal windows:** keep minicom open in one window and run `make` in the other. Open minicom *before* `make write`, so the first messages are not missed.
- **Reset without reflashing:** unplug and replug the Pico's micro-USB cable without pressing BOOTSEL. Keep the USB-serial adapter plugged in, so minicom stays connected.
- **If minicom says the device is locked** after a terminal was closed without quitting minicom: `rm -f /opt/homebrew/Cellar/minicom/2.11.1/var/LCK..cu.usbserial-1110` (adjust the version and device name).

# Board Overview: H8/3069F LAN Board vs. Raspberry Pi Pico 2 H

This page compares the original board and the target board, and shows how their parts correspond.

---

## H8/3069F Network-Capable Microcontroller LAN Board

<img width="515" height="388" alt="image" src="https://github.com/user-attachments/assets/d120866e-7c8b-4c6b-8433-0dee6d5633c5" />

### ① H8/3069F microcontroller

### ② DIP switch
Selects the CPU's operating mode: writing to the flash ROM, or booting from the flash ROM.

### ③ Reset button

### ④ Power connector
Connect the power adapter here.

### ⑤ Serial connector
An I/O (Input/Output) interface of the board.

### ⑥ LAN connector
An I/O interface of the board.

### Key point
The flash ROM can be rewritten over the serial port without any special equipment, so you can write your own boot loader.

---

## Raspberry Pi Pico 2 H

<img width="716" height="398" alt="image" src="https://github.com/user-attachments/assets/b0daa84a-ef99-44dd-9de2-b47839ac5315" />

### ① RP2350 microcontroller
- CPU cores: 2 × Arm Cortex-M33 and 2 × RISC-V (Hazard3). One of the two types is selected at boot.
- 520 KB of on-chip RAM. There is no flash ROM inside the chip; it is mounted on the board as a separate chip (see ⑦).

### ② BOOTSEL button (corresponds to the DIP switch)
Holding it down at power-on enters the mode for writing to the flash ROM (⑦). Booting without pressing it starts the program from the flash ROM.

### ③ Reset button: none
Connecting the RUN pin (pin 30) to GND resets the board.

### ④ Power connector (micro-USB)
A USB cable to a PC provides both power and program writing.

### ⑤ Serial: no dedicated connector
UART0 is brought out on GPIO pins (GP0 = TX on pin 1, GP1 = RX on pin 2) and connected to a PC through a USB-to-serial converter.

> **Note:** The signals are at 3.3 V. Connecting an RS-232C device (around ±12 V) directly can damage the board.

### ⑥ LAN: none

### ⑦ QSPI flash ROM
Where the program is stored. The CPU fetches and executes instructions directly from it (XIP: eXecute In Place).

### ⑧ Debug connector (3-pin SWD)
Connecting a Debug Probe or similar tool lets you write programs and debug them by halting execution and inspecting their state.

### ⑨ LED
For checking operation (connected to GP25).

### Key point
The boot ROM inside the chip has a built-in USB programming function, so the flash ROM can be rewritten without any special equipment.

---

## Part correspondence

| # | H8/3069F LAN board | Raspberry Pi Pico 2 H |
|---|---|---|
| ① | H8/3069F (H8/300H core × 1) | RP2350 (Cortex-M33 × 2 / Hazard3 × 2) |
| ② | DIP switch | BOOTSEL button |
| ③ | Reset button | None (RUN pin 30 to GND) |
| ④ | DC power jack | micro-USB |
| ⑤ | RS-232C D-sub 9-pin connector | UART0 on GP0/GP1 (3.3 V) |
| ⑥ | LAN connector (RTL8019AS) | None |
| ⑦ | Flash ROM built into the MCU | External QSPI flash ROM |
| ⑧ | — | SWD debug connector |
| ⑨ | — | LED (GP25) |

# Step 1: Hello World

## main.c
```c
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
```

On the H8/3069F, the CPU and peripherals are clocked from the external crystal right after reset, and the SCI pins are dedicated to serial, so configuring the SCI registers is enough.

On the RP2350, peripherals are stopped after power-on. Before using the UART, `board_init()` does the following:

1. Start the crystal oscillator (XOSC, 12MHz)
2. Feed a clock to the peripherals (`clk_peri`)
3. Release UART, GPIO, and pads from reset
4. Switch GP0/GP1 to UART and clear pad isolation (ISO, new in RP2350)

This is board-wide setup rather than serial-specific, so it lives in a separate file (`board.c`) instead of inside `serial_init()`.

## board.c

```c
/*
 * Board init for Pico 2 H (not in the book: the H8 needs none of this)
 *
 *   1. Start the 12MHz crystal (XOSC)
 *   2. clk_ref <- XOSC, clk_sys <- clk_ref, clk_peri <- clk_sys  (all 12MHz)
 *   3. Take IO_BANK0 / PADS_BANK0 / UART0 out of reset
 *   4. Route GP0 = UART0 TX, GP1 = UART0 RX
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
  xosc_init();
  clocks_init();
  unreset(RESETS_IO_BANK0 | RESETS_PADS_BANK0 | RESETS_UART0);
  gpio_set_uart(0, 0);         /* GP0: UART0 TX */
  gpio_set_uart(1, PADS_PUE);  /* GP1: UART0 RX (pull-up) */
}
```

| Function | What it does |
|---|---|
| `xosc_init()` | Starts the 12MHz crystal oscillator and waits until it is stable |
| `clocks_init()` | Switches `clk_ref` and `clk_sys` to the crystal, then enables `clk_peri` for the UART |
| `unreset()` | Releases peripherals from reset and waits until they are ready |
| `gpio_set_uart()` | Enables the pad input, selects the UART function, and clears pad isolation |

- **No PLL:** Everything runs at 12MHz to keep step 1 simple.
- **Atomic register aliases:** Writing to `base + 0x3000` clears only the given bits (used for RESETS and pad ISO), so no read-modify-write is needed.
- **Pad isolation (ISO):** New in RP2350. Pads are isolated after reset, so a pin outputs nothing until ISO is cleared.
- Register definitions are in [`rp2350.h`](01/bootload/rp2350.h). `board.h` only declares `board_init()`.

## startup.s
```asm
	.syntax unified
	.cpu cortex-m33
	.thumb

	.section .text
	.global	start
	.type	start, %function
	.thumb_func
start:
	ldr	r0, =0x20082000
	mov	sp, r0
	bl	main
1:	b	1b
```

### `startup.s`: H8 vs Cortex-M33

| Book (H8) | Pico 2 H (Cortex-M33) | Purpose |
|---|---|---|
| `.h8300h` | `.syntax unified`<br>`.cpu cortex-m33`<br>`.thumb` | Target CPU |
| `#.type _start,@function` | `.type start, %function`<br>`.thumb_func` | Declare as a function (**required** on Arm) |
| `mov.l #0xffff00,sp` | `ldr r0, =0x20082000`<br>`mov sp, r0` | Set the stack pointer |
| `jsr @_main` | `bl main` | Call `main` |
| `1: bra 1b` | `1: b 1b` | Infinite loop |

- **Leading `_` in symbol names:** The H8 gcc adds `_` to C function names (`main` → `_main`); the Arm gcc does not. That's why the book's `vector.c` refers to `start` while its `startup.s` defines `_start`.
- **Two instructions for SP:** A Thumb-2 instruction (16 or 32 bits long) can't hold an arbitrary 32-bit value, so `ldr r0, =0x20082000` is used first. It is a pseudo-instruction: the assembler places the value in a nearby literal pool and loads it from there.
- **SP is already set at reset:** On Cortex-M, the CPU loads the initial SP from entry 0 of the vector table at reset, so setting SP again here isn't strictly needed. It is kept to match the structure of the book's `startup.s`.
- **`.thumb_func`:** Without it, the Thumb bit isn't set in the vector table and the CPU faults right after reset.
- **`jsr` vs `bl`:** H8 `jsr` pushes the return address onto the stack; Arm `bl` stores it in the `lr` register.
- **No `.data`/`.bss` initialization yet:** Same as the book's step 1. It will be added in step 3.

## vector.c

```c
/*
 * Vector table + IMAGE_DEF block
 *
 * H8: vectors[] is an array of handler addresses starting at address 0.
 * Cortex-M: word 0 is the initial stack pointer, word 1 the reset handler.
 * The RP2350 boot ROM loads SP and PC from here.
 */
#include "defines.h"

extern void start(void);

void (*vectors[])(void) __attribute__((section(".vectors"), used)) = {
  (void (*)(void))0x20082000, /* 0: initial SP (end of SRAM) */
  start,                   /* 1: Reset */
};

/*
 * IMAGE_DEF block: the RP2350 boot ROM only boots an image that has
 * this marker within the first 4KB of flash.
 * "Secure Arm executable for RP2350" (minimum IMAGE_DEF in the datasheet).
 */
const uint32 image_def[] __attribute__((section(".embedded_block"), used)) = {
  0xffffded3, /* PICOBIN_BLOCK_MARKER_START */
  0x10210142, /* IMAGE_TYPE: EXE | Secure | Arm | RP2350 */
  0x000001ff, /* LAST item, size 1 */
  0x00000000, /* Link to next block: 0 = points to itself */
  0xab123579, /* PICOBIN_BLOCK_MARKER_END */
};
```

### `vector.c`: H8 vs Cortex-M33

| | Book (H8) | Pico 2 H (Cortex-M33) |
|---|---|---|
| Entry 0 | Reset handler (`start`) | Initial stack pointer |
| Entry 1 | Interrupt vector | Reset handler (`start`) |
| Number of entries | 64, unused ones filled with `NULL` | 2 (only what step 1 needs) |
| Placement | `vector.o(.data)` in `ld.scr` | `section(".vectors")` attribute + `vector.o(.vectors)` in `ld.scr` |
| Extra | None | `image_def[]`: IMAGE_DEF block required by the RP2350 boot ROM |

- On Cortex-M, the CPU loads both the initial SP and the reset handler from the vector table at reset.
- The full exception and interrupt table (NMI, HardFault, UART IRQ, etc.) will be added in step 7.

## lib.h & lib.c

`lib.h` and `lib.c` only call the serial driver function (`serial_send_byte()`) and never touch the hardware directly, so they don't need to change when the CPU changes.

## serial.h

`serial.h` is the interface to the hardware-dependent `serial.c`. Only the implementation in `serial.c` was rewritten; the function names and arguments (just a device index) contain nothing H8-specific, so the interface stays the same.

## serial.c

```c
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
#define UART_FR_RXFE  (1UL << 4)  /* RX FIFO empty (used in step 2) */
#define UART_LCR_H_WLEN_8 (3UL << 5)
#define UART_LCR_H_FEN    (1UL << 4)
#define UART_CR_UARTEN (1UL << 0)
#define UART_CR_TXE    (1UL << 8)
#define UART_CR_RXE    (1UL << 9)

static struct {
  volatile struct rp2350_uart *uart;
} regs[SERIAL_DEVICE_NUM] = {
  { (volatile struct rp2350_uart *)UART0_BASE },
  { (volatile struct rp2350_uart *)UART1_BASE },
};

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
  uart->lcr_h = UART_LCR_H_WLEN_8 | UART_LCR_H_FEN; /* 8N1, FIFO on (also latches the divisor) */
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
```

The functions seen from `lib.c` are the same as the book, but the hardware underneath changes from the H8 SCI to the RP2350 UART (Arm PL011).

### `serial.c`: Book vs Pico 2 H

| | Book (H8 SCI) | Pico 2 H (RP2350 UART) |
|---|---|---|
| Register struct | `struct h8_3069f_sci` (SMR, BRR, SCR, TDR, SSR, ...) | `struct rp2350_uart` (DR, FR, IBRD, FBRD, LCR_H, CR, ...) |
| Devices | 3 (SCI0–2) | 2 (UART0, 1) |
| Baud rate | One value in BRR (64 for 9600 bps @ 20MHz) | Integer IBRD + fractional FBRD (6 and 33 for 115200 bps @ 12MHz) |
| Ready to send | TDRE bit in SSR is 1 | TXFF bit (TX FIFO full) in FR is 0 |
| Send | Write TDR, then clear TDRE | Just write DR (no flag handling) |
| FIFO | None | 32 bytes |

## defines.h

```c
#ifndef _DEFINES_H_INCLUDED_
#define _DEFINES_H_INCLUDED_

#define NULL ((void *)0)
#define SERIAL_DEFAULT_DEVICE 0

typedef unsigned char  uint8;
typedef unsigned short uint16;
typedef unsigned long  uint32;

#endif
```

### `defines.h`: Book vs Pico 2 H

| | Book (H8) | Pico 2 H |
|---|---|---|
| `SERIAL_DEFAULT_DEVICE` | `1` (SCI1, wired to the board's serial connector) | `0` (UART0 on GP0/GP1) |

The type definitions are unchanged: `unsigned long` is 32 bits on both the H8 and Arm gcc toolchains, so `uint32` still works as-is.

## ld.scr

```ld
OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(start)

SECTIONS
{
	. = 0x10000000;

	.vectors : {
		vector.o(.vectors)
	}

	.text : {
		vector.o(.embedded_block)
		*(.text)
	}

	.rodata : {
		*(.strings)
		*(.rodata)
		*(.rodata.*)
	}

	.data : {
		*(.data)
	}

	.bss : {
		*(.bss)
		*(COMMON)
	}
}
```

### `ld.scr`: Book vs Pico 2 H

| | Book (H8) | Pico 2 H |
|---|---|---|
| Output format | `h8300h` (`OUTPUT_FORMAT` commented out) | `elf32-littlearm`, `arm` |
| Entry | `"_start"` | `start` |
| Start address | `0x0` | `0x10000000` (top of flash) |
| Vectors | `vector.o(.data)` | `vector.o(.vectors)` |
| Added | — | `vector.o(.embedded_block)`: places the IMAGE_DEF block right after the vectors |

- Like the book, `.data` and `.bss` are placed in flash, so global variables can't be written yet. This is fixed in step 3.

## Makefile

```makefile
PREFIX  = $(shell brew --prefix)
ARCH    = arm-none-eabi
BINDIR  = $(PREFIX)/bin
ADDNAME = $(ARCH)-

AR      = $(BINDIR)/$(ADDNAME)ar
AS      = $(BINDIR)/$(ADDNAME)as
CC      = $(BINDIR)/$(ADDNAME)gcc
LD      = $(BINDIR)/$(ADDNAME)ld
NM      = $(BINDIR)/$(ADDNAME)nm
OBJCOPY = $(BINDIR)/$(ADDNAME)objcopy
OBJDUMP = $(BINDIR)/$(ADDNAME)objdump
RANLIB  = $(BINDIR)/$(ADDNAME)ranlib
STRIP   = $(BINDIR)/$(ADDNAME)strip

PICOTOOL = $(BINDIR)/picotool

OBJS  = vector.o startup.o main.o board.o
OBJS += lib.o serial.o

TARGET = kzload

CFLAGS = -Wall -mcpu=cortex-m33 -mthumb -mfloat-abi=soft -nostdinc -nostdlib -fno-builtin
CFLAGS += -ffreestanding
CFLAGS += -Wno-pointer-sign # The book passes char * strings to unsigned char *
CFLAGS += -I.
#CFLAGS += -g
CFLAGS += -Os
CFLAGS += -DKZLOAD

LFLAGS = -static -T ld.scr -L.

.SUFFIXES: .c .o
.SUFFIXES: .s .o

all :		$(TARGET)

$(TARGET) :	$(OBJS)
		$(CC) $(OBJS) -o $(TARGET) $(CFLAGS) $(LFLAGS)
		cp $(TARGET) $(TARGET).elf
		$(STRIP) $(TARGET)

.c.o :		$<
		$(CC) -c $(CFLAGS) $<

.s.o :		$<
		$(CC) -c $(CFLAGS) $<

# picotool detects the file type from the extension, so convert from .elf
$(TARGET).uf2 :	$(TARGET)
		$(PICOTOOL) uf2 convert $(TARGET).elf $(TARGET).uf2 --family rp2350-arm-s

image :		$(TARGET).uf2

# Hold BOOTSEL while plugging in USB, then run "make write"
write :		$(TARGET).uf2
		$(PICOTOOL) load -x $(TARGET).uf2

clean :
		rm -f $(OBJS) $(TARGET) $(TARGET).elf $(TARGET).uf2
```

### `Makefile`: Book vs Pico 2 H

| | Book (H8) | Pico 2 H |
|---|---|---|
| `PREFIX` | `/usr/local` | `$(shell brew --prefix)` |
| `ARCH` | `h8300-elf` | `arm-none-eabi` |
| Flash tool | `H8WRITE`, `H8WRITE_SERDEV` | `PICOTOOL` |
| `OBJS` | `vector.o startup.o main.o lib.o serial.o` | Adds `board.o` |
| CPU flags | `-mh` | `-mcpu=cortex-m33 -mthumb -mfloat-abi=soft` |
| Extra flags | — | `-ffreestanding`, `-Wno-pointer-sign` |
| `make image` | `kzload.mot` (S-record) | `kzload.uf2` |
| `make write` | h8write over serial | `picotool load` over USB |

- **`PREFIX`:** `brew --prefix` returns `/opt/homebrew` on Apple Silicon and `/usr/local` on Intel Macs, so the Makefile works on both.
- **`-Wno-pointer-sign`:** The book passes string literals (`char *`) to `unsigned char *` parameters. Newer gcc warns about this with `-Wall`, so the warning is disabled to keep the source identical to the book.
- **UF2 conversion:** picotool detects the file type from the extension, so `kzload.uf2` is converted from `kzload.elf` rather than the stripped `kzload`.

## How to Run

```sh
cd 01/bootload
make
make image
```

`make` builds `kzload` and `kzload.elf`; `make image` builds `kzload.uf2`.

1. Hold the BOOTSEL button while plugging in USB. A drive named `RP2350` appears.
2. Drag `kzload.uf2` onto it, or run `make write`.
3. Connect a 3.3V USB-serial adapter:

| Pico 2 H | USB-serial adapter |
|---|---|
| GP0 (pin 1, TX) | RX |
| GP1 (pin 2, RX) | TX |
| GND (pin 3) | GND |

4. Find your adapter with `ls /dev/cu.*` (for example, `/dev/cu.usbserial-1110` for a CH340 adapter), then open a terminal. You should see `Hello World!`. See [Practical Notes for macOS](#practical-notes-for-macos) if nothing appears.

```sh
minicom -D /dev/cu.usbserial-XXXX -b 115200
```

> On macOS, use the `/dev/cu.*` device rather than `/dev/tty.*`. The `tty.*` device waits for the DCD (carrier detect) signal and may not open.

# Step 2: Serial Communication

## Accessing Controller Registers Through a Struct (List 2.1)

List 2.1 in the book shows how to control a serial controller by reading and writing its registers through a C struct: a struct of `volatile char` members is overlaid on the controller's register address (`0x10000000`, a placeholder used for explanation), and each register is accessed with `serreg->reg1`.

The technique works the same way on the Pico 2 H. In fact, `serial.c` from step 1 already uses it (`struct rp2350_uart`). Only three things differ:

| | Book (List 2.1 / H8 SCI) | Pico 2 H (RP2350 UART) |
|---|---|---|
| Base address | `0x10000000` (placeholder) | `UART0_BASE` = `0x40070000` |
| Register width | 8-bit (`volatile char`) | 32-bit (`volatile uint32`) |
| Layout | Contiguous (`reg1` ... `reg16`) | Gaps between registers, filled with padding members |

- **Address:** On the RP2350, `0x10000000` happens to be the start of flash (XIP), as shown in the memory map above. Using it as-is would read the flash contents instead of the UART.
- **Register width:** The H8 SCI registers are 1 byte each and packed back to back, which is what List 2.1 assumes. The RP2350 UART registers are 4 bytes apart. With `char` members, the second register would be at offset 1 instead of 4, so you could not reach the intended register.
- **Padding:** The RP2350 UART has unused offsets (e.g. `0x08`–`0x14`). Padding members (`_res0`, `_res1`) keep every register at its correct offset.

```c
struct rp2350_uart {
  volatile uint32 dr;       /* 0x00 data */
  volatile uint32 rsr;      /* 0x04 receive status / error clear */
  volatile uint32 _res0[4]; /* 0x08-0x14 unused (padding) */
  volatile uint32 fr;       /* 0x18 flags */
  /* ... */
};

volatile struct rp2350_uart *uart = (volatile struct rp2350_uart *)UART0_BASE;

c = uart->dr;     /* read from the data register (receive) */
uart->dr = 0x01;  /* write to the data register (transmit) */
```

What stays the same as the book: marking registers `volatile`, pointing a struct pointer at a fixed address, and accessing registers with `->`.

- **Initialization first:** On the RP2350, the UART registers can only be used after `board_init()` (step 1) has set up the clock, released the UART from reset, and routed GP0/GP1. Writes made before that have no effect.
- **Tip: checking the layout:** A missing padding member silently shifts every register after it. This project's `serial.c` doesn't include such a check, but you can add a compile-time check like the following below the struct definition. `__builtin_offsetof` works even with `-nostdinc`:

```c
_Static_assert(__builtin_offsetof(struct rp2350_uart, fr)   == 0x18, "fr offset");
_Static_assert(__builtin_offsetof(struct rp2350_uart, ibrd) == 0x24, "ibrd offset");
_Static_assert(__builtin_offsetof(struct rp2350_uart, cr)   == 0x30, "cr offset");
```

## On-Chip Serial Controller (Section 2.2.1)

### Controlling the UART

The H8/3069F has three on-chip serial controllers called SCI (SCI0–SCI2), and the board's serial connector is wired to SCI1.

The RP2350 has two on-chip UARTs (UART0 and UART1) as its serial controllers. They are Arm PL011 UARTs, a standard design used in many Arm microcontrollers. The Pico 2 H has no serial connector, so this port uses UART0 on GP0 (TX) and GP1 (RX), connected to a PC through a USB-serial adapter. Serial input and output work by controlling UART0.

| | H8/3069F | RP2350 (Pico 2 H) |
|---|---|---|
| Serial controllers | SCI × 3 (SCI0–SCI2) | UART × 2 (UART0, UART1) |
| Used by this project | SCI1 (wired to the serial connector) | UART0 (GP0/GP1) |
| Pins | Dedicated to the SCI | Shared GPIO pins, switched to UART in `board_init()` |
| FIFO | None | 32 bytes each for TX and RX |

A controller connected outside the CPU can be mapped to any address, depending on how its chip select is decoded. An on-chip controller like the UART is already part of the chip, so its register addresses are fixed. On the RP2350, the UART0 registers are mapped as shown in the table below.

### UART0 register mapping

| Register | Address | Size | Purpose |
|---|---|---|---|
| UARTDR | `0x40070000` | 4 bytes | Data: write a byte to send it, read to get a received byte |
| UARTRSR | `0x40070004` | 4 bytes | Receive status (errors) / error clear |
| UARTFR | `0x40070018` | 4 bytes | Flags: TX FIFO full, RX FIFO empty, busy, etc. |
| UARTIBRD | `0x40070024` | 4 bytes | Baud rate divisor (integer part) |
| UARTFBRD | `0x40070028` | 4 bytes | Baud rate divisor (fractional part) |
| UARTLCR_H | `0x4007002c` | 4 bytes | Line control: word length, parity, stop bits, FIFO enable |
| UARTCR | `0x40070030` | 4 bytes | Control: enable the UART, TX, and RX |
| UARTIFLS | `0x40070034` | 4 bytes | FIFO level that triggers an interrupt |
| UARTIMSC | `0x40070038` | 4 bytes | Interrupt mask |

UART1 has the same registers starting at `0x40078000`. For details, see the UART section of the RP2350 datasheet (based on the Arm PL011 Technical Reference Manual).

### H8 SCI vs RP2350 UART registers

The registers that play the same roles as the book's SCI registers:

| Role | H8 SCI | RP2350 UART |
|---|---|---|
| Serial mode (data bits, parity, stop bits) | SMR | UARTLCR_H |
| Baud rate | BRR (one value) | UARTIBRD + UARTFBRD (integer + fraction) |
| Enable/disable TX and RX | SCR | UARTCR (interrupts: UARTIMSC) |
| Byte to send | TDR | UARTDR (write) |
| Status (TX done, RX done, etc.) | SSR | UARTFR (errors: UARTRSR) |
| Received byte | RDR | UARTDR (read) |

- **One data register:** The SCI has separate registers for sending (TDR) and receiving (RDR). The UART uses one address (UARTDR): writing sends, reading receives.
- **No flag clearing:** With the SCI, software clears the TDRE/RDRF bits in SSR after each byte. The UART's FIFO handles this, so the flags in UARTFR only need to be read.
- **Register size:** SCI registers are 1 byte and packed back to back. UART registers are 4 bytes each with gaps between some of them (see List 2.1 above).

### Register definitions (from `serial.c`)

These registers are defined as a struct near the top of `serial.c`, like the book's `struct h8_3069f_sci`. The base addresses `UART0_BASE` (`0x40070000`) and `UART1_BASE` (`0x40078000`) are defined in [`rp2350.h`](01/bootload/rp2350.h).

```c
/* serial.c */
struct rp2350_uart {
  volatile uint32 dr;       /* 0x00 data */
  volatile uint32 rsr;      /* 0x04 receive status / error clear */
  volatile uint32 _res0[4]; /* 0x08-0x14 unused (padding) */
  volatile uint32 fr;       /* 0x18 flags */
  volatile uint32 _res1;    /* 0x1c unused (padding) */
  volatile uint32 ilpr;     /* 0x20 */
  volatile uint32 ibrd;     /* 0x24 integer baud divisor */
  volatile uint32 fbrd;     /* 0x28 fractional baud divisor */
  volatile uint32 lcr_h;    /* 0x2c line control */
  volatile uint32 cr;       /* 0x30 control */
  volatile uint32 ifls;     /* 0x34 interrupt FIFO level */
  volatile uint32 imsc;     /* 0x38 interrupt mask */
};

static struct {
  volatile struct rp2350_uart *uart;
} regs[SERIAL_DEVICE_NUM] = {
  { (volatile struct rp2350_uart *)UART0_BASE },
  { (volatile struct rp2350_uart *)UART1_BASE },
};
```

| | Book (H8) | Pico 2 H |
|---|---|---|
| Base addresses | `H8_3069F_SCI0`–`SCI2` macros in `serial.c` | `UART0_BASE`, `UART1_BASE` in `rp2350.h` |
| Struct | `struct h8_3069f_sci` (7 × `uint8`) | `struct rp2350_uart` (`uint32` + padding) |
| Device table | `regs[]` with 3 entries | `regs[]` with 2 entries |

## Mode Register (Section 2.2.2)

In the book, SMR (serial mode register) sets the frame format: data bits, parity, and stop bits. On the RP2350, the same job is done by **UARTLCR_H** (line control register).

| SMR bit (H8) | Meaning | RP2350 UARTLCR_H |
|---|---|---|
| 0, 1: CKS0, CKS1 | Clock select (divider) | None (baud rate is set only by UARTIBRD/UARTFBRD) |
| 2: MP | Multiprocessor mode | None |
| 3: STOP | Stop bits: 0 = 1 bit, 1 = 2 bits | bit 3: STP2 (same meaning) |
| 4: O/E | Parity type: 0 = even, 1 = odd | bit 2: EPS (**1 = even**, 0 = odd: reversed) |
| 5: PE | Parity enable | bit 1: PEN |
| 6: CHR | Data bits: 0 = 8 bits, 1 = 7 bits | bits 5–6: WLEN (`3` = 8 bits, `2` = 7 bits) |
| 7: C/A | 0 = async, 1 = clocked sync | None (async only) |
| — | — | bit 4: FEN (FIFO enable) |

```c
/* serial.c */
#define UART_LCR_H_WLEN_8 (3UL << 5)
#define UART_LCR_H_FEN    (1UL << 4)
```

Like the book, this port uses 8 data bits, no parity, and 1 stop bit (8N1), the common setting today.

| | Book (H8 SCI) | Pico 2 H (RP2350 UART) |
|---|---|---|
| 8N1 | `smr = 0` | `lcr_h = UART_LCR_H_WLEN_8 \| UART_LCR_H_FEN` |
| 7 bits, even parity, 2 stop bits | `smr = CHR \| PE \| STOP` | `lcr_h = (2UL << 5) \| PEN \| EPS \| STP2` |

- **Zero is not 8N1:** With the SCI, writing 0 gives 8N1. With the PL011, WLEN = 0 means **5 data bits**, so WLEN must be set to 8 bits explicitly.
- **Parity type is reversed:** SMR's O/E bit selects odd parity with 1; UARTLCR_H's EPS bit selects even parity with 1.
- **FIFO:** The SCI has no FIFO. FEN turns on the 32-byte TX/RX FIFOs, so `serial_send_byte()` only waits when the FIFO is full.
- **Also latches the baud rate:** Writing UARTLCR_H is what makes the UARTIBRD/UARTFBRD values take effect (see 2.2.4).

## Control Register (Section 2.2.3)

In the book, SCR (serial control register) turns TX/RX and their interrupts on and off. On the RP2350, these jobs are split between two registers: **UARTCR** (control) and **UARTIMSC** (interrupt mask).

| SCR bit (H8) | Meaning | RP2350 UART |
|---|---|---|
| 0, 1: CKE0, CKE1 | Clock enable | None (async only, clocked from `clk_peri`) |
| 4: RE | Receive enable | UARTCR bit 9: RXE |
| 5: TE | Transmit enable | UARTCR bit 8: TXE |
| 6: RIE | Receive interrupt enable | UARTIMSC bit 4: RXIM |
| 7: TIE | Transmit interrupt enable | UARTIMSC bit 5: TXIM |
| — | — | UARTCR bit 0: UARTEN (enables the whole UART) |

```c
/* serial.c */
#define UART_CR_UARTEN (1UL << 0)
#define UART_CR_TXE    (1UL << 8)
#define UART_CR_RXE    (1UL << 9)
```

`serial_init()` follows the same rule as the book: **configure the controller while it is disabled, and enable it last.**

```c
uart->cr = 0;                                     /* Disable first */
uart->ibrd = ibrd;                                /* Baud rate (2.2.4) */
uart->fbrd = fbrd;
uart->lcr_h = UART_LCR_H_WLEN_8 | UART_LCR_H_FEN; /* 8N1, FIFO on */
uart->imsc = 0;                                   /* No interrupts */
uart->cr = UART_CR_UARTEN | UART_CR_TXE | UART_CR_RXE; /* Enable last */
```

| | Book (H8 SCI) | Pico 2 H (RP2350 UART) |
|---|---|---|
| Disable | `scr = 0` | `cr = 0` |
| Interrupts off | Part of `scr = 0` | `imsc = 0` (separate register) |
| Enable | `scr = RE \| TE` | `cr = UARTEN \| TXE \| RXE` |
| Clear status | `ssr = 0` | Not needed |

- **UARTEN:** Besides TXE and RXE, the PL011 has a master enable bit. Nothing is sent or received unless UARTEN is also set.
- **Interrupts:** The book doesn't use serial interrupts until step 7. UARTIMSC is set to 0 here and the interrupt bits will be defined in step 7.

## Baud Rate Register (Section 2.2.4)

In the book, BRR sets the baud rate with a single value (64 for 9600 bps at 20MHz, taken from the table in the H8 manual). The RP2350 UART uses a divisor with an integer part and a fractional part:

```
Divisor = UART clock / (16 × baud rate) = UARTIBRD + UARTFBRD / 64
```

With `clk_peri` = 12MHz (set in `board.c`):

| Baud rate | Divisor | UARTIBRD | UARTFBRD | Error |
|---|---|---|---|---|
| 9600 bps | 78.125 | 78 | 8 | 0% |
| 115200 bps | 6.510... | 6 | 33 | about 0.08% |

Instead of a fixed value, `serial_init()` computes the divisor from `UART_CLK_HZ` and `UART_BAUD`:

```c
#define UART_CLK_HZ 12000000UL  /* clk_peri (see board.c) */
#define UART_BAUD   115200UL    /* The book uses 9600; change here if you like */

/* Baud divisor = UART_CLK / (16 * baud), fraction in 1/64 units */
uint32 div = (8 * UART_CLK_HZ) / UART_BAUD;  /* = divisor * 128 */
uint32 ibrd = div >> 7;
uint32 fbrd = ((div & 0x7f) + 1) / 2;        /* round to nearest 1/64 */
```

| | Book (H8 SCI) | Pico 2 H (RP2350 UART) |
|---|---|---|
| Register | BRR (1 byte) | UARTIBRD (16-bit) + UARTFBRD (6-bit) |
| Clock | 20MHz system clock | `clk_peri` = 12MHz |
| Clock divider | SMR bits 0–1 (set to 1/1) | None |
| How the value is chosen | Looked up in the manual's table | Computed at runtime |
| Baud rate | 9600 bps | 115200 bps |

- **Why 115200 bps works:** The book stays at 9600 bps because higher rates can be unreliable with the H8's limited SCI clock. The fractional divisor keeps the error at about 0.08% even at 115200 bps with a 12MHz clock.
- **Write order matters:** UARTIBRD and UARTFBRD take effect only when UARTLCR_H is written afterwards, so `serial_init()` writes them before `lcr_h`.
- **If the clock changes:** When a later step uses the PLL to raise `clk_peri`, only `UART_CLK_HZ` needs to change.

## Sending One Character (Section 2.2.5)

The book sends a character using two SCI registers: TDR (the byte to send) and SSR (status). On the RP2350, UARTDR holds the byte and **UARTFR** (flag register) shows the status.

| SSR bit (H8) | Meaning | RP2350 UARTFR |
|---|---|---|
| 7: TDRE | 1 = transmit done (TDR is empty) | bit 5: TXFF, 1 = TX FIFO **full** (opposite sense) |
| 6: RDRF | 1 = receive done (data in RDR) | bit 4: RXFE, 1 = RX FIFO **empty** (opposite sense) |
| — | — | bit 7: TXFE (TX FIFO empty), bit 3: BUSY (still sending) |

```c
/* serial.c */
#define UART_FR_TXFF  (1UL << 5)  /* TX FIFO full */
#define UART_FR_RXFE  (1UL << 4)  /* RX FIFO empty */
```

| Step | Book (H8 SCI) | Pico 2 H (RP2350 UART) |
|---|---|---|
| 1 | Wait until SSR.TDRE is 1 | Wait until UARTFR.TXFF is 0 |
| 2 | Write the byte to TDR | Write the byte to UARTDR |
| 3 | Clear SSR.TDRE to start sending | Not needed: writing UARTDR starts it |
| 4 | The SCI sets TDRE again when done | The FIFO accepts the next byte while sending |

`serial_is_send_enable()` and `serial_send_byte()` from step 1 already do this:

```c
int serial_is_send_enable(int index)
{
  volatile struct rp2350_uart *uart = regs[index].uart;
  return !(uart->fr & UART_FR_TXFF);   /* Room in the TX FIFO? */
}

int serial_send_byte(int index, unsigned char c)
{
  volatile struct rp2350_uart *uart = regs[index].uart;

  while (!serial_is_send_enable(index))
    ;
  uart->dr = c;   /* No flag to clear, unlike TDRE on the SCI */

  return 0;
}
```

- **Opposite sense:** SSR's bits say "ready" when they are 1. UARTFR's bits say "not ready" (full/empty) when they are 1, so the checks are inverted.
- **Common pattern:** Like the book's note says, most controllers follow the same pattern: stop the controller, set the mode, then start it; and to handle an event, check the status register. The PL011 follows this too, except that the FIFO removes the step of clearing status bits.

## Terminal Conversion (Section 2.2.6)

`puts()` calls `putc()`, which calls the serial driver's `serial_send_byte()`. `putc()` converts the C newline `'\n'` (0x0a) into `"\r\n"`, because serial terminals expect a carriage return before the line feed.

```c
/* lib.c */
int putc(unsigned char c)
{
  if (c == '\n')
    serial_send_byte(SERIAL_DEFAULT_DEVICE, '\r');
  return serial_send_byte(SERIAL_DEFAULT_DEVICE, c);
}
```

This code is unchanged from the book. Only the output device differs: `SERIAL_DEFAULT_DEVICE` is UART0 instead of SCI1 (see `defines.h` in step 1).

## Adding Library Functions (Section 2.3)

Step 2 adds common library functions to `lib.c` so later steps can use them without the C standard library.

**Files changed:** [`lib.h`](02/bootload/lib.h), [`lib.c`](02/bootload/lib.c), [`main.c`](02/bootload/main.c)
(The other files in [`02/bootload`](02/bootload) are the same as step 1.)

### lib.h

```c
#ifndef _LIB_H_INCLUDED_
#define _LIB_H_INCLUDED_

void *memset(void *b, int c, long len);                  /* Fill memory */
void *memcpy(void *dst, const void *src, long len);      /* Copy memory */
int memcmp(const void *b1, const void *b2, long len);    /* Compare memory */
int strlen(const char *s);                               /* String length */
char *strcpy(char *dst, const char *src);                /* Copy string */
int strcmp(const char *s1, const char *s2);              /* Compare strings */
int strncmp(const char *s1, const char *s2, int len);    /* Compare strings (with length) */

int putc(unsigned char c);                       /* Send one character */
int puts(unsigned char *str);                    /* Send a string */
int putxval(unsigned long value, int column);    /* Print a value in hex */

#endif
```

### lib.c

The library functions are plain C with no hardware access, so they work on the RP2350 without changes. See [`lib.c`](02/bootload/lib.c) for the full source. The new output function is `putxval()`, which prints a value in hex:

```c
/* Print a value in hex (column: number of digits, 0 = as many as needed) */
int putxval(unsigned long value, int column)
{
  char buf[9];
  char *p;

  p = buf + sizeof(buf) - 1;
  *(p--) = '\0';

  if (!value && !column)
    column++;

  while (value || column) {
    *(p--) = "0123456789abcdef"[value & 0xf];
    value >>= 4;
    if (column) column--;
  }

  puts(p + 1);

  return 0;
}
```

### `int` size: H8 vs Cortex-M33

The book spends some time on `int` being 16 bits on the H8. This doesn't apply to the Pico 2 H:

| | Book (H8/300H) | Pico 2 H (Cortex-M33) |
|---|---|---|
| `int` | 16 bits | 32 bits |
| `long` | 32 bits | 32 bits |
| `-mint32` option | Exists, but not used (breaks multiply/divide) | Not needed: `int` is already 32 bits |
| 32-bit divide | No hardware instruction (needs a software library) | Hardware instructions (`SDIV`/`UDIV`) |

- **Lengths stay `long`:** The book uses `long` for memory lengths because `int` is only 16 bits on the H8. On Arm both are 32 bits, so `long` is kept to match the book.
- **Decimal output works:** The book avoids a decimal version of `putxval()` because 32-bit division isn't available on the H8. On the Cortex-M33, `value / 10` compiles to a single hardware instruction, so the book's decimal version (List 2.16) would also work.
- **`memset`/`memcpy` also help the compiler:** Even with `-ffreestanding`, gcc may generate calls to `memset()` and `memcpy()` on its own (for example, for large struct copies). Defining them here avoids link errors later.

## Running the Program (Section 2.4)

`main.c` adds calls to `putxval()`:

```c
#include "defines.h"
#include "board.h"
#include "serial.h"
#include "lib.h"

int main(void)
{
  board_init();  /* Added: required only on Pico 2 H */
  serial_init(SERIAL_DEFAULT_DEVICE);

  puts("Hello World!\n");

  putxval(0x10, 0);   puts("\n");
  putxval(0xffff, 0); puts("\n");

  while (1)
    ;

  return 0;
}
```

### How to Run

```sh
cd 02/bootload
make
make image
```

Write `kzload.uf2` the same way as step 1 (hold BOOTSEL while plugging in USB, then `make write`), and open the terminal:

```sh
minicom -D /dev/cu.usbserial-XXXX -b 115200
```

The book switches the DIP switch between write mode and run mode. On the Pico 2 H, `make write` (`picotool load -x`) writes the program and starts it right away, so no switching is needed.

Expected output:

```
Hello World!
10
ffff
```

## Startup (Section 2.5)

The book explains how the CPU finds the first instruction: through the **reset vector** in the interrupt vector table. The idea is the same on the Pico 2 H, but the table looks different (see `vector.c` in step 1).

| | Book (H8) | Pico 2 H (RP2350, Cortex-M33) |
|---|---|---|
| Vector table location | `0x000000`–`0x0000ff` (fixed) | `0x10000000` (top of flash), placed by `ld.scr` |
| What runs first after reset | The CPU reads the reset vector | The boot ROM checks the IMAGE_DEF block, then starts the image |
| Entry 0 | Reset vector (`start`) | Initial stack pointer |
| Entry 1 | Other interrupt vector | Reset vector (`start`) |
| Symbol names | `_start` in `startup.s`, `start` in C | `start` in both (no leading `_`) |

- **Reset is an exception:** On both CPUs, reset is handled like an interrupt: the CPU looks up the handler address in the vector table and jumps there.
- **Linker script:** `ld.scr` puts `vector.o(.vectors)` first, so the table lands at the top of flash. The linker script is covered in more detail in step 3.
- **Interrupts:** The full vector table and interrupt handling come in step 7.

## Summary 

This step covered the serial driver, added library functions, and explained startup. One problem remains: **static (global) variables can't be written yet.** Automatic (local) variables live on the stack in SRAM, so they work. But `.data` and `.bss` are still placed in flash by `ld.scr` (same as the book), so writes to global and static variables don't work as expected. Step 3 fixes this.

# Step 3: Reading and Writing Static Variables

## Memory Layout (Section 3.1)

### Writing a static variable (3.1.1)

The book starts with an experiment: define a global variable with an initial value, change it, and print it before and after. On the Pico 2 H, the experiment looks like this (temporary change to `02/bootload/main.c`; put it back afterwards):

```c
#include "defines.h"
#include "board.h"
#include "serial.h"
#include "lib.h"

volatile int value = 10;   /* Global variable with an initial value */

int main(void)
{
  board_init();
  serial_init(SERIAL_DEFAULT_DEVICE);

  puts("Hello World!\n");

  putxval(value, 0); puts("\n");   /* Print value */
  value = 20;                      /* Change it to 20 */
  putxval(value, 0); puts("\n");   /* Print it again */

  while (1)
    ;

  return 0;
}
```

If the program worked as written, it would print `a` and then `14` (hex for 10 and 20). Like the book, the second value doesn't change as expected, because `value` is placed in flash (see 3.1.6).

- **Cache:** As the book's footnote says, a CPU with a cache can make a write look like it worked. The RP2350 reads flash through the XIP cache, so the exact output may depend on the cache. Either way, the value is not really stored in flash.

### Memory map: H8/3069F vs Pico 2 H (3.1.2)

Both chips put ROM and RAM at fixed addresses. The Pico 2 H has much more of both (see the memory map at the top of this README).

| | H8/3069F (book, Figure 3.1) | Pico 2 H (RP2350) |
|---|---|---|
| Interrupt vectors | `0x000000`–`0x0000ff` (start of ROM) | Start of flash, `0x10000000` (placed by `ld.scr`) |
| ROM (flash) | `0x000000`–`0x07ffff`, internal 512KB | `0x10000000`–, external 4MB |
| RAM | `0xffbf20`–`0xffff1f`, internal 16KB | `0x20000000`–`0x20081fff`, 520KB |
| I/O registers | `0xffff20`–`0xffffe9` | `0x40000000`– (UART0 at `0x40070000`, etc.) |
| Boot ROM | None | `0x00000000`–, 32KB |

### Memory regions (3.1.3)

A program in memory is split into regions. This is the same on the H8 and on Arm:

| Region | Contents | ELF section |
|---|---|---|
| Text | Machine code the CPU executes | `.text` |
| Data | Static variables **with** an initial value | `.data` |
| BSS | Static variables **without** an initial value (cleared to zero) | `.bss` |

| Kind of variable | Example | Placed in |
|---|---|---|
| Global or `static`, with an initial value | `int a = 1;` | Data (`.data`) |
| Global or `static`, no initial value | `int a;` | BSS (`.bss`) |
| Local (automatic) variable | `int a;` inside a function | Stack |
| Function body | `int func() { ... }` | Text (`.text`) |

- **BSS has no contents in the file:** The executable only records the size of `.bss`. The memory is reserved and cleared to zero when the program starts.
- **`const` and string literals:** These go to `.rodata` (read-only data), which is fine to keep in flash.

### Sections (3.1.4)

The executable file (ELF) is also divided into **sections** that match these regions. The book uses `readelf` to look inside. macOS doesn't come with `readelf`, but the Arm toolchain includes `arm-none-eabi-readelf`:

```sh
cd 02/bootload
make
arm-none-eabi-readelf -a kzload.elf
```

Use `kzload.elf`, not `kzload`: the Makefile strips symbol information from `kzload`.

Excerpt of the output for step 2:

```
ELF Header:
  Class:                             ELF32
  Data:                              2's complement, little endian
  Machine:                           ARM
  Entry point address:               0x1000001d

Section Headers:
  [Nr] Name              Type            Addr     Off    Size   ES Flg Lk Inf Al
  [ 1] .vectors          PROGBITS        10000000 001000 000008 00  WA  0   0  4
  [ 2] .text             PROGBITS        10000008 001008 000254 00  AX  0   0  4
  [ 3] .text.startup     PROGBITS        1000025c 00125c 00003c 00  AX  0   0  4
  [ 4] .rodata           PROGBITS        10000298 001298 000027 00   A  0   0  4

Program Headers:
  Type           Offset   VirtAddr   PhysAddr   FileSiz MemSiz  Flg Align
  LOAD           0x001000 0x10000000 0x10000000 0x002bf 0x002bf RWE 0x1000

Symbol table '.symtab':
   Num:    Value  Size Type    Bind   Vis      Ndx Name
    31: 10000298     8 OBJECT  LOCAL  DEFAULT    4 regs
    41: 1000025d    60 FUNC    GLOBAL DEFAULT    3 main
    43: 10000191    28 FUNC    GLOBAL DEFAULT    2 putc
    48: 10000000     8 OBJECT  GLOBAL DEFAULT    1 vectors
```

| | Book (H8, List 3.3) | Pico 2 H |
|---|---|---|
| Byte order | Big endian | Little endian |
| `.text` address | `0x00000100` | `0x10000008` (right after `.vectors`) |
| Symbol names | `_main`, `_regs` (leading `_`) | `main`, `regs` |
| Function addresses | Even | Odd (`main` = `0x1000025d`): the Thumb bit is set |
| `regs[]` | `.data` section | `.rodata` section (see 3.1.6) |
| `main` | `.text` | `.text.startup`: gcc puts `main` in its own section with `-Os` |

All of these addresses are in flash, so like the book, the program runs from ROM (flash).

### Where variables live (3.1.5)

A variable is just a name for a place in memory. There are two ways to allocate that place:

- **Automatic variables** are allocated on the stack.
- **Static variables** are allocated in the static area (`.data` or `.bss`).

Automatic variables work fine already: `startup.s` (and the vector table) set the stack pointer to `0x20082000`, the end of SRAM.

### The problem with static variables (3.1.6)

In the book, `regs[]` in `serial.c` is in `.data`, which is in ROM. Any code that writes to it would be trying to write to ROM.

In the Pico 2 H build, `regs[]` ended up in `.rodata`: gcc noticed that this `static` array is never written and treated it as read-only. Either way it is in flash, so it can be read but not written. With the experiment in 3.1.1, `value` goes into `.data`, also in flash:

```
  [ 4] .rodata           PROGBITS        100002a0 0012a0 000027 00   A  0   0  4
  [ 5] .data             PROGBITS        100002c8 0012c8 000004 00  WA  0   0  4
    53: 100002c8     4 OBJECT  GLOBAL DEFAULT    5 value
```

### The linker script (3.1.7)

Where each section goes is decided at link time by the linker script, `ld.scr`. Here is how the step 1–2 script places things:

| Line in `ld.scr` | Meaning |
|---|---|
| `. = 0x10000000;` | Set the **location counter** (`.`, the current address) to the start of flash |
| `.vectors : { vector.o(.vectors) }` | Create `.vectors` from `vector.o`'s `.vectors` section, at `0x10000000` |
| `.text : { vector.o(.embedded_block) *(.text) }` | Then the IMAGE_DEF block and all machine code |
| `.rodata : { *(.strings) *(.rodata) *(.rodata.*) }` | Then read-only data such as string literals |

After each section is placed, the location counter moves forward by its size, so the sections are packed one after another.

| | Book (H8) | Pico 2 H |
|---|---|---|
| Start address | `. = 0x0;` | `. = 0x10000000;` |
| Vectors | `vector.o(.data)` | `vector.o(.vectors)` |
| Added | — | `vector.o(.embedded_block)` (IMAGE_DEF) |

`.vectors`, `.text`, and `.rodata` never change while the program runs, so keeping them in flash is fine.

### Where static variables end up (3.1.8)

The problem is `.data` and `.bss`. They come right after `.rodata`, so they also land in flash, and their values can't be changed.

The book then tries moving the location counter to RAM before `.data`. The Pico 2 H version:

```ld
	.rodata : {
		*(.strings)
		*(.rodata)
		*(.rodata.*)
	}

	. = 0x20000000;		/* Move the location counter to SRAM */

	.data : {
		*(.data)
	}
```

Now `value` is in SRAM, and the program header shows a second segment there:

```
  [ 5] .data             PROGBITS        20000000 002000 000004 00  WA  0   0  4
  Type           Offset   VirtAddr   PhysAddr   FileSiz MemSiz  Flg Align
  LOAD           0x001000 0x10000000 0x10000000 0x002c7 0x002c7 RWE 0x1000
  LOAD           0x002000 0x20000000 0x20000000 0x00004 0x00004 RW  0x1000
```

But this doesn't work either. The initial value (`10`) now has to be written straight into SRAM. Flashing only stores data in flash, and SRAM loses its contents when the power is turned off, so nothing guarantees that `value` starts at 10.

| Where the variable is | Problem |
|---|---|
| Flash (ROM) | Can't be written |
| SRAM | The initial value is lost when the power is off |

### What's needed to write static variables (3.1.9)

To make static variables writable, the program needs to:

1. Keep the initial values in flash (written when the program is flashed)
2. At startup, copy the initial values from flash to SRAM
3. Access the variables at their SRAM addresses

So a variable needs **two addresses**: where its initial value is stored, and where the program accesses it.

| Term | Also called | Meaning | Pico 2 H |
|---|---|---|---|
| Physical address (PA) | Load address, LMA | Where the initial value is stored | Flash (`0x10000000`–) |
| Virtual address (VA) | Logical address, link address, VMA | Where the program reads and writes the variable | SRAM (`0x20000000`–) |

Like the book, this README uses `PA` and `VA` to match the `PhysAddr` and `VirtAddr` columns in `readelf`'s **Program Headers**. Making these two different is called "VA ≠ PA" (or "VMA ≠ LMA"). In every build so far, `VirtAddr` and `PhysAddr` are the same.

- **Sections vs segments:** Sections are what the linker uses to group code and data. **Segments** (the Program Headers) are what a **loader** uses to put the program into memory at run time.
- **The loader on the Pico 2 H:** There is no explicit loader yet. Writing the program to flash plays that role: `picotool` and the boot ROM here, `h8write` in the book.

Section 3.2 makes VA ≠ PA in the linker script and adds the copy from flash to SRAM at startup.

## Making Static Variables Writable (Section 3.2)

Now the program gets "VA ≠ PA": a linker script that gives `.data` and `.bss` an SRAM address (VA) and a flash address (PA), plus a copy from flash to SRAM at startup.

**Files changed:** [`ld.scr`](03/bootload/ld.scr), [`main.c`](03/bootload/main.c), [`startup.s`](03/bootload/startup.s), [`vector.c`](03/bootload/vector.c)
(The book changes `ld.scr`, `main.c`, and `startup.s`. `vector.c` is an extra change for the Pico 2 H; see 3.2.3. The other files in [`03/bootload`](03/bootload) are the same as step 2.)

### Linker script changes (3.2.1)

```ld
OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(start)

MEMORY
{
	romall(rx)	: o = 0x10000000, l = 0x400000 /* 4MB (external flash) */
	vectors(r)	: o = 0x10000000, l = 0x000100 /* top of flash */
	rom(rx)		: o = 0x10000100, l = 0x3fff00

	ramall(rwx)	: o = 0x20000000, l = 0x082000 /* 520KB (SRAM) */
	data(rwx)	: o = 0x20080000, l = 0x001000
	stack(rw)	: o = 0x20082000, l = 0x000000 /* end of SRAM */
}

SECTIONS
{
	.vectors : {
		vector.o(.vectors)
		vector.o(.embedded_block)
	} > vectors

	.text : {
		text_start = . ;
		*(.text)
		*(.text.*)
		etext = . ;
	} > rom

	.rodata : {
		rodata_start = . ;
		*(.strings)
		*(.rodata)
		*(.rodata.*)
		. = ALIGN(4);
		erodata = . ;
	} > rom

	.data : {
		data_start = . ;
		*(.data)
		*(.data.*)
		edata = . ;
	} > data AT> rom

	.bss : {
		bss_start = . ;
		*(.bss)
		*(.bss.*)
		*(COMMON)
		ebss = . ;
	} > data AT> rom

	. = ALIGN(4);
	end = . ;

	.stack : {
		_stack = . ;
	} > stack
}
```

#### MEMORY: defining memory regions

The new `MEMORY` command names regions of memory. `o` is the start address (origin) and `l` is the size (length). The letters in parentheses are attributes: `r` read, `w` write, `x` execute.

| Region | Book (H8) | Pico 2 H | Meaning |
|---|---|---|---|
| `romall` | `0x000000`, 512KB | `0x10000000`, 4MB | All of ROM (flash) |
| `vectors` | `0x000000`, 256 bytes | `0x10000000`, 256 bytes | Vector table at the top of ROM |
| `rom` | `0x000100`– | `0x10000100`– | The rest of ROM, for code and read-only data |
| `ramall` | `0xffbf20`, 16KB | `0x20000000`, 520KB | All of RAM |
| `data` | `0xfffc20`, `0x300` bytes | `0x20080000`, 4KB | Static variables (`.data`, `.bss`) |
| `stack` | `0xffff00` | `0x20082000` (end of SRAM) | Initial stack pointer |

Regions can overlap: `vectors` and `rom` are parts of `romall`, and `data` and `stack` are near the end of `ramall`. The names make the purpose of each address range clear.

On the Pico 2 H, SRAM is used like this:

| Address | Use |
|---|---|
| `0x20000000`–`0x2007ffff` | Free (the OS will be loaded here in later steps) |
| `0x20080000`–`0x20080fff` | `data` region: kzload's static variables |
| `0x20081000`–`0x20081fff` | Stack (grows down from `0x20082000`) |

#### SECTIONS: placing sections in regions

`> region` at the end of a section puts it in that region:

| Section | Placement | VA | PA |
|---|---|---|---|
| `.vectors` | `> vectors` | Flash | Flash |
| `.text` | `> rom` | Flash | Flash |
| `.rodata` | `> rom` | Flash | Flash |
| `.data` | `> data AT> rom` | **SRAM** | **Flash** |
| `.bss` | `> data AT> rom` | **SRAM** | (no contents) |

`> data AT> rom` is the key: the linker generates code that reads and writes `.data` at its SRAM address (VA), but stores the initial values in flash (PA), right after `.rodata`.

The `xxx_start = . ;` and `exxx = . ;` lines define **symbols** at the start and end of each section, so the C code can find them (see 3.2.2). `. = ALIGN(4);` rounds the location counter up to a multiple of 4 (4-byte **alignment**).

#### Differences from the book

| | Book (H8) | Pico 2 H | Why |
|---|---|---|---|
| Symbol names used from C | `_data_start`, `_edata`, ... | `data_start`, `edata`, ... | The Arm gcc doesn't add `_` to C names, so the names in `ld.scr` must match the C names exactly |
| Stack symbol | `_stack` | `_stack` | Used from assembly and C as `_stack`, so the name stays the same |
| `.vectors` | `vector.o(.data)` | `vector.o(.vectors)` and `vector.o(.embedded_block)` | The IMAGE_DEF block moves into `.vectors`, because `rom` now starts at `0x10000100` |
| `.text` | `*(.text)` | `*(.text)` and `*(.text.*)` | gcc puts `main` in `.text.startup` with `-Os`; this keeps it in `.text` |
| End of `.rodata` | `_erodata = . ;` | `. = ALIGN(4);` then `erodata = . ;` | `.data` is 4-byte aligned, so its PA is rounded up to a multiple of 4. Aligning `erodata` keeps it equal to the PA of `.data`, which the copy in 3.2.2 relies on |

### Copying static variables (3.2.2)

The linker script alone isn't enough: at startup, the initial values must be copied from flash to SRAM. `main.c` gets an `init()` function for this:

```c
#include "defines.h"
#include "board.h"
#include "serial.h"
#include "lib.h"

static int init(void)
{
  /* Symbols defined in the linker script */
  extern int erodata, data_start, edata, bss_start, ebss;

  /*
   * Initialize the data and BSS areas.
   * Global variables are not initialized until this is done.
   */
  memcpy(&data_start, &erodata, (long)&edata - (long)&data_start);
  memset(&bss_start, 0, (long)&ebss - (long)&bss_start);

  board_init();  /* Added: required only on Pico 2 H */

  /* Initialize the serial device */
  serial_init(SERIAL_DEFAULT_DEVICE);

  return 0;
}
```

```c
memcpy(&data_start, &erodata, (long)&edata - (long)&data_start);
memset(&bss_start, 0, (long)&ebss - (long)&bss_start);
```

| Symbol | Where it points | Pico 2 H value |
|---|---|---|
| `erodata` | End of `.rodata` = PA of `.data` (initial values in flash) | `0x100004a8` |
| `data_start` | Start of `.data` in SRAM (copy destination) | `0x20080000` |
| `edata` | End of `.data` in SRAM | `0x20080008` |
| `bss_start` | Start of `.bss` in SRAM | `0x20080008` |
| `ebss` | End of `.bss` in SRAM | `0x20080010` |

- **Linker symbols in C:** `erodata` and the others aren't defined in any C file; they come from `ld.scr`. Declaring them `extern` and taking their address (`&data_start`) gives the address the symbol points to. Only the address matters, so the `int` type is just a placeholder.
- **Order matters:** No static variable may be used before `init()` runs: `.data` doesn't have its initial values yet, and `.bss` isn't cleared. That's why `init()` is the first thing `main()` calls.
- **`board_init()` moves into `init()`:** It runs after the copy, together with `serial_init()`. `serial.c`'s `regs[]` is in `.rodata` (see 3.1.6), but if it were in `.data`, `serial_init()` would have to come after the copy, as in the book.

### Stack pointer setting (3.2.3)

The stack address used to be written directly as a number. Now it comes from the `_stack` symbol in the linker script, so all address definitions are in one place.

```asm
	.syntax unified
	.cpu cortex-m33
	.thumb

	.section .text
	.global	start
	.type	start, %function
	.thumb_func
start:
	ldr	r0, =_stack
	mov	sp, r0
	bl	main
1:	b	1b
```

On the Pico 2 H, the vector table also holds the initial stack pointer (entry 0), so `vector.c` uses the same symbol:

```c
extern void start(void);
extern char _stack;        /* Defined in ld.scr (end of SRAM) */

void (*vectors[])(void) __attribute__((section(".vectors"), used)) = {
  (void (*)(void))&_stack,   /* 0: initial SP (end of SRAM) */
  start,                   /* 1: Reset */
};
```

| | Book (H8) | Pico 2 H |
|---|---|---|
| Before | `mov.l #0xffff00,sp` | `ldr r0, =0x20082000` and vector entry `0x20082000` |
| After | `mov.l #_stack,sp` | `ldr r0, =_stack` and vector entry `&_stack` |

### Sample program for static variables (3.2.4)

`main.c` defines four static variables, prints them, changes them, and prints them again:

```c
int global_data = 0x10;
int global_bss;
static int static_data = 0x20;
static int static_bss;

static void printval(void)
{
  puts("global_data = "); putxval(global_data, 0); puts("\n");
  puts("global_bss  = "); putxval(global_bss,  0); puts("\n");
  puts("static_data = "); putxval(static_data, 0); puts("\n");
  puts("static_bss  = "); putxval(static_bss,  0); puts("\n");
}

int main(void)
{
  init();

  puts("Hello World!\n");

  printval();
  puts("overwrite variables.\n");
  global_data = 0x20;
  global_bss  = 0x30;
  static_data = 0x40;
  static_bss  = 0x50;
  printval();

  while (1)
    ;

  return 0;
}
```

`arm-none-eabi-readelf -a kzload.elf` now shows (excerpt):

```
Section Headers:
  [Nr] Name              Type            Addr     Off    Size   ES Flg Lk Inf Al
  [ 1] .vectors          PROGBITS        10000000 001000 00001c 00  WA  0   0  4
  [ 2] .text             PROGBITS        10000100 001100 00032c 00  AX  0   0  4
  [ 3] .rodata           PROGBITS        1000042c 00142c 00007c 00   A  0   0  4
  [ 4] .data             PROGBITS        20080000 002000 000008 00  WA  0   0  4
  [ 5] .bss              NOBITS          20080008 002008 000008 00  WA  0   0  4

Program Headers:
  Type           Offset   VirtAddr   PhysAddr   FileSiz MemSiz  Flg Align
  LOAD           0x001000 0x10000000 0x10000000 0x0001c 0x0001c RW  0x1000
  LOAD           0x001100 0x10000100 0x10000100 0x003a8 0x003a8 R E 0x1000
  LOAD           0x002000 0x20080000 0x100004a8 0x00008 0x00010 RW  0x1000

Symbol table '.symtab':
   Num:    Value  Size Type    Bind   Vis      Ndx Name
    59: 10000100     0 NOTYPE  GLOBAL DEFAULT    2 text_start
    66: 10000101     0 FUNC    GLOBAL DEFAULT    2 start
    60: 100002ed    28 FUNC    GLOBAL DEFAULT    2 putc
    57: 100003b9   116 FUNC    GLOBAL DEFAULT    2 main
    50: 1000042c     0 NOTYPE  GLOBAL DEFAULT    2 etext
    45: 1000042c     0 NOTYPE  GLOBAL DEFAULT    3 rodata_start
    39: 1000042c     8 OBJECT  LOCAL  DEFAULT    3 regs
    52: 100004a8     0 NOTYPE  GLOBAL DEFAULT    3 erodata
    62: 20080000     0 NOTYPE  GLOBAL DEFAULT    4 data_start
    46: 20080000     4 OBJECT  GLOBAL DEFAULT    4 global_data
    22: 20080004     4 OBJECT  LOCAL  DEFAULT    4 static_data
    44: 20080008     0 NOTYPE  GLOBAL DEFAULT    4 edata
    53: 20080008     0 NOTYPE  GLOBAL DEFAULT    5 bss_start
    47: 20080008     4 OBJECT  GLOBAL DEFAULT    5 global_bss
    24: 2008000c     4 OBJECT  LOCAL  DEFAULT    5 static_bss
    64: 20080010     0 NOTYPE  GLOBAL DEFAULT    5 ebss
    49: 20080010     0 NOTYPE  GLOBAL DEFAULT    5 end
    69: 20082000     0 NOTYPE  GLOBAL DEFAULT    6 _stack
```

| Section | Address | Location |
|---|---|---|
| `.text` | `0x10000100` | Flash |
| `.rodata` | `0x1000042c` | Flash |
| `.data` | `0x20080000` | SRAM |
| `.bss` | `0x20080008` | SRAM |

- **Three segments:** The first two (vectors, and code + read-only data) have `VirtAddr` = `PhysAddr` in flash. The third is `.data` + `.bss`: `VirtAddr` is in SRAM (`0x20080000`) and `PhysAddr` is in flash (`0x100004a8`, equal to `erodata`). This is "VA ≠ PA".
- **`FileSiz` ≠ `MemSiz`:** In the third segment, `FileSiz` (`0x8`) is only `.data`, while `MemSiz` (`0x10`) includes `.bss`. `.bss` has no contents in the file; only its size is needed to reserve and clear it.
- **Variables:** `global_data` and `static_data` (with initial values) are in `.data`; `global_bss` and `static_bss` (without) are in `.bss`. Functions such as `main` and `putc` stay in flash.
- **`regs[]`:** In the book, `regs[]` moves to RAM along with `.data`. In the Pico 2 H build, it stays in `.rodata` in flash, because gcc treats it as read-only (see 3.1.6).
- **Stack:** `_stack` is `0x20082000`, the end of SRAM, as defined in `ld.scr`.

## Running the Program (Section 3.3)

```sh
cd 03/bootload
make
make image
```

Write `kzload.uf2` the same way as before (hold BOOTSEL while plugging in USB, then `make write`) and open the terminal. Variables with initial values start with those values, variables without start at zero, and all of them can be changed:

```
Hello World!
global_data = 10
global_bss  = 0
static_data = 20
static_bss  = 0
overwrite variables.
global_data = 20
global_bss  = 30
static_data = 40
static_bss  = 50
```

## Summary

Static variables can now be read and written, so programs finally behave the way they are written in C. On a PC the system takes care of this; in embedded programming, the program has to do it itself. The next step starts building the boot loader.

# Step 4: Transferring Files over Serial

## The Boot Loader (Section 4.1)

So far, every program has been written to flash and run from flash. Steps 1–3 already provide what a boot loader needs: the stack pointer is set (so C functions can be called), static variables work, and the serial port can send. From here on, the program becomes a **boot loader**.

### Why a boot loader is needed (4.1.1)

Flash memory can only be rewritten a limited number of times. The book notes that the H8/3069F's internal flash is guaranteed for only 100 rewrites, which would run out quickly while developing an OS.

So instead of writing the OS to flash every time, a small program in flash receives the OS over serial, loads it into RAM, and starts it. This program is the boot loader, and starting the system in stages like this is called **bootstrapping**.

On the Pico 2 H, the external flash can be rewritten many more times than the H8's internal flash, so the rewrite limit is less of a concern. The boot loader is still worth building:

- **Faster development:** Once kzload is in flash, a new OS can be sent over serial without holding BOOTSEL and reconnecting USB.
- **Same structure as the book:** The rest of the book builds on the boot loader + OS split.

The trade-off: RAM loses its contents when the power is off, so the OS has to be downloaded every time. A finished product usually puts the OS in flash instead (**ROM-ization**). The book lists three ways:

| | Method | Pico 2 H notes |
|---|---|---|
| ① | Write the OS itself to flash and run it from there (with VA ≠ PA for the data area) | Natural on the RP2350: code runs from flash through XIP, like kzload does now |
| ② | Like ①, but also copy the text area to RAM at startup, because ROM is slower than RAM | XIP flash is slower than SRAM (the cache helps), so this can speed things up |
| ③ | Keep both the boot loader and the OS image in flash; the boot loader loads the OS into RAM | Keeps the boot loader, so the OS needs no changes |

Like the book, this port doesn't ROM-ize the OS.

## File Transfer over Serial (Section 4.2)

The boot loader needs to:

- Download the OS executable over serial and keep it in RAM
- Load (expand) the executable into the right place in RAM
- Run the loaded OS

This step does the first part: downloading a file. Instead of inventing a custom format (which would need a custom program on the PC side too), the book uses **XMODEM**, an old and simple file transfer protocol from the days of modem communication. Many tools support it, and it's simple to implement. It isn't fast or very robust, but the OS is small, and a failed transfer can simply be repeated.

### The XMODEM protocol (4.2.1)

| Side | Rules |
|---|---|
| Sender | ① Start sending when an NAK arrives from the receiver<br>② Send the data in fixed-size blocks; pad the last block with EOF (`0x1a`)<br>③ After each block, wait for ACK (send the next block) or NAK (resend the same block)<br>④ At the end, send EOT and wait for ACK<br>⑤ To cancel, send CAN |
| Receiver | ① When ready, send NAK periodically; start receiving when data arrives<br>② On SOH, receive a block; reply ACK if it's correct, NAK if not (e.g. checksum error)<br>③ On EOT, reply ACK and finish<br>④ To cancel, send CAN |

Block format:

| Field | Size | Meaning |
|---|---|---|
| a | 1 byte | SOH (`0x01`) |
| b | 1 byte | Block number, starting at 1 (after 255 comes 0) |
| c | 1 byte | Block number with all bits inverted (for checking) |
| d | 128 bytes | Data; padded with EOF if shorter than 128 bytes |
| e | 1 byte | Checksum of the data |

**ACK** (ACKnowledge) means "received correctly", and **NAK** (Negative AcKnowledge) means "error, send again".

## Implementing XMODEM (Section 4.3)

| | Files |
|---|---|
| Added | [`xmodem.h`](04/bootload/xmodem.h), [`xmodem.c`](04/bootload/xmodem.c): the XMODEM protocol |
| Changed | [`main.c`](04/bootload/main.c): command operation<br>[`ld.scr`](04/bootload/ld.scr): buffer area for downloads<br>[`serial.h`](04/bootload/serial.h), [`serial.c`](04/bootload/serial.c): receiving characters<br>[`lib.h`](04/bootload/lib.h), [`lib.c`](04/bootload/lib.c): library functions for receiving strings<br>[`Makefile`](04/bootload/Makefile): add `xmodem.o` |

This is the same list as the book. The other files in [`04/bootload`](04/bootload) are the same as step 3.

### XMODEM implementation (4.3.1)

```c
#ifndef _XMODEM_H_INCLUDED_
#define _XMODEM_H_INCLUDED_

long xmodem_recv(char *buf);  /* Receive a file with XMODEM */

#endif
```

```c
#include "defines.h"
#include "serial.h"
#include "lib.h"
#include "xmodem.h"

#define XMODEM_SOH 0x01
#define XMODEM_STX 0x02
#define XMODEM_EOT 0x04
#define XMODEM_ACK 0x06
#define XMODEM_NAK 0x15
#define XMODEM_CAN 0x18
#define XMODEM_EOF 0x1a /* Ctrl-Z */

#define XMODEM_BLOCK_SIZE 128

/* Send NAK periodically until the sender starts */
static int xmodem_wait(void)
{
  long cnt = 0;

  while (!serial_is_recv_enable(SERIAL_DEFAULT_DEVICE)) {
    if (++cnt >= 2000000) {
      cnt = 0;
      serial_send_byte(SERIAL_DEFAULT_DEVICE, XMODEM_NAK);
    }
  }

  return 0;
}

/* Receive one block */
static int xmodem_read_block(unsigned char block_number, char *buf)
{
  unsigned char c, block_num, check_sum;
  int i;

  block_num = serial_recv_byte(SERIAL_DEFAULT_DEVICE);
  if (block_num != block_number)
    return -1;

  block_num ^= serial_recv_byte(SERIAL_DEFAULT_DEVICE);
  if (block_num != 0xff)
    return -1;

  check_sum = 0;
  for (i = 0; i < XMODEM_BLOCK_SIZE; i++) {
    c = serial_recv_byte(SERIAL_DEFAULT_DEVICE);
    *(buf++) = c;
    check_sum += c;
  }

  check_sum ^= serial_recv_byte(SERIAL_DEFAULT_DEVICE);
  if (check_sum)
    return -1;

  return i;
}

long xmodem_recv(char *buf)
{
  int r, receiving = 0;
  long size = 0;
  unsigned char c, block_number = 1;

  while (1) {
    if (!receiving)
      xmodem_wait(); /* Send NAK until the sender starts */

    c = serial_recv_byte(SERIAL_DEFAULT_DEVICE);

    if (c == XMODEM_EOT) { /* End of transfer */
      serial_send_byte(SERIAL_DEFAULT_DEVICE, XMODEM_ACK);
      break;
    } else if (c == XMODEM_CAN) { /* Cancelled */
      return -1;
    } else if (c == XMODEM_SOH) { /* Start of a block */
      receiving++;
      r = xmodem_read_block(block_number, buf);
      if (r < 0) { /* Receive error */
        serial_send_byte(SERIAL_DEFAULT_DEVICE, XMODEM_NAK);
      } else { /* Received correctly */
        block_number++;
        size += r;
        buf  += r;
        serial_send_byte(SERIAL_DEFAULT_DEVICE, XMODEM_ACK);
      }
    } else {
      if (receiving)
        return -1;
    }
  }

  return size;
}
```

| Function | Role |
|---|---|
| `xmodem_wait()` | Sends NAK periodically until the sender starts |
| `xmodem_read_block()` | Receives one block and checks the block number and checksum |
| `xmodem_recv()` | The whole receive process; returns the file size, or -1 on error |

`xmodem.c` only calls the serial driver, so it is the same as the book.

- **NAK interval:** `xmodem_wait()` sends NAK every 2,000,000 loop iterations. The book says this is about 8 seconds on the H8. The interval depends on the CPU clock and the compiled code, so on the Pico 2 H (12MHz) it will be different. Change the number if transfers are hard to start.
- **Known timing issue:** As the book explains, if the counter hits its limit right after a byte starts arriving, an NAK can be sent in the middle of a transfer. This is rare, and a failed transfer can be retried.

### Command operation (4.3.2)

`main.c` now shows a **prompt** (`kzload>`), reads a command line, and acts on it:

| Command | Action |
|---|---|
| `load` | Download a file with XMODEM into the buffer |
| `dump` | Hex dump of the downloaded file |

```c
#include "defines.h"
#include "board.h"
#include "serial.h"
#include "xmodem.h"
#include "lib.h"

static int init(void)
{
  /* Symbols defined in the linker script */
  extern int erodata, data_start, edata, bss_start, ebss;

  /*
   * Initialize the data and BSS areas.
   * Global variables are not initialized until this is done.
   */
  memcpy(&data_start, &erodata, (long)&edata - (long)&data_start);
  memset(&bss_start, 0, (long)&ebss - (long)&bss_start);

  board_init();  /* Added: required only on Pico 2 H */

  /* Initialize the serial device */
  serial_init(SERIAL_DEFAULT_DEVICE);

  return 0;
}

/* Hex dump of memory */
static int dump(char *buf, long size)
{
  long i;

  if (size < 0) {
    puts("no data.\n");
    return -1;
  }
  for (i = 0; i < size; i++) {
    putxval(buf[i], 2);
    if ((i & 0xf) == 15) {
      puts("\n");
    } else {
      if ((i & 0xf) == 7) puts(" ");
      puts(" ");
    }
  }
  puts("\n");

  return 0;
}

static void wait()
{
  volatile long i;
  for (i = 0; i < 300000; i++)
    ;
}

int main(void)
{
  static char buf[16];
  static long size = -1;
  static unsigned char *loadbuf = NULL;
  extern int buffer_start; /* Buffer defined in the linker script */

  init();

  puts("kzload (kozos boot loader) started.\n");

  while (1) {
    puts("kzload> "); /* Prompt */
    gets(buf); /* Receive a command from the serial port */

    if (!strcmp(buf, "load")) { /* Download a file with XMODEM */
      loadbuf = (char *)(&buffer_start);
      size = xmodem_recv(loadbuf);
      wait(); /* Wait until the transfer program exits and the terminal is back */
      if (size < 0) {
        puts("\nXMODEM receive error!\n");
      } else {
        puts("\nXMODEM receive succeeded.\n");
      }
    } else if (!strcmp(buf, "dump")) { /* Hex dump of memory */
      puts("size: ");
      putxval(size, 0);
      puts("\n");
      dump(loadbuf, size);
    } else {
      puts("unknown.\n");
    }
  }

  return 0;
}
```

- **`init()`** is the same as in step 3. The static variable sample from step 3 is removed.
- **`gets()`** reads one line from the console (see 4.3.5), and `strcmp()` (from step 2) checks the command.
- **`wait()`** waits a moment after the transfer, until the transfer program exits and the terminal is back in control.
- **`char` is unsigned on Arm:** `dump()` passes `buf[i]` (a `char`) to `putxval()`. On the H8, `char` is signed, so a byte of `0x80` or more would be sign-extended to `ffffff80`. On Arm, `char` is unsigned by default, so every byte prints as two hex digits.

### Placing the file buffer (4.3.3)

The download buffer is defined in the linker script, so all memory layout lives in one place:

```ld
MEMORY
{
	romall(rx)	: o = 0x10000000, l = 0x400000 /* 4MB (external flash) */
	vectors(r)	: o = 0x10000000, l = 0x000100 /* top of flash */
	rom(rx)		: o = 0x10000100, l = 0x3fff00

	ramall(rwx)	: o = 0x20000000, l = 0x082000 /* 520KB (SRAM) */
	buffer(rwx)	: o = 0x20060000, l = 0x020000 /* 128KB */
	data(rwx)	: o = 0x20080000, l = 0x001000
	stack(rw)	: o = 0x20082000, l = 0x000000 /* end of SRAM */
}
```

```ld
	.buffer : {
		buffer_start = . ;
	} > buffer
```

`buffer_start` is a symbol at the start of the `buffer` region, used from C as `&buffer_start`, just like `data_start` in step 3.

The downloaded file is only kept here temporarily: later steps expand it to its real place in RAM, starting from the beginning of SRAM. So the buffer goes in the upper part of SRAM:

| | Book (H8) | Pico 2 H |
|---|---|---|
| `buffer` | `0xffdf20`, 8KB | `0x20060000`, 128KB |
| `data` | `0xfffc20`, `0x300` bytes | `0x20080000`, 4KB |
| `stack` | `0xffff00` | `0x20082000` |

| Address (Pico 2 H) | Use |
|---|---|
| `0x20000000`–`0x2005ffff` | Free (for the OS in later steps) |
| `0x20060000`–`0x2007ffff` | `buffer`: XMODEM download buffer |
| `0x20080000`–`0x20080fff` | `data`: kzload's static variables |
| `0x20081000`–`0x20081fff` | Stack (grows down from `0x20082000`) |

- **Data and stack:** On the H8, the stack grows down from `0xffff00` toward the `data` region, with only about `0x300` bytes in between, so the book warns about large local or static variables. On the Pico 2 H, `data` and the stack each have their own 4KB, but the same caution applies: if they collide, return addresses and variables on the stack get corrupted.

### Serial receive functions (4.3.4)

```c
#ifndef _SERIAL_H_INCLUDED_
#define _SERIAL_H_INCLUDED_

int serial_init(int index);                          /* Initialize device */
int serial_is_send_enable(int index);                /* Ready to send? */
int serial_send_byte(int index, unsigned char b);    /* Send one byte */
int serial_is_recv_enable(int index);                /* Data received? */
unsigned char serial_recv_byte(int index);           /* Receive one byte */

#endif
```

```c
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
```

| | Book (H8 SCI) | Pico 2 H (RP2350 UART) |
|---|---|---|
| Data received? | SSR.RDRF is 1 | UARTFR.RXFE is 0 |
| Read the data | RDR | UARTDR (bits 7:0) |
| After reading | Clear SSR.RDRF | Nothing (the FIFO handles it) |

- **Error bits:** Reading UARTDR also returns error flags (framing, parity, break, overrun) in bits 11:8, so the data is masked with `& 0xff`.
- **Comment fix:** The comment on `UART_FR_RXFE` used to say "used in step 2"; it is actually first used here.

### Console receive functions (4.3.5)

Like sending, receiving needs terminal conversion. `getc()` and `gets()` are added to `lib.c`, the receive counterparts of `putc()` and `puts()`:

```c
#ifndef _LIB_H_INCLUDED_
#define _LIB_H_INCLUDED_

void *memset(void *b, int c, long len);                  /* Fill memory */
void *memcpy(void *dst, const void *src, long len);      /* Copy memory */
int memcmp(const void *b1, const void *b2, long len);    /* Compare memory */
int strlen(const char *s);                               /* String length */
char *strcpy(char *dst, const char *src);                /* Copy string */
int strcmp(const char *s1, const char *s2);              /* Compare strings */
int strncmp(const char *s1, const char *s2, int len);    /* Compare strings (with length) */

int putc(unsigned char c);                       /* Send one character */
unsigned char getc(void);                        /* Receive one character */
int puts(unsigned char *str);                    /* Send a string */
int gets(unsigned char *buf);                    /* Receive one line */
int putxval(unsigned long value, int column);    /* Print a value in hex */

#endif
```

```c
/* Receive one character (converts '\r' to '\n' and echoes it back) */
unsigned char getc(void)
{
  unsigned char c = serial_recv_byte(SERIAL_DEFAULT_DEVICE);
  c = (c == '\r') ? '\n' : c;
  putc(c); /* Echo back */
  return c;
}

/* Receive one line (up to the newline, which is removed) */
int gets(unsigned char *buf)
{
  int i = 0;
  unsigned char c;
  do {
    c = getc();
    if (c == '\n')
      c = '\0';
    buf[i++] = c;
  } while (c);
  return i - 1;
}
```

- **Terminal conversion:** The Enter key sends `'\r'`, which `getc()` converts to `'\n'`.
- **Echo back:** `getc()` sends each received character back with `putc()`. Without this, nothing would appear in the terminal while typing, even though the board receives the characters. The book does this in `getc()` (console processing), keeping the serial driver to plain sending and receiving.

These functions are the same as the book.

### Makefile (4.3.6)

```makefile
OBJS  = vector.o startup.o main.o board.o
OBJS += lib.o serial.o xmodem.o
```

## Running the Program (Section 4.4)

### Installing the file transfer program (4.4.1)

The XMODEM sender on the PC side comes from **lrzsz**, already installed in [Build Tools](#build-tools-macos):

```sh
brew install minicom lrzsz
```

The command name depends on the package: Homebrew's lrzsz may install it as `lsx` rather than `sx`. Check which one you have:

```sh
ls $(brew --prefix)/bin | grep sx
```

### Trying a file transfer (4.4.2)

```sh
cd 04/bootload
make
make image
```

Write `kzload.uf2` as before (hold BOOTSEL while plugging in USB, then `make write`), and connect with minicom:

```sh
minicom -D /dev/cu.usbserial-XXXX -b 115200
```

The prompt appears. Typing an unknown command prints `unknown.`, which shows that receiving works. `load` starts waiting for an XMODEM transfer, and kzload sends NAK periodically (not shown on the screen):

```
kzload (kozos boot loader) started.
kzload> aaa
unknown.
kzload> load
```

Points to watch for any terminal program (from the book):

- **Start the transfer quickly** after choosing it. While you're picking a file, kzload keeps sending NAK; some transfer programs treat the queued NAKs as errors.
- **Wait a few seconds** if the transfer doesn't start right away: NAK is only sent every few seconds.
- **Turn flow control off** (both hardware and software). With flow control on, binary transfers fail.

### Minicom (4.4.4)

The book covers cu, minicom, Kermit, HyperTerminal, and TeraTerm. On macOS, this port uses **minicom**.

1. Run `minicom -s` to open the setup menu.
   - **Serial port setup:** set both hardware and software flow control to **No**.
   - **File transfer protocols:** the upload `xmodem` entry (U) runs `sx`. If you only have `lsx` (see 4.4.1), change it to `lsx -vv`. Setting **Use filename selection window** to **No** lets you type the file name directly.
   - Save and exit.
2. Connect with `minicom -D /dev/cu.usbserial-XXXX -b 115200` and type `load` at the prompt.
3. Within a few seconds, press **esc**, then **S** to open the upload menu (Homebrew's minicom uses Meta, not Ctrl-A), choose **xmodem**, and enter the full path of the file. The book suggests sending `defines.h` first.

If it works, kzload prints `XMODEM receive succeeded.`; if not, `XMODEM receive error!`.

- **Type `load` first.** If the transfer starts while kzload is still at the prompt, `gets()` echoes the data back, and the sender shows `Got 01 for sector ACK` (it received its own SOH byte). Cancel with Ctrl-C, reset the board, and try again in the right order.

The book runs minicom as the superuser; on macOS this isn't needed to use the serial port.

### Checking the result (4.4.8)

After the transfer, `dump` shows the buffer. For this port's `defines.h` (217 bytes):

```
kzload> dump
size: 100
23 69 66 6e 64 65 66 20  5f 44 45 46 49 4e 45 53
5f 48 5f 49 4e 43 4c 55  44 45 44 5f 0a 23 64 65
66 69 6e 65 20 5f 44 45  46 49 4e 45 53 5f 48 5f
49 4e 43 4c 55 44 45 44  5f 0a 0a 23 64 65 66 69
   :
0a 0a 23 65 6e 64 69 66  0a 1a 1a 1a 1a 1a 1a 1a
1a 1a 1a 1a 1a 1a 1a 1a  1a 1a 1a 1a 1a 1a 1a 1a
1a 1a 1a 1a 1a 1a 1a 1a  1a 1a 1a 1a 1a 1a 1a 1a
kzload>
```

Compare it with the original file. macOS includes `hexdump`:

```sh
hexdump -C defines.h
```

```
00000000  23 69 66 6e 64 65 66 20  5f 44 45 46 49 4e 45 53  |#ifndef _DEFINES|
00000010  5f 48 5f 49 4e 43 4c 55  44 45 44 5f 0a 23 64 65  |_H_INCLUDED_.#de|
00000020  66 69 6e 65 20 5f 44 45  46 49 4e 45 53 5f 48 5f  |fine _DEFINES_H_|
00000030  49 4e 43 4c 55 44 45 44  5f 0a 0a 23 64 65 66 69  |INCLUDED_..#defi|
   :
000000c0  65 64 20 6c 6f 6e 67 20  20 75 69 6e 74 33 32 3b  |ed long  uint32;|
000000d0  0a 0a 23 65 6e 64 69 66  0a                       |..#endif.|
000000d9
```

The contents match. The size is `0x100` (256) instead of 217 (`0xd9`), and the end is filled with `0x1a`: XMODEM sends whole 128-byte blocks and pads the last one with EOF. This doesn't matter for downloading executables.

## Assembler Programming (Section 4.5)

The OS is written in C as much as possible, but three parts must be in assembler: **startup**, **interrupt entry and exit**, and **thread dispatch**. This section reads the assembler that gcc produces for the Cortex-M33.

### The stack (4.5.1)

Local (automatic) variables only need to exist while their function runs. A **stack** manages this: a pointer (the **stack pointer**) marks how much of a reserved area is in use; a function call moves the pointer to take space (a **stack frame**), and returning moves it back. The compiler generates this code automatically. The Cortex-M33 stack grows toward smaller addresses, the same as the H8.

### Assembler, registers, and the program counter (4.5.2–4.5.4)

The CPU executes machine code: numbers that mean instructions. Instructions are simple: load a value from memory into a register, add registers, store a register to memory, and so on. A RISC CPU like the Cortex-M33 can't operate on memory directly, so `c = a + b` becomes "load, load, add, store". Reading memory into a register is a **load**, and writing a register to memory is a **store**.

These are the **CPU registers** (not the controller registers from step 2):

| Role | H8/300H | Cortex-M33 |
|---|---|---|
| General-purpose registers | ER0–ER6 (32-bit) | R0–R12 (32-bit) |
| Stack pointer (SP) | ER7 | R13 (`sp`) |
| Return address | On the stack (pushed by `jsr`) | R14, the link register (`lr`) |
| Program counter (PC) | PC | R15 (`pc`) |

The **program counter** holds the address of the instruction being executed. A jump (branch) instruction just writes a new value into it.

### Mnemonics and assembler (4.5.5)

An instruction is made of an **opcode** (what to do) and **operands** (registers, addresses, values). Writing machine code as numbers is hard to read, so each opcode gets a short name, a **mnemonic** (`ldr`, `str`, `add`, ...). Code written with mnemonics is **assembly language**; converting it to machine code is **assembling**, done by the **assembler**; and converting machine code back is **disassembling**.

### Arm assembler (4.5.6)

As in the book, add a small function and look at the disassembled result. This is a temporary experiment; remove it afterwards. Add `func()` to `lib.c` (`volatile` keeps the compiler from optimizing it away) and call `func(1, 2);` from `main()` after `init()`:

```c
int func(int a, int b)
{
  volatile int c;
  c = a + b;
  return c;
}
```

Disassemble the final executable with the Arm toolchain's `objdump`:

```sh
arm-none-eabi-objdump -d kzload.elf
```

```
10000478 <main>:
   :
1000049e:	2102      	movs	r1, #2
100004a0:	2001      	movs	r0, #1
100004a2:	f7ff ff3d 	bl	10000320 <func>
   :

10000320 <func>:
10000320:	b082      	sub	sp, #8
10000322:	4408      	add	r0, r1
10000324:	9001      	str	r0, [sp, #4]
10000326:	9801      	ldr	r0, [sp, #4]
10000328:	b002      	add	sp, #8
1000032a:	4770      	bx	lr
```

The call in `main()`:

| Instruction | Meaning |
|---|---|
| `movs r1, #2` | Second argument (`b = 2`) in `r1` |
| `movs r0, #1` | First argument (`a = 1`) in `r0` |
| `bl 10000320 <func>` | Call `func()`: jump there and save the return address in `lr` |

`func()` itself:

| Instruction | Meaning |
|---|---|
| `sub sp, #8` | Take 8 bytes on the stack for `c` (kept a multiple of 8, as the Arm ABI requires for the stack) |
| `add r0, r1` | `r0 = r0 + r1`, that is `a + b` |
| `str r0, [sp, #4]` | Store the result into `c` on the stack |
| `ldr r0, [sp, #4]` | Load `c` back into `r0` as the return value (redundant, but `volatile` forces it) |
| `add sp, #8` | Release the stack space |
| `bx lr` | Return to the address in `lr` |

Differences from the book's H8 listing:

| | Book (H8) | Pico 2 H (Cortex-M33) |
|---|---|---|
| Arguments | `r0`, `r1` | `r0`, `r1` |
| Return value | `r0` | `r0` |
| Call / return | `jsr` (return address on the stack) / `rts` | `bl` (return address in `lr`) / `bx lr` |
| Frame pointer | `er6` saved and used | Not used (gcc omits it with `-Os`) |
| Stack access | `@(0xfffe:16,er6)` (displacement from `er6`) | `[sp, #4]` (offset from `sp`) |
| Immediate values | `#2` | `#2` |
| Byte order | Big endian | Little endian |
| Function addresses | Even | Even in the listing; the Thumb bit is added when the address is used as a pointer |

- **Machine code:** `movs r1, #2` is `2102`, a 16-bit Thumb instruction. In memory it is stored little endian, as the bytes `02 21`.
- **Reading tip (from the book):** Don't follow every instruction; guess the purpose of each part. The start of a function usually takes stack space and saves registers; the end restores them and returns.

### Registers with fixed roles (4.5.7)

`sp`, `lr`, and `pc` have roles defined by the CPU. Which registers carry arguments and return values is decided by the **ABI** (Application Binary Interface) for each CPU, so code from compilers that follow the same ABI can be linked together. On Arm, this is the AAPCS:

| Registers | Role (AAPCS) |
|---|---|
| `r0`–`r3` | First four arguments; `r0` also holds the return value |
| `r4`–`r11` | Must be preserved by the called function |
| `r12` | Scratch register |
| `r13` (`sp`), `r14` (`lr`), `r15` (`pc`) | Stack pointer, link register, program counter |

### Startup (4.5.8)

`startup.s` from step 3:

```asm
start:
	ldr	r0, =_stack
	mov	sp, r0
	bl	main
1:	b	1b
```

- **Labels:** `start:` is a **label**; it stands for its address and is also a symbol.
- **Stack pointer first:** C code uses the stack, so `sp` must be set before calling `main()`. `_stack` comes from the linker script.
- **`1:` and `1b`:** `1b` means the nearest `1:` label **b**ackward (`1f` would mean forward). `b 1b` jumps to itself, an infinite loop that stops the CPU from running into random code if `main()` ever returns. These local labels work the same way in the GNU assembler for Arm.

## Summary

The boot loader now accepts commands and can download a file over serial with XMODEM. The next step loads the downloaded executable (ELF) into memory.

# Step 5: Parsing the ELF Format

## Object File Formats (Section 5.1)

So far we've called the file built by `make` an "executable file". It isn't just a raw image of memory: it has headers and a defined layout. Such a layout is called an **object file format**. Old examples are a.out, the MS-DOS EXE format, and COFF. The most common one today is **ELF**.

## The ELF Format (Section 5.2)

gcc writes its output (object files and executables) in ELF unless told otherwise. ELF is flexible: it describes sections and segments separately, keeps VA and PA apart, and supports 32/64-bit and both endiannesses.

To load a program into memory, the boot loader only needs the **segment** information, so that's the focus here.

| | Book (H8/3069F) | Pico 2 H (RP2350) |
|---|---|---|
| ELF class | 32-bit (ELF32) | 32-bit (ELF32) |
| Endianness | Big endian | Little endian |
| Machine | Renesas H8/300 | ARM |

### Sections and segments (5.2.1)

- **Section:** used by the **linker**. When object files are linked, sections of the same kind (`.text`, `.data`, `.bss`, ...) are merged into one. Object files already have sections.
- **Segment:** used by the **loader**, the program that expands an executable into memory (kzload is a kind of loader; one that reads ELF is an **ELF loader**). Segments are created by linking, so object files don't have them.

A loader looks at the segment information and copies each segment into memory as described. Sections are for the linker; segments are for the loader.

### The structure of an ELF file (5.2.2)

```
+---------------------------+
| ELF header                |  <- file type, CPU, where the two tables are
+---------------------------+
| Program header table      |  <- one program header per segment
+---------------------------+
| Section / segment contents|
|   ...                     |
+---------------------------+
| Section header table      |  <- one section header per section
+---------------------------+
```

- The **ELF header** is at the start of the file. It tells where the two tables are and how many entries they have.
- Each **section header** gives a section's start position and size; each **program header** does the same for a segment.
- Sections and segments are independent: they don't need to be contiguous, can overlap, and don't need a one-to-one match. In practice, a segment usually groups several sections with similar roles so they can be loaded together.

### The ELF header (5.2.3)

`readelf -a` shows the header. This is the step 4 `kzload.elf` (your numbers may differ slightly, depending on the compiler version):

```
$ arm-none-eabi-readelf -a kzload.elf
ELF Header:
  Magic:   7f 45 4c 46 01 01 01 00 00 00 00 00 00 00 00 00 
  Class:                             ELF32
  Data:                              2's complement, little endian
  Version:                           1 (current)
  OS/ABI:                            UNIX - System V
  ABI Version:                       0
  Type:                              EXEC (Executable file)
  Machine:                           ARM
  Version:                           0x1
  Entry point address:               0x10000101
  Start of program headers:          52 (bytes into file)
  Start of section headers:          10040 (bytes into file)
  Flags:                             0x5000200, Version5 EABI, soft-float ABI
  Size of this header:               52 (bytes)
  Size of program headers:           32 (bytes)
  Number of program headers:         3
  Size of section headers:           40 (bytes)
  Number of section headers:         11
  Section header string table index: 10
```

The first 16 bytes are identification bytes, stored byte by byte so they can be read before the bit width and endianness are known:

| Offset | readelf | Meaning | Book (H8) | Pico 2 H |
|---|---|---|---|---|
| 0–3 | Magic | `0x7f 'E' 'L' 'F'` (**magic number**) | same | same |
| 4 | Class | 1 = 32-bit, 2 = 64-bit | 1 | 1 |
| 5 | Data | 1 = little endian, 2 = big endian | **2** | **1** |
| 6 | Version | ELF version | 1 | 1 |
| 7 | OS/ABI | OS type | 0 | 0 |
| 8 | ABI Version | OS version | 0 | 0 |
| 9–15 | – | Reserved (unused) | 0 | 0 |

A **magic number** is a fixed value at the start of a file that identifies its type. Unused bytes kept for future extensions are called a **reserved area**.

The rest of the header (32-bit ELF):

| readelf | Size | Meaning | Book (H8) | Pico 2 H |
|---|---|---|---|---|
| Type | 2 | File type (2 = executable) | EXEC | EXEC |
| Machine | 2 | CPU architecture | H8/300 (46) | **ARM (40)** |
| Version | 4 | ELF version | 1 | 1 |
| Entry point address | 4 | Start address | `0x100` | `0x10000101` |
| Start of program headers | 4 | Position of the program header table | 52 | 52 |
| Start of section headers | 4 | Position of the section header table | 2256 | 10040 |
| Flags | 4 | CPU-specific flags | `0x810000` | `0x5000200` (EABI version 5, soft-float) |
| Size of this header | 2 | ELF header size | 52 | 52 |
| Size of program headers | 2 | Size of one program header | 32 | 32 |
| Number of program headers | 2 | Number of program headers | 3 | 3 |
| Size of section headers | 2 | Size of one section header | 40 | 40 |
| Number of section headers | 2 | Number of section headers | 9 | 11 |
| Section header string table index | 2 | Section that holds the section names | 6 | 10 |

- **Entry point ends in 1:** `start` is at `0x10000100`, but the entry point is `0x10000101`. Bit 0 is the Thumb bit (step 1), the same as in the vector table.

### The section header table (5.2.4)

```
Section Headers:
  [Nr] Name              Type            Addr     Off    Size   ES Flg Lk Inf Al
  [ 0]                   NULL            00000000 000000 000000 00      0   0  0
  [ 1] .vectors          PROGBITS        10000000 001000 00001c 00  WA  0   0  4
  [ 2] .text             PROGBITS        10000100 001100 0004a8 00  AX  0   0  4
  [ 3] .rodata           PROGBITS        100005a8 0015a8 0000a0 00   A  0   0  4
  [ 4] .data             PROGBITS        20080000 002000 000004 00  WA  0   0  4
  [ 5] .bss              NOBITS          20080004 002004 000014 00  WA  0   0  4
  [ 6] .comment          PROGBITS        00000000 002004 000026 01  MS  0   0  1
  [ 7] .ARM.attributes   ARM_ATTRIBUTES  00000000 00202a 000032 00      0   0  1
  [ 8] .symtab           SYMTAB          00000000 00205c 000500 10      9  46  4
  [ 9] .strtab           STRTAB          00000000 00255c 000186 00      0   0  1
  [10] .shstrtab         STRTAB          00000000 0026e2 000056 00      0   0  1
```

| readelf | Size | Meaning |
|---|---|---|
| Name | 4 | Section name (position of the string in `.shstrtab`) |
| Type | 4 | Section type |
| Flg | 4 | Flags (W = write, A = alloc, X = execute) |
| Addr | 4 | Address (VA) |
| Off | 4 | Position in the file |
| Size | 4 | Size |
| Lk / Inf / Al / ES | 4 each | Linked section, extra info, alignment, entry size |

- **[Nr]** is the section number (the index in the table).
- **Name** holds only a 4-byte position. Names have variable length, so they are kept together in the `.shstrtab` section, whose number is the header's *Section header string table index*.
- **Addr** is the address where the section runs, that is, the VA. `.text` runs in flash (`0x10000100`) and `.data` runs in SRAM (`0x20080000`).
- **Off / Size** tell which bytes of the file belong to the section. `.text` is `0x4a8` bytes starting at byte `0x1100`.

Compared to the book, the Pico build also has `.comment` (the compiler version) and `.ARM.attributes` (Arm build attributes, such as the CPU and float ABI). Neither is loaded into memory.

### The program header table (5.2.5)

```
Program Headers:
  Type           Offset   VirtAddr   PhysAddr   FileSiz MemSiz  Flg Align
  LOAD           0x001000 0x10000000 0x10000000 0x0001c 0x0001c RW  0x1000
  LOAD           0x001100 0x10000100 0x10000100 0x00548 0x00548 R E 0x1000
  LOAD           0x002000 0x20080000 0x10000648 0x00004 0x00018 RW  0x1000

 Section to Segment mapping:
  Segment Sections...
   00     .vectors 
   01     .text .rodata 
   02     .data .bss
```

| readelf | Size | Meaning |
|---|---|---|
| Type | 4 | Segment type (LOAD = loaded into memory) |
| Offset | 4 | Position in the file |
| VirtAddr | 4 | Virtual address (VA) |
| PhysAddr | 4 | Physical address (PA) |
| FileSiz | 4 | Size in the file |
| MemSiz | 4 | Size in memory |
| Flg | 4 | Flags (R = read, W = write, E = execute) |
| Align | 4 | Alignment |

What the three segments show:

| Segment | Sections | VA vs PA | FileSiz vs MemSiz |
|---|---|---|---|
| 00 | `.vectors` | VA = PA (flash) | Equal |
| 01 | `.text` `.rodata` | VA = PA (flash) | Equal |
| 02 | `.data` `.bss` | **VA ≠ PA**: VA in SRAM, PA in flash (step 3) | **MemSiz is larger**: `.bss` takes memory but has no bytes in the file |

| | Book (H8) | Pico 2 H |
|---|---|---|
| Segments | 3 | 3 |
| First segment | `.vectors` at `0x0` | `.vectors` (+ IMAGE_DEF block) at `0x10000000` |
| Data segment VA / PA | `0xfffc20` / `0x7ec` | `0x20080000` / `0x10000648` |
| Align | `0x1` | `0x1000` (the linker's default page size for Arm) |
| Meaning of R/W/E | None (no memory protection) | None for now: the Cortex-M33 has an MPU, but kzload doesn't use it |

Flags matter on CPUs with memory protection: a loader can mark a segment read-only before starting the program. The RP2350's Cortex-M33 has an **MPU** (memory protection unit), so it could use them, but this port, like the book, ignores them.

## Expanding Memory Using the Program Headers (Section 5.3)

This step adds ELF parsing. For now it only parses and prints the program headers; the next step actually loads the segments. Section headers aren't needed for loading, so they aren't parsed.

| | Files |
|---|---|
| Added | [`elf.h`](05/bootload/elf.h), [`elf.c`](05/bootload/elf.c): ELF parsing |
| Changed | [`main.c`](05/bootload/main.c): adds the `run` command<br>[`Makefile`](05/bootload/Makefile): add `elf.o` |

The other files in [`05/bootload`](05/bootload) are the same as step 4.

### The ELF parser (5.3.1)

`elf.h`:

```c
#ifndef _ELF_H_INCLUDED_
#define _ELF_H_INCLUDED_

int elf_load(char *buf);

#endif
```

`elf.c` defines one struct for the ELF header and one for a program header. Casting a pointer to the buffer to `struct elf_header *` lets the code read the fields by name. This is a common way to parse a file format.

```c
#include "defines.h"
#include "elf.h"
#include "lib.h"

/* ELF header (32-bit ELF; long is 4 bytes and short is 2 bytes on Arm) */
struct elf_header {
  struct {
    unsigned char magic[4];     /* Magic number: 0x7f 'E' 'L' 'F' */
    unsigned char class;        /* 32-bit / 64-bit */
    unsigned char format;       /* Endianness */
    unsigned char version;      /* ELF format version */
    unsigned char abi;          /* OS type */
    unsigned char abi_version;  /* OS version */
    unsigned char reserve[7];   /* Reserved (unused) */
  } id;
  short type;                   /* File type */
  short arch;                   /* CPU type */
  long version;                 /* ELF format version */
  long entry_point;             /* Start address */
  long program_header_offset;   /* Position of the program header table */
  long section_header_offset;   /* Position of the section header table */
  long flags;                   /* Flags */
  short header_size;            /* Size of the ELF header */
  short program_header_size;    /* Size of one program header */
  short program_header_num;     /* Number of program headers */
  short section_header_size;    /* Size of one section header */
  short section_header_num;     /* Number of section headers */
  short section_name_index;     /* Section that holds the section names */
};

/* Program header */
struct elf_program_header {
  long type;          /* Segment type */
  long offset;        /* Position in the file */
  long virtual_addr;  /* Virtual address (VA) */
  long physical_addr; /* Physical address (PA) */
  long file_size;     /* Size in the file */
  long memory_size;   /* Size in memory */
  long flags;         /* Flags */
  long align;         /* Alignment */
};

/* Check the ELF header */
static int elf_check(struct elf_header *header)
{
  if (memcmp(header->id.magic, "\x7f" "ELF", 4))
    return -1;

  if (header->id.class   != 1) return -1; /* ELF32 */
  if (header->id.format  != 1) return -1; /* Little endian (the book: 2 = big endian) */
  if (header->id.version != 1) return -1; /* version 1 */
  if (header->type       != 2) return -1; /* Executable file */
  if (header->version    != 1) return -1; /* version 1 */

  /* Arm (EM_ARM = 40). The book checks for H8/300 (46) or H8/300H (47) */
  if (header->arch != 40) return -1;

  return 0;
}

/* Load segment by segment */
static int elf_load_program(struct elf_header *header)
{
  int i;
  struct elf_program_header *phdr;

  for (i = 0; i < header->program_header_num; i++) {
    /* Get the program header */
    phdr = (struct elf_program_header *)
      ((char *)header + header->program_header_offset +
       header->program_header_size * i);

    if (phdr->type != 1) /* Loadable segment (PT_LOAD)? */
      continue;

    /* For now, print the segment information instead of loading it */
    putxval(phdr->offset,        6); puts(" ");
    putxval(phdr->virtual_addr,  8); puts(" ");
    putxval(phdr->physical_addr, 8); puts(" ");
    putxval(phdr->file_size,     5); puts(" ");
    putxval(phdr->memory_size,   5); puts(" ");
    putxval(phdr->flags,         2); puts(" ");
    putxval(phdr->align,         2); puts("\n");
  }

  return 0;
}

/* Parse an ELF file */
int elf_load(char *buf)
{
  struct elf_header *header = (struct elf_header *)buf;

  if (elf_check(header) < 0) /* Check the ELF header */
    return -1;

  if (elf_load_program(header) < 0) /* Load segment by segment */
    return -1;

  return 0;
}
```

Changes from the book:

| | Book (H8) | Pico 2 H |
|---|---|---|
| Endianness check (`id.format`) | `2` (big endian) | `1` (little endian) |
| Machine check (`arch`) | `46` or `47` (H8/300, H8/300H) | `40` (ARM) |
| `long` / `short` | 4 / 2 bytes | 4 / 2 bytes (same, so the structs match ELF32 as is) |

- **Same struct layout:** Every field falls on its natural alignment (the 2-byte fields start at offsets 16 and 18, the 4-byte fields at 20 and after), so gcc adds no padding and `sizeof(struct elf_header)` is 52 on both CPUs.
- **Byte order:** The struct reads values in the CPU's own byte order. That's why the endianness check matters: a big-endian ELF read on the little-endian Cortex-M33 would give wrong values.

### Adding the run command (5.3.2)

`run` passes the buffer to `elf_load()`. For now it only parses the file; the next step extends it to load and jump to the program, hence the name "run".

```diff
 #include "xmodem.h"
+#include "elf.h"
 #include "lib.h"
 ...
       dump(loadbuf, size);
+    } else if (!strcmp(buf, "run")) { /* Run an ELF file */
+      elf_load(loadbuf); /* Load (expand) it into memory */
     } else {
       puts("unknown.\n");
     }
```

Note the two meanings of "load": the `load` command *downloads* a file over XMODEM, and `elf_load()` *loads (expands)* it into memory.

### Makefile changes (5.3.3)

```make
OBJS  = vector.o startup.o main.o board.o
OBJS += lib.o serial.o xmodem.o elf.o
```

### Why is the section header table at the end? (5.3.4)

The program header table is right after the ELF header, but the section header table is at the end of the file. The book's explanation:

- **Program headers at the front:** kzload saves the whole file in a buffer and then expands it, so it can only receive files up to the buffer size (128KB on the Pico, at `0x20060000`). A loader that expands segments directly as the file arrives needs to know where each segment goes before the data comes, so the program headers must be near the start.
- **Section headers at the end:** Sections are only for the linker (and debuggers). Stripping them off saves space; if they were at the front, removing them would shift every offset after them. At the end, they can be cut without affecting the rest.

## Running the Program (Section 5.4)

A sample executable is needed. Like the book, use the step 4 boot loader, `04/bootload/kzload.elf`. It is linked to run from flash, so it can't really be expanded into RAM. That's why `elf_load_program()` only prints the segment information this time.

Build and write step 5 as before:

```sh
cd 05/bootload
make
make image
make write   
```

Hold BOOTSEL while plugging in USB before `make write`.

Connect with minicom, run `load`, and send `04/bootload/kzload.elf` (esc, S, xmodem). If the step 4 folder has no `kzload.elf`, run `make` in `04/bootload` first. Use `kzload.elf`, not the stripped `kzload`.

```
kzload (kozos boot loader) started.
kzload> load

XMODEM receive succeeded.
kzload> dump
size: 2900
7f 45 4c 46 01 01 01 00  00 00 00 00 00 00 00 00
02 00 28 00 01 00 00 00  01 01 00 10 34 00 00 00
   :
00 00 00 00 00 00 00 00  01 00 00 00 00 00 00 00
1a 1a 1a 1a 1a 1a 1a 1a  1a 1a 1a 1a 1a 1a 1a 1a
kzload>
```

- The first 4 bytes are the magic number `7f 45 4c 46`, so an ELF file arrived.
- The size is rounded up to a multiple of 128 (XMODEM blocks), and the end is padded with `1a` (EOF).
- **Little endian in the dump:** On the second line, `02 00` is Type = 2, `28 00` is Machine = 40 (ARM), and `01 01 00 10` is the entry point `0x10000101`. The lowest byte comes first. In the book's big-endian dump, the same fields read in order (`00 02`, ...).

Then run `run`:

```
kzload> run
001000 10000000 10000000 0001c 0001c 06 1000
001100 10000100 10000100 00548 00548 05 1000
002000 20080000 10000648 00004 00018 06 1000
kzload>
```

Compare it with the program headers from `readelf -l` above. Each line is Offset, VirtAddr, PhysAddr, FileSiz, MemSiz, Flg, Align, so they should match. Flg is printed as a number: `06` = RW (R = 4, W = 2) and `05` = R E (R = 4, E = 1).

The values above come from one build; yours will match your own `readelf -l` output.

If `run` prints nothing, `elf_check()` rejected the file. For example, sending the book's H8 `kzload.elf` would fail the endianness and machine checks.

## Logic Circuits (Section 5.5)

The second half of the step is background for understanding how a CPU works. It doesn't depend on the board, so this is only a short summary.

### Logic operations (5.5.1)

Operations on two values, 0 and 1:

| A | B | NOT A | A AND B | A OR B | A XOR B |
|---|---|---|---|---|---|
| 0 | 0 | 1 | 0 | 0 | 0 |
| 0 | 1 | 1 | 0 | 1 | 1 |
| 1 | 0 | 0 | 0 | 1 | 1 |
| 1 | 1 | 0 | 1 | 1 | 0 |

A table like this is a **truth table**. AND is the **logical product**, OR the **logical sum**, and XOR the **exclusive OR**.

The same operations exist in C as bit operators (`~`, `&`, `|`, `^`), and kzload already uses them on registers, e.g. `uart->fr & UART_FR_RXFE`. The RP2350's atomic register aliases (step 1) are XOR (+0x1000), SET = OR (+0x2000), and CLR = AND NOT (+0x3000).

### 2-bit addition (5.5.2)

Name the bits of A and B as A2 A1 and B2 B1 (high, low), and the 3-bit result C3 C2 C1. Then:

```
C1 = A1 XOR B1
C2 = (A1 AND B1) XOR (A2 XOR B2)
C3 = ((A1 AND B1) AND (A2 XOR B2)) OR (A2 AND B2)
```

Addition can be built from logic operations alone. This is the basic principle of an electronic computer.

### Logic gates and the adder (5.5.3–5.5.4)

A circuit (made of transistors and so on) that performs one basic logic operation is a **logic gate**: NOT, AND, OR, and XOR gates. Wiring gates as in the formulas above gives an **adder**. A circuit whose output depends only on its current inputs is a **combinational logic circuit**.

### Comparator and multiplexer (5.5.5–5.5.6)

- **Comparator:** outputs 1 only when two values match (for 2 bits: `NOT (A1 XOR B1) AND NOT (A2 XOR B2)`). Step 2's address decoding for chip selects uses comparators.
- **Multiplexer (data selector):** picks one of several inputs according to a select value (S0, S1 pick one of I0–I3).

### Sequential circuits and memory (5.5.7)

A circuit that feeds its output back into its input, so the output depends on both the current input and the past state, is a **sequential circuit**. The typical example is the **flip-flop** (F/F):

| S | R | Output Q |
|---|---|---|
| 0 | 0 | Keeps its value |
| 0 | 1 | 0 |
| 1 | 0 | 1 |
| 1 | 1 | Undefined (not allowed) |

A flip-flop can change its state and keep it, so it stores 1 bit. Adding a chip select (CS) to control writing gives a 1-bit memory. With comparators to select a memory by address and a multiplexer to pick its output, several 1-bit memories become a memory with addresses (the book builds a 4-bit memory with addresses 0–3).

Memory built from flip-flops is **SRAM**: fast but expensive, so it's used where speed matters, such as caches. **DRAM** stores bits in capacitors and is used where capacity matters, such as main memory. The RP2350's 520KB of on-chip RAM is SRAM, and its XIP cache (step 3) is SRAM too.

## Summary

kzload can now parse an ELF file and read its program headers. The next step completes the boot loader: it actually loads a program into memory and runs it.

# Step 6: Hello World, Again

## Loading a Program (Section 6.1)

The step 1 "Hello World" was written to flash and ran from flash. An OS could be developed that way, but every change would mean rewriting flash. From this step on, the work is split in two:

- **Boot loader (kzload):** stays in flash and starts the other program
- **The program it starts:** a new "Hello World" that runs in **RAM**, later extended into the OS

### The entry point (6.1.1)

After expanding the segments into RAM, the boot loader has to know where to start executing. This start address is called the **start address** or **entry point**. Many object file formats record it; formats that don't usually start at the beginning of the text area. ELF keeps it in the ELF header (*Entry point address*), so the loader should jump there.

Starting from the entry point just means jumping to its address. This is often called "handing over control" or "passing the CPU".

### Returning the entry point (6.1.2)

In step 5, `elf_load()` only checked the header and printed the program headers. It now needs two changes:

- `elf_load_program()` copies each segment into memory instead of printing it.
- `elf_load()` returns the entry point from the ELF header.

## Creating "Hello World" (Section 6.2)

The boot loader gets entry point support, and a new program is needed for it to start. Most of it reuses existing code; the linker script changes so that the program runs in RAM. Because the boot loader puts it in RAM from the start, the "VA ≠ PA" handling from step 3 isn't needed.

| | Boot loader (`06/bootload`) | "Hello World" (`06/os`) |
|---|---|---|
| Added | None | [`main.c`](06/os/main.c): `main()` that prints "Hello World"<br>[`ld.scr`](06/os/ld.scr): linker script for RAM<br>[`Makefile`](06/os/Makefile)<br>Copied unchanged from the boot loader: [`defines.h`](06/os/defines.h), [`lib.h`](06/os/lib.h), [`lib.c`](06/os/lib.c), [`serial.h`](06/os/serial.h), [`serial.c`](06/os/serial.c), [`rp2350.h`](06/os/rp2350.h), [`startup.s`](06/os/startup.s) |
| Changed | [`elf.h`](06/bootload/elf.h), [`elf.c`](06/bootload/elf.c): copy to memory, return the entry point<br>[`main.c`](06/bootload/main.c): start from the entry point | None |

The other files in [`06/bootload`](06/bootload) are the same as step 5. Compared to the book, the OS side also needs `rp2350.h`, because `serial.c` takes the UART base addresses from it.

### Expanding segments into RAM (6.2.1)

`elf_load_program()` now copies each segment instead of printing it:

```c
/* Load segment by segment */
static int elf_load_program(struct elf_header *header)
{
  int i;
  struct elf_program_header *phdr;

  for (i = 0; i < header->program_header_num; i++) {
    /* Get the program header */
    phdr = (struct elf_program_header *)
      ((char *)header + header->program_header_offset +
       header->program_header_size * i);

    if (phdr->type != 1) /* Loadable segment (PT_LOAD)? */
      continue;

    /* Copy the segment to its PA, then clear the rest (BSS) */
    memcpy((char *)phdr->physical_addr, (char *)header + phdr->offset,
           phdr->file_size);
    memset((char *)phdr->physical_addr + phdr->file_size, 0,
           phdr->memory_size - phdr->file_size);
  }

  return 0;
}
```

- **Copy to the PA:** The destination is `physical_addr` (PA), not `virtual_addr` (VA). For this "Hello World", VA = PA, so either would work, but the VA is a logical address; the place to load to is the PA.
- **Clear the BSS:** When `file_size` is smaller than `memory_size`, the rest is cleared to zero with `memset()`. This prepares the BSS area: `.data` and `.bss` have the same attributes and may share one segment, and `.bss` has no bytes in the file.

### Can segments be expanded directly? (6.2.2)

kzload works in two stages: `load` downloads the whole file into the buffer, and `run` copies it to its real place. Half of RAM has to be set aside for the buffer. On the H8, with 16KB of RAM, a download can only be about 8KB.

Expanding segments directly while the file arrives would remove the buffer. ELF allows this (its program headers are near the start of the file), but it's more complex, so the book doesn't do it. Formats like Motorola S-record, which carry the destination address on every line, suit this approach well.

On the Pico 2 H, the buffer is 128KB out of 520KB of SRAM, so it's much less of a limit.

### Getting the entry point (6.2.3)

`elf_load()` now returns the entry point. Its return type changes from `int` to `char *`, so errors return `NULL` instead of `-1`:

```c
/* Load an ELF file and return its entry point (NULL on error) */
char *elf_load(char *buf)
{
  struct elf_header *header = (struct elf_header *)buf;

  if (elf_check(header) < 0) /* Check the ELF header */
    return NULL;

  if (elf_load_program(header) < 0) /* Load segment by segment */
    return NULL;

  return (char *)header->entry_point;
}
```

`elf.h` changes to match:

```c
#ifndef _ELF_H_INCLUDED_
#define _ELF_H_INCLUDED_

char *elf_load(char *buf);

#endif
```

### Starting from the entry point (6.2.4)

The `run` command now takes the return value of `elf_load()` as the entry point, puts it in a function pointer, and calls it. The call jumps to the entry point, and the loaded program takes over. It probably never returns.

```c
int main(void)
{
  static char buf[16];
  static long size = -1;
  static unsigned char *loadbuf = NULL;
  char *entry_point;
  void (*f)(void);
  extern int buffer_start; /* Buffer defined in the linker script */
   :
    } else if (!strcmp(buf, "run")) { /* Run an ELF file */
      entry_point = elf_load(loadbuf); /* Load (expand) it into memory */
      if (!entry_point) {
        puts("run error!\n");
      } else {
        puts("starting from entry point: ");
        putxval((unsigned long)entry_point, 0);
        puts("\n");
        /* Added for Pico 2 H: make sure the copied code is visible to instruction fetch */
        __asm__ volatile ("dsb\n\tisb" ::: "memory");
        f = (void (*)(void))entry_point;
        f(); /* Hand control to the loaded program */
        /* Never returns here */
      }
    } else {
      puts("unknown.\n");
    }
   :
```

| | Book (H8) | Pico 2 H |
|---|---|---|
| Entry point printed | `ffc020` | `20000101` (bit 0 is the Thumb bit) |
| Call through `f()` | `jsr` | `blx`: bit 0 = 1 keeps the CPU in Thumb state |
| Before the call | — | `dsb` / `isb` (see below) |

- **The Thumb bit is required:** The linker sets bit 0 of the entry point, because `start` is a Thumb function (`.thumb_func`). Calling an address with bit 0 = 0 would try to switch to Arm state, which the Cortex-M33 doesn't have, and cause a fault.
- **`dsb` / `isb` (Pico addition):** The code was just written to SRAM as data. The Arm architecture asks for a data synchronization barrier (`dsb`, wait until the writes finish) and an instruction synchronization barrier (`isb`, refetch instructions) before running newly written code. The RP2350's SRAM has no cache, so it would probably work without them, but they make the handover correct by the rules.

### The Hello World program (6.2.5)

The libraries and serial driver written for the boot loader can be reused:

| File | Reused as is? |
|---|---|
| `defines.h`, `lib.h`, `lib.c`, `serial.h`, `serial.c`, `startup.s` | Yes |
| `rp2350.h` | Yes (Pico addition) |
| `main.c`, `ld.scr`, `Makefile` | No: new versions for "Hello World" |

`board.c`, `vector.c`, `xmodem.c`, and `elf.c` aren't needed. The clocks, resets, GPIO, and UART are already set up by kzload, and the program is started by a function call, not by a reset, so it needs no vector table or IMAGE_DEF block.

### Folder layout (6.2.6)

From now on, the program the boot loader starts lives in an `os` folder next to `bootload`:

```
12Step-OS-Pico-2H/
├── 01/bootload/   ... step 1
├── 02/bootload/
│      :
├── 06/
│   ├── bootload/  ... step 6 boot loader
│   └── os/        ... step 6 "Hello World" (grows into the OS)
└── 07/
    ├── bootload/
    └── os/
```

The folder is named `os` because this "Hello World" will be extended into the embedded OS. The book also keeps `h8write` in a `tools` folder; on the Pico 2 H, picotool (installed with Homebrew) takes its place, so there's no `tools` folder.

### The new main.c (6.2.7)

```c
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
```

This `main.c` is much simpler than the boot loader's. The boot loader's `init()` did three things, and none of them are needed here:

| `init()` in the boot loader | Why "Hello World" doesn't need it |
|---|---|
| Copy the data area | It runs in RAM from the start (VA = PA) |
| Clear the BSS area | The boot loader's `memset()` in `elf_load_program()` already did it |
| `board_init()` + `serial_init()` | The boot loader already set up the clocks, pins, and UART |

`main()` prints "Hello World!", then reads commands like the step 4 boot loader. Only `echo` (print the rest of the line) and `exit` are implemented.

### The linker script (6.2.8)

The linker script is based on the boot loader's, changed to place everything in RAM:

```ld
OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(start)

MEMORY
{
	ramall(rwx)	: o = 0x20000000, l = 0x082000 /* 520KB (SRAM) */
	ram(rwx)	: o = 0x20000100, l = 0x05ff00 /* up to the kzload buffer */
	stack(rw)	: o = 0x20082000, l = 0x000000 /* end of SRAM */
}

SECTIONS
{
	.text : {
		text_start = . ;
		*(.text)
		*(.text.*)
		etext = . ;
	} > ram

	.rodata : {
		rodata_start = . ;
		*(.strings)
		*(.rodata)
		*(.rodata.*)
		erodata = . ;
	} > ram

	.data : {
		data_start = . ;
		*(.data)
		*(.data.*)
		edata = . ;
	} > ram

	.bss : {
		bss_start = . ;
		*(.bss)
		*(.bss.*)
		*(COMMON)
		ebss = . ;
	} > ram

	. = ALIGN(4);
	end = . ;

	.stack : {
		_stack = . ;
	} > stack
}
```

| | Book (H8) | Pico 2 H |
|---|---|---|
| `OUTPUT_FORMAT` | Enabled: `"elf32-h8300"` (was commented out for the boot loader) | `"elf32-littlearm"` (already enabled) |
| ROM regions | Removed | Removed |
| `ram` | `0xffc020`– | `0x20000100`–`0x2005ffff` |
| `stack` | `0xffff00` | `0x20082000` (end of SRAM) |
| `.vectors`, `.buffer` | Removed | Removed |
| `.text`, `.rodata`, `.data`, `.bss` | `> ram` (no `AT> rom`) | `> ram` (no `AT> rom`) |

- **256 bytes left at the start:** Like the book, `ram` starts 256 bytes (`0x100`) after the start of SRAM. The ELF header and program header table are loaded into memory as part of the first segment, so space is left for them in front of `.text`.
- **Up to the kzload buffer:** `ram` ends at `0x2005ffff`. The program must not overlap the download buffer (`0x20060000`–) while `elf_load()` copies from it, or kzload's own data and stack, which are in use during the copy.
- **Reusing kzload's stack:** The stack starts at `0x20082000`, the same place as kzload's. kzload never gets control back, so its stack can be reused.
- **No `AT> rom`:** VA ≠ PA isn't needed: the boot loader puts the program in RAM at its PA, so VA = PA.

SRAM while "Hello World" runs:

| Address | Use |
|---|---|
| `0x20000000`–`0x200000ff` | ELF header and program headers (loaded with the first segment) |
| `0x20000100`–`0x2005ffff` | "Hello World": `.text`, `.rodata`, `.data`, `.bss` |
| `0x20060000`–`0x2007ffff` | kzload's download buffer (still holds the ELF file) |
| `0x20080000`–`0x20081fff` | kzload's data and stack, then the "Hello World" stack (grows down from `0x20082000`) |

### The entry point setting (6.2.9)

Where does the program's entry point come from? `ENTRY(start)` near the top of the linker script makes the linker write the address of `start` (in `startup.s`) into the ELF header. kzload's `f()` call then starts there.

The boot loader's linker script has the same line, but it doesn't matter there: on the H8, the boot loader starts from the reset vector. On the Pico 2 H, too, the boot ROM starts kzload from the vector table, not from the ELF entry point (picotool converts the ELF to UF2, and the entry point isn't used).

### Makefile (6.2.10)

The OS `Makefile` is based on the boot loader's:

| | Boot loader | "Hello World" |
|---|---|---|
| `OBJS` | `vector.o startup.o main.o board.o lib.o serial.o xmodem.o elf.o` | `startup.o main.o lib.o serial.o` |
| `TARGET` | `kzload` | `kozos` |
| `CFLAGS` | `-DKZLOAD` | `-DKOZOS` |
| `make image` / `make write` | UF2 conversion / picotool | Removed (sent over XMODEM instead) |

The book removes the S-record conversion and h8write; this port removes the UF2 conversion and picotool for the same reason. `-DKOZOS` isn't used yet; it's there so shared code can later tell whether it's built into the boot loader or the OS.

### Building Hello World (6.2.11)

```sh
cd 06/os
make
```

This builds `kozos` (stripped, the one to send) and `kozos.elf`. No `make image`: the file is sent to kzload as an ELF file. Check it with `readelf` (values may differ slightly with your compiler):

```sh
arm-none-eabi-readelf -a kozos.elf
```

```
  Entry point address:               0x20000101
   :
Section Headers:
  [Nr] Name              Type            Addr     Off    Size   ES Flg Lk Inf Al
  [ 0]                   NULL            00000000 000000 000000 00      0   0  0
  [ 1] .text             PROGBITS        20000100 000100 000280 00  AX  0   0  4
  [ 2] .rodata           PROGBITS        20000380 000380 00003e 00   A  0   0  4
  [ 3] .bss              NOBITS          200003be 0003be 000020 00  WA  0   0  1
   :
Program Headers:
  Type           Offset   VirtAddr   PhysAddr   FileSiz MemSiz  Flg Align
  LOAD           0x000000 0x20000000 0x20000000 0x003be 0x003de RWE 0x1000

 Section to Segment mapping:
  Segment Sections...
   00     .text .rodata .bss
```

- **Entry point:** `0x20000101`, in RAM (`start` at `0x20000100` + the Thumb bit).
- **Sections:** all at `0x200001xx`–`0x200003xx`, in RAM.
- **Segments:** VA = PA, in RAM.

| | Book (H8) | Pico 2 H |
|---|---|---|
| Segments | 2 (code, then `.data` + `.bss`) | 1 (`.text`, `.rodata`, `.bss`) |
| First segment | Offset 0, includes the ELF header | Offset 0, includes the ELF header (VA `0x20000000`) |
| `.data` | Yes | None: this `main.c` has no initialized static variables |
| Flg | `R E`, then `RW` | `RWE` (everything in one segment) |

With no `.data`, `.bss` fits in the same page, so the linker puts everything in one segment. `FileSiz` (`0x3be`) and `MemSiz` (`0x3de`) still differ by the 32-byte `buf` in `.bss`.

## Running the Program (Section 6.3)

Build and write the step 6 boot loader as usual:

```sh
cd 06/bootload
make
make image
make write
```

Hold BOOTSEL while plugging in USB before `make write`.

Connect with minicom, run `load`, and send `06/os/kozos` (esc, S, xmodem). Then run `run`:

```
kzload (kozos boot loader) started.
kzload> load

XMODEM receive succeeded.
kzload> run
starting from entry point: 20000101
Hello World!
> echo aaa
 aaa
>
```

`Hello World!` comes from the program in RAM, and `echo` works, so the boot loader loaded the program and handed over control. The space before `aaa` is there because `echo` prints everything after the four letters `echo`, including the space.

- **Send `kozos` from `06/os`,** not `kzload.elf`. kzload's segments are in flash, and `run` would try to copy them there.
- **`exit`** returns from `main()` into the infinite loop in `startup.s`. To start over, reset the board (connect RUN to GND, or unplug and replug USB) and load again: RAM loses the program when the power is off.

## How a CPU Works (Section 6.4)

This builds on the logic circuits from step 5. The parts there (registers built from flip-flops, adders, comparators, multiplexers) are enough to build a CPU.

Take the book's sample instruction from step 4: opcode `0x03` means "add the registers named by operands 2 and 3, store the result in the register named by operand 1". So `03 03 01 02` means `r3 = r1 + r2`.

| What has to happen | Circuit used |
|---|---|
| Pick the two input registers (operands 2 and 3) | Multiplexers in front of the adder's two inputs |
| Add them | Adder |
| Write the result to the right register (operand 1) | Comparators on operand 1 drive each register's chip select |
| Do this only for opcode `0x03` | Another comparator on the opcode, ANDed with the write enable |

The circuit that decodes instructions and selects which circuits work is the CPU's **core**. The core decides the instruction set; the other way around, a core is designed to follow its instruction set. An embedded CPU chip combines a core with peripheral I/O controllers called **peripherals**.

This is exactly what the RP2350 is: Arm Cortex-M33 cores (and Hazard3 RISC-V cores) plus peripherals such as the UART, GPIO, and timers. Other chips with a Cortex-M33 core run the same Thumb instructions; what differs is the peripherals. That's why porting this OS from the H8 mostly changed the parts that touch peripherals (`board.c`, `serial.c`) and the CPU-specific bits (`startup.s`, `vector.c`).

## Summary

The basic boot loader is done: it downloads a program over serial and runs it. That completes Part 1 of the book. Part 2 extends this "Hello World" into an embedded OS, with interrupts, threads, and memory management.

# Step 7: Interrupts

## Interrupt Handling (Section 7.1)

Until now, `serial_recv_byte()` waited for a character in a busy loop (**polling**). With an interrupt, the CPU does other work (or sleeps), and when a character arrives, the serial controller signals the CPU. The CPU stops what it is doing, runs an **interrupt handler**, and then returns to the interrupted code.

The key points, which apply to every CPU:

- The handler's address is registered in the **interrupt vector table**.
- On an interrupt, the CPU saves the PC and status register automatically, then jumps to the handler.
- The handler saves the other registers it may change (**entry**), does its work, restores them, and returns (**exit**).
- The handler must **clear the interrupt cause** (for example, read the received byte). Otherwise the interrupt fires again right after returning, forever.

## H8/3069F vs Cortex-M33 (Section 7.2)

This is where the two CPUs differ most:

| | Book (H8/3069F) | Pico 2 H (Cortex-M33) |
|---|---|---|
| Vector table | 64 entries at `0x000000` (fixed) | 16 system entries + 52 IRQs, at the address in **VTOR** |
| Serial receive | SCI1 RXI1 (vector 57) | UART0 IRQ 33 (vector 16 + 33 = 49) |
| System call | `trapa` instruction (vectors 8–11) | `svc` instruction (SVCall, vector 11) |
| Errors | — | HardFault and other fault vectors (3–7) |
| Interrupt controller | Built-in, not used by the book | **NVIC**: each IRQ must be enabled here too |
| Saved automatically | PC and CCR (4 bytes) | r0–r3, r12, lr, pc, xPSR (32 bytes) |
| Disable / enable | `orc.b #0xc0,ccr` / `andc.b #0x3f,ccr` | `cpsid i` / `cpsie i` (PRIMASK) |
| Return from interrupt | `rte` | `bx lr` (lr holds a special **EXC_RETURN** value) |
| Sleep | `sleep` | `wfi` (wait for interrupt) |

- **Two switches for a peripheral interrupt:** The UART's own mask register (UARTIMSC) and the NVIC both have to let the IRQ through. On the H8, the SCI's SCR bits are enough.
- **Cortex-M saves more:** The CPU pushes the registers that a C function may change (AAPCS caller-saved registers), so a handler could even be a plain C function. Like the book, this port still saves the remaining registers (r4–r11) in assembly, so every register is on the stack. Later steps need this to switch threads.

## Implementing Interrupt Handlers in the Boot Loader (Section 7.3)

### Software interrupt vectors (7.3.1)

The CPU vector table is in flash, written together with kzload, so the OS can't change it. The book uses two stages:

1. The CPU vector table points to handlers in kzload.
2. The OS writes the address of its own handler into RAM: the **software interrupt vectors**.
3. kzload's handler looks up the software vector and calls the OS handler.

Only three types are defined:

| Type | Value | CPU vectors (Pico 2 H) |
|---|---|---|
| `SOFTVEC_TYPE_SOFTERR` (software error) | 0 | HardFault, MemManage, BusFault, UsageFault, SecureFault |
| `SOFTVEC_TYPE_SYSCALL` (system call) | 1 | SVCall |
| `SOFTVEC_TYPE_SERINTR` (serial interrupt) | 2 | UART0 (IRQ 33), UART1 (IRQ 34) |

The error and system call types aren't used until the next step.

| | Files |
|---|---|
| Boot loader: added | [`intr.h`](07/bootload/intr.h), [`intr.S`](07/bootload/intr.S): interrupt entry and exit<br>[`interrupt.h`](07/bootload/interrupt.h), [`interrupt.c`](07/bootload/interrupt.c): software interrupt vectors |
| Boot loader: changed | [`ld.scr`](07/bootload/ld.scr), [`vector.c`](07/bootload/vector.c), [`main.c`](07/bootload/main.c), [`Makefile`](07/bootload/Makefile)<br>Pico additions: [`board.c`](07/bootload/board.c) (VTOR), [`rp2350.h`](07/bootload/rp2350.h) (VTOR, NVIC, IRQ numbers) |
| OS: added | `intr.h`, `interrupt.h`, `interrupt.c`, `rp2350.h`: same as the boot loader |
| OS: changed | [`ld.scr`](07/os/ld.scr), [`serial.h`](07/os/serial.h), [`serial.c`](07/os/serial.c), [`main.c`](07/os/main.c), [`Makefile`](07/os/Makefile) |

### Linker script (7.3.2)

The software vectors go at the start of SRAM, like the book (16 entries × 4 bytes):

```ld
	vectors(r)	: o = 0x10000000, l = 0x000200 /* top of flash */
	rom(rx)		: o = 0x10000200, l = 0x3ffe00

	ramall(rwx)	: o = 0x20000000, l = 0x082000 /* 520KB (SRAM) */
	softvec(rw)	: o = 0x20000000, l = 0x000040 /* top of SRAM */
	   :
	.softvec : {
		softvec = . ;
	} > softvec
```

- **`vectors` grows to 512 bytes:** The full table is 68 entries (272 bytes) plus the IMAGE_DEF block, so `rom` now starts at `0x10000200`. VTOR also needs the table aligned to a power of two at least as large as the table, and `0x10000000` is.

### Interrupt entry and exit (7.3.3)

[`intr.h`](07/bootload/intr.h) defines the three types as plain `#define`s, because `intr.S` includes it too. The `.S` extension (capital S) tells gcc to run the C preprocessor first, so `#include` and `#define` work in assembly; `.s` files are assembled as is.

```asm
	.macro	INTR_ENTRY_EXIT type
	push	{r4-r12, lr}	/* Save the registers the CPU didn't save */
	mov	r1, sp		/* 2nd argument: stack pointer */
	movs	r0, #\type	/* 1st argument: software interrupt vector type */
	bl	interrupt	/* Call interrupt() in interrupt.c */
	pop	{r4-r12, lr}	/* Restore the registers */
	bx	lr		/* Return from the exception (lr = EXC_RETURN) */
	.endm

intr_serintr:			/* Serial interrupt */
	INTR_ENTRY_EXIT SOFTVEC_TYPE_SERINTR
```

| | Book (H8) | Pico 2 H |
|---|---|---|
| Registers saved here | er0–er6 (one `mov.l` each) | r4–r11 in one `push` (r0–r3, r12 already saved by the CPU) |
| `lr` | — | Saved, because `bl interrupt` overwrites it and it holds EXC_RETURN |
| Arguments | `r0` = type, `er1` = SP | `r0` = type, `r1` = SP (AAPCS) |
| Return | `rte` | `bx lr` |

- **Why r12 is pushed again:** It's already in the CPU's frame, but pushing 10 registers (40 bytes) keeps the stack 8-byte aligned, as the Arm ABI requires when calling a C function.
- **The three handlers** are the same except for the type, so a macro generates them; the book writes each one out.

### Calling the handler (7.3.4)

[`interrupt.h`](07/bootload/interrupt.h):

```c
extern char softvec[];
#define SOFTVEC_ADDR (softvec)

typedef short softvec_type_t;
typedef void (*softvec_handler_t)(softvec_type_t type, unsigned long sp);

#define SOFTVECS ((softvec_handler_t *)SOFTVEC_ADDR)

#define INTR_ENABLE  __asm__ volatile ("cpsie i" ::: "memory")
#define INTR_DISABLE __asm__ volatile ("cpsid i" ::: "memory")
```

[`interrupt.c`](07/bootload/interrupt.c) is the same as the book: `softvec_init()` clears all entries, `softvec_setintr()` sets one, and `interrupt()` (called from `intr.S`) calls the handler for the type, if one is set.

- **`softvec[]` instead of `softvec`:** Declaring the linker symbol as an array of unknown size stops newer gcc from warning that `SOFTVECS[1]` is "outside the bounds" of a one-byte `char`.
- **Disabling interrupts is one instruction:** `cpsid i` sets PRIMASK atomically, like `orc.b` on the H8. The `"memory"` clobber keeps the compiler from moving memory accesses across it.

### Setting the handlers (7.3.5)

[`vector.c`](07/bootload/vector.c) now fills in the whole table:

```c
  intr_softerr,            /*  3: HardFault */
  intr_softerr,            /*  4: MemManage */
     :
  intr_syscall,            /* 11: SVCall (svc instruction) */
     :
  intr_serintr,            /* IRQ 33: UART0 */
  intr_serintr,            /* IRQ 34: UART1 */
```

[`board.c`](07/bootload/board.c) points **VTOR** (Vector Table Offset Register) at this table. On the H8, the table position is fixed; on Cortex-M, VTOR says where it is:

```c
  REG32(SCB_VTOR) = (uint32)vectors;
```

[`main.c`](07/bootload/main.c) calls `softvec_init()` in `init()`, and disables interrupts first thing in `main()` with `INTR_DISABLE`. The [`Makefile`](07/bootload/Makefile) adds `intr.o` and `interrupt.o`, and a `.S.o` rule.

### OS changes (7.3.6–7.3.7)

The OS uses the same `intr.h`, `interrupt.h`, and `interrupt.c`, and its [`ld.scr`](07/os/ld.scr) defines the same `softvec` region:

```ld
	softvec(rw)	: o = 0x20000000, l = 0x000040 /* top of SRAM */
	ram(rwx)	: o = 0x20001100, l = 0x05ef00 /* up to the kzload buffer */
```

- **`ram` moves to `0x20001100` (Pico only):** In step 6, the first segment (with the ELF header) was loaded at `0x20000000`, which would now overwrite the software vectors. Starting `.text` in the next 4KB page moves the whole segment to `0x20001000`. In the book, the H8's segment already starts after `softvec`.

### Serial receive interrupt (7.3.8)

[`serial.c`](07/os/serial.c) adds six functions (`serial_intr_is_send_enable()`, `serial_intr_send_enable()`, `serial_intr_send_disable()`, and the same three for receive):

| | Book (H8 SCI) | Pico 2 H (RP2350 UART) |
|---|---|---|
| Receive interrupt on | SCR.RIE = 1 | UARTIMSC.RXIM + RTIM = 1, and the IRQ enabled in the NVIC |
| Send interrupt on | SCR.TIE = 1 | UARTIMSC.TXIM = 1, and the IRQ enabled in the NVIC |

```c
void serial_intr_recv_enable(int index)
{
  volatile struct rp2350_uart *uart = regs[index].uart;
  /* RXIM fires at the FIFO level; RTIM fires for fewer characters after a short pause */
  uart->imsc |= UART_IMSC_RXIM | UART_IMSC_RTIM;
  nvic_enable(regs[index].irq);
}
```

- **RTIM (receive timeout):** With the FIFO on, RXIM only fires when the FIFO reaches its trigger level (half full by default). RTIM fires when characters are waiting and nothing more has arrived for 32 bit periods, so a single typed character also raises an interrupt.
- **Clearing the cause:** Reading the byte from UARTDR clears the receive interrupt, so `getc()` in the handler does it. If more characters are waiting, the interrupt fires again and the handler reads the next one.

### Interrupt-driven main.c (7.3.9)

[`main.c`](07/os/main.c) no longer calls `gets()` in a loop. The handler `intr()` reads one character per interrupt, buffers it, and runs the command when Enter arrives:

```c
int main(void)
{
  INTR_DISABLE; /* Disable interrupts */

  puts("kozos boot succeed!\n");

  softvec_setintr(SOFTVEC_TYPE_SERINTR, intr);
  serial_intr_recv_enable(SERIAL_DEFAULT_DEVICE);

  puts("> ");

  INTR_ENABLE; /* Enable interrupts */
  while (1) {
    __asm__ volatile ("wfi"); /* Sleep until an interrupt */
  }

  return 0;
}
```

- **Set up with interrupts off, then enable:** If an interrupt came before the handler was registered, it would go nowhere. kzload already starts the OS with interrupts off, so the first `INTR_DISABLE` is just a safeguard, as in the book.
- **`wfi`:** The CPU stops and waits; an interrupt wakes it, the handler runs, and the loop calls `wfi` again. This is **interrupt-driven** (or event-driven) operation, and it uses less power than a busy loop.
- **`exit`** isn't implemented in this version, the same as the book.

The OS [`Makefile`](07/os/Makefile) adds `interrupt.o` and a `.S.o` rule.

## Running the Program (Section 7.4)

Build both, write kzload, and load the OS as in step 6:

```sh
cd 07/bootload
make
make image
make write
```

Hold BOOTSEL while plugging in USB before `make write`. Then build the OS:

```sh
cd ../os
make
```

In minicom, run `load`, send `07/os/kozos`, then `run`:

```
kzload> run
starting from entry point: 20001101
kozos boot succeed!
> echo test
 test
>
```

The entry point is now `0x20001101` because `ram` moved (see 7.3.6).

On hardware, the first command after `run` may print `unknown.`: a stray byte left in the receive FIFO is added to the front of the line. Type it again and `echo` works (see [Known issues](#known-issues)).

## Summary

Interrupts now work: kzload's vector table sends exceptions and the UART IRQ to `intr.S`, which calls the handler the OS registered in the software interrupt vectors. The boot loader is now almost finished; the next step starts the OS itself, beginning with threads.

# Step 8: Implementing Threads

## Overview (Section 8.1)

A single main loop that polls for work gets messy as soon as one task takes a long time. While it runs, everything else stops, unless each task saves its own state and returns to the loop every so often. An OS solves this in one place:

- Each service becomes a **task**, written as if it had the CPU to itself, and runs as a **thread**.
- The OS stops a thread, saves its **context** (the registers and stack pointer), picks the next thread (**scheduling**) and restores that thread's context (**dispatch**).
- Threads are switched from interrupts, because an interrupt already stops the running code and saves its registers. The OS is the code that runs after the interrupt handler.
- A thread asks the OS for a service with a **system call**. The call raises a software interrupt, so the OS always runs "on the other side" of an interrupt.

Each thread needs its own stack. Its context is just the stack pointer, because the interrupt entry has already pushed every register onto that stack.

## Book vs Pico 2 H

| | Book (H8/3069F) | Pico 2 H (Cortex-M33) |
|---|---|---|
| System call instruction | `trapa #0` (vector 8) | `svc #0` (SVCall, vector 11) |
| Frame saved by the CPU | PC, CCR | r0–r3, r12, lr, pc, xPSR |
| Frame saved by `intr.S` | er0–er6 | r4–r12, lr (EXC_RETURN) |
| Dispatch | restore er0–er6, then `rte` | restore r4–r12 and lr, then `bx lr` |
| First dispatch (from `kz_start()`) | the same `rte` | done by hand, because `main()` is not inside an exception |
| Interrupts while threads run | enabled by the CCR value on the stack | enabled with `cpsie i` at the first dispatch (`svc` with interrupts disabled would cause a HardFault) |
| Argument of `thread_init()` | ER0 | r0 |

## Changes

| | Files |
|---|---|
| Boot loader (final version) | [`ld.scr`](08/bootload/ld.scr), [`startup.s`](08/bootload/startup.s), [`vector.c`](08/bootload/vector.c), [`intr.S`](08/bootload/intr.S) |
| OS: new | [`kozos.h`](08/os/kozos.h), [`kozos.c`](08/os/kozos.c): threads<br>[`syscall.h`](08/os/syscall.h), [`syscall.c`](08/os/syscall.c): system call API<br>[`test08_1.c`](08/os/test08_1.c): test program |
| OS: modified | [`ld.scr`](08/os/ld.scr), [`startup.s`](08/os/startup.s), [`defines.h`](08/os/defines.h), [`main.c`](08/os/main.c), [`Makefile`](08/os/Makefile) |

### Stacks (8.2.1, 8.2.3)

There are three kinds of stack: the **boot stack** (start-up), the **interrupt stack** (interrupt handling) and one **user stack** per thread.

```ld
	userstack(rw)	: o = 0x2007c000, l = 0x000000 /* thread stacks (up to 0x20080000) */
	bootstack(rw)	: o = 0x20082000, l = 0x000000 /* end of SRAM */
	intrstack(rw)	: o = 0x20082000, l = 0x000000 /* end of SRAM */
```

- The boot loader defines `bootstack` and `intrstack`, and the OS also defines `userstack`. Thread stacks are taken upward from `userstack`, so there is room for 16KB, up to kzload's data at `0x20080000`.
- In `ld.scr` the symbol is `userstack` with no underscore. The H8 compiler adds `_` to C names; ARM gcc does not.

[`intr.S`](08/bootload/intr.S) now saves the registers on the thread's stack and then switches to the interrupt stack:

```asm
	push	{r4-r12, lr}	/* Save the registers the CPU didn't save */
	mov	r1, sp		/* 2nd argument: interrupted stack pointer */
	ldr	r0, =_intrstack
	mov	sp, r0		/* Use the interrupt stack */
	push	{r0, r1}	/* Save the old stack pointer (r0: padding) */
	movs	r0, #\type
	bl	interrupt
	pop	{r0, r1}
	mov	sp, r1		/* Restore the old stack pointer */
	pop	{r4-r12, lr}
	bx	lr
```

- **Why the step 7 OS no longer works**, as in the book: its stack also ends at `0x20082000`, so the interrupt stack overwrites it.
- **Cortex-M has its own way**: two stack pointers, MSP for handlers and PSP for threads, and the CPU switches between them by itself. This port keeps the book's design (MSP only, switched by software) so that the code matches the book.

### Dispatch (8.2.4)

`dispatch(&context)` in [`startup.s`](08/os/startup.s) loads the thread's stack pointer and undoes what `intr.S` did:

```asm
dispatch:
	ldr	r0, [r0]	/* r0 = the thread's stack pointer */
	mrs	r1, ipsr	/* Exception number (0 = thread mode) */
	cbz	r1, 1f
	mov	sp, r0
	pop	{r4-r12, lr}	/* Restore the registers saved by intr.S */
	bx	lr		/* Return from the exception: the CPU restores the rest */
1:	...			/* First dispatch from kz_start() */
```

- **`bx lr` only acts as an exception return inside an exception.** `kz_start()` is called from `main()` in thread mode, so the first dispatch (`1:`) pops the frame by hand, enables interrupts and jumps to the thread with `bx r12`.

### The OS (8.2.5–8.2.13)

[`kozos.c`](08/os/kozos.c) follows the book: the TCB `kz_thread`, the ready queue (`getcurrent()`/`putcurrent()`), `thread_run()`, `thread_exit()`, `setintr()`, the system call handling, `schedule()` (round robin), `thread_intr()` and `kz_start()`.

The only CPU-dependent parts are the initial stack frame built by `thread_run()` and the system call instruction.

```c
  /* Frame pushed by the CPU on exception entry */
  *(--sp) = 0x01000000;                    /* xPSR: Thumb bit */
  *(--sp) = (uint32)thread_init & ~1UL;    /* PC: the thread starts here */
  *(--sp) = (uint32)thread_end;            /* LR */
  *(--sp) = 0; /* R12 */
  *(--sp) = 0; /* R3 */
  *(--sp) = 0; /* R2 */
  *(--sp) = 0; /* R1 */
  *(--sp) = (uint32)thp; /* R0: argument of thread_init() */

  /* Frame pushed by intr.S */
  *(--sp) = 0xfffffff9; /* LR: EXC_RETURN (thread mode, main stack) */
  for (i = 12; i >= 4; i--)
    *(--sp) = 0; /* R12-R4 */
```

- **xPSR must have the Thumb bit (bit 24) set.** Cortex-M only runs Thumb code, and returning with the bit clear causes a fault.
- **The stacked PC has bit 0 cleared.** Function addresses carry the Thumb bit (`...1`), but on an exception return bit 0 of the PC must be 0.
- **`0xfffffff9`** means "return to thread mode and use the main stack (MSP)". It is the value the CPU itself puts in `lr` when a thread is interrupted.

```c
void kz_syscall(kz_syscall_type_t type, kz_syscall_param_t *param)
{
  current->syscall.type = type;
  current->syscall.param = param;
  __asm__ volatile ("svc #0" ::: "memory"); /* Raise the SVCall exception */
}
```

### Using the OS (8.2.14–8.2.16)

- [`defines.h`](08/os/defines.h) adds `kz_thread_id_t`, `kz_func_t` and `kz_handler_t`.
- [`main.c`](08/os/main.c) calls `kz_start(start_threads, "start", 0x100, 0, NULL)`. The initial thread starts the `command` thread with `kz_run()` and then ends.
- [`test08_1.c`](08/os/test08_1.c) is the `echo`/`exit` command loop, now running as a thread.
- In the [`Makefile`](08/os/Makefile), add `kozos.o syscall.o test08_1.o` to `OBJS`.

A stack size of 0x100 is enough: the deepest path of the `command` thread uses about 90 bytes, plus 72 bytes for an interrupt frame.

## Running the Program (Section 8.3)

This is the last time the boot loader changes, so write kzload once more:

```sh
cd 08/bootload
make
make image
make write
```

Then build the OS, `load` it from minicom and `run`:

```sh
cd ../os
make
```

```
kzload> run
starting from entry point: 20001101
kozos boot succeed!
start EXIT.
test08_1 started.
> echo test
 test
> exit
test08_1 exit.
command EXIT.
system error!
```

- `start EXIT.`: the initial thread returns after starting `command`, and ends through `thread_end()` → `kz_exit()`.
- `system error!`: once `command` exits, no thread is ready, so `schedule()` calls `kz_sysdown()`.

## Summary

The OS now has threads: a task is written as its own program and runs on the OS. Context switching happens only in the interrupt entry (`intr.S`) and in `dispatch()`, and the rest of the OS is plain C. From now on only the OS changes; the boot loader is finished.

# Step 9: Priority Scheduling

## Priority-based Scheduling (Section 9.1)

- **Sleep and wakeup**: a thread is **ready** while it is in the ready queue and **sleeping** (waiting) while it is not. Taking it out of the queue puts it to sleep; putting it back **wakes it up**.
- **Priority**: with one round-robin queue, a thread that has just become ready may wait behind every other thread. Embedded systems often need some work to start within a fixed time (**real-time**), so each thread gets a **priority**, and a ready thread with a higher priority always runs first.
- **Preemption**: KOZOS is **preemptive**. An interrupt can switch to a higher-priority thread at any point. In a **non-preemptive** OS, threads switch only when a thread gives up the CPU itself.
- **Idle thread**: a thread at the lowest priority that only puts the CPU to sleep. The ready queue is then never empty, and the CPU saves power when there is nothing to do.

As in the book, a smaller priority value means a higher priority. The values go from 0 to 15.

## Book vs Pico 2 H

From this step on, only the OS changes. Keep using the step 8 boot loader.

| | Book (H8/3069F) | Pico 2 H (Cortex-M33) |
|---|---|---|
| Priority 0 thread runs with interrupts disabled | sets the I bit of the CCR on the initial stack | **not ported** (see below) |
| Faulting thread for the test | `trapa #1` (pretends to be an illegal access) | `udf #0`, an undefined instruction, which causes a real fault |
| Idle thread | `sleep` | `wfi` |

- **Priority 0 and interrupts**: on the H8 the CCR is stacked with the PC, so `thread_run()` can start a thread with interrupts masked. On Cortex-M, PRIMASK is not part of the exception frame. Also, `svc` with PRIMASK set causes a HardFault, and the priority 0 initial thread does call `kz_run()`. The book does not use this feature, so all threads here start with interrupts enabled.
- **`udf #0`**: the UsageFault is not enabled, so it escalates to a HardFault (vector 3). That vector goes to `intr_softerr`, so the thread is stopped through `SOFTVEC_TYPE_SOFTERR`, exactly as the book intends.

## Changes

| | Files |
|---|---|
| New | [`test09_1.c`](09/os/test09_1.c), [`test09_2.c`](09/os/test09_2.c), [`test09_3.c`](09/os/test09_3.c): sample threads |
| Modified | [`kozos.h`](09/os/kozos.h), [`kozos.c`](09/os/kozos.c), [`syscall.h`](09/os/syscall.h), [`syscall.c`](09/os/syscall.c), [`main.c`](09/os/main.c), [`Makefile`](09/os/Makefile) |
| Removed | `test08_1.c` (no longer built) |

### New system calls (9.2.1)

`kz_run()` and `kz_start()` take a `priority` argument after `name`.

| System call | Meaning |
|---|---|
| `int kz_wait(void)` | Move to the back of the ready queue and let other threads run |
| `int kz_sleep(void)` | Leave the ready queue (sleep) |
| `int kz_wakeup(kz_thread_id_t id)` | Put a sleeping thread back in the ready queue |
| `kz_thread_id_t kz_getid(void)` | Get your own thread ID |
| `int kz_chpri(int priority)` | Change your priority (returns the old one) |

### kozos.c (9.2.2–9.2.8)

- **TCB**: adds `priority` and `flags`. `KZ_THREAD_FLAG_READY` (bit 0) is set while the thread is in a ready queue (`flags |= ...` sets the bit, `flags &= ~...` clears it).
- **Ready queues**: `readyque[PRIORITY_NUM]`, one queue per priority. `getcurrent()` and `putcurrent()` use the queue of `current->priority`, update the READY flag, and do nothing if the thread is already out of (or already in) the queue.
- **System calls**: `thread_wait()` only calls `putcurrent()`. `thread_sleep()` does nothing, so the thread stays out of the queue. `thread_wakeup()` puts the given thread back. `thread_getid()` returns the TCB address. `thread_chpri()` changes the priority and requeues the thread.
- **`schedule()`** searches the queues from priority 0 and runs the head of the first queue that is not empty.

The only Cortex-M-specific code is still the frame built by `thread_run()` (see step 8). The H8 CCR trick is not needed.

### Sample program (9.2.10–9.2.11)

[`main.c`](09/os/main.c) starts the initial thread `idle` at priority 0. It starts `test09_1` (priority 1), `test09_2` (2) and `test09_3` (3), then lowers itself to 15 and becomes the idle thread:

```c
  kz_chpri(15); /* Lowest priority: become the idle thread */
  INTR_ENABLE; /* Enable interrupts */
  while (1) {
    __asm__ volatile ("wfi"); /* Sleep until an interrupt */
  }
```

In [`test09_1.c`](09/os/test09_1.c) the fault is caused by an undefined instruction:

```c
  puts("test09_1 trap in.\n");
  __asm__ volatile ("udf #0"); /* Undefined instruction: causes a fault */
  puts("test09_1 trap out.\n");
```

In the [`Makefile`](09/os/Makefile), replace `test08_1.o` with `test09_1.o test09_2.o test09_3.o`.

## Running the Program (Section 9.3)

There is no need to write the boot loader again. Build only the OS, then `load` it and `run`:

```sh
cd 09/os
make
```

```
kzload> run
starting from entry point: 20001101
kozos boot succeed!
test09_1 started.
test09_1 sleep in.
test09_2 started.
test09_2 sleep in.
test09_3 started.
test09_3 wakeup in (test09_1).
test09_1 sleep out.
test09_1 chpri in.
test09_3 wakeup out.
test09_3 wakeup in (test09_2).
test09_2 sleep out.
test09_2 chpri in.
test09_1 chpri out.
test09_1 wait in.
test09_3 wakeup out.
test09_3 wait in.
test09_2 chpri out.
test09_2 wait in.
test09_1 wait out.
test09_1 trap in.
test09_1 DOWN.
test09_1 EXIT.
test09_3 wait out.
test09_3 exit in.
test09_3 EXIT.
test09_2 wait out.
test09_2 exit.
test09_2 EXIT.
```

- **Sleep (9.3.1)**: each thread runs in priority order until it sleeps.
- **Priority change (9.3.2)**: `kz_wakeup()` makes `test09_1` ready. It has a higher priority than `test09_3`, so it runs at once. After `kz_chpri(3)` it has the same priority as `test09_3` and goes to the back of that queue.
- **Round robin (9.3.3)**: once all three have priority 3, `kz_wait()` passes the CPU around in queue order: `test09_1` → `test09_3` → `test09_2`.
- **Faulting thread (9.3.4)**: after `udf #0` only `test09_1` is stopped (`DOWN.`, `EXIT.`), and the other threads keep running.
- **Thread exit (9.3.5–9.3.6)**: `test09_3` ends with `kz_exit()`, and `test09_2` ends by returning from its main function (`thread_end()` → `kz_exit()`).
- Unlike step 8 there is no `system error!` at the end: the idle thread is always ready, and it waits in `wfi`.

## Summary

Threads now have priorities, and they can sleep, wake up, give up the CPU and change their priority. Priority scheduling suits an embedded OS: the developer tests the whole product and sets the priorities, whereas a general-purpose OS must protect itself from buggy applications that users install, and shares the CPU over time instead (TSS).

# Step 10: Memory Management in the OS

## Overview (Sections 10.1–10.2)

An OS manages resources. The three main parts of a computer are the CPU, memory and I/O. Threads share CPU time between tasks, and this step adds a way to share **memory**.

- **Static** memory management fixes every area when the program is linked (for example, in the linker script). **Dynamic** management **allocates** areas while the program runs and **frees** them when they are no longer needed.
- **Variable-size** management (`malloc()`/`free()`) cuts any size from a **memory pool**. Each area starts with a **memory header** holding its size, and freed areas are kept in a linked list (a **heap**). Allocating has to search that list, so nobody can tell how long it takes, and that is bad for real-time behaviour and for interrupt handling. Repeated allocation also leads to **fragmentation**.
- **Fixed-size** management keeps a few pools of blocks with fixed sizes, and gives out the smallest block that fits. Some memory is wasted, but allocating and freeing only take or put back the head of a list, so they always take the same short time. KOZOS uses this method.

## Book vs Pico 2 H

The code is the same as the book. Only the linker symbol name is different:

| | Book (H8/3069F) | Pico 2 H (Cortex-M33) |
|---|---|---|
| Symbol for the free area | `_freearea` | `freearea` (no `_`, see step 8) |
| `sizeof(kzmem_block)` | 8 | 8 (pointer 4 + `int` 4), so the usable sizes are 8, 24 and 56 bytes as in the book |
| Pool start | `0x00ffd1a8` | `0x20001c88` (Arm GNU Toolchain 15.3.rel2) |

`freearea` is placed after `.bss`, so it is not part of the ELF file, and kzload does not clear it. That is fine, because `kzmem_init()` writes every block header.

## Changes

| | Files |
|---|---|
| New | [`memory.h`](10/os/memory.h), [`memory.c`](10/os/memory.c): memory management library<br>[`test10_1.c`](10/os/test10_1.c): sample program |
| Modified | [`ld.scr`](10/os/ld.scr), [`syscall.h`](10/os/syscall.h), [`syscall.c`](10/os/syscall.c), [`kozos.h`](10/os/kozos.h), [`kozos.c`](10/os/kozos.c), [`main.c`](10/os/main.c), [`Makefile`](10/os/Makefile) |
| Removed | `test09_1.c`, `test09_2.c`, `test09_3.c` (no longer built) |

### Memory pool (10.3.1)

[`ld.scr`](10/os/ld.scr) marks the free RAM after `.bss` as the start of the pool:

```ld
	.freearea : {
		. = ALIGN(8);
		freearea = . ;
	} > ram
```

### Memory management library (10.3.2–10.3.6)

[`memory.c`](10/os/memory.c) follows the book:

- `kzmem_block` is the memory header (`next` and `size`). `kzmem_pool` holds a block size, a block count and the free list.
- `pool[] = { {16, 8}, {32, 8}, {64, 4} }`: 640 bytes in all.
- `kzmem_init()` cuts each pool into blocks and links them into its free list. It uses a pointer to a pointer (`mpp`) to build the list.
- `kzmem_alloc(size)` finds the first pool where `size <= block size - sizeof(kzmem_block)`, takes the head of its free list and returns the address just after the header (`mp + 1`).
- `kzmem_free(mem)` steps back to the header (`(kzmem_block *)mem - 1`), finds the pool with the same block size and puts the block at the head of its free list.
- If no block is free, or the size is too big for any pool, `kz_sysdown()` stops the system. The pools must then be tuned.

### System calls (10.3.7)

The free lists must not be changed by two threads at once, so memory is allocated and freed through system calls. The OS runs them as one uninterrupted step.

```c
void *kz_kmalloc(int size);  /* Allocate */
int kz_kmfree(void *p);      /* Free */
```

- [`syscall.h`](10/os/syscall.h) adds `KZ_SYSCALL_TYPE_KMALLOC`/`KMFREE` and their parameter structs.
- [`syscall.c`](10/os/syscall.c) adds the API functions.
- [`kozos.c`](10/os/kozos.c) adds `thread_kmalloc()`/`thread_kmfree()`, which call `kzmem_alloc()`/`kzmem_free()`, and calls `kzmem_init()` at the start of `kz_start()`.

### Sample program (10.3.8)

[`test10_1.c`](10/os/test10_1.c) allocates two areas for each size from 4 to 56 bytes, fills them with `a` and `b`, prints their addresses and contents, and frees them. [`main.c`](10/os/main.c) starts it with `kz_run(test10_1_main, "test10_1", 1, 0x100, 0, NULL)`. In the [`Makefile`](10/os/Makefile), use `kozos.o syscall.o memory.o test10_1.o`.

## Running the Program (Section 10.4)

Build the OS, then `load` and `run`:

```sh
cd 10/os
make
```

First find where the pool starts:

```sh
arm-none-eabi-nm kozos.elf | grep freearea
```

With Arm GNU Toolchain 15.3.rel2 this gives `20001c88`, and the output on hardware is:

```
kzload> run
starting from entry point: 20001101
kozos boot succeed!
test10_1 started.
20001c90 aaa
20001ca0 bbb
20001ca0 aaaaaaa
20001c90 bbbbbbb
20001d10 aaaaaaaaaaa
20001d30 bbbbbbbbbbb
   :
20001e10 aaaaaaaaaaaaaaaaaaaaaaaaaaa
20001e50 bbbbbbbbbbbbbbbbbbbbbbbbbbb
   :
20001e50 aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
20001e10 bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb
test10_1 exit.
test10_1 EXIT.
```

If your compiler places `freearea` somewhere else, add the same offsets to your address:

| Block | Header | Data (returned address) |
|---|---|---|
| 16-byte, 1st / 2nd | `freearea + 0x00` / `+ 0x10` | `+ 0x08` / `+ 0x18` |
| 32-byte, 1st / 2nd | `freearea + 0x80` / `+ 0xa0` | `+ 0x88` / `+ 0xa8` |
| 64-byte, 1st / 2nd | `freearea + 0x180` / `+ 0x1c0` | `+ 0x188` / `+ 0x1c8` |

- Sizes 4–8 use the 16-byte pool, 12–24 the 32-byte pool and 28–56 the 64-byte pool. The 8-byte header is part of each block.
- The two addresses swap each time. A freed block goes to the head of its free list, so the block freed last is used first.

## Summary

The OS now manages memory as well as CPU time, using fixed-size pools that allocate and free in constant time. Many other designs exist, trading speed, memory efficiency and debugging features against each other, but they all build on the same ideas.

# Step 11: Inter-task Communication

## Overview (Sections 11.1–11.2)

- **System tasks**: an embedded OS keeps the kernel small. Services such as a file system or a device driver run as ordinary threads (**system tasks**), and **user tasks** ask them for work through **inter-task communication**.
- **Reentrancy**: KOZOS is preemptive, so a thread can be switched out in the middle of a function, and another thread may then run the same function. If the function uses a `static` buffer or drives a device (for example `serial_send_byte()`), the first thread finds its data changed. This is a timing-dependent bug and is hard to find.
- **Ways to avoid it**:
  - virtual memory (processes instead of threads; needs an MMU and does not suit an embedded OS);
  - putting the service in the kernel (the kernel grows);
  - making the function **reentrant** (no `static` or global variables);
  - **exclusion** (disable interrupts, locks, semaphores, mutexes; keep disabled sections short);
  - a design where reentry cannot happen (for example with priorities);
  - **making the service a thread**, so that only one thread ever touches the resource.
- **KOZOS messages**: one `int` and one `char *` per message, sent to a **message box** that queues them. `kz_recv()` **blocks** until a message arrives. Messages also let threads **synchronize** (wait for each other).

## Book vs Pico 2 H

The code is plain C, so it is the same as the book except for one detail:

| | Book (H8/3069F) | Pico 2 H (Cortex-M33) |
|---|---|---|
| `long dummy[1]` in `kz_msgbox` | needed: the size must be a power of two, otherwise array indexing calls `__mulsi3`, which the H8 build does not have | **not needed**: Cortex-M33 has a 32-bit multiply instruction |
| `int` in a message | 2 bytes | 4 bytes |

## Changes

| | Files |
|---|---|
| New | [`test11_1.c`](11/os/test11_1.c), [`test11_2.c`](11/os/test11_2.c): sample programs |
| Modified | [`defines.h`](11/os/defines.h), [`syscall.h`](11/os/syscall.h), [`syscall.c`](11/os/syscall.c), [`kozos.h`](11/os/kozos.h), [`kozos.c`](11/os/kozos.c), [`main.c`](11/os/main.c), [`Makefile`](11/os/Makefile) |
| Removed | `test10_1.c` (no longer built) |

### Message IDs and system calls (11.3.1–11.3.2)

[`defines.h`](11/os/defines.h) defines the message box IDs:

```c
typedef enum {
  MSGBOX_ID_MSGBOX1 = 0,
  MSGBOX_ID_MSGBOX2,
  MSGBOX_ID_NUM
} kz_msgbox_id_t;
```

```c
int kz_send(kz_msgbox_id_t id, int size, char *p);
kz_thread_id_t kz_recv(kz_msgbox_id_t id, int *sizep, char **pp);
```

`kz_recv()` stores the `size` and `p` from `kz_send()` in `*sizep` and `*pp` (skipped if NULL), and returns the sender's thread ID. [`syscall.h`](11/os/syscall.h) and [`syscall.c`](11/os/syscall.c) add `KZ_SYSCALL_TYPE_SEND`/`RECV` in the same way as before.

### Sending and receiving (11.3.3)

In [`kozos.c`](11/os/kozos.c):

- `kz_msgbuf` (**message buffer**) holds one message: `next`, `sender`, `size` and `p`. `kz_msgbox` holds the waiting thread (`receiver`) and the **message queue** (`head`, `tail`). There is one box per ID in `msgboxes[]`.
- `sendmsg()` allocates a buffer with `kzmem_alloc()` and adds it to the tail of the queue. `recvmsg()` takes the head, writes the results into the receiver's system call parameters, clears `receiver` and frees the buffer. The queue works like the ready queue (`getcurrent()`/`putcurrent()`).
- `thread_send()` queues the message. If a thread is waiting, it receives the message at once and goes back to the ready queue.
- `thread_recv()` registers the caller as `receiver`. If the queue is empty, it just returns, so the thread stays out of the ready queue and sleeps (the call **blocks**). Otherwise it receives at once and stays ready.
- `kz_start()` clears `msgboxes[]`.

### Sample program (11.3.4)

- [`test11_1.c`](11/os/test11_1.c) (priority 1) receives two messages from `MSGBOX1`, then sends two to `MSGBOX2`.
- [`test11_2.c`](11/os/test11_2.c) (priority 2) does the opposite.
- Each pair is first a string in static memory, then a string allocated with `kz_kmalloc()`. The receiver frees the allocated one.

This shows both cases:
- `kz_recv()` before `kz_send()`: the receiver blocks and wakes up when the message is sent.
- `kz_send()` before `kz_recv()`: the message waits in the box and is received without blocking.

In [`main.c`](11/os/main.c), start `test11_1` with priority 1 and `test11_2` with priority 2. In the [`Makefile`](11/os/Makefile), use `kozos.o syscall.o memory.o test11_1.o test11_2.o`.

## Running the Program (Section 11.4)

```sh
cd 11/os
make
```

```
kzload> run
starting from entry point: 20001101
kozos boot succeed!
test11_1 started.
test11_1 recv in.
test11_2 started.
test11_2 send in.
test11_1 recv out.
static memory
test11_1 recv in.
test11_2 send out.
test11_2 send in.
test11_1 recv out.
allocated memory
test11_1 send in.
test11_1 send out.
test11_1 send in.
test11_1 send out.
test11_1 exit.
test11_1 EXIT.
test11_2 send out.
test11_2 recv in.
test11_2 recv out.
static memory
test11_2 recv in.
test11_2 recv out.
allocated memory
test11_2 exit.
test11_2 EXIT.
```

- `test11_1` has the higher priority, so it runs first and blocks in `kz_recv()`. When `test11_2` sends, `test11_1` becomes ready and runs at once.
- `test11_1` sends both messages without blocking and exits. The messages stay in `MSGBOX2`, and `test11_2` receives them in order without blocking.

## Summary

Threads can now exchange messages and synchronize with each other. With inter-task communication, heavy services can be moved out of the kernel into system tasks (a **microkernel**), instead of putting everything in the kernel (a **monolithic kernel**).

# Step 12: External Interrupts

## Interrupts and Threads (Section 12.1)

- **Keep interrupt handlers short.** In step 7 the command was handled inside the serial interrupt handler. Heavy work there blocks every other interrupt. A better design: the receive handler only takes the character and passes it to a thread, and the thread handles the command.
- **Send interrupt.** `serial_send_byte()` busy-waits until the UART can take the next character. Instead, a thread can put a string into a send buffer and send only the first character. Each time a character has been sent, a send interrupt comes and the handler sends the next one. Meanwhile other threads run, or the idle thread sleeps.
- **Non-task context.** An interrupt handler has no TCB, so it has nowhere to save a context. It cannot sleep, and it must not make system calls (a system call is itself an interrupt, and KOZOS does not support nested interrupts).
- **Service calls.** For handlers, KOZOS adds **service calls**: `kx_wakeup()`, `kx_kmalloc()`, `kx_kmfree()` and `kx_send()`. They do the same work as the `kz_` system calls, but as plain function calls. They are allowed only for services that never wait, so there is no `kx_recv()`. Threads must not use them.
- **Exclusion.** The send buffer is used both by the console driver thread and by the send interrupt, so the thread disables interrupts while it changes the buffer.
- **Interrupt management.** The new system call `kz_setintr()` lets a thread register its own interrupt handler. With CPU time (threads), memory, and I/O (device-driver threads and interrupt handling) managed, KOZOS can now be called an OS.

## Book vs Pico 2 H

| | Book (H8/3069F) | Pico 2 H (RP2350) |
|---|---|---|
| Send interrupt | fires each time the SCI's one-character buffer becomes empty | the PL011 FIFO is **turned off** in `serial_init()`, so the UART behaves the same way |
| `long dummy[3]` in `struct consreg` | makes the size a power of two (avoids `__mulsi3`) | not needed |
| `int` in `struct consreg` | 2 bytes (2 bytes of padding after `index`) | 4 bytes (no padding) |

- **Why the FIFO is turned off.** With the FIFO on, the PL011 send interrupt fires only when the FIFO level crosses its trigger level (half full). Sending one character at a time never fills the FIFO that far, so the interrupt might never come. With the FIFO off, the UART holds one character, and the send interrupt fires once that character has been sent, as on the H8.
- **Same priority, no nesting.** On Cortex-M, exceptions with the same priority cannot interrupt each other. All the UART IRQs and SVC are left at the default priority 0, so the OS still runs without being interrupted, as in the book.

## Changes

| | Files |
|---|---|
| New | [`consdrv.h`](12/os/consdrv.h), [`consdrv.c`](12/os/consdrv.c): console driver thread<br>[`command.c`](12/os/command.c): command thread |
| Modified | [`defines.h`](12/os/defines.h), [`syscall.h`](12/os/syscall.h), [`syscall.c`](12/os/syscall.c), [`kozos.h`](12/os/kozos.h), [`kozos.c`](12/os/kozos.c), [`main.c`](12/os/main.c), [`Makefile`](12/os/Makefile)<br>Pico 2 H only: [`serial.c`](12/os/serial.c) (FIFO off) |
| Removed | `test11_1.c`, `test11_2.c` (no longer built) |

### Message IDs, system calls and service calls (12.2.1–12.2.3)

- [`defines.h`](12/os/defines.h): `MSGBOX_ID_CONSINPUT` (handler → command thread, one line of input) and `MSGBOX_ID_CONSOUTPUT` (threads → console driver, requests).
- [`syscall.h`](12/os/syscall.h), [`syscall.c`](12/os/syscall.c): `kz_setintr()`, and the service calls `kx_wakeup()`, `kx_kmalloc()`, `kx_kmfree()`, `kx_send()`, which call `kz_srvcall()` instead of `kz_syscall()`.
- [`kozos.c`](12/os/kozos.c):
  - `setintr()` becomes `thread_setintr()`, the system call function. It also calls `putcurrent()`, so the calling thread keeps running.
  - `srvcall_proc()` sets `current = NULL` and calls `call_functions()`. In a handler, `current` is the interrupted thread, which has nothing to do with the call. `thread_intr()` schedules after the handler and sets `current` again.
  - `kz_srvcall()` just calls `srvcall_proc()`: a service call is a plain function call.

### Console driver thread (12.2.4–12.2.8)

[`consdrv.c`](12/os/consdrv.c) receives requests in `MSGBOX_ID_CONSOUTPUT`. The first character of each request is the console number; the second is the command:

| Command | Meaning |
|---|---|
| `u` (`CONSDRV_CMD_USE`) | Start using the console: allocate the buffers, initialize the UART, enable the receive interrupt |
| `w` (`CONSDRV_CMD_WRITE`) | Write the rest of the message to the console |

- `send_string()` copies the string into the send buffer (`\n` → `\r\n`), enables the send interrupt and sends the first character with `send_char()`. The send interrupt sends the rest.
- `consdrv_intr()` is registered with `kz_setintr(SOFTVEC_TYPE_SERINTR, ...)`. On receive, it echoes the character and stores it. On Enter, it copies the line into memory from `kx_kmalloc()` and sends it with `kx_send()`. On send, it sends the next character, or disables the send interrupt when the buffer is empty.
- The thread calls `send_string()` between `INTR_DISABLE` and `INTR_ENABLE`, so the send interrupt cannot run `send_char()` while the buffer is being changed.

### Command thread (12.2.9)

[`command.c`](12/os/command.c) sends `u` with `send_use()`. Then it loops: it prints `command> ` with `send_write()`, waits for a line with `kz_recv(MSGBOX_ID_CONSINPUT, ...)`, and handles `echo`.

Memory is allocated by the sender and freed by the receiver: lines from `kx_kmalloc()` in the handler are freed by the command thread, and requests from `send_write()` are freed by the console driver.

[`main.c`](12/os/main.c) starts `consdrv` (priority 1, stack 0x200) and `command` (priority 8, stack 0x200). In the [`Makefile`](12/os/Makefile), use `kozos.o syscall.o memory.o consdrv.o command.o`.

## Running the Program (Section 12.3)

```sh
cd 12/os
make
```

On hardware the boot message is cut short:

```
kzload> run
starting from entry point: 20001101
kozos bootcommand>
```

`command>` is printed by the console driver through the send interrupt, so interrupt-driven output works. The rest of `kozos boot succeed!` is lost because the console driver re-initializes the UART while the message is still in the transmit FIFO (see [Known issues](#known-issues)). Commands work as in the book:

```
command> echo aaa
 aaa
command> hello
unknown.
command>
```

## Summary

KOZOS is complete. The console driver thread is a system task, the command thread is a user task, and they talk through messages. Interrupts drive the threads, and the idle thread puts the CPU to sleep when there is nothing to do. It is small, but it has the structure of a real embedded system built on an OS.
