00000000053f1ad0 <executable_eh_frame_walk>:
push   %rbp
push   %r15
push   %r14
push   %r13
push   %r12
push   %rbx
sub    $0x98,%rsp
mov    0x38(%rdi),%rax
mov    %rdx,%r14
mov    %esi,%edx
mov    0x48(%rdi),%rcx
mov    0xc8(%rdi),%r11
mov    0xe0(%rdi),%rbx
test   %r14,%r14
mov    (%rax,%rdx,8),%r10
mov    0x50(%rdi),%rax
mov    (%rcx,%rdx,8),%r9
lea    0xf(%rsp),%rcx
cmovne %r14,%rcx
mov    %rcx,0x28(%rsp)
mov    (%rax,%rdx,4),%eax
mov    %eax,0x1c(%rsp)
mov    0x58(%rdi),%rax
mov    (%rax,%rdx,4),%ebp
setne  %al
test   %ebp,%ebp
setne  %cl
and    %al,%cl
cmp    $0x1,%cl
jne    53f1b73 <executable_eh_frame_walk+0xa3>
mov    $0x40,%ecx
mov    $0xffffffffffffffff,%rdx
xor    %eax,%eax
vpxor  %xmm0,%xmm0,%xmm0
mov    %ebp,%edi
mov    %ebp,%esi
nopl   0x0(%rax)
sub    $0x40,%esi
mov    %eax,%r8d
cmovae %ecx,%edi
add    $0x40,%eax
bzhi   %rdi,%rdx,%rdi
kmovq  %rdi,%k1
mov    %esi,%edi
vmovdqu8 %zmm0,(%r14,%r8,1){%k1}
cmp    %eax,%ebp
ja     53f1b50 <executable_eh_frame_walk+0x80>
test   %r9,%r9
setne  %al
test   %r10,%r10
sete   %cl
cmp    $0x8,%r10
setae  %dl
and    %al,%dl
cmp    $0x1,%dl
jne    53f1d49 <executable_eh_frame_walk+0x279>
mov    0x1c(%rsp),%edi
mov    0x28(%rsp),%r8
mov    $0x1,%eax
mov    %rbx,0x30(%rsp)
xor    %r15d,%r15d
vpxor  %xmm1,%xmm1,%xmm1
mov    %r10,%rsi
movq   $0x0,0x10(%rsp)
mov    %r9,0x48(%rsp)
mov    %r10,0x40(%rsp)
mov    %r11,0x38(%rsp)
mov    %rax,0x20(%rsp)
add    %edi,%ebp
mov    %edi,%r12d
mov    %ebp,%ebx
jmp    53f1bfd <executable_eh_frame_walk+0x12d>
data16 data16 cs nopw 0x0(%rax,%rax,1)
mov    $0x1,%al
mov    %r10,%r15
mov    %r10,%rsi
sub    %r15,%rsi
test   %al,%al
je     53f1d5a <executable_eh_frame_walk+0x28a>
cmp    $0x7,%rsi
jbe    53f1d5a <executable_eh_frame_walk+0x28a>
mov    (%r9,%r15,1),%rdx
test   %edx,%edx
je     53f1be0 <executable_eh_frame_walk+0x110>
mov    $0xffffffff,%ecx
cmp    $0x4,%edx
jb     53f1d83 <executable_eh_frame_walk+0x2b3>
add    $0xfffffffffffffffc,%rsi
mov    %edx,%r13d
cmp    %rsi,%r13
ja     53f1d83 <executable_eh_frame_walk+0x2b3>
mov    %rdx,%rax
shr    $0x20,%rax
je     53f1c80 <executable_eh_frame_walk+0x1b0>
cmp    %ebp,%r12d
jae    53f1d10 <executable_eh_frame_walk+0x240>
neg    %rax
mov    0x20(%rsp),%rcx
mov    %r12d,%r12d
lea    0x4(%r15,%rax,1),%rax
vpbroadcastq %rax,%zmm0
lea    0x8(%r15),%rax
vpcmpeqq %zmm0,%zmm1,%k0
lea    -0x1(%rcx),%esi
kmovd  %k0,%ecx
and    %sil,%cl
nop
mov    (%r11,%r12,4),%esi
cmp    %rsi,%rax
jbe    53f1ce6 <executable_eh_frame_walk+0x216>
inc    %r12
cmp    %r12,%rbx
jne    53f1c60 <executable_eh_frame_walk+0x190>
xor    %eax,%eax
mov    %ebp,%r12d
jmp    53f1d12 <executable_eh_frame_walk+0x242>
nopl   0x0(%rax,%rax,1)
cmpl   $0xff,0x20(%rsp)
ja     53f1cc8 <executable_eh_frame_walk+0x1f8>
mov    %r9,%rdi
mov    %r15,%rsi
vmovdqu64 %zmm1,0x50(%rsp)
vzeroupper
call   53f1da0 <executable_cie_indexable>
vmovdqu64 0x50(%rsp),%zmm1
mov    0x28(%rsp),%r8
mov    0x1c(%rsp),%edi
mov    0x38(%rsp),%r11
mov    0x40(%rsp),%r10
mov    0x48(%rsp),%r9
jmp    53f1cca <executable_eh_frame_walk+0x1fa>
xor    %eax,%eax
mov    0x20(%rsp),%rcx
kmovd  %ecx,%k1
add    %ecx,%ecx
vpbroadcastq %r15,%zmm1{%k1}
mov    %rcx,0x20(%rsp)
add    $0x4,%r15
jmp    53f1d36 <executable_eh_frame_walk+0x266>
cmp    $0xc,%edx
jb     53f1d10 <executable_eh_frame_walk+0x240>
test   %cl,%cl
je     53f1d10 <executable_eh_frame_walk+0x240>
cmp    %rsi,%rax
jne    53f1d10 <executable_eh_frame_walk+0x240>
mov    0x30(%rsp),%rax
movzbl (%rax,%r12,1),%eax
and    $0x7f,%al
cmp    $0x5,%al
sete   %al
jmp    53f1d12 <executable_eh_frame_walk+0x242>
nopw   0x0(%rax,%rax,1)
xor    %eax,%eax
mov    %r12d,%ecx
add    $0x4,%r15
sub    %edi,%ecx
test   %r14,%r14
cmove  %r14,%rcx
inc    %r12d
movb   $0x1,(%r8,%rcx,1)
mov    0x10(%rsp),%rcx
inc    %ecx
mov    %rcx,0x10(%rsp)
add    %r13,%r15
mov    %r10,%rsi
sub    %r15,%rsi
test   %al,%al
jne    53f1bf3 <executable_eh_frame_walk+0x123>
jmp    53f1d5a <executable_eh_frame_walk+0x28a>
or     %cl,%al
movq   $0x0,0x10(%rsp)
xor    %r15d,%r15d
mov    %r10,%rsi
mov    $0xffffffff,%ecx
test   %al,%al
je     53f1d83 <executable_eh_frame_walk+0x2b3>
cmp    %r10,%r15
jne    53f1d71 <executable_eh_frame_walk+0x2a1>
mov    0x10(%rsp),%rax
mov    %eax,%ecx
jmp    53f1d83 <executable_eh_frame_walk+0x2b3>
cmp    $0x4,%rsi
jb     53f1d83 <executable_eh_frame_walk+0x2b3>
xor    %eax,%eax
cmp    (%r9,%r15,1),%eax
sbb    %ecx,%ecx
or     0x10(%rsp),%ecx
mov    %ecx,%eax
add    $0x98,%rsp
pop    %rbx
pop    %r12
pop    %r13
pop    %r14
pop    %r15
pop    %rbp
vzeroupper
ret
