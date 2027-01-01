.text
.globl collatz_asis_0
.p2align 6
.skip 0,0x90
collatz_asis_0:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
1: cmp %rdi,%rcx; jb 2f; leave; ret
2: mov $0,%edx; mov %rcx,%rsi
3: cmp $1,%rsi; jne 6f
 cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; jmp 1b
6: mov $1,%r8d; test %rsi,%r8; jne 7f; shr $1,%rsi; jmp 8f
7: imul $3,%rsi,%r8; mov %r8,%rsi; add $1,%rsi
8: lea 1(%rdx),%rdx; jmp 3b

.globl collatz_asis_16
.p2align 6
.skip 16,0x90
collatz_asis_16:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
1: cmp %rdi,%rcx; jb 2f; leave; ret
2: mov $0,%edx; mov %rcx,%rsi
3: cmp $1,%rsi; jne 6f
 cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; jmp 1b
6: mov $1,%r8d; test %rsi,%r8; jne 7f; shr $1,%rsi; jmp 8f
7: imul $3,%rsi,%r8; mov %r8,%rsi; add $1,%rsi
8: lea 1(%rdx),%rdx; jmp 3b

.globl collatz_asis_32
.p2align 6
.skip 32,0x90
collatz_asis_32:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
1: cmp %rdi,%rcx; jb 2f; leave; ret
2: mov $0,%edx; mov %rcx,%rsi
3: cmp $1,%rsi; jne 6f
 cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; jmp 1b
6: mov $1,%r8d; test %rsi,%r8; jne 7f; shr $1,%rsi; jmp 8f
7: imul $3,%rsi,%r8; mov %r8,%rsi; add $1,%rsi
8: lea 1(%rdx),%rdx; jmp 3b

.globl collatz_asis_48
.p2align 6
.skip 48,0x90
collatz_asis_48:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
1: cmp %rdi,%rcx; jb 2f; leave; ret
2: mov $0,%edx; mov %rcx,%rsi
3: cmp $1,%rsi; jne 6f
 cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; jmp 1b
6: mov $1,%r8d; test %rsi,%r8; jne 7f; shr $1,%rsi; jmp 8f
7: imul $3,%rsi,%r8; mov %r8,%rsi; add $1,%rsi
8: lea 1(%rdx),%rdx; jmp 3b

.globl collatz_rotated_0
.p2align 6
.skip 0,0x90
collatz_rotated_0:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
 cmp %rdi,%rcx; jae 9f
2: mov $0,%edx; mov %rcx,%rsi
 cmp $1,%rsi; je 4f
6: mov $1,%r8d; test %rsi,%r8; jne 7f; shr $1,%rsi; jmp 8f
7: imul $3,%rsi,%r8; mov %r8,%rsi; add $1,%rsi
8: lea 1(%rdx),%rdx; cmp $1,%rsi; jne 6b
4: cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; cmp %rdi,%rcx; jb 2b
9: leave; ret

.globl collatz_rotated_16
.p2align 6
.skip 16,0x90
collatz_rotated_16:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
 cmp %rdi,%rcx; jae 9f
2: mov $0,%edx; mov %rcx,%rsi
 cmp $1,%rsi; je 4f
6: mov $1,%r8d; test %rsi,%r8; jne 7f; shr $1,%rsi; jmp 8f
7: imul $3,%rsi,%r8; mov %r8,%rsi; add $1,%rsi
8: lea 1(%rdx),%rdx; cmp $1,%rsi; jne 6b
4: cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; cmp %rdi,%rcx; jb 2b
9: leave; ret

.globl collatz_rotated_32
.p2align 6
.skip 32,0x90
collatz_rotated_32:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
 cmp %rdi,%rcx; jae 9f
2: mov $0,%edx; mov %rcx,%rsi
 cmp $1,%rsi; je 4f
