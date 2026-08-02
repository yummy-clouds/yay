global gdt_flush
extern gdt_ptr

gdt_flush:
    lgdt [gdt_ptr]        ; Load the GDT pointer into the CPU register
    
    ; Perform a far jump to reload our new Code Segment register (0x08)
    jmp 0x08:.reload_segments

.reload_segments:
    ; Reload all the Data Segment registers with our data segment selector (0x10)
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    ret