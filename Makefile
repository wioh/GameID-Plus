ifeq ($(strip $(VITASDK)),)
$(error Set VITASDK to your VitaSDK directory, e.g. export VITASDK=/usr/local/vitasdk)
endif

TARGET  := gameidplus
OBJS    := src/main.o src/title_id.o src/rows.o
CC      := $(VITASDK)/bin/arm-vita-eabi-gcc
CFLAGS  := -std=gnu17 -O2 -Wall -Wextra -mcpu=cortex-a9 -mthumb -fno-builtin
LDFLAGS := -Wl,-q -nostartfiles
LIBS    := -ltaihen_stub -lSceLibKernel_stub -lSceIofilemgr_stub 

all: $(TARGET).suprx

$(TARGET).suprx: $(TARGET).velf
	$(VITASDK)/bin/vita-make-fself -c $< $@

$(TARGET).velf: $(TARGET).elf exports.yml
	$(VITASDK)/bin/vita-elf-create -e exports.yml $< $@

$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) $^ $(LIBS) -o $@

src/%.o: src/%.c src/rows.h src/title_id.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET).elf $(TARGET).velf $(TARGET).suprx

.PHONY: all clean
test:
	cc -Wall -Wextra tests/test.c src/rows.c -o tests/run && ./tests/run $(DUMP)
