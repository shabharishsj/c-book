CC     = arm-none-eabi-gcc
CORE   = -mcpu=cortex-m3 -mthumb
CFLAGS = -std=c17 $(CORE) -Os -g -Wall -Wextra -ffreestanding
OBJ    = startup.o say.o hello.o

hello.elf: $(OBJ) chip.ld
	$(CC) $(CORE) -nostdlib -T chip.ld $(OBJ) -lgcc -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: hello.elf
	qemu-system-arm -M mps2-an385 -display none -monitor none \
	    -serial stdio -semihosting -kernel hello.elf

clean:
	rm -f *.o *.elf