6: mov $1,%r8d; test %rsi,%r8; jne 7f; shr $1,%rsi; jmp 8f
7: imul $3,%rsi,%r8; mov %r8,%rsi; add $1,%rsi
8: lea 1(%rdx),%rdx; cmp $1,%rsi; jne 6b
4: cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; cmp %rdi,%rcx; jb 2b
9: leave; ret

.globl collatz_rotated_48
.p2align 6
.skip 48,0x90
collatz_rotated_48:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
 cmp %rdi,%rcx; jae 9f
2: mov $0,%edx; mov %rcx,%rsi
 cmp $1,%rsi; je 4f
6: mov $1,%r8d; test %rsi,%r8; jne 7f; shr $1,%rsi; jmp 8f
7: imul $3,%rsi,%r8; mov %r8,%rsi; add $1,%rsi
8: lea 1(%rdx),%rdx; cmp $1,%rsi; jne 6b
4: cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; cmp %rdi,%rcx; jb 2b
9: leave; ret

.globl collatz_rotated_cmov_0
.p2align 6
.skip 0,0x90
collatz_rotated_cmov_0:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
 cmp %rdi,%rcx; jae 9f
2: mov $0,%edx; mov %rcx,%rsi
 cmp $1,%rsi; je 4f
6: mov $1,%r8d; imul $3,%rsi,%r9; add $1,%r9; mov %rsi,%r10; shr $1,%r10; test %rsi,%r8; mov %r10,%rsi; cmovne %r9,%rsi
 lea 1(%rdx),%rdx; cmp $1,%rsi; jne 6b
4: cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; cmp %rdi,%rcx; jb 2b
9: leave; ret

.globl collatz_rotated_cmov_16
.p2align 6
.skip 16,0x90
collatz_rotated_cmov_16:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
 cmp %rdi,%rcx; jae 9f
2: mov $0,%edx; mov %rcx,%rsi
 cmp $1,%rsi; je 4f
6: mov $1,%r8d; imul $3,%rsi,%r9; add $1,%r9; mov %rsi,%r10; shr $1,%r10; test %rsi,%r8; mov %r10,%rsi; cmovne %r9,%rsi
 lea 1(%rdx),%rdx; cmp $1,%rsi; jne 6b
4: cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; cmp %rdi,%rcx; jb 2b
9: leave; ret

.globl collatz_rotated_cmov_32
.p2align 6
.skip 32,0x90
collatz_rotated_cmov_32:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
 cmp %rdi,%rcx; jae 9f
2: mov $0,%edx; mov %rcx,%rsi
 cmp $1,%rsi; je 4f
6: mov $1,%r8d; imul $3,%rsi,%r9; add $1,%r9; mov %rsi,%r10; shr $1,%r10; test %rsi,%r8; mov %r10,%rsi; cmovne %r9,%rsi
 lea 1(%rdx),%rdx; cmp $1,%rsi; jne 6b
4: cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; cmp %rdi,%rcx; jb 2b
9: leave; ret

.globl collatz_rotated_cmov_48
.p2align 6
.skip 48,0x90
collatz_rotated_cmov_48:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
 cmp %rdi,%rcx; jae 9f
2: mov $0,%edx; mov %rcx,%rsi
 cmp $1,%rsi; je 4f
6: mov $1,%r8d; imul $3,%rsi,%r9; add $1,%r9; mov %rsi,%r10; shr $1,%r10; test %rsi,%r8; mov %r10,%rsi; cmovne %r9,%rsi
 lea 1(%rdx),%rdx; cmp $1,%rsi; jne 6b
4: cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; cmp %rdi,%rcx; jb 2b
9: leave; ret

.globl sieve_asis_0
.p2align 6
.skip 0,0x90
sieve_asis_0:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax
1: cmp %esi,%eax; jl 9f
 mov $0,%eax; mov $2,%ecx
2: cmp %esi,%ecx; jl 3f; leave; ret
3: movslq %ecx,%rdx; movzbl (%rdi,%rdx),%r8d; test %r8d,%r8d; je 5f
 lea 1(%rax),%eax; lea (%rcx,%rcx),%edx
