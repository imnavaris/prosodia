.text
.global _start
_start:
    xor %rbp, %rbp
    and $-16, %rsp
    call prosodia_main
    mov %rax, %rdi
    mov $60, %rax
    syscall
.section .note.GNU-stack,"",@progbits
