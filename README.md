# 12Step-OS-Pico-2H
Porting the sample OS from "12ステップで作る組み込みOS自作入門" (KOZOS) from the H8/3069F to the Raspberry Pi Pico 2 H (RP2350), built on macOS.

# Build Tools (macOS)
```sh
brew install --cask gcc-arm-embedded   # Official Arm GNU Toolchain (arm-none-eabi-gcc)
brew install picotool                  # ELF-to-UF2 conversion and flashing
brew install minicom lrzsz             # Serial terminal and XMODEM transfer (replacing kermit used in the book)
```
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

# Board Overview: H8/3069F LAN Board vs. Raspberry Pi Pico 2 H

This page compares the original board and the target board, and shows how their parts correspond.

---

## H8/3069F Network-Capable Microcontroller LAN Board

<img width="515" height="388" alt="image" src="https://github.com/user-attachments/assets/d120866e-7c8b-4c6b-8433-0dee6d5633c5" />

### ① H8/3069F microcontroller
- **Microcontroller (MCU):** a small computer that combines a CPU, memory, I/O ports, timers, serial communication and more on a single chip.
- **CPU:** the central processing unit, which reads and executes program instructions one at a time.

### ② DIP switch
Selects the CPU's operating mode: writing to the flash ROM, or booting from the flash ROM.
- **Flash ROM (flash memory):** memory that keeps its contents when the power is off and can be rewritten electrically.
- **Boot:** the startup process from power-on or reset until the target program starts running.

### ③ Reset button

### ④ Power connector
Connect the power adapter here.

### ⑤ Serial connector
An I/O (Input/Output) interface of the board.
- **Interface:** a definition of the connector shape, pin assignment, voltage levels and signaling method. Serial communication is the most common one.

### ⑥ LAN connector
An I/O interface of the board.

### Key point
The flash ROM can be rewritten over the serial port without any special equipment, so you can write your own boot loader.
- **Boot loader:** a small program that runs first, right after power-on or reset. It loads the main program into memory and hands over execution to it.

---

## Raspberry Pi Pico 2 H

<img width="716" height="398" alt="image" src="https://github.com/user-attachments/assets/b0daa84a-ef99-44dd-9de2-b47839ac5315" />

### ① RP2350 microcontroller
- CPU cores: 2 × Arm Cortex-M33 and 2 × RISC-V (Hazard3). One of the two types is selected at boot.
- 520 KB of on-chip RAM. There is no flash ROM inside the chip; it is mounted on the board as a separate chip (see ⑦).
- **RAM:** working memory used while a program is running. Reads and writes are very fast, but the contents are lost when the power is off.

### ② BOOTSEL button (corresponds to the DIP switch)
Holding it down at power-on enters the mode for writing to the flash ROM (⑦). Booting without pressing it starts the program from the flash ROM.

### ③ Reset button: none
Connecting the RUN pin (pin 30) to GND resets the board.
- **GND:** the 0 V reference point for voltages in an electrical circuit.

### ④ Power connector (micro-USB)
A USB cable to a PC provides both power and program writing.

### ⑤ Serial: no dedicated connector
UART0 is brought out on GPIO pins (GP0 = TX on pin 1, GP1 = RX on pin 2) and connected to a PC through a USB-to-serial converter.
- **UART0:** the first (number 0) of the UART communication blocks built into the RP2350.
- **UART:** a serial communication circuit that sends and receives data one bit at a time.
- **GPIO pin:** a general-purpose pin that software can configure as either input or output.

> **Note:** The signals are at 3.3 V. Connecting an RS-232C device (around ±12 V) directly can damage the board.

### ⑥ LAN: none

### ⑦ QSPI flash ROM
Where the program is stored. The CPU fetches and executes instructions directly from it (XIP: eXecute In Place).

### ⑧ Debug connector (3-pin SWD)
Connecting a Debug Probe or similar tool lets you write programs and debug them by halting execution and inspecting their state.
- **Debugging:** the work of finding and fixing bugs in a program.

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
make            # builds kzload and kzload.elf
make image      # builds kzload.uf2
```

1. Hold the BOOTSEL button while plugging in USB. A drive named `RP2350` appears.
2. Drag `kzload.uf2` onto it, or run `make write`.
3. Connect a 3.3V USB-serial adapter:

| Pico 2 H | USB-serial adapter |
|---|---|
| GP0 (pin 1, TX) | RX |
| GP1 (pin 2, RX) | TX |
| GND (pin 3) | GND |

4. Find your adapter with `ls /dev/cu.usb*`, then open a terminal. You should see `Hello World!`.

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
