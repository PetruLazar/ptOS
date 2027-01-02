[bits 64]
[default rel]

[section .data]

; symbols for .data
global interruptNr
global errCode
global kernelPaging

errCode: dq 0
kernelPaging: dq 0
interruptNr: db 0

[section .text]

; externals for .text
[extern exceptionHandler]
[extern irqHandler]
[extern irqApicHandler]
[extern os_serviceHandler]

; symbols for .text
global isr_0
global isr_1
global isr_2
global isr_3
global isr_4
global isr_5
global isr_6
global isr_7
global isr_8
global isr_9
global isr_a
global isr_b
global isr_c
global isr_d
global isr_e
global isr_f
global isr_10
global isr_11
global isr_12
global isr_13
global isr_14
global isr_15
global isr_16
global isr_17
global isr_18
global isr_19
global isr_1a
global isr_1b
global isr_1c
global isr_1d
global isr_1e
global isr_1f

global isr_30

global irq_0
global irq_1
global irq_2
global irq_3
global irq_4
global irq_5
global irq_6
global irq_7
global irq_8
global irq_9
global irq_10
global irq_11
global irq_12
global irq_13
global irq_14
global irq_15

global irq_80
global irq_81
global irq_82
global irq_83
global irq_84
global irq_85
global irq_86
global irq_87
global irq_88
global irq_89
global irq_8a
global irq_8b
global irq_8c
global irq_8d
global irq_8e
global irq_8f
global irq_90
global irq_91
global irq_92
global irq_93
global irq_94
global irq_95
global irq_96
global irq_97

global irq_fe
global irq_ff

global getRSP
global getRBP
global loadidt
global disableInterrupts
global enableInterrupts
global getCR2
global isr_common
global irq_common

isr_common:
call pushCpuState
; call c++ handler
lea rdi, [rsp]
movzx rsi, byte [interruptNr]
mov rdx, [errCode]
call exceptionHandler
call popCpuState
iretq

irq_common:
call pushCpuState
;call c++ handler
lea rdi, [rsp]
movzx rsi, byte [interruptNr]
xor rdx, rdx
call irqHandler
call popCpuState
iretq

irq_apic_common:
call pushCpuState
lea rdi, [rsp]
movzx rsi, byte [interruptNr]
call irqApicHandler
call popCpuState
iretq

isr_0:
cli
mov byte [interruptNr], 0x0
jmp isr_common

isr_1:
cli
mov byte [interruptNr], 0x1
jmp isr_common

isr_2:
cli
mov byte [interruptNr], 0x2
jmp isr_common

isr_3:
cli
mov byte [interruptNr], 0x3
jmp isr_common

isr_4:
cli
mov byte [interruptNr], 0x4
jmp isr_common

isr_5:
cli
mov byte [interruptNr], 0x5
jmp isr_common

isr_6:
cli
mov byte [interruptNr], 0x6
jmp isr_common

isr_7:
cli
mov byte [interruptNr], 0x7
jmp isr_common

isr_8:
cli
pop qword [errCode]
mov byte [interruptNr], 0x8
jmp isr_common

isr_9:
cli
mov byte [interruptNr], 0x9
jmp isr_common

isr_a:
cli
pop qword [errCode]
mov byte [interruptNr], 0xa
jmp isr_common

isr_b:
cli
pop qword [errCode]
mov byte [interruptNr], 0xb
jmp isr_common

isr_c:
cli
pop qword [errCode]
mov byte [interruptNr], 0xc
jmp isr_common

isr_d:
cli
pop qword [errCode]
mov byte [interruptNr], 0xd
jmp isr_common

isr_e:
cli
pop qword [errCode]
mov byte [interruptNr], 0xe
jmp isr_common

isr_f:
cli
mov byte [interruptNr], 0xf
jmp isr_common

isr_10:
cli
mov byte [interruptNr], 0x10
jmp isr_common

isr_11:
cli
pop qword [errCode]
mov byte [interruptNr], 0x11
jmp isr_common

isr_12:
cli
mov byte [interruptNr], 0x12
jmp isr_common

isr_13:
cli
mov byte [interruptNr], 0x13
jmp isr_common

isr_14:
cli
mov byte [interruptNr], 0x14
jmp isr_common

isr_15:
cli
pop qword [errCode]
mov byte [interruptNr], 0x15
jmp isr_common

isr_16:
cli
mov byte [interruptNr], 0x16
jmp isr_common

isr_17:
cli
mov byte [interruptNr], 0x17
jmp isr_common

isr_18:
cli
mov byte [interruptNr], 0x18
jmp isr_common

isr_19:
cli
mov byte [interruptNr], 0x19
jmp isr_common

isr_1a:
cli
mov byte [interruptNr], 0x1a
jmp isr_common

isr_1b:
cli
mov byte [interruptNr], 0x1b
jmp isr_common

isr_1c:
cli
mov byte [interruptNr], 0x1c
jmp isr_common

isr_1d:
cli
pop qword [errCode]
mov byte [interruptNr], 0x1d
jmp isr_common

isr_1e:
cli
pop qword [errCode]
mov byte [interruptNr], 0x1e
jmp isr_common

isr_1f:
cli
mov byte [interruptNr], 0x1f
jmp isr_common

getRSP:
lea rax, [rsp+8]
ret
getRBP:
lea rax, [rbp]
ret

isr_30:
cli
call pushCpuState
; call c++ handler
lea rdi, [rsp]
call os_serviceHandler
call popCpuState
sti
iretq

irq_0:
cli
mov byte [interruptNr], 0
jmp irq_common

irq_1:
cli
mov byte [interruptNr], 1
jmp irq_common

irq_2:
cli
mov byte [interruptNr], 2
jmp irq_common

irq_3:
cli
mov byte [interruptNr], 3
jmp irq_common

irq_4:
cli
mov byte [interruptNr], 4
jmp irq_common

irq_5:
cli
mov byte [interruptNr], 5
jmp irq_common

irq_6:
cli
mov byte [interruptNr], 6
jmp irq_common

irq_7:
cli
mov byte [interruptNr], 7
jmp irq_common

irq_8:
cli
mov byte [interruptNr], 8
jmp irq_common

irq_9:
cli
mov byte [interruptNr], 9
jmp irq_common

irq_10:
cli
mov byte [interruptNr], 10
jmp irq_common

irq_11:
cli
mov byte [interruptNr], 11
jmp irq_common

irq_12:
cli
mov byte [interruptNr], 12
jmp irq_common

irq_13:
cli
mov byte [interruptNr], 13
jmp irq_common

irq_14:
cli
mov byte [interruptNr], 14
jmp irq_common

irq_15:
cli
mov byte [interruptNr], 15
jmp irq_common



irq_80:
cli
mov byte [interruptNr], 0
jmp irq_apic_common

irq_81:
cli
mov byte [interruptNr], 1
jmp irq_apic_common

irq_82:
cli
mov byte [interruptNr], 2
jmp irq_apic_common

irq_83:
cli
mov byte [interruptNr], 3
jmp irq_apic_common

irq_84:
cli
mov byte [interruptNr], 4
jmp irq_apic_common

irq_85:
cli
mov byte [interruptNr], 5
jmp irq_apic_common

irq_86:
cli
mov byte [interruptNr], 6
jmp irq_apic_common

irq_87:
cli
mov byte [interruptNr], 7
jmp irq_apic_common

irq_88:
cli
mov byte [interruptNr], 8
jmp irq_apic_common

irq_89:
cli
mov byte [interruptNr], 9
jmp irq_apic_common

irq_8a:
cli
mov byte [interruptNr], 10
jmp irq_apic_common

irq_8b:
cli
mov byte [interruptNr], 11
jmp irq_apic_common

irq_8c:
cli
mov byte [interruptNr], 12
jmp irq_apic_common

irq_8d:
cli
mov byte [interruptNr], 13
jmp irq_apic_common

irq_8e:
cli
mov byte [interruptNr], 14
jmp irq_apic_common

irq_8f:
cli
mov byte [interruptNr], 15
jmp irq_apic_common

irq_90:
cli
mov byte [interruptNr], 16
jmp irq_apic_common

irq_91:
cli
mov byte [interruptNr], 17
jmp irq_apic_common

irq_92:
cli
mov byte [interruptNr], 18
jmp irq_apic_common

irq_93:
cli
mov byte [interruptNr], 19
jmp irq_apic_common

