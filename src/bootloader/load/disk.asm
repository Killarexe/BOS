.macro enter_real_mode
  .code32
  jmp $0x18, $1f
  
  .code16
  1:
    mov %cr0, %eax
    and $0xFE, %al
    mov %eax, %cr0

    jmp $0x00, $2f

  2:
    mov $0x00, %ax
    mov %ax, %ds
    mov %ax, %ss

    sti
.endm

.macro enter_protected_mode
  cli

  mov %cr0, %eax
  or $0x01, %al
  mov %eax, %cr0

  jmp $0x08, $1f

  .code32
  1:
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %ss
.endm

.macro linear_to_segment_offset linear_addr, target_seg, reg32, reg16
    mov \linear_addr, \reg32
    shr $4, \reg32          
    mov \reg16, \target_seg 
    mov \linear_addr, \reg32
    and $0x0F, \reg32        
.endm


.globl disk_get_drive_settings
disk_get_drive_settings:
  .code32
  
  push %ebp
  mov %esp, %ebp

  enter_real_mode
  .code16

  push %es
  push %bx
  push %esi
  push %di

  // Call BIOS interrupt 0x13
  mov 8(%bp), %dl // Disk
  mov $0x08, %ah
  mov $0x00, %di
  mov %di, %es
  stc
  int $0x13

  // Return bool value
  mov $0x01, %eax
  sbb $0x00, %eax

  // Drive type from bl
  linear_to_segment_offset 12(%bp), %es, %esi, %si
  mov %bl, %es:(%si)
  
  // Cylinders
  mov %ch, %bl
  mov %cl, %bh
  shr $0x06, %bh
  inc %bx

  linear_to_segment_offset 16(%bp), %es, %esi, %si
  mov %bx, %es:(%si)

  // Sectors
  xor %ch, %ch
  and $0x3F, %cl

  linear_to_segment_offset 20(%bp), %es, %esi, %si
  mov %cx, %es:(%si)

  // Heads
  mov %dh, %cl
  inc %cx

  linear_to_segment_offset 24(%bp), %es, %esi, %si
  mov %cx, %es:(%si)

  pop %di
  pop %esi
  pop %bx
  pop %es

  push %eax

  enter_protected_mode
  .code32

  pop %eax

  mov %ebp, %esp
  pop %ebp
  ret

.globl disk_reset
disk_reset:
  push %ebp
  mov %esp, %ebp

  enter_real_mode
  .code16

  mov $0x00, %ah
  mov 8(%bp), %dl
  stc
  int $0x13

  mov $0x01, %eax
  sbb $0x00, %eax

  push %eax

  enter_protected_mode
  .code32

  pop %eax

  mov %ebp, %esp
  pop %ebp
  ret

.globl disk_read_raw
disk_read_raw:
  push %ebp
  mov %esp, %ebp

  enter_real_mode
  .code16

  push %ebx
  push %es

  mov 8(%bp), %dl   # DL = drive
  mov 12(%bp), %ch  # CH = cylinder (low)
  mov 13(%bp), %cl
  shl $0x06, %cl

  mov 16(%bp), %al  
  and $0x3F, %al
  or %al, %cl # CL = sector + cylinder (high)

  mov 20(%bp), %dh  # DH = head
  mov 24(%bp), %al  # AL = count

  linear_to_segment_offset 28(%bp), %es, %ebx, %bx

  mov $0x02, %ah
  stc
  int $0x13  # Call int 0x13

  mov $0x01, %eax
  sbb $0x00, %eax   # Bool return value

  pop %es
  pop %ebx

  push %eax

  enter_protected_mode
  .code32

  pop %eax

  mov %ebp, %esp
  pop %ebp
  ret
