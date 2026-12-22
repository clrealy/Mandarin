// Intel SDM3A ch6 / AMD APM2 ch8: exception gates and CPU error-code frames.
// Only CPU exceptions 0..31 are installed. IF remains clear throughout.
.code32
.balign 4
.global mandarin_ap_stubs32
mandarin_ap_stubs32:
.set mandarin_ap_vector, 0
.rept {faults}
1:
.if (({error_mask} >> mandarin_ap_vector) & 1) == 0
    pushl $0
.endif
    .byte 0x6a, mandarin_ap_vector
    jmp mandarin_ap_fault32
    .fill {stub_bytes} - (. - 1b), 1, 0x90
.set mandarin_ap_vector, mandarin_ap_vector + 1
.endr
mandarin_ap_fault32:
    cli
    xor %eax, %eax
    mov ${fault_writing}, %edx
    lock cmpxchgl %edx, (mandarin_ap_fault_record - mandarin_ap_start)(%ebp)
    jne mandarin_ap_fault32_halt
    mov (%esp), %eax
    mov %eax, (mandarin_ap_fault_record - mandarin_ap_start + 4)(%ebp)
    movl $32, (mandarin_ap_fault_record - mandarin_ap_start + 8)(%ebp)
    mov 4(%esp), %eax
    mov %eax, (mandarin_ap_fault_record - mandarin_ap_start + 16)(%ebp)
    mov 8(%esp), %eax
    mov %eax, (mandarin_ap_fault_record - mandarin_ap_start + 24)(%ebp)
    mov %cr2, %eax
    mov %eax, (mandarin_ap_fault_record - mandarin_ap_start + 32)(%ebp)
    // The copied image initialized upper halves to zero. Locked publication
    // drains preceding stores even while this offline AP has caching disabled;
    // the BSP uses an actual Acquire load of the same aligned physical word.
    mov ${fault_ready}, %eax
    xchgl %eax, (mandarin_ap_fault_record - mandarin_ap_start)(%ebp)
mandarin_ap_fault32_halt:
    cli
    hlt
    jmp mandarin_ap_fault32_halt

.code64
.balign 4
.global mandarin_ap_stubs64
mandarin_ap_stubs64:
.set mandarin_ap_vector, 0
.rept {faults}
1:
.if (({error_mask} >> mandarin_ap_vector) & 1) == 0
    pushq $0
.endif
    .byte 0x6a, mandarin_ap_vector
    jmp mandarin_ap_fault64
    .fill {stub_bytes} - (. - 1b), 1, 0x90
.set mandarin_ap_vector, mandarin_ap_vector + 1
.endr
mandarin_ap_fault64:
    cli
    // The executable identity page is read-only. Only its loader-owned
    // writable physmap alias can receive the retained failure record.
    mov mandarin_ap_fault_alias(%rip), %rdi
    xor %eax, %eax
    mov ${fault_writing}, %edx
    lock cmpxchgl %edx, (%rdi)
    jne mandarin_ap_fault64_halt
    mov (%rsp), %eax
    mov %eax, 4(%rdi)
    movl $64, 8(%rdi)
    mov 8(%rsp), %rax
    mov %rax, 16(%rdi)
    mov 16(%rsp), %rax
    mov %rax, 24(%rdi)
    mov %cr2, %rax
    mov %rax, 32(%rdi)
    mov ${fault_ready}, %eax
    xchgl %eax, (%rdi)
mandarin_ap_fault64_halt:
    cli
    hlt
    jmp mandarin_ap_fault64_halt

.balign 8
.global mandarin_ap_fault_record
mandarin_ap_fault_record: .zero {fault_record_bytes}
.global mandarin_ap_fault_alias
mandarin_ap_fault_alias: .quad 0
.global mandarin_ap_early_stack
mandarin_ap_early_stack: .quad 0
.global mandarin_ap_idtr32
mandarin_ap_idtr32: .word ({faults} * 8 - 1)
.long 0
.global mandarin_ap_idtr64
mandarin_ap_idtr64: .word ({faults} * 16 - 1)
.quad 0
.balign 8
.global mandarin_ap_idt32
mandarin_ap_idt32: .zero ({faults} * 8)
.global mandarin_ap_idt64
mandarin_ap_idt64: .zero ({faults} * 16)