4: cmp %esi,%edx; jl 6f
5: lea 1(%rcx),%ecx; jmp 2b
6: movslq %edx,%r8; movb $0,(%rdi,%r8); lea (%rdx,%rcx),%edx; jmp 4b
9: movslq %eax,%rcx; movb $1,(%rdi,%rcx); lea 1(%rax),%eax; jmp 1b

.globl sieve_asis_16
.p2align 6
.skip 16,0x90
sieve_asis_16:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax
1: cmp %esi,%eax; jl 9f
 mov $0,%eax; mov $2,%ecx
2: cmp %esi,%ecx; jl 3f; leave; ret
3: movslq %ecx,%rdx; movzbl (%rdi,%rdx),%r8d; test %r8d,%r8d; je 5f
 lea 1(%rax),%eax; lea (%rcx,%rcx),%edx
4: cmp %esi,%edx; jl 6f
5: lea 1(%rcx),%ecx; jmp 2b
6: movslq %edx,%r8; movb $0,(%rdi,%r8); lea (%rdx,%rcx),%edx; jmp 4b
9: movslq %eax,%rcx; movb $1,(%rdi,%rcx); lea 1(%rax),%eax; jmp 1b

.globl sieve_asis_32
.p2align 6
.skip 32,0x90
sieve_asis_32:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax
1: cmp %esi,%eax; jl 9f
 mov $0,%eax; mov $2,%ecx
2: cmp %esi,%ecx; jl 3f; leave; ret
3: movslq %ecx,%rdx; movzbl (%rdi,%rdx),%r8d; test %r8d,%r8d; je 5f
 lea 1(%rax),%eax; lea (%rcx,%rcx),%edx
4: cmp %esi,%edx; jl 6f
5: lea 1(%rcx),%ecx; jmp 2b
6: movslq %edx,%r8; movb $0,(%rdi,%r8); lea (%rdx,%rcx),%edx; jmp 4b
9: movslq %eax,%rcx; movb $1,(%rdi,%rcx); lea 1(%rax),%eax; jmp 1b

.globl sieve_asis_48
.p2align 6
.skip 48,0x90
sieve_asis_48:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax
1: cmp %esi,%eax; jl 9f
 mov $0,%eax; mov $2,%ecx
2: cmp %esi,%ecx; jl 3f; leave; ret
3: movslq %ecx,%rdx; movzbl (%rdi,%rdx),%r8d; test %r8d,%r8d; je 5f
 lea 1(%rax),%eax; lea (%rcx,%rcx),%edx
4: cmp %esi,%edx; jl 6f
5: lea 1(%rcx),%ecx; jmp 2b
6: movslq %edx,%r8; movb $0,(%rdi,%r8); lea (%rdx,%rcx),%edx; jmp 4b
9: movslq %eax,%rcx; movb $1,(%rdi,%rcx); lea 1(%rax),%eax; jmp 1b

.globl sieve_rotated_0
.p2align 6
.skip 0,0x90
sieve_rotated_0:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax
 cmp %esi,%eax; jge 7f
9: movslq %eax,%rcx; movb $1,(%rdi,%rcx); lea 1(%rax),%eax; cmp %esi,%eax; jl 9b
7: mov $0,%eax; mov $2,%ecx
 cmp %esi,%ecx; jge 8f
3: movslq %ecx,%rdx; movzbl (%rdi,%rdx),%r8d; test %r8d,%r8d; je 5f
 lea 1(%rax),%eax; lea (%rcx,%rcx),%edx
 cmp %esi,%edx; jge 5f
6: movslq %edx,%r8; movb $0,(%rdi,%r8); lea (%rdx,%rcx),%edx; cmp %esi,%edx; jl 6b
5: lea 1(%rcx),%ecx; cmp %esi,%ecx; jl 3b
8: leave; ret

