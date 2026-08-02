#include <stdint.h>

// Forward declarations of terminal utilities from kernel.c
void terminal_writestring(const char* data);
void terminal_initialize(void);

// External string utilities from string.c
int strcmp(const char* s1, const char* s2);

// Low level function to write a 16-bit word out to an I/O port
static inline void outw(uint16_t port, uint16_t val) {
    asm volatile ( "outw %0, %1" : : "a"(val), "Nd"(port) );
}

// Main parsing center
void set_command_interpreter(const char* buffer) {
    // 1. If buffer is empty, just print a newline prompt
    if (strcmp(buffer, "") == 0) {
        terminal_writestring("\nscratch-os> ");
        return;
    }

    // 2. Help Command
    if (strcmp(buffer, "help") == 0) {
        terminal_writestring("\nAvailable commands:\n");
        terminal_writestring("  help   - Show this command log menu\n");
        terminal_writestring("  clear  - Wipe the console screen clear\n");
        terminal_writestring("  about  - View OS architecture details\n");
        terminal_writestring("  off    - Power down the machine cleanly\n");
    } 
    // 3. Clear Command
    else if (strcmp(buffer, "clear") == 0) {
        terminal_initialize();
    } 
    // 4. About Command
    else if (strcmp(buffer, "about") == 0) {
        terminal_writestring("\nScratch OS [Version 0.0.2 Prototype]\n");
        terminal_writestring("Built safely in 32-Bit Flat Memory Protected Mode.\n");
    } 
    // 5. Off (Shutdown) Command
    else if (strcmp(buffer, "off") == 0) {
        terminal_writestring("\nShutting down system safely...\n");
        
        // QEMU ACPI Shutdown Signals
        // Sends the power-off sequence to the virtual power management chips
        outw(0xB004, 0x2000); // Older QEMU versions
        outw(0x604, 0x2000);  // Newer QEMU versions / Bochs
        outw(0x4004, 0x3400); // VirtualBox fallback
        
        // If the hardware power-off fails, fall back to a safe infinite CPU halt loop
        terminal_writestring("Shutdown failed or not supported on this hardware.\n");
        terminal_writestring("System halted safely.");
        while(1) {
            asm volatile("cli; hlt");
        }
    }
    // 6. Unknown Command Catch
    else {
        terminal_writestring("\nCommand not found: '");
        terminal_writestring(buffer);
        terminal_writestring("'. Type 'help' for options.\n");
    }

    // Print prompt for the next entry (if we didn't clear or shut down)
    if (strcmp(buffer, "clear") != 0 && strcmp(buffer, "off") != 0) {
        terminal_writestring("scratch-os> ");
    }
}