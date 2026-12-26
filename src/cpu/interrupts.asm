bits 32                                 ; Generate 32-bit x86 machine code

section .text                           ; Place all assembly routines in the executable .text section

; ---------------------------------------------------------------------------
; Load a new Global Descriptor Table (GDT) and refresh all segment registers
; C Prototype: void gdt_flush(uint32_t gdt_ptr);
; ---------------------------------------------------------------------------
global gdt_flush                        ; Make gdt_flush visible to C linker
gdt_flush:                              ; Function entry label
	mov eax, [esp + 4]                  ; Read first function argument (pointer to gdt_ptr) from stack
	lgdt [eax]                          ; Load the GDT base and limit into CPU's GDTR register

	mov ax, 0x10                        ; 0x10 = byte offset of Kernel Data Segment (entry #2 in GDT)
	mov ds, ax                          ; Update Data Segment register
	mov es, ax                          ; Update Extra Segment register
	mov fs, ax                          ; Update FS general segment register
	mov gs, ax                          ; Update GS general segment register
	mov ss, ax                          ; Update Stack Segment register
	jmp 0x08:.flush                     ; Far jump to selector 0x08 (Kernel Code Segment) to reload CS
.flush:                                 ; Landing target right after CS is reloaded
	ret                                 ; Return back to C caller (`gdt_init`)

; ---------------------------------------------------------------------------
; Load the Interrupt Descriptor Table (IDT) into the CPU
; C Prototype: void idt_load(uint32_t idt_ptr);
; ---------------------------------------------------------------------------
global idt_load                         ; Make idt_load visible to C linker
idt_load:                               ; Function entry label
	mov eax, [esp + 4]                  ; Read first function argument (pointer to idt_ptr) from stack
	lidt [eax]                          ; Load the IDT base and limit into CPU's IDTR register
	ret                                 ; Return back to C caller (`idt_init`)

; ---------------------------------------------------------------------------
; Macro for CPU exceptions that do NOT push an error code automatically
; ---------------------------------------------------------------------------
%macro ISR_NOERRCODE 1                  ; Macro taking 1 parameter (%1 = interrupt vector number)
global isr%1                            ; Export symbol `isr0`, `isr1`, etc. to C
isr%1:                                  ; Label jumped to by CPU when this interrupt fires
	push dword 0                        ; Push a dummy error code 0 so stack layout stays uniform
	push dword %1                       ; Push the interrupt number so C knows which exception fired
	jmp isr_common_stub                 ; Jump to shared stub that saves registers and calls C
%endmacro                               ; End of ISR_NOERRCODE macro

; ---------------------------------------------------------------------------
; Macro for CPU exceptions where the CPU ALREADY pushes an error code
; ---------------------------------------------------------------------------
%macro ISR_ERRCODE 1                    ; Macro taking 1 parameter (%1 = interrupt vector number)
global isr%1                            ; Export symbol `isr8`, `isr10`, etc. to C
isr%1:                                  ; Label jumped to by CPU (error code is already on stack)
	push dword %1                       ; Push the interrupt number onto the stack
	jmp isr_common_stub                 ; Jump to shared stub that saves registers and calls C
%endmacro                               ; End of ISR_ERRCODE macro

; ---------------------------------------------------------------------------
; Macro for hardware Interrupt Requests (IRQs 0..15 mapped to IDT 32..47)
; ---------------------------------------------------------------------------
%macro IRQ 2                            ; Macro taking 2 parameters (%1 = IRQ#, %2 = IDT vector#)
global irq%1                            ; Export symbol `irq0`..`irq15` to C
irq%1:                                  ; Label jumped to when hardware IRQ fires
	push dword 0                        ; Push dummy error code 0 to match `registers_t` layout
	push dword %2                       ; Push remapped IDT vector (32..47)
	jmp irq_common_stub                 ; Jump to shared IRQ stub
%endmacro                               ; End of IRQ macro

; Generate the 32 Intel CPU Exception Stubs (Vectors 0 - 31)
ISR_NOERRCODE 0                         ; Exception 0:  Division By Zero
ISR_NOERRCODE 1                         ; Exception 1:  Debug Exception
ISR_NOERRCODE 2                         ; Exception 2:  Non-Maskable Interrupt (NMI)
ISR_NOERRCODE 3                         ; Exception 3:  Breakpoint (INT 3)
ISR_NOERRCODE 4                         ; Exception 4:  Overflow (INTO)
ISR_NOERRCODE 5                         ; Exception 5:  Bound Range Exceeded
ISR_NOERRCODE 6                         ; Exception 6:  Invalid Opcode
ISR_NOERRCODE 7                         ; Exception 7:  Device Not Available (No FPU)
ISR_ERRCODE   8                         ; Exception 8:  Double Fault (pushes error code)
ISR_NOERRCODE 9                         ; Exception 9:  Coprocessor Segment Overrun
ISR_ERRCODE   10                        ; Exception 10: Invalid TSS (pushes error code)
ISR_ERRCODE   11                        ; Exception 11: Segment Not Present (pushes error code)
ISR_ERRCODE   12                        ; Exception 12: Stack-Segment Fault (pushes error code)
ISR_ERRCODE   13                        ; Exception 13: General Protection Fault (pushes error code)
ISR_ERRCODE   14                        ; Exception 14: Page Fault (pushes error code)
ISR_NOERRCODE 15                        ; Exception 15: Reserved / Unknown
ISR_NOERRCODE 16                        ; Exception 16: x87 Floating-Point Exception
ISR_ERRCODE   17                        ; Exception 17: Alignment Check (pushes error code)
ISR_NOERRCODE 18                        ; Exception 18: Machine Check
ISR_NOERRCODE 19                        ; Exception 19: SIMD Floating-Point Exception
ISR_NOERRCODE 20                        ; Exception 20: Virtualization Exception
ISR_ERRCODE   21                        ; Exception 21: Control Protection Exception (pushes error code)
ISR_NOERRCODE 22                        ; Exception 22: Reserved by Intel
ISR_NOERRCODE 23                        ; Exception 23: Reserved by Intel
ISR_NOERRCODE 24                        ; Exception 24: Reserved by Intel
ISR_NOERRCODE 25                        ; Exception 25: Reserved by Intel
ISR_NOERRCODE 26                        ; Exception 26: Reserved by Intel
ISR_NOERRCODE 27                        ; Exception 27: Reserved by Intel
ISR_NOERRCODE 28                        ; Exception 28: Reserved by Intel
ISR_NOERRCODE 29                        ; Exception 29: Reserved by Intel
ISR_ERRCODE   30                        ; Exception 30: Security Exception (pushes error code)
ISR_NOERRCODE 31                        ; Exception 31: Reserved by Intel

; Generate the 16 Hardware IRQ Stubs (IRQs 0..15 -> IDT Vectors 32..47)
IRQ 0,  32                              ; IRQ 0  -> Vector 32: PIT System Timer
IRQ 1,  33                              ; IRQ 1  -> Vector 33: PS/2 Keyboard
IRQ 2,  34                              ; IRQ 2  -> Vector 34: Cascade from Slave PIC
IRQ 3,  35                              ; IRQ 3  -> Vector 35: COM2 Serial Port
IRQ 4,  36                              ; IRQ 4  -> Vector 36: COM1 Serial Port
IRQ 5,  37                              ; IRQ 5  -> Vector 37: LPT2 Parallel Port
IRQ 6,  38                              ; IRQ 6  -> Vector 38: Floppy Disk Controller
IRQ 7,  39                              ; IRQ 7  -> Vector 39: LPT1 Parallel Port
IRQ 8,  40                              ; IRQ 8  -> Vector 40: CMOS Real-Time Clock
IRQ 9,  41                              ; IRQ 9  -> Vector 41: Available / ACPI / NIC
IRQ 10, 42                              ; IRQ 10 -> Vector 42: Available / SCSI / NIC
IRQ 11, 43                              ; IRQ 11 -> Vector 43: Available / SCSI / NIC
IRQ 12, 44                              ; IRQ 12 -> Vector 44: PS/2 Mouse
IRQ 13, 45                              ; IRQ 13 -> Vector 45: FPU / Coprocessor
IRQ 14, 46                              ; IRQ 14 -> Vector 46: Primary ATA Hard Disk
IRQ 15, 47                              ; IRQ 15 -> Vector 47: Secondary ATA Hard Disk

; ---------------------------------------------------------------------------
; Common ISR Stub: Saves CPU state, calls C `isr_handler`, restores state
; ---------------------------------------------------------------------------
extern isr_handler                      ; Declare C exception handler defined in idt.c
isr_common_stub:                        ; All 32 ISR stubs jump here
	pusha                               ; Save EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI onto stack

	xor eax, eax                        ; Clear all 32 bits of EAX to zero
	mov ax, ds                          ; Copy current 16-bit Data Segment into AX
	push eax                            ; Save original DS selector onto the stack

	mov ax, 0x10                        ; Load Kernel Data Segment selector (0x10)
	mov ds, ax                          ; Ensure DS points to kernel data
	mov es, ax                          ; Ensure ES points to kernel data
	mov fs, ax                          ; Ensure FS points to kernel data
	mov gs, ax                          ; Ensure GS points to kernel data

	push esp                            ; Push ESP (pointer to `registers_t` struct) as argument
	call isr_handler                    ; Call C function `isr_handler(registers_t* regs)`
	add esp, 4                          ; Pop the 4-byte `regs` pointer argument off the stack

	pop eax                             ; Pop saved original DS selector from stack
	mov ds, ax                          ; Restore original DS
	mov es, ax                          ; Restore original ES
	mov fs, ax                          ; Restore original FS
	mov gs, ax                          ; Restore original GS

	popa                                ; Restore all 8 general-purpose registers
	add esp, 8                          ; Clean up pushed interrupt number and error code (8 bytes)
	iret                                ; Return from interrupt (pops EIP, CS, EFLAGS)

; ---------------------------------------------------------------------------
; Common IRQ Stub: Saves CPU state, calls C `irq_handler`, restores state
; ---------------------------------------------------------------------------
extern irq_handler                      ; Declare C IRQ dispatcher defined in idt.c
irq_common_stub:                        ; All 16 IRQ stubs jump here
	pusha                               ; Save all 8 general-purpose registers onto stack

	xor eax, eax                        ; Clear EAX to zero
	mov ax, ds                          ; Copy current Data Segment selector into AX
	push eax                            ; Push saved DS onto stack

	mov ax, 0x10                        ; Load Kernel Data Segment selector (0x10)
	mov ds, ax                          ; Switch DS to kernel data segment
	mov es, ax                          ; Switch ES to kernel data segment
	mov fs, ax                          ; Switch FS to kernel data segment
	mov gs, ax                          ; Switch GS to kernel data segment

	push esp                            ; Pass pointer to saved `registers_t` struct on stack
	call irq_handler                    ; Call C function `irq_handler(registers_t* regs)`
	add esp, 4                          ; Remove the 4-byte pointer argument from stack

	pop eax                             ; Pop saved DS selector back into EAX
	mov ds, ax                          ; Restore original DS
	mov es, ax                          ; Restore original ES
	mov fs, ax                          ; Restore original FS
	mov gs, ax                          ; Restore original GS

	popa                                ; Restore all 8 general-purpose registers
	add esp, 8                          ; Discard pushed interrupt number and dummy error code
	iret                                ; Return from interrupt and resume interrupted code
