CC = gcc
LD = ld
CFLAGS = -std=c11 -O2 -Wall -Wextra -Werror -ffreestanding -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -march=x86-64 -mtune=core2 -m64 -mno-red-zone -mno-sse -mno-mmx -msoft-float
.PHONY: all check test iso smoke clean
all: build/tsx.elf
build:
	mkdir -p build
build/entry.o: boot/entry.S | build
	$(CC) -m64 -c -o $@ $<
build/executive.o: kernel/executive.c kernel/arch/x86_64/interrupt.h kernel/mm/physical.h kernel/mm/virtual.h kernel/time/dispatch.h | build
	$(CC) $(CFLAGS) -c -o $@ $<
build/interrupt.o: kernel/arch/x86_64/interrupt.c kernel/arch/x86_64/interrupt.h kernel/time/dispatch.h | build
	$(CC) $(CFLAGS) -c -o $@ $<
build/isr.o: kernel/arch/x86_64/interrupt.S | build
	$(CC) -m64 -c -o $@ $<
build/physical.o: kernel/mm/physical.c kernel/mm/physical.h | build
	$(CC) $(CFLAGS) -c -o $@ $<
build/dispatch.o: kernel/time/dispatch.c kernel/time/dispatch.h kernel/time/reservation.h | build
	$(CC) $(CFLAGS) -c -o $@ $<
build/reservation.o: kernel/time/reservation.c kernel/time/reservation.h | build
	$(CC) $(CFLAGS) -c -o $@ $<
build/virtual.o: kernel/mm/virtual.c kernel/mm/virtual.h | build
	$(CC) $(CFLAGS) -c -o $@ $<
build/tsx.elf: build/entry.o build/executive.o build/interrupt.o build/isr.o build/physical.o build/virtual.o build/dispatch.o build/reservation.o boot/link.ld
	$(LD) -m elf_x86_64 -nostdlib -z max-page-size=0x1000 -T boot/link.ld -o $@ $(filter %.o,$^)
build/reservation-test: kernel/time/reservation.c kernel/time/reservation.h tests/reservation_test.c | build
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -o $@ kernel/time/reservation.c tests/reservation_test.c
build/physical-test: kernel/mm/physical.c kernel/mm/physical.h tests/physical_test.c | build
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -o $@ kernel/mm/physical.c tests/physical_test.c
test: build/reservation-test build/physical-test
	./build/reservation-test
	./build/physical-test
check: build/tsx.elf test
	python3 tests/check_elf.py
iso: build/tsx.elf
	grub-file --is-x86-multiboot2 $<
	mkdir -p build/iso/boot/grub
	cp $< build/iso/boot/tsx.elf
	printf 'set timeout=0\nset default=0\nterminal_output console\nset gfxpayload=text\nmenuentry "TSX/200" {\n  multiboot2 /boot/tsx.elf\n  boot\n}\n' > build/iso/boot/grub/grub.cfg
	grub-mkrescue -o build/tsx.iso build/iso
smoke: iso
	@rc=0; timeout 12s qemu-system-x86_64 -cpu core2duo -m 128M -smp 2 -cdrom build/tsx.iso -display none -serial stdio -monitor none -no-reboot -d int,cpu_reset -D build/qemu-debug.log > build/serial.log 2>&1 || rc=$$?; head -c 4096 build/serial.log; if test $$rc -ne 124 || ! grep -Fq 'TSX: VM PROTECTION OK' build/serial.log || ! grep -Fq 'TSX: DISPATCH OK' build/serial.log || grep -Fq 'TSX: FATAL EXCEPTION' build/serial.log; then echo "QEMU smoke failure: exit $$rc"; tail -n 120 build/qemu-debug.log; objdump -d build/tsx.elf > build/disassembly.log; exit 1; fi
	grep -F 'TSX: BOOT OK' build/serial.log
	grep -F 'TSX: TIMER OK' build/serial.log
	grep -F 'TSX: MEMORY OK' build/serial.log
	grep -F 'TSX: VM PROTECTION OK' build/serial.log
	grep -F 'TSX: DISPATCH OK' build/serial.log
	! grep -F 'TSX: FATAL EXCEPTION' build/serial.log
clean:
	rm -rf build
