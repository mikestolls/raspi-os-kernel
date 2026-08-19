# Raspberry Pi Bare-Metal Kernel

A freestanding AArch64 kernel for the Raspberry Pi 3B. The linker places the
boot entry and kernel image at `0x80000`; the entry code starts CPU 0, parks
other CPUs, clears `.bss`, sets the stack to `0x80000`, and calls
`kernel_main`.

## Hardware And Console

The implementation assumes the Raspberry Pi 3 peripheral MMIO base
`0x3F000000` and builds for the Cortex-A53. It initializes the PL011 UART0 at
115200 baud, 8-bit words, with FIFOs enabled, assuming a 48 MHz UART reference
clock. The code does not configure GPIO pin multiplexing, so a physical-board
setup must already route the PL011 UART to the required pins.

The console layer compiles and links both PL011 UART0 and the BCM auxiliary
UART1, then probes and initializes them at runtime. Output is broadcast to
every active console. Input is selected by driver priority: UART0 has priority
`0` and UART1 has priority `-1`, so UART0 is currently the primary input.
Console input is non-blocking. `qemu-system-aarch64 -M raspi3b` is the
supported emulator setup.

After initialization, the kernel runs an interactive shell. It displays a
banner and `> ` prompt, echoes input, accepts carriage return or newline,
handles backspace and Delete, and stores at most 63 characters plus a null
terminator. ANSI escape sequences select a visible blinking bar cursor.

Commands:

```text
help
clear
```

`help` lists the commands, `clear` clears and homes an ANSI-compatible
terminal, and any other non-empty command reports an error.

## Requirements

Install these tools on `PATH`:

- `aarch64-linux-gnu-gcc`
- `aarch64-linux-gnu-ld`
- `aarch64-linux-gnu-objcopy`
- `make`
- `qemu-system-aarch64` for `run` or `debug`

## Build

The default mode is `debug`, using `-O0 -g`; release mode uses `-O3` without
debug symbols. Both are freestanding builds with `-nostdlib` and
`-nostartfiles`.

Object files are stored under `obj/<mode>`. The Makefile creates that
mode-specific directory before compiling, and places ELF and raw image
artifacts under `build/<mode>`.

```sh
make
```

This produces `build/debug/kernel8.elf` and `build/debug/kernel8.img`. Build a
release image with:

```sh
make release
```

Release artifacts are `build/release/kernel8.elf` and
`build/release/kernel8.img`. Remove all generated object and build files with:

```sh
make clean
```

## Run In QEMU

Run the current build mode (debug by default) with terminal serial I/O:

```sh
make run
```

This starts `qemu-system-aarch64 -M raspi3b` with
`build/debug/kernel8.img`, `-serial null`, and `-serial stdio`. Stop QEMU with
`Ctrl-C`. To run the release image, use:

```sh
make MODE=release run
```

## Bare-Metal Caveats

`linker.ld` places `.text` in a read/execute ELF load segment, `.rodata` in a
read-only segment, and `.data` plus `.bss` in a read/write segment. These ELF
permissions are not enforced by the processor until the kernel enables the
MMU and configures page tables.

On a physical Raspberry Pi, GPIO pin multiplexing must also be configured to
route the selected UART signals to the required pins. The kernel does not
configure that GPIO muxing.

## Developer Workflow

```sh
make debug
```

`debug` rebuilds the debug image, then runs:

```sh
qemu-system-aarch64 -M raspi3b \
	-kernel build/debug/kernel8.elf \
	-serial stdio \
	-serial telnet:127.0.0.1:4222,server,nowait
```

This provides QEMU serial I/O on standard input/output and a telnet serial
server at `127.0.0.1:4222`. Output is sent to both active consoles. UART0 is
the primary input because its priority (`0`) is higher than UART1's (`-1`);
`console_init` selects the highest-priority initialized driver with a `getc`
operation. It does not start paused or enable a GDB stub. Connect to the
telnet serial server with a telnet client if needed.

VS Code tasks `Start QEMU GDB Server` and `Build and Debug QEMU` both run
`make debug`. The checked-in `Debug Kernel (AArch64)` launch configuration uses
`/usr/bin/gdb-multiarch` and attempts to attach to `localhost:1234`; that
connection is not provided by the current `make debug` command.

## Project Layout

```text
src/entry.s                    AArch64 boot entry and BSS initialization
src/kernel.c                   Kernel entry point
src/shell.c                    Interactive shell
src/drivers/console/console.c  Console selection and dispatch
src/drivers/console/console_uart0.c  PL011 UART0 console
src/drivers/console/console_uart1.c  BCM auxiliary UART1 console
src/drivers/console/console_fb.c     Empty framebuffer console placeholder
src/drivers/mailbox.c                Empty mailbox driver placeholder
src/memory.c                   Minimal memory helpers
src/string.c                   Minimal string helpers
linker.ld                      Kernel memory layout and entry symbol
Makefile                       Build, QEMU, and cleanup targets
```

## Current Scope

The kernel has no interrupt handling, process or scheduling support,
filesystem, framebuffer console implementation, or complete hardware
abstraction layer. The checked-in VS Code launch configuration expects a GDB
server at `localhost:1234`, but the current `make debug` target does not start
one; its telnet server listens on `127.0.0.1:4222` instead.