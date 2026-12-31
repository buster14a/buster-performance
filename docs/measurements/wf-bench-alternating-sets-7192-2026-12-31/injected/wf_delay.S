/* Disposable 200,000 ns (200 us) entry delay object for buster#7192 validation ONLY.
 * Spins once at process entry on Linux SYS_clock_gettime(CLOCK_MONOTONIC_RAW),
 * restores initial stack and register state, and tail-jumps to wf_cc_start.
 * Zero .data/.rodata/.bss, no glibc calls, no destructor, no exit wrapper.
 */
.section .text.wf_delay_start,"ax",@progbits
.globl wf_delay_start
.type wf_delay_start, @function
.p2align 4
wf_delay_start:
    pushq %rax
    pushq %rcx
    pushq %rdx
    pushq %rsi
    pushq %rdi
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %rbx
    pushq %rbp
    pushq %r12
    subq  $32, %rsp               /* 0(%rsp): struct timespec t0; 16(%rsp): struct timespec now */

    movl  $228, %eax              /* SYS_clock_gettime */
    movl  $4, %edi                /* CLOCK_MONOTONIC_RAW */
    leaq  0(%rsp), %rsi
    syscall
    testq %rax, %rax
    js    .Lwf_delay_done

    movq  0(%rsp), %r12           /* t0.tv_sec */
    imulq $1000000000, %r12, %r12
    addq  8(%rsp), %r12           /* + t0.tv_nsec */
    addq  $200000, %r12           /* deadline = t0 + 200,000 ns */

.Lwf_delay_loop:
    movl  $228, %eax              /* SYS_clock_gettime */
    movl  $4, %edi                /* CLOCK_MONOTONIC_RAW */
    leaq  16(%rsp), %rsi
    syscall
    testq %rax, %rax
    js    .Lwf_delay_done
    movq  16(%rsp), %rbx          /* now.tv_sec */
    imulq $1000000000, %rbx, %rbx
    addq  24(%rsp), %rbx          /* + now.tv_nsec */
    cmpq  %r12, %rbx
    jb    .Lwf_delay_loop

.Lwf_delay_done:
    addq  $32, %rsp
    popq  %r12
    popq  %rbp
    popq  %rbx
    popq  %r11
    popq  %r10
    popq  %r9
    popq  %r8
    popq  %rdi
    popq  %rsi
    popq  %rdx
    popq  %rcx
    popq  %rax
    jmp   wf_cc_start
.size wf_delay_start, .-wf_delay_start
.section .note.GNU-stack,"",@progbits
