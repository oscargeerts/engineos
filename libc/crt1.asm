%define SYS_EXIT 1

extern main

section .text

global _start
_start:
    call main
    
    mov rdi, rax
    mov eax, SYS_EXIT
    syscall
