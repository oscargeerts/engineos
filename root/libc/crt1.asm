extern main

section .text

global _start
_start:
    call main
    
    mov rdi, rax
    mov eax, 1
    syscall
