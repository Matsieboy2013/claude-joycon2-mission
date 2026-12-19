.RECIPEPREFIX := >

ifeq ($(strip $(DEVKITPRO)),)
$(error DEVKITPRO is niet ingesteld. Installeer devkitPro of bouw via GitHub Actions)
endif

TARGET := joycon2-mission
LIBNX  := $(DEVKITPRO)/libnx
CC     := $(DEVKITPRO)/devkitA64/bin/aarch64-none-elf-gcc

ARCH    := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
CFLAGS  := -g -Wall -O2 -ffunction-sections $(ARCH) -D__SWITCH__ -I$(LIBNX)/include
LDFLAGS := -specs=$(LIBNX)/switch.specs -g $(ARCH)

all: $(TARGET).nro

$(TARGET).elf: source/main.c
> $(CC) $(CFLAGS) $< $(LDFLAGS) -L$(LIBNX)/lib -lnx -o $@

$(TARGET).nacp:
> $(DEVKITPRO)/tools/bin/nacptool --create "Joy-Con 2 Mission Control" "Matsie" "0.1.0" $@

$(TARGET).nro: $(TARGET).elf $(TARGET).nacp
> $(DEVKITPRO)/tools/bin/elf2nro $(TARGET).elf $@ --nacp=$(TARGET).nacp

clean:
> rm -f $(TARGET).elf $(TARGET).nacp $(TARGET).nro

.PHONY: all clean
