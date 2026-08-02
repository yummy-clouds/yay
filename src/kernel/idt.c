#include <stdint.h>
#include <stddef.h>

// --- 1. DEFINE STRUCTURES & FORWARD DECLARATIONS AT THE TOP ---

// Structure mapping the registers pushed during our asm stub execution
struct registers {
    uint32_t ds;                                      // Data segment selector
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;  // Pushed by pusha
    uint32_t int_no, err_code;                        // Pushed manually in asm stub
    uint32_t eip, cs, eflags, useresp, ss;            // Pushed automatically by CPU
};

// Declaring internal terminal print utility from kernel.c
void terminal_writestring(const char* data);

// Structure defining an IDT entry
struct idt_entry_struct {
    uint16_t base_lo;             // The lower 16 bits of the address to jump to
    uint16_t sel;                 // Kernel segment selector (0x08 for code segment)
    uint8_t  always0;             // This must always be zero
    uint8_t  flags;               // Flags (Type and Attributes)
    uint16_t base_hi;             // The upper 16 bits of the address to jump to
} __attribute__((packed));
typedef struct idt_entry_struct idt_entry_t;

// Structure defining the pointer passed to 'lidt'
struct idt_ptr_struct {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));
typedef struct idt_ptr_struct idt_ptr_t;

// Registering 256 interrupt lines
idt_entry_t idt_entries[256];
idt_ptr_t   idt_ptr;

// External assembly hooks
extern void idt_load();
extern void isr0();
extern void irq1();
void pic_remap(void); // From pic.c

// Low-level port input helper
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    asm volatile ( "inb %1, %0" : "=a"(ret) : "Nd"(port) );
    return ret;
}

// Low-level port output helper
static inline void outb_pic(uint16_t port, uint8_t val) {
    asm volatile ( "outb %0, %1" : : "a"(val), "Nd"(port) );
}

// Helper to configure a single IDT gateway slot
static void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags) {
    idt_entries[num].base_lo = base & 0xFFFF;
    idt_entries[num].base_hi = (base >> 16) & 0xFFFF;
    idt_entries[num].sel     = sel;
    idt_entries[num].always0 = 0;
    idt_entries[num].flags   = flags; 
}

// --- 2. CORE FUNCTIONS ---

// Initializer called by your kernel sequence
void init_idt() {
    idt_ptr.limit = (sizeof(idt_entry_t) * 256) - 1;
    idt_ptr.base  = (uint32_t)&idt_entries;

    // Clear the whole table array to 0 initially
    for(int i = 0; i < 256; i++) {
        idt_set_gate(i, 0, 0, 0);
    }

    // Assign Exception 0 (Division by Zero) to our Assembly ISR handler stub
    idt_set_gate(0, (uint32_t)isr0, 0x08, 0x8E);

    // Remap hardware signals out of the way of exceptions
    pic_remap();

    // Assign IDT slot 33 to our hardware Keyboard handler loop
    idt_set_gate(33, (uint32_t)irq1, 0x08, 0x8E);

    // Load the final table structure into the CPU hardware
    idt_load();
    
    // Explicitly enable interrupts on the CPU core
    asm volatile("sti");
}
// The global routing function for CPU exceptions (Make sure this exists!)
void isr_handler(struct registers regs) {
    if (regs.int_no == 0) {
        terminal_writestring("\n!!! CPU EXCEPTION 0: DIVISION BY ZERO DETECTED !!!\n");
        terminal_writestring("Kernel entering absolute halt lock state.");
        for(;;);
    }
}
// Add these declarations near your other forward declarations at the top of idt.c:
void set_command_interpreter(const char* buffer);
void clear_buffer(char* buffer, int length);

// Create a static global storage buffer for key inputs
static char input_buffer[256];
static int buffer_index = 0;

// Primitive US-Keyboard layout map (Remains unchanged)
static const char kbdus[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',  
  '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',    
    0,  'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',   0,     
 '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/',   0, '*',   0, ' '
};

// Rewrite your irq_handler function block exactly like this:
void irq_handler(struct registers regs) {
    if (regs.int_no == 33) {
        uint8_t scancode = inb(0x60);

        if (scancode & 0x80) {
            // Key release - ignored
        } else {
            char c = kbdus[scancode];
            
            if (c != 0) {
                // Handle Backspace input
                if (c == '\b') {
                    if (buffer_index > 0) {
                        buffer_index--;
                        input_buffer[buffer_index] = '\0';
                        char str[2] = {c, '\0'};
                        terminal_writestring(str); // Clean text on screen
                    }
                } 
                // Handle Enter key submit
                else if (c == '\n') {
                    input_buffer[buffer_index] = '\0'; // Null-terminate buffer string
                    
                    set_command_interpreter(input_buffer); // Ship to parser!
                    
                    clear_buffer(input_buffer, 256); // Clean slate for next command
                    buffer_index = 0;
                } 
                // Handle standard letters/numbers typing
                else {
                    if (buffer_index < 255) { // Leave room for null terminator
                        input_buffer[buffer_index] = c;
                        buffer_index++;
                        
                        char str[2] = {c, '\0'};
                        terminal_writestring(str);
                    }
                }
            }
        }
    }

    // Keep your Acknowledge EOI signals intact underneath!
    if (regs.int_no >= 40) {
        outb_pic(0xA0, 0x20); 
    }
    outb_pic(0x20, 0x20);     
}