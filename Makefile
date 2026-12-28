CC=$(DEVKITARM)/bin/arm-none-eabi-
roca.gba: main.c
	$(CC)gcc -mthumb -mthumb-interwork -O2 -specs=gba.specs main.c -o roca.elf
	$(CC)objcopy -O binary roca.elf $@
	$(DEVKITPRO)/tools/bin/gbafix $@
