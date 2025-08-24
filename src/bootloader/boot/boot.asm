.code16
.text
.global _start

/**********************
 * File load settings *
 **********************/
.set LOAD_SEGMENT, 0x0000
.set LOAD_OFFSET, 0x0500

start:

/****************
 * FAT12 Header *
 ****************/
jmp _start
nop

.ascii "MSWIN4.1"
BYTES_PER_SECTOR:         .word 512
SECTORS_PER_CLUSTER:      .byte 1
RESERVED_SECTORS:         .word 1
FAT_COUNT:                .byte 2
DIRECTORY_ENTRIES_COUNT:  .word 0x00E0
TOTAL_SECTORS:            .word 2880  // 2880 * 512 = 1.44MB
MEDIA_DESCRIPTOR_TYPE:    .byte 0xF0
SECTORS_PER_FAT:          .word 9
SECTORS_PER_TRACK:        .word 18
HEADS_COUNT:              .word 2
HIDDEN_SECTORS:           .long 0
LARGE_SECTOR_COUNT:       .long 0

/************************
 * Extended boot record *
 ************************/
DRIVE_NUMBER: .byte 0
.byte 0
SIGNATURE: .byte 0x29
SERIAL_NUMBER: .long 0x33370520
VOLUME_LABEL: .ascii "BOS 1.0    "
SYSTEM_ID: .ascii "FAT12   "

/**************
 * Code start *
 **************/
_start:
  // Set data segments
  mov $00, %ax
  mov %ax, %ds
  mov %ax, %es

  // Set stack (offset = 0x07C00)
  mov %ax, %ss
  mov $0x7C00, %sp

  // Fixes segment location in some BIOSes
  push %es
  pushw $.after
  retf

.after:
  // Show loading message
  mov $msg_loading, %si
  call print

  // Read drive properties
  mov %dl, (DRIVE_NUMBER)
  push %es
  mov $0x08, %ah
  int $0x13
  jc read_error
  pop %es

  // Set properties into registers
  and $0x3F, %cl
  xor %ch, %ch
  mov %cx, (SECTORS_PER_TRACK)

  inc %dh
  mov %dh, (HEADS_COUNT)

  // Calculate LBA of root directory:
  //   RESERVED_SECTORS + FAT_COUNT * SECTORS_PER_FAT
  mov (SECTORS_PER_FAT), %ax
  mov (FAT_COUNT), %bl
  xor %bh, %bh
  mul %bx
  add (RESERVED_SECTORS), %ax
  push %ax

  // Calculate size of root directory:
  // (32 * DIRECTORY_ENTRIES_COUNT) / BYTES_PER_SECTOR
  mov (DIRECTORY_ENTRIES_COUNT), %ax
  shl $0x05, %ax
  xor %dx, %dx
  divw (BYTES_PER_SECTOR)
  
  // remainder != 0 => add 1
  test %dx, %dx
  jz .read_root_dir
  inc %ax 

.read_root_dir:
  mov %al, %cl
  pop %ax
  mov (DRIVE_NUMBER), %dl
  mov $buffer, %bx
  call disk_read

  xor %bx, %bx
  mov $buffer, %di

.search_file:
  mov $file_path, %si
  mov $11, %cx
  push %di
  repe cmpsb
  pop %di
  je .found_file

  add $32, %di
  inc %bx
  cmp (DIRECTORY_ENTRIES_COUNT), %bx
  jl .search_file
  
  jmp file_not_found_error

.found_file:
  mov 26(%di), %ax
  mov %ax, (file_cluster)

  // Load file into memory
  mov (RESERVED_SECTORS), %ax
  mov $buffer, %bx
  mov (SECTORS_PER_FAT), %cl
  mov (DRIVE_NUMBER), %dl
  call disk_read

  mov $LOAD_SEGMENT, %bx
  mov %bx, %es
  mov $LOAD_OFFSET, %bx

.load_file_loop:
  // Read next cluster
  mov (file_cluster), %ax

  add $31, %ax // Hardcoded value

  mov $1, %cl
  mov (DRIVE_NUMBER), %dl
  call disk_read

  add (BYTES_PER_SECTOR), %bx

  // Calculate the location of the next cluster
  mov (file_cluster), %ax
  mov $0x03, %cx
  mul %cx
  mov $0x02, %cx
  div %cx // ax = index entry in FAT, dx = cluster mod 2

  mov $buffer, %si
  add %ax, %si
  mov %ds:(%si), %ax

  or %dx, %dx
  jz .even_cluster

.odd_cluster:
  shr $0x04, %ax
  jmp .load_file_loop_check

.even_cluster:
  and $0x0FFF, %ax

.load_file_loop_check:
  cmp $0x0FF8, %ax
  jae .load_file_end

  mov %ax, (file_cluster)
  jmp .load_file_loop

.load_file_end:
  mov (DRIVE_NUMBER), %dl

  mov $LOAD_SEGMENT, %ax
  mov %ax, %ds
  mov %ax, %es

  jmp $LOAD_SEGMENT, $LOAD_OFFSET

  jmp wait_key_and_reboot

  cli
  hlt


/*
 * Disk functions
 */

// void disk_read(LBA_address: ax, number_sectors: cl, drive_number: dl, address: es:bx)
disk_read:
  push %ax
  push %bx
  push %cx
  push %dx
  push %di

  push %cx
  call lba_to_chs
  pop %ax

  mov $0x02, %ah
  mov $0x03, %di

.retry_loop:
  pusha
  stc
  int $0x13
  jnc .read_done

  popa
  call disk_reset

  dec %di
  test %di, %di
  jnz .retry_loop

.fail_read:
  jmp read_error

.read_done:
  popa

  pop %di
  pop %dx
  pop %cx
  pop %bx
  pop %ax
  ret

// void disk_reset(drive_number: dl);
disk_reset:
  pusha
  xor %ah, %ah
  stc
  int $0x13
  jc read_error
  popa
  ret

// (sector_number: cx(0..5), cylinder: cx(6..15), head: dh) lba_to_chs(lba_address: ax);
lba_to_chs:
  push %ax
  push %dx

  xor %dx, %dx
  divw (SECTORS_PER_TRACK)

  inc %dx
  mov %dx, %cx

  xor %dx, %dx
  divw (HEADS_COUNT)

  mov %dl, %dh
  mov %al, %ch
  shl $0x06, %ah
  or %ah, %cl

  pop %ax
  mov %al, %dl
  pop %ax
  ret

/*
 * Output funcitons
 */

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

/*
 * Error handling
 */
read_error:
  mov $msg_read_failed, %si
  call print
  jmp wait_key_and_reboot

file_not_found_error:
  mov $msg_file_not_found, %si
  call print
  jmp wait_key_and_reboot

wait_key_and_reboot:
  xor %ah, %ah
  int $0x16     // Wait kay
  jmp 0xFFFF // Reboot

stop:
 cli
 hlt

msg_loading: .ascii "Loading boot file...\x0D\x0A\0"
msg_read_failed: .ascii "Read disk failed!\x0D\x0A\0"
msg_file_not_found: .ascii "LOAD.BIN file not found!\x0D\x0A\0"
file_path: .ascii "LOAD    BIN"
file_cluster: .byte 0x00

.space 510-(.-start)
.word 0xAA55

buffer:
