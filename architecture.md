# Scratch OS Architecture Specification

## 1. System Overview
- **Architecture**: x86 32-bit (IA-32) Protected Mode, Flat Memory Model (4 GB address space).
- **Target Platform**: IBM PC Compatible (QEMU / Bochs / Bare Metal).
- **Boot Protocol**: Multiboot specification compliant (`boot.asm`), loaded via GRUB.
- **Kernel Stack**: 16 KB reserved in `.bss` (`boot.asm`).

## 2. Memory & Segmentation (GDT)
Configured in `src/kernel/gdt.c` and loaded via `src/boot/gdt.asm`:
- **Pointer Structure**: `gdt_ptr` (limit: 23 bytes, base address) loaded via `lgdt`.
- **GDT Descriptors (3 entries)**:
  | Index | Selector | Description | Base | Limit | Access Byte | Granularity Byte |
  |-------|----------|-------------|------|-------|-------------|------------------|
  | 0     | `0x00`   | Null Descriptor | `0x00000000` | `0x00000000` | `0x00` | `0x00` |
  | 1     | `0x08`   | Kernel Code Segment | `0x00000000` | `0xFFFFFFFF` (4 GB) | `0x9A` | `0xCF` |
  | 2     | `0x10`   | Kernel Data Segment | `0x00000000` | `0xFFFFFFFF` (4 GB) | `0x92` | `0xCF` |
- **Segment Flush**: Far jump to `0x08:.reload_segments` reloads `CS`; data segment registers (`DS`, `ES`, `FS`, `GS`, `SS`) reloaded with `0x10`.

## 3. Interrupts & Hardware Handling (IDT & PIC)
Configured in `src/kernel/idt.c`, `src/kernel/pic.c`, and `src/boot/idt.asm`:
- **IDT**: 256 gates (`idt_entries[256]`, `idt_ptr`) loaded via `lidt`.
- **8259 PIC Remapping**:
  - Master PIC: Command port `0x20`, Data port `0x21` -> Vector offset `32` (`0x20`).
  - Slave PIC: Command port `0xA0`, Data port `0xA1` -> Vector offset `40` (`0x28`).
  - Cascade: Master IRQ 2 connected to Slave IRQ 2 (`0x04` / `0x02`), 8086 mode enabled.
- **Configured Interrupt Gates**:
  - `ISR 0` (Vector 0): CPU Exception 0 - Division by Zero (`isr0` stub in `idt.asm`).
  - `IRQ 0` (Vector 32): Programmable Interval Timer (PIT) at 100 Hz.
  - `IRQ 1` (Vector 33): PS/2 Keyboard controller (`irq1` stub in `idt.asm`).

## 4. Input & Interactive Shell Subsystem
- **Keyboard Driver** (`src/kernel/idt.c`):
  - Controller port `0x60` (data read).
  - Scan Code Set 1 translation table (`kbdus[128]`).
  - 256-byte input buffer (`input_buffer[256]`, `buffer_index`) supporting typing, backspace (`\b`), and enter (`\n`).
- **Command Interpreter** (`src/kernel/shell.c`):
  - Commands: `help` (menu), `clear` (reset screen), `about` (system info), `off` (ACPI/QEMU shutdown via ports `0xB004`, `0x604`, `0x4004`).
- **String Primitives** (`src/kernel/string.c`):
  - `strlen(const char* str)`: String length.
  - `strcmp(const char* s1, const char* s2)`: Exact string comparison.
  - `clear_buffer(char* buffer, int length)`: Memory zeroing utility.

## 5. Video & Display Architecture
The display pipeline is evolving from VGA Text Mode to Mode 13h with software font rendering:
- **VGA Text Mode (Legacy)** (`src/kernel/kernel.c`):
  - Memory buffer: `0xB8000` (80 columns × 25 rows, 16-bit `[attribute:character]` entries).
  - Hardware cursor: Controlled via CRT Controller Index `0x3D4` and Data `0x3D5` (registers `0x0E`, `0x0F`).
  - Output routines: `terminal_initialize`, `terminal_putchar`, `terminal_writestring`, `terminal_scroll`.
- **VGA Mode 13h (Graphics Subsystem)**:
  - Resolution: 320 × 200 pixels, 256 indexed colors (1 byte per pixel).
  - Linear Framebuffer: `0xA0000` (64,000 bytes total, offset = $y \times 320 + x$).
  - I/O Register Setup: VGA Sequencer (`0x3C4`/`0x3C5`), CRT Controller (`0x3D4`/`0x3D5`), Graphics Controller (`0x3CE`/`0x3CF`), Attribute Controller (`0x3C0`).
  - Drawing Primitives: `draw_pixel(x, y, color)`, `clear_screen_graphics(color)`, `draw_rectangle(x, y, w, h, color)`.
- **Graphical Font Engine (Option A - Core Target)**:
  - **Bitmap Font Table**: Compact 8×8 bitmask glyph array representing ASCII alphanumeric and punctuation characters.
  - **Font Renderer**:
    - `graphics_draw_char(int x, int y, char c, uint8_t color)`: Renders glyphs by testing bits in the bitmap and calling `draw_pixel`.
    - `graphics_print(int x, int y, const char* str, uint8_t color)`: Iterates strings with auto-advancing X/Y coordinates.
  - **Graphical Shell Integration**: Emulates terminal state (cursor X/Y, scrolling 320x200 pixel rows, visual backspace box erasing) to host the interactive shell on `0xA0000`.

## 6. Directory Structure
```
yukti/
├── Makefile              # Build targets and compiler flags (-m32, -nostdlib)
├── linker.ld             # Linker script placing kernel at 1 MB (0x100000)
├── architecture.md       # Hardware and subsystem architectural specification
├── phases.md             # Project milestones and implementation phases
├── src/
│   ├── boot/
│   │   ├── boot.asm      # Multiboot header, kernel stack, _start entry
│   │   ├── gdt.asm       # GDT reload (lgdt + far jump)
│   │   └── idt.asm       # Low-level interrupt stubs (isr0, irq1)
│   ├── kernel/
│   │   ├── kernel.c      # Kernel entry point and VGA text mode driver
│   │   ├── gdt.c         # GDT table setup (Code, Data, Null descriptors)
│   │   ├── idt.c         # IDT initialization, ISR dispatcher, keyboard handler
│   │   ├── pic.c         # 8259 PIC initialization and remapping
│   │   ├── shell.c       # Command interpreter (help, clear, about, off)
│   │   └── string.c      # Minimal libc string functions
│   └── drivers/          # Hardware device drivers (video, timer, keyboard)
```
