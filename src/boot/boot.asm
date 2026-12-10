bits 32

section .multiboot
	align 4
	dd 0x1BADB002              ; Multiboot magic number
	dd 0x00                    ; Flags
	dd -(0x1BADB002 + 0x00)    ; Checksum: magic + flags + checksum = 0

section .text
global start
extern kernel_main

start:
	cli                        ; Disable interrupts during early setup
	mov esp, stack_top         ; Initialize the 32-bit call stack pointer
	call kernel_main           ; Jump into C kernel

.hang:
	hlt                        ; Halt CPU if kernel_main ever returns
	jmp .hang                  ; Safe infinite halt loop

section .bss
align 16
stack_bottom:
	resb 16384                 ; Allocate 16 KB dedicated kernel stack
stack_top:
