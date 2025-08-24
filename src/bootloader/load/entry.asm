.code16
.section .entry, "ax", @progbits

.extern __bss_start
.extern __end

.extern start

.set KEYBORD_CONTROLLER_DATA_PORT, 0x60
.set KEYBORD_CONTROLLER_COMMAND_PORT, 0x64
.set KEYBORD_CONTROLLER_READ_CONTROL_OUTPUT_PORT, 0xD0
.set KEYBORD_CONTROLLER_WRITE_CONTROL_OUTPUT_PORT, 0xD1

.set KEYBORD_CONTROLLER_DISABLE_KEYBOARD, 0xAD
.set KEYBORD_CONTROLLER_ENABLE_KEYBORD, 0xAE

.globl entry
entry:
  mov %dl, (boot_drive)

  mov %ds, %ax
  mov %ax, %ss
  mov $0xFFF0, %sp
  mov %sp, %bp

  mov $msg_jumping, %si
  call print

  call A20_enable

  cli
  // Load GDT & enable protected mode
  lgdt (GDT_description)
  mov %cr0, %eax
  or $1, %al
  mov %eax, %cr0

  jmp $0x08, $protected_mode


A20_enable:
  call A20_wait_input
  mov KEYBORD_CONTROLLER_DISABLE_KEYBOARD, %al
  out %al, $KEYBORD_CONTROLLER_COMMAND_PORT

  call A20_wait_input
  mov KEYBORD_CONTROLLER_READ_CONTROL_OUTPUT_PORT, %al
  out %al, $KEYBORD_CONTROLLER_COMMAND_PORT

  call A20_wait_output
  in $KEYBORD_CONTROLLER_READ_CONTROL_OUTPUT_PORT, %al
  push %eax

  call A20_wait_input
  mov KEYBORD_CONTROLLER_WRITE_CONTROL_OUTPUT_PORT, %al
  out %al, $KEYBORD_CONTROLLER_COMMAND_PORT

  call A20_wait_input
  pop %eax
  or $2, %al
  out %al, $KEYBORD_CONTROLLER_DATA_PORT
  
  call A20_wait_input
  mov KEYBORD_CONTROLLER_ENABLE_KEYBORD, %al
  out %al, $KEYBORD_CONTROLLER_COMMAND_PORT

  call A20_wait_input
  ret

A20_wait_input:
  in $KEYBORD_CONTROLLER_COMMAND_PORT, %al
  test $2, %al
  jnz A20_wait_input
  ret

A20_wait_output:
  in $KEYBORD_CONTROLLER_COMMAND_PORT, %al
  test $1, %al
  jnz A20_wait_output
  ret

// void print(str: ds:si)
print:
  push %si
  push %ax
  push %bx

  .print_loop:
    lodsb
    or %al, %al
    jz .print_done

    mov $0x0E, %ah
    xor %bh, %bh
    int $0x10

    jmp .print_loop

  .print_done:
    pop %bx
    pop %ax
    pop %si
    ret


.code32
protected_mode:
  mov $0x10, %ax
  mov %ax, %ss
  mov %ax, %ds

  mov $__bss_start, %edi
  mov $__end, %ecx
  sub %edi, %ecx
  xor %al, %al
  cld
  rep stosb

  xor %edx, %edx
  mov (boot_drive), %dl
  push %edx

  call start

  cli
  hlt

.code16

msg_jumping: .ascii "Jumping to 32-bit protected mode...\x0D\x0A\0"

GDT:
  .long 0x00000000
  .long 0x00000000
  
  // 32-bit Code segment (0x00000 - 0xFFFFF)
  .word 0xFFFF
  .word 0x0000
  .byte 0x00
  .byte 0b10011010 // Access (present, ring 0, code segment, executable, direction 0, readable)
  .byte 0b11001111 // 32-bit
  .byte 0x00

  // 32-bit Data segment (0x00000 - 0xFFFFF)
  .word 0xFFFF
  .word 0x0000
  .byte 0x00
  .byte 0b10010010 // Access (present, ring 0, data segment, executable, direction 0, writeable)
  .byte 0b11001111 // 32-bit
  .byte 0x00

  // 16-bit Code segment (0x00000 - 0xFFFFF)
  .word 0xFFFF
  .word 0x0000
  .byte 0x00
  .byte 0b10011010 // Access (present, ring 0, code segment, executable, direction 0, readable)
  .byte 0b00001111 // 16-bit
  .byte 0x00
  
  // 16-bit Data segment (0x00000 - 0xFFFFF)
  .word 0xFFFF
  .word 0x0000
  .byte 0x00
  .byte 0b10010010 // Access (present, ring 0, data segment, executable, direction 0, writeable)
  .byte 0b00001111 // 16-bit
  .byte 0x00

GDT_description:
  .word (GDT_description - GDT)
  .long GDT

boot_drive:
  .byte 0x00
