# SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
# Save the optional signal mask, then tail-call the SDK's MS ABI setjmp.
.text
.globl sigsetjmp
sigsetjmp:
    movl %edx,256(%rcx)
    testl %edx,%edx
    jz setjmp
    pushq %rcx
    subq $32,%rsp
    leaq 260(%rcx),%r8
    xorl %ecx,%ecx
    xorl %edx,%edx
    call sigprocmask
    addq $32,%rsp
    popq %rcx
    jmp setjmp