.globl sieve_rotated_16
.p2align 6
.skip 16,0x90
sieve_rotated_16:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax
 cmp %esi,%eax; jge 7f
9: movslq %eax,%rcx; movb $1,(%rdi,%rcx); lea 1(%rax),%eax; cmp %esi,%eax; jl 9b
7: mov $0,%eax; mov $2,%ecx
 cmp %esi,%ecx; jge 8f
3: movslq %ecx,%rdx; movzbl (%rdi,%rdx),%r8d; test %r8d,%r8d; je 5f
 lea 1(%rax),%eax; lea (%rcx,%rcx),%edx
 cmp %esi,%edx; jge 5f
6: movslq %edx,%r8; movb $0,(%rdi,%r8); lea (%rdx,%rcx),%edx; cmp %esi,%edx; jl 6b
5: lea 1(%rcx),%ecx; cmp %esi,%ecx; jl 3b
8: leave; ret

.globl sieve_rotated_32
.p2align 6
.skip 32,0x90
sieve_rotated_32:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax
 cmp %esi,%eax; jge 7f
9: movslq %eax,%rcx; movb $1,(%rdi,%rcx); lea 1(%rax),%eax; cmp %esi,%eax; jl 9b
7: mov $0,%eax; mov $2,%ecx
 cmp %esi,%ecx; jge 8f
3: movslq %ecx,%rdx; movzbl (%rdi,%rdx),%r8d; test %r8d,%r8d; je 5f
 lea 1(%rax),%eax; lea (%rcx,%rcx),%edx
 cmp %esi,%edx; jge 5f
6: movslq %edx,%r8; movb $0,(%rdi,%r8); lea (%rdx,%rcx),%edx; cmp %esi,%edx; jl 6b
5: lea 1(%rcx),%ecx; cmp %esi,%ecx; jl 3b
8: leave; ret

.globl sieve_rotated_48
.p2align 6
.skip 48,0x90
sieve_rotated_48:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax
 cmp %esi,%eax; jge 7f
9: movslq %eax,%rcx; movb $1,(%rdi,%rcx); lea 1(%rax),%eax; cmp %esi,%eax; jl 9b
7: mov $0,%eax; mov $2,%ecx
 cmp %esi,%ecx; jge 8f
3: movslq %ecx,%rdx; movzbl (%rdi,%rdx),%r8d; test %r8d,%r8d; je 5f
 lea 1(%rax),%eax; lea (%rcx,%rcx),%edx
 cmp %esi,%edx; jge 5f
6: movslq %edx,%r8; movb $0,(%rdi,%r8); lea (%rdx,%rcx),%edx; cmp %esi,%edx; jl 6b
5: lea 1(%rcx),%ecx; cmp %esi,%ecx; jl 3b
8: leave; ret

.globl collatz_asis_lea_0
.p2align 6
.skip 0,0x90
collatz_asis_lea_0:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
1: cmp %rdi,%rcx; jb 2f; leave; ret
2: mov $0,%edx; mov %rcx,%rsi
3: cmp $1,%rsi; jne 6f
 cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; jmp 1b
6: mov $1,%r8d; test %rsi,%r8; jne 7f; shr $1,%rsi; jmp 8f
7: lea 1(%rsi,%rsi,2),%rsi
8: lea 1(%rdx),%rdx; jmp 3b


.globl collatz_asis_lea_16
.p2align 6
.skip 16,0x90
collatz_asis_lea_16:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
1: cmp %rdi,%rcx; jb 2f; leave; ret
2: mov $0,%edx; mov %rcx,%rsi
3: cmp $1,%rsi; jne 6f
 cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; jmp 1b
6: mov $1,%r8d; test %rsi,%r8; jne 7f; shr $1,%rsi; jmp 8f
7: lea 1(%rsi,%rsi,2),%rsi
8: lea 1(%rdx),%rdx; jmp 3b


