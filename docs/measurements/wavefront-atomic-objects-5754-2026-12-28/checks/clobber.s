.macro W name
.globl __wrap_\name
__wrap_\name:
  lea 8(%rsp), %rax
  test $15, %al
  jz 1f
  lock incl misaligned(%rip)
1: lock incl calls(%rip)
  # trash what a callee may change
  movdqu junk(%rip), %xmm0
  movdqa %xmm0, %xmm1
  movdqa %xmm0, %xmm2
  movdqa %xmm0, %xmm3
  movdqa %xmm0, %xmm4
  movdqa %xmm0, %xmm5
  movdqa %xmm0, %xmm6
  movdqa %xmm0, %xmm7
  movdqa %xmm0, %xmm8
  movdqa %xmm0, %xmm15
  mov $-1, %r10
  mov $-1, %r11
  jmp __real_\name
.endm
.text
W __atomic_load
W __atomic_store
W __atomic_compare_exchange
W __atomic_fetch_add_16
W __atomic_fetch_sub_16
W __atomic_fetch_and_16
W __atomic_fetch_or_16
W __atomic_fetch_xor_16
.data
junk: .quad -1, -1
.globl calls, misaligned
calls: .long 0
misaligned: .long 0
