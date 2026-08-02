#include <stddef.h>
#include <stdint.h>

// VGA Text Mode Dimensions
const size_t VGA_WIDTH = 80;
const size_t VGA_HEIGHT = 25;

// Terminal State Tracking
size_t terminal_row;
size_t terminal_column;
uint8_t terminal_color;
volatile uint16_t* terminal_buffer;

// Forward declarations for GDT and IDT setup routines
void init_gdt(void);
void init_idt(void);

// Helper to combine character and color into a single 16-bit value
static inline uint16_t vga_entry(unsigned char uc, uint8_t color) {
    return (uint16_t) uc | (uint16_t) color << 8;
}

// Helper function to talk directly to VGA hardware cursor controller ports
void update_cursor(int x, int y) {
    uint16_t pos = y * VGA_WIDTH + x;

    // Send command to the VGA Controller CRT Index Register (0x3D4)
    // 0x0F tells the chip we are setting the lower byte of the cursor offset
    asm volatile("outb %0, %1" : : "a"((uint8_t)0x0F), "Nd"((uint16_t)0x3D4));
    asm volatile("outb %0, %1" : : "a"((uint8_t)(pos & 0xFF)), "Nd"((uint16_t)0x3D5));

    // 0x0E tells the chip we are setting the higher byte of the cursor offset
    asm volatile("outb %0, %1" : : "a"((uint8_t)0x0E), "Nd"((uint16_t)0x3D4));
    asm volatile("outb %0, %1" : : "a"((uint8_t)((pos >> 8) & 0xFF)), "Nd"((uint16_t)0x3D5));
}

// Initialize the terminal screen parameters and clear it
void terminal_initialize(void) {
    terminal_row = 0;
    terminal_column = 0;
    terminal_color = 0x07; // Light grey text on black background
    terminal_buffer = (volatile uint16_t*) 0xB8000;
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            terminal_buffer[y * VGA_WIDTH + x] = vga_entry(' ', terminal_color);
        }
    }
    update_cursor(terminal_column, terminal_row); // Sync hardware cursor position
}

// Function to handle scrolling when text hits the bottom row
void terminal_scroll(void) {
    for (size_t y = 1; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            terminal_buffer[(y - 1) * VGA_WIDTH + x] = terminal_buffer[y * VGA_WIDTH + x];
        }
    }
    size_t last_row_start = (VGA_HEIGHT - 1) * VGA_WIDTH;
    for (size_t x = 0; x < VGA_WIDTH; x++) {
        terminal_buffer[last_row_start + x] = vga_entry(' ', terminal_color);
    }
    terminal_row = VGA_HEIGHT - 1;
    terminal_column = 0;
    update_cursor(terminal_column, terminal_row); // Sync hardware cursor position
}

// Put a single character at a specific coordinate (Must be defined before terminal_putchar)
void terminal_putentryat(char c, uint8_t color, size_t x, size_t y) {
    const size_t index = y * VGA_WIDTH + x;
    terminal_buffer[index] = vga_entry(c, color);
}

// Write a character and automatically handle newlines, backspaces, wrapping, and scrolling
void terminal_putchar(char c) {
    // Handle Backspace structural code
    if (c == '\b') {
        if (terminal_column > 0) {
            terminal_column--;
        } else if (terminal_row > 0) {
            terminal_row--;
            terminal_column = VGA_WIDTH - 1;
        }
        terminal_putentryat(' ', terminal_color, terminal_column, terminal_row);
        update_cursor(terminal_column, terminal_row);
        return;
    }

    // Handle Newline structural code
    if (c == '\n') {
        terminal_column = 0;
        if (++terminal_row == VGA_HEIGHT) {
            terminal_scroll();
        }
        update_cursor(terminal_column, terminal_row);
        return;
    }

    // Regular Printable Character Execution
    terminal_putentryat(c, terminal_color, terminal_column, terminal_row);
    if (++terminal_column == VGA_WIDTH) {
        terminal_column = 0;
        if (++terminal_row == VGA_HEIGHT) {
            terminal_scroll();
        }
    }
    update_cursor(terminal_column, terminal_row);
}

// Write a null-terminated string block
void terminal_writestring(const char* data) {
    for (size_t i = 0; data[i] != '\0'; i++) {
        terminal_putchar(data[i]);
    }
}

// Main execution entrypoint called directly from boot.asm
void kernel_main(void) {
    terminal_initialize();
    terminal_writestring("Scratch OS Console Driver Initialized.\n");
    
    init_gdt();
    terminal_writestring("GDT safely loaded into CPU!\n");
    
    init_idt();
    terminal_writestring("IDT & PIC Active! Interrupt handlers open.\n\n");

    terminal_writestring("Welcome to your Kernel Shell!\n");
    terminal_writestring("scratch-os> "); // Initial Shell Prompt!
    
    while(1) {
        asm volatile("hlt");
    }
}