bits 32

section .text

; ---------------------------------------------------------------------------
; GDT Flush: Loads the new GDT and performs a far jump to reload CS (0x08)
; and data segment registers (0x10).
; Prototype: void gdt_flush(uint32_t gdt_ptr);
; ---------------------------------------------------------------------------
global gdt_flush
gdt_flush:
	mov eax, [esp + 4]         ; Get pointer to gdt_ptr struct
	lgdt [eax]                 ; Load new GDT into GDTR register

	mov ax, 0x10               ; 0x10 is the offset of Kernel Data Segment
	mov ds, ax
	mov es, ax
	mov fs, ax
	mov gs, ax
	mov ss, ax
	jmp 0x08:.flush            ; Far jump to reload CS with 0x08 (Kernel Code Segment)
.flush:
	ret

; ---------------------------------------------------------------------------
; IDT Load: Loads the Interrupt Descriptor Table into the IDTR register.
; Prototype: void idt_load(uint32_t idt_ptr);
; ---------------------------------------------------------------------------
global idt_load
idt_load:
	mov eax, [esp + 4]         ; Get pointer to idt_ptr struct
	lidt [eax]                 ; Load new IDT into IDTR register
	ret

; ---------------------------------------------------------------------------
; Macros for CPU Exception ISRs (0 - 31)
; ---------------------------------------------------------------------------
%macro ISR_NOERRCODE 1
global isr%1
isr%1:
	push dword 0               ; Dummy error code
	push dword %1              ; Interrupt number
	jmp isr_common_stub
%endmacro

%macro ISR_ERRCODE 1
global isr%1
isr%1:
	; CPU already pushed error code
	push dword %1              ; Interrupt number
	jmp isr_common_stub
%endmacro

; Hardware IRQ macro (remapped to IDT entries 32 - 47)
%macro IRQ 2
global irq%1
irq%1:
	push dword 0               ; Dummy error code
	push dword %2              ; Remapped IDT vector number (32 + IRQ)
	jmp irq_common_stub
%endmacro

; CPU Exceptions 0 - 31
ISR_NOERRCODE 0                ; Divide By Zero
ISR_NOERRCODE 1                ; Debug
ISR_NOERRCODE 2                ; Non Maskable Interrupt
ISR_NOERRCODE 3                ; Breakpoint
ISR_NOERRCODE 4                ; Into Detected Overflow
ISR_NOERRCODE 5                ; Out of Bounds
ISR_NOERRCODE 6                ; Invalid Opcode
ISR_NOERRCODE 7                ; No Coprocessor
ISR_ERRCODE   8                ; Double Fault
ISR_NOERRCODE 9                ; Coprocessor Segment Overrun
ISR_ERRCODE   10               ; Bad TSS
ISR_ERRCODE   11               ; Segment Not Present
ISR_ERRCODE   12               ; Stack Fault
ISR_ERRCODE   13               ; General Protection Fault
ISR_ERRCODE   14               ; Page Fault
ISR_NOERRCODE 15               ; Unknown Interrupt
ISR_NOERRCODE 16               ; Coprocessor Fault
ISR_ERRCODE   17               ; Alignment Check
ISR_NOERRCODE 18               ; Machine Check
ISR_NOERRCODE 19               ; SIMD Floating-Point Exception
ISR_NOERRCODE 20               ; Virtualization Exception
ISR_ERRCODE   21               ; Control Protection Exception
ISR_NOERRCODE 22               ; Reserved
ISR_NOERRCODE 23               ; Reserved
ISR_NOERRCODE 24               ; Reserved
ISR_NOERRCODE 25               ; Reserved
ISR_NOERRCODE 26               ; Reserved
ISR_NOERRCODE 27               ; Reserved
ISR_NOERRCODE 28               ; Reserved
ISR_NOERRCODE 29               ; Reserved
ISR_ERRCODE   30               ; Security Exception
ISR_NOERRCODE 31               ; Reserved

; Hardware IRQs 0 - 15 -> IDT Vectors 32 - 47
IRQ 0,  32                     ; PIT System Timer
IRQ 1,  33                     ; PS/2 Keyboard
IRQ 2,  34                     ; Cascade (Slave PIC)
IRQ 3,  35                     ; COM2
IRQ 4,  36                     ; COM1
IRQ 5,  37                     ; LPT2
IRQ 6,  38                     ; Floppy Disk
IRQ 7,  39                     ; LPT1
IRQ 8,  40                     ; CMOS Real-time Clock
IRQ 9,  41                     ; Free / SCSI / NIC
IRQ 10, 42                     ; Free / SCSI / NIC
IRQ 11, 43                     ; Free / SCSI / NIC
IRQ 12, 44                     ; PS/2 Mouse
IRQ 13, 45                     ; FPU / Coprocessor
IRQ 14, 46                     ; Primary ATA Hard Disk
IRQ 15, 47                     ; Secondary ATA Hard Disk

; ---------------------------------------------------------------------------
; Common ISR Stub: Saves CPU state, calls C handler, restores CPU state
; ---------------------------------------------------------------------------
extern isr_handler
isr_common_stub:
	pusha

	xor eax, eax
	mov ax, ds
	push eax

	mov ax, 0x10
	mov ds, ax
	mov es, ax
	mov fs, ax
	mov gs, ax

	push esp
	call isr_handler
	add esp, 4

	pop eax
	mov ds, ax
	mov es, ax
	mov fs, ax
	mov gs, ax

	popa
	add esp, 8
	iret

; ---------------------------------------------------------------------------
; Common IRQ Stub: Saves CPU state, calls C IRQ handler, restores CPU state
; ---------------------------------------------------------------------------
extern irq_handler
irq_common_stub:
	pusha

	xor eax, eax
	mov ax, ds
	push eax

	mov ax, 0x10
	mov ds, ax
	mov es, ax
	mov fs, ax
	mov gs, ax

	push esp
	call irq_handler
	add esp, 4

	pop eax
	mov ds, ax
	mov es, ax
	mov fs, ax
	mov gs, ax

	popa
	add esp, 8
	iret
