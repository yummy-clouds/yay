#include <stdint.h>

#define PIC1_COMMAND 0x20
#define PIC1_DATA    0x21
#define PIC2_COMMAND 0xA0
#define PIC2_DATA    0xA1

#define ICW1_INIT    0x10
#define ICW1_ICW4    0x01

// Low level function to write a byte out to an I/O port
static inline void outb(uint16_t port, uint8_t val) {
    asm volatile ( "outb %0, %1" : : "a"(val), "Nd"(port) );
}

// Low level function to read a byte from an I/O port (used for tiny delay cycles)
static inline void io_wait(void) {
    asm volatile ( "outb %%al, $0x80" : : );
}

void pic_remap(void) {
    // Save current masks
    uint8_t a1 = ((volatile uint8_t)PIC1_DATA);
    uint8_t a2 = ((volatile uint8_t)PIC2_DATA);

    // Start initialization sequence (Cascade mode)
    outb(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4);
    io_wait();
    outb(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4);
    io_wait();

    // Map Master PIC to Vector 32 (0x20) and Slave PIC to Vector 40 (0x28)
    outb(PIC1_DATA, 0x20);
    io_wait();
    outb(PIC2_DATA, 0x28);
    io_wait();

    // Tell Master PIC that there is a slave PIC at IRQ2 (0x04)
    outb(PIC1_DATA, 0x04);
    io_wait();
    // Tell Slave PIC its cascade identity (0x02)
    outb(PIC2_DATA, 0x02);
    io_wait();

    // Set 8086 mode
    outb(PIC1_DATA, ICW1_ICW4);
    io_wait();
    outb(PIC2_DATA, ICW1_ICW4);
    io_wait();

    // Restore saved masks
    outb(PIC1_DATA, a1);
    outb(PIC2_DATA, a2);
}