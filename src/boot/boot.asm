bits 32                             ; Tell NASM to generate 32-bit x86 Protected Mode instructions

section .multiboot                  ; Put the Multiboot header in its own section at the start of binary
	align 4                         ; Multiboot spec requires the header to be 4-byte aligned
	dd 0x1BADB002                   ; Magic number so GRUB/QEMU recognizes this as a Multiboot kernel
	dd 0x00                         ; Flags = 0 (no extra bootloader features requested)
	dd -(0x1BADB002 + 0x00)         ; Checksum: magic + flags + checksum must equal 0

section .text                       ; Start of executable machine code section
global start                        ; Export `start` symbol so the linker knows where execution begins
extern kernel_main                  ; Declare `kernel_main` as defined externally in C (main.c)

start:                              ; Bootloader jumps here first in 32-bit Protected Mode
	cli                             ; Disable maskable hardware interrupts until IDT is ready
	mov esp, stack_top              ; Point stack register ESP to the top of our 16 KB stack (grows down)
	call kernel_main                ; Call the C kernel entry function `kernel_main()`

.hang:                              ; Fallback safety loop if `kernel_main` ever returns
	hlt                             ; Put CPU into low-power halt state until next interrupt
	jmp .hang                       ; Jump back to `.hang` forever so CPU never executes garbage RAM

section .bss                        ; Uninitialized data section (takes 0 bytes on disk, zeroed in RAM)
align 16                            ; Align the stack to a 16-byte boundary as required by System V ABI
stack_bottom:                       ; Lowest memory address of our kernel stack
	resb 16384                      ; Reserve 16,384 bytes (16 KB) of RAM for the kernel stack
stack_top:                          ; Highest memory address of the stack (ESP starts here)
