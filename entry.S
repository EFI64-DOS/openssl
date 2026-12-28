# SPDX-License-Identifier: MIT
.text
.globl _start
_start:
    subq $40, %rsp
    call filter
    movl %eax,%r10d
    xor %eax,%eax
    syscall
    ud2
.globl channel
channel:
    movq %rcx,%r10
    movq %r9,%rax
    syscall
    ret
