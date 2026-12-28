# SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
.text
.globl channel
channel:
    movq %rcx,%r10
    movq %r9,%rax
    syscall
    ret
