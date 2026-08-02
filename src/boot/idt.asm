global idt_load
extern idt_ptr

idt_load:
    lidt [idt_ptr]        ; Load the IDT pointer into the CPU register
    ret

; Define a generic Interrupt Service Routine (ISR) for CPU Exception 0 (Division by zero)
global isr0
extern isr_handler

isr0:
    cli                 ; Disable interrupts completely during handling
    push byte 0         ; Push a dummy error code (since ISR 0 doesn't create one)
    push byte 0         ; Push the interrupt number (0)
    jmp isr_common_stub

; Common stub that saves CPU state and calls our C code
isr_common_stub:
    pusha               ; Pushes edi, esi, ebp, esp, ebx, edx, ecx, eax

    mov ax, ds          ; Lower 16-bits of eax = ds
    push eax            ; Save the data segment descriptor

    mov ax, 0x10        ; Load the kernel data segment descriptor
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    call isr_handler    ; Jump directly into our C handler code

    pop eax             ; Reload the original data segment descriptor
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    popa                ; Pops edi, esi, ebp, etc.
    add esp, 8          ; Cleans up the pushed error code and ISR number
    sti                 ; Re-enable interrupts
    iret                ; Special return instruction from interrupt

global irq1
extern irq_handler

irq1:
    cli
    push byte 0         ; Dummy error code
    push byte 33        ; Interrupt entry 33 (IRQ 1)
    jmp irq_common_stub

irq_common_stub:
    pusha
    mov ax, ds
    push eax

    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    call irq_handler    ; Route to our new hardware interrupt handler

    pop eax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    popa
    add esp, 8
    sti
    iret