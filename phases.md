# Scratch OS Development Phases

## Phase 1: Bootloader & CPU Foundation (Completed)
- [x] Multiboot specification header and 16 KB kernel stack setup (`src/boot/boot.asm`).
- [x] Flat-model Global Descriptor Table (GDT) with 4 GB code and data segments (`src/kernel/gdt.c`, `src/boot/gdt.asm`).
- [x] Interrupt Descriptor Table (IDT) configuration with 256 gates (`src/kernel/idt.c`, `src/boot/idt.asm`).
- [x] 8259 PIC remapping to hardware IRQ vectors 32–47 (`src/kernel/pic.c`).
- [x] CPU exception handler hook (ISR 0 divide-by-zero).

## Phase 2: VGA Text Console & Interactive Shell (Completed)
- [x] VGA Text Mode (80x25) memory buffer driver at `0xB8000` (`src/kernel/kernel.c`).
- [x] Hardware cursor positioning via ports `0x3D4` and `0x3D5`.
- [x] Text scrolling, newline (`\n`), and backspace (`\b`) support.
- [x] PS/2 keyboard IRQ 1 handler (Vector 33) with Scan Code Set 1 translation table.
- [x] Interactive terminal shell (`src/kernel/shell.c`) with `help`, `clear`, `about`, and ACPI `off` commands.
- [x] Minimal string library (`strlen`, `strcmp`, `clear_buffer` in `src/kernel/string.c`).

## Phase 3: Hardware Timer & Timekeeping (Completed)
- [x] PIT (Programmable Interval Timer) channel 0 initialized at 100 Hz on IRQ 0 (Vector 32).
- [x] Global tick counter for timing and tick-based `sleep(ms)` delay routine.
- [x] Visual boot loading bar.

## Phase 4: VGA Mode 13h Transition (Current State)
- [x] Direct hardware register switching to Mode 13h (320x200, 256 colors).
- [x] Direct linear framebuffer rendering at `0xA0000`.
- [x] Basic 2D graphics primitives: `draw_pixel`, `clear_screen_graphics`, `draw_rectangle`.
- [!] **Identified Problem**: Entering Mode 13h disabled native VGA text-mode character generation, breaking the interactive shell and keyboard visual feedback.

## Phase 5: Graphical Font Engine & Text Rendering Core (Current Focus - Option A)
- [ ] **Bitmap Font Array**:
  - Implement full 8x8 bitmap font array covering ASCII alphanumeric characters and common symbols.
- [ ] **Pixel Font Renderer**:
  - Implement `graphics_draw_char(int x, int y, char c, uint8_t color)` to unpack glyph bitmasks into pixels.
  - Implement `graphics_print(int x, int y, const char* str, uint8_t color)` for drawing strings pixel-by-pixel.
- [ ] **Graphical Terminal Emulation**:
  - Track virtual cursor position (`cursor_x`, `cursor_y`), character spacing, and line height.
  - Implement newline wrapping and graphical screen scrolling (row shifting at `0xA0000`).
  - Implement graphical backspace erasing (clearing glyph bounding box to background color).
- [ ] **Shell & Keyboard Re-Integration**:
  - Reconnect the PS/2 keyboard input buffer and prompt (`scratch-os> `) to render via `graphics_print`.
  - Restore interactive command execution (`help`, `clear`, `about`, `off`) visually inside Mode 13h.

## Phase 6: Memory Management & Advanced Features (Future Roadmap)
- [ ] Physical Memory Manager (Bitmap page frame allocator).
- [ ] Virtual Memory & Paging (Page Directory and Page Tables).
- [ ] Kernel Heap Allocator (`kmalloc`, `kfree`).
- [ ] Double buffering / VSync support to prevent screen tearing.
- [ ] Preemptive multitasking and user-mode tasks.
