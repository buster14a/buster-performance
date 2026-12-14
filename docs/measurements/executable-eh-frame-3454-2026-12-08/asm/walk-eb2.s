0000000004e9ff70 <executable_eh_frame_walk>:
push   %rbp
push   %r15
push   %r14
push   %r13
push   %r12
push   %rbx
sub    $0x98,%rsp
mov    0x48(%rdi),%r10
mov    0x38(%rdi),%rax
mov    %esi,%r9d
mov    (%r10,%r9,8),%r15
mov    (%rax,%r9,8),%r11
test   %r15,%r15
setne  %al
test   %r11,%r11
sete   %r10b
cmp    $0x8,%r11
setae  %sil
and    %al,%sil
cmp    $0x1,%sil
jne    4ea01fe <executable_eh_frame_walk+0x28e>
mov    %rdx,0x8(%rsp)
mov    0x50(%rdi),%rsi
mov    0x58(%rdi),%rdx
mov    0xe0(%rdi),%rax
mov    0xc8(%rdi),%r14
sub    %rcx,%r8
mov    %rdi,0x18(%rsp)
mov    %rcx,0x20(%rsp)
xor    %ebp,%ebp
vpxor  %xmm1,%xmm1,%xmm1
xor    %edi,%edi
mov    %r11,0x38(%rsp)
mov    %r8,0x28(%rsp)
mov    $0x1,%r8d
mov    (%rsi,%r9,4),%r13d
mov    (%rdx,%r9,4),%r9d
mov    %rax,0x30(%rsp)
mov    %r11,%rsi
add    %r13d,%r9d
mov    %r9d,%r12d
mov    %r9d,0x14(%rsp)
jmp    4ea003d <executable_eh_frame_walk+0xcd>
data16 data16 data16 cs nopw 0x0(%rax,%rax,1)
mov    $0x1,%al
mov    %r11,%rbp
mov    %r11,%rsi
sub    %rbp,%rsi
test   %al,%al
je     4ea0208 <executable_eh_frame_walk+0x298>
cmp    $0x7,%rsi
jbe    4ea0208 <executable_eh_frame_walk+0x298>
mov    (%r15,%rbp,1),%rdx
test   %edx,%edx
je     4ea0020 <executable_eh_frame_walk+0xb0>
mov    $0xffffffff,%ecx
cmp    $0x4,%edx
jb     4ea022a <executable_eh_frame_walk+0x2ba>
add    $0xfffffffffffffffc,%rsi
mov    %edx,%ebx
cmp    %rsi,%rbx
ja     4ea022a <executable_eh_frame_walk+0x2ba>
mov    %rdx,%rax
shr    $0x20,%rax
je     4ea00c0 <executable_eh_frame_walk+0x150>
cmp    %r9d,%r13d
jae    4ea01e0 <executable_eh_frame_walk+0x270>
neg    %rax
lea    -0x1(%r8),%esi
mov    %r13d,%r13d
lea    0x4(%rbp,%rax,1),%rax
vpbroadcastq %rax,%zmm0
lea    0x8(%rbp),%rax
vpcmpeqq %zmm0,%zmm1,%k0
kmovd  %k0,%ecx
and    %sil,%cl
nopw   0x0(%rax,%rax,1)
mov    (%r14,%r13,4),%esi
cmp    %rsi,%rax
jbe    4ea0126 <executable_eh_frame_walk+0x1b6>
inc    %r13
cmp    %r13,%r12
jne    4ea00a0 <executable_eh_frame_walk+0x130>
xor    %eax,%eax
mov    %r9d,%r13d
jmp    4ea01e2 <executable_eh_frame_walk+0x272>
nopl   0x0(%rax,%rax,1)
cmp    $0xff,%r8d
ja     4ea010d <executable_eh_frame_walk+0x19d>
mov    %rdi,0x48(%rsp)
mov    %r15,%rdi
mov    %rbp,%rsi
mov    %r8,0x40(%rsp)
vmovdqu64 %zmm1,0x50(%rsp)
vzeroupper
call   4ea0250 <executable_cie_indexable>
vmovdqu64 0x50(%rsp),%zmm1
mov    0x40(%rsp),%r8
mov    0x14(%rsp),%r9d
mov    0x48(%rsp),%rdi
mov    0x38(%rsp),%r11
jmp    4ea010f <executable_eh_frame_walk+0x19f>
xor    %eax,%eax
kmovd  %r8d,%k1
add    %r8d,%r8d
vpbroadcastq %rbp,%zmm1{%k1}
add    $0x4,%rbp
jmp    4ea01eb <executable_eh_frame_walk+0x27b>
cmp    $0xc,%edx
jb     4ea01e0 <executable_eh_frame_walk+0x270>
test   %cl,%cl
je     4ea01e0 <executable_eh_frame_walk+0x270>
cmp    %rsi,%rax
jne    4ea01e0 <executable_eh_frame_walk+0x270>
mov    0x30(%rsp),%rax
movzbl (%rax,%r13,1),%eax
and    $0x7f,%al
cmp    $0x5,%al
sete   %al
jne    4ea01e2 <executable_eh_frame_walk+0x272>
cmpq   $0x0,0x8(%rsp)
je     4ea01e2 <executable_eh_frame_walk+0x272>
mov    0x18(%rsp),%rdx
mov    0xd8(%rdx),%rax
mov    0xe0(%rdx),%rcx
movslq (%rax,%r13,4),%rax
cmpb   $0x0,(%rcx,%r13,1)
jns    4ea018e <executable_eh_frame_walk+0x21e>
mov    0xf0(%rdx),%rcx
mov    %eax,%eax
mov    (%rcx,%rax,8),%rax
mov    0xb8(%rdx),%rcx
mov    0xd0(%rdx),%rdx
mov    (%rdx,%r13,4),%edx
mov    (%rcx,%rdx,4),%ecx
sub    0x20(%rsp),%rcx
add    %rax,%rcx
movslq %ecx,%rsi
setno  %dl
cmp    %rcx,%rsi
sete   %al
and    %dl,%al
mov    0x28(%rsp),%rdx
lea    (%rdx,%rbp,1),%ecx
mov    %esi,%edx
mov    0x8(%rsp),%rsi
shl    $0x20,%rcx
or     %rcx,%rdx
mov    %rdx,(%rsi)
add    $0x8,%rsi
mov    %rsi,0x8(%rsp)
jmp    4ea01e2 <executable_eh_frame_walk+0x272>
nopl   (%rax)
xor    %eax,%eax
add    $0x4,%rbp
inc    %edi
inc    %r13d
add    %rbx,%rbp
mov    %r11,%rsi
sub    %rbp,%rsi
test   %al,%al
jne    4ea0033 <executable_eh_frame_walk+0xc3>
jmp    4ea0208 <executable_eh_frame_walk+0x298>
or     %r10b,%al
xor    %edi,%edi
xor    %ebp,%ebp
mov    %r11,%rsi
mov    $0xffffffff,%ecx
test   %al,%al
je     4ea022a <executable_eh_frame_walk+0x2ba>
cmp    %r11,%rbp
jne    4ea021a <executable_eh_frame_walk+0x2aa>
mov    %edi,%ecx
jmp    4ea022a <executable_eh_frame_walk+0x2ba>
cmp    $0x4,%rsi
jb     4ea022a <executable_eh_frame_walk+0x2ba>
xor    %eax,%eax
cmp    (%r15,%rbp,1),%eax
sbb    %ecx,%ecx
or     %edi,%ecx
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