.globl collatz_asis_lea_32
.p2align 6
.skip 32,0x90
collatz_asis_lea_32:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
1: cmp %rdi,%rcx; jb 2f; leave; ret
2: mov $0,%edx; mov %rcx,%rsi
3: cmp $1,%rsi; jne 6f
 cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; jmp 1b
6: mov $1,%r8d; test %rsi,%r8; jne 7f; shr $1,%rsi; jmp 8f
7: lea 1(%rsi,%rsi,2),%rsi
8: lea 1(%rdx),%rdx; jmp 3b


.globl collatz_asis_lea_48
.p2align 6
.skip 48,0x90
collatz_asis_lea_48:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
1: cmp %rdi,%rcx; jb 2f; leave; ret
2: mov $0,%edx; mov %rcx,%rsi
3: cmp $1,%rsi; jne 6f
 cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; jmp 1b
6: mov $1,%r8d; test %rsi,%r8; jne 7f; shr $1,%rsi; jmp 8f
7: lea 1(%rsi,%rsi,2),%rsi
8: lea 1(%rdx),%rdx; jmp 3b


.globl collatz_all_lea_0
.p2align 6
.skip 0,0x90
collatz_all_lea_0:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
 cmp %rdi,%rcx; jae 9f
2: mov $0,%edx; mov %rcx,%rsi
 cmp $1,%rsi; je 4f
6: mov $1,%r8d; lea 1(%rsi,%rsi,2),%r9; mov %rsi,%r10; shr $1,%r10; test %rsi,%r8; mov %r10,%rsi; cmovne %r9,%rsi
 lea 1(%rdx),%rdx; cmp $1,%rsi; jne 6b
4: cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; cmp %rdi,%rcx; jb 2b
9: leave; ret


.globl collatz_all_lea_16
.p2align 6
.skip 16,0x90
collatz_all_lea_16:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
 cmp %rdi,%rcx; jae 9f
2: mov $0,%edx; mov %rcx,%rsi
 cmp $1,%rsi; je 4f
6: mov $1,%r8d; lea 1(%rsi,%rsi,2),%r9; mov %rsi,%r10; shr $1,%r10; test %rsi,%r8; mov %r10,%rsi; cmovne %r9,%rsi
 lea 1(%rdx),%rdx; cmp $1,%rsi; jne 6b
4: cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; cmp %rdi,%rcx; jb 2b
9: leave; ret


.globl collatz_all_lea_32
.p2align 6
.skip 32,0x90
collatz_all_lea_32:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
 cmp %rdi,%rcx; jae 9f
2: mov $0,%edx; mov %rcx,%rsi
 cmp $1,%rsi; je 4f
6: mov $1,%r8d; lea 1(%rsi,%rsi,2),%r9; mov %rsi,%r10; shr $1,%r10; test %rsi,%r8; mov %r10,%rsi; cmovne %r9,%rsi
 lea 1(%rdx),%rdx; cmp $1,%rsi; jne 6b
4: cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; cmp %rdi,%rcx; jb 2b
9: leave; ret


.globl collatz_all_lea_48
.p2align 6
.skip 48,0x90
collatz_all_lea_48:
 .byte 0x40; push %rbp; mov %rsp,%rbp; sub $0x40,%rsp; mov $0,%eax; mov $1,%ecx
 cmp %rdi,%rcx; jae 9f
2: mov $0,%edx; mov %rcx,%rsi
 cmp $1,%rsi; je 4f
6: mov $1,%r8d; lea 1(%rsi,%rsi,2),%r9; mov %rsi,%r10; shr $1,%r10; test %rsi,%r8; mov %r10,%rsi; cmovne %r9,%rsi
 lea 1(%rdx),%rdx; cmp $1,%rsi; jne 6b
4: cmp %rax,%rdx; jbe 5f; mov %rdx,%rax
5: lea 1(%rcx),%rcx; cmp %rdi,%rcx; jb 2b
9: leave; ret


.section .note.GNU-stack,"",@progbits
