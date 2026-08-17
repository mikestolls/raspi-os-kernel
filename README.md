# Raspberry Pi OS Kernel

A small bare-metal AArch64 kernel for the Raspberry Pi 3. The current kernel
starts an interactive UART shell with a minimal command set.

## Features

- AArch64 kernel entry point at `0x80000`
- Raspberry Pi 3 PL011 UART input and output
- Interactive shell with a 64-byte command buffer
- Built-in `help` and `clear` commands
- Freestanding build with no standard library or runtime startup files

## Requirements

Install the following tools and make sure they are available on `PATH`:

- `aarch64-linux-gnu-gcc`
- `aarch64-linux-gnu-ld`
- `aarch64-linux-gnu-objcopy`
- `make`
- `qemu-system-aarch64` (optional, for emulation)

The Makefile targets the Cortex-A53 processor used by the Raspberry Pi 3.

## Build

From the repository root:

```sh
make
```

The build produces:

- `build/kernel8.elf` - linked ELF image for debugging
- `build/kernel8.img` - raw kernel image for Raspberry Pi or QEMU

To remove generated files:

```sh
make clean
```

## Run With QEMU

Start the kernel with serial input and output connected to the terminal:

```sh
make run
```

The shell currently supports:

```text
help
clear
```

Press `Ctrl-C` to stop QEMU.

## Debug With QEMU and GDB

Start QEMU paused with its GDB stub enabled:

```sh
make debug
```

In another terminal, connect an AArch64 GDB client to port `1234`:

```sh
aarch64-linux-gnu-gdb build/kernel8.elf
```

Then, at the GDB prompt:

```gdb
target remote :1234
continue
```

## Project Layout

```text
src/entry.s       AArch64 entry point
src/kernel.c      Kernel entry and CPU helpers
src/shell.c       UART driver and interactive shell
src/memory.c      Minimal memory helpers
src/string.c      Minimal string helpers
linker.ld         Kernel memory layout and entry symbol
Makefile          Build, run, debug, and clean targets
```

## Status

This is an educational, early-stage kernel. It currently provides UART
interaction but does not yet include interrupts, processes, scheduling,
filesystem support, or a complete hardware abstraction layer.
# raspi-os-kernel