# TSX/200 — Time-Sharing Executive/200

An independent experimental operating system for the ThinkPad X200, investigating explicit temporal allocation and computation-oriented resource management.

## Edition 0: bootstrap

The initial executive enters x86-64 long mode from a Multiboot2 loader, installs an initial identity mapping and GDT, and emits diagnostics over VGA text and COM1. It installs exception vectors, checks legacy PIT interrupts, and attempts physical memory discovery. A temporal reservation model is host-tested and drives a boot-time preemptive dispatch demonstration with two independent kernel stacks. This is not yet protected user-space execution. It is not a beta, installer, or multi-core executive.

Build on an x86-64 Linux development host with GNU GCC and binutils:

    make
    make check  # requires Python 3; static checks only

For ISO creation and emulator testing, install GRUB BIOS utilities, xorriso, mtools and QEMU (Debian/Ubuntu packages: grub-common grub-pc-bin xorriso mtools qemu-system-x86).

    make iso
    make smoke

The smoke test requires the serial marker TSX: BOOT OK and timer and memory markers, and a timeout consistent with deliberate idle. The ISO is for non-destructive testing; no installation or disk writing is implemented. Physical X200 boot is unverified. Do not overwrite an internal drive with this image.

See [TSX-001](docs/TSX-001.md) for the proposed computation model.

License: GNU AGPL v3.0; see LICENSE.
