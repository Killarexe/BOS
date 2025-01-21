org 0x7C00

boot:
  xor ax, ax
  xor bx, bx
  xor cx, cx
  xor dx, dx

  mov ah, 0x0E
  mov bx, boot_message
  print_message:
    mov al, [bx]
    cmp al, 0x00
    je init_driver
    int 0x10
    inc bx
    jmp print_message

speaker_control:
  ; Function to turn speaker on/off
  ; Input: AL = 1 to enable, 0 to disable
  
  push ax
  push bx
  push cx
  push dx
  
  ; Read current timer 2 value (PC speaker uses timer 2)
  mov al, 0b10000110    ; Counter 2, read/write low/high, mode 3
  out 0x43, al          ; Write to timer control port
  
  ; Set frequency (1000 Hz)
  mov ax, 1193         ; Input clock of 1.193182 MHz
  out 0x42, al         ; Write low byte
  mov al, ah
  out 0x42, al         ; Write high byte
  
  ; Read current port B value
  in al, 0x61          ; Read from port B
  
  cmp byte [esp + 10], 0   ; Check input parameter (enable/disable)
  je disable_speaker
  
  enable_speaker:
    or al, 0x03          ; Set bits 0 and 1 (enable speaker + timer)
    jmp apply_change

  disable_speaker:
    and al, 0xFC         ; Clear bits 0 and 1 (disable speaker + timer)

apply_change:
  out 0x61, al         ; Write back to port B
  
  pop dx
  pop cx
  pop bx
  pop ax
  ret

init_driver:
  jmp loop

loop:
  jmp loop

boot_message: db "MMML OS v1.0.0", 0x00

times 510-($-$$) db 0
db 0x55, 0xAA
