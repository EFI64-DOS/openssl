# SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
.text
.globl _start
_start:
    subq $40, %rsp
    call filter
    movl %eax,%r10d
    xor %eax,%eax
    syscall
    ud2
