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

OBJS  = vector.o startup.o intr.o main.o interrupt.o board.o
OBJS += lib.o serial.o xmodem.o elf.o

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
.SUFFIXES: .S .o

all :		$(TARGET)

$(TARGET) :	$(OBJS)
		$(CC) $(OBJS) -o $(TARGET) $(CFLAGS) $(LFLAGS)
		cp $(TARGET) $(TARGET).elf
		$(STRIP) $(TARGET)

.c.o :		$<
		$(CC) -c $(CFLAGS) $<

.s.o :		$<
		$(CC) -c $(CFLAGS) $<

.S.o :		$<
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