irq_94:
cli
mov byte [interruptNr], 20
jmp irq_apic_common

irq_95:
cli
mov byte [interruptNr], 21
jmp irq_apic_common

irq_96:
cli
mov byte [interruptNr], 22
jmp irq_apic_common

irq_97:
cli
mov byte [interruptNr], 23
jmp irq_apic_common


irq_fe:
cli
mov byte [interruptNr], 254
jmp irq_apic_common

irq_ff:
cli
mov byte [interruptNr], 255
jmp irq_apic_common


disableInterrupts:
cli
ret

enableInterrupts:
sti
ret

; rdi - address of IDT descriptor
loadidt:
lidt [rdi]
ret

getCR2:
mov rax, cr2
ret

pushCpuState:
sub rsp, REGS_T_SIZE - 8 ; 8 bytes are the return address already on the stack
mov [rsp + REGS_T_RAX], rax
mov [rsp + REGS_T_RBX], rbx
mov [rsp + REGS_T_RCX], rcx
mov [rsp + REGS_T_RDX], rdx
mov [rsp + REGS_T_RDI], rdi
mov [rsp + REGS_T_RSI], rsi
mov [rsp + REGS_T_R8], r8
mov [rsp + REGS_T_R9], r9
mov [rsp + REGS_T_R10], r10
mov [rsp + REGS_T_R11], r11
mov [rsp + REGS_T_R12], r12
mov [rsp + REGS_T_R13], r13
mov [rsp + REGS_T_R14], r14
mov [rsp + REGS_T_R15], r15
mov r8, fs
mov r9, gs
mov [rsp + REGS_T_FS], r8
mov [rsp + REGS_T_GS], r9
mov [rsp + REGS_T_RBP], rbp
mov rax, [rsp + REGS_T_CR3] ; get return address
mov rdi, cr3
mov rsi, [kernelPaging]
mov [rsp + REGS_T_CR3], rdi
mov cr3, rsi
jmp rax ; jump back to return address

popCpuState:
mov rsi, [rsp + REGS_T_CR3 + 8] ; cr3
mov rax, [rsp]
mov cr3, rsi
mov [rsp + REGS_T_CR3 + 8], rax ; return address
mov rax, [rsp + REGS_T_RAX + 8] ; rax
mov rbx, [rsp + REGS_T_RBX + 8] ; rbx
mov rcx, [rsp + REGS_T_RCX + 8] ; rcx
mov rdx, [rsp + REGS_T_RDX + 8] ; rdx
mov rdi, [rsp + REGS_T_RDI + 8] ; rdi
mov rsi, [rsp + REGS_T_RSI + 8] ; rsi
mov r8, [rsp + REGS_T_R8 + 8] ; r8
mov r9, [rsp + REGS_T_R9 + 8] ; r9
mov r10, [rsp + REGS_T_R10 + 8] ; r10
mov r11, [rsp + REGS_T_R11 + 8] ; r11
mov r12, [rsp + REGS_T_R12 + 8] ; r12
mov r13, [rsp + REGS_T_R13 + 8] ; r13
mov r14, [rsp + REGS_T_R14 + 8] ; r14
mov r15, [rsp + REGS_T_R15 + 8] ; r15
mov fs, [rsp + REGS_T_FS + 8] ; fs
mov gs, [rsp + REGS_T_GS + 8] ; gs
mov rbp, [rsp + REGS_T_RBP + 8] ; rbp
add rsp, 18 * 0x8
ret

REGS_T_RAX equ 0x00
REGS_T_RBX equ 0x08
REGS_T_RCX equ 0x10
REGS_T_RDX equ 0x18
REGS_T_RDI equ 0x20
REGS_T_RSI equ 0x28
REGS_T_R8 equ 0x30
REGS_T_R9 equ 0x38
REGS_T_R10 equ 0x40
REGS_T_R11 equ 0x48
REGS_T_R12 equ 0x50
REGS_T_R13 equ 0x58
REGS_T_R14 equ 0x60
REGS_T_R15 equ 0x68
REGS_T_FS equ 0x70
REGS_T_GS equ 0x78
REGS_T_RBP equ 0x80
REGS_T_CR3 equ 0x88
REGS_T_SIZE equ 0x90 ; partial structure, only until CR3