.code32

// void __attribute__((cdecl)) GDT_load(GDTDescriptor* descriptor, uint16_t code_segment, uint16_t data_segment);
.globl GDT_load
GDT_load:
  // make new call frame
  push %ebp
  mov %esp, %ebp
  
  // load gdt
  mov 8(%ebp), %eax
  lgdt (%eax)

  // reload code segment
  mov 12(%ebp), %eax
  push %eax
  push $.reload_cs
  lret

  .reload_cs:
    // reload data segments
    mov 16(%ebp), %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs
    mov %ax, %ss

    // restore old call frame
    mov %ebp, %esp
    pop %ebp
    ret
