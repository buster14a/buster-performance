00000000053f1f50 <executable_eh_frame_walk>:
push   %rbp
push   %r15
push   %r14
push   %r13
push   %r12
push   %rbx
sub    $0x78,%rsp
mov    %rdx,%r14
mov    %esi,%edx
mov    0x38(%rdi),%rax
mov    0x50(%rdi),%rsi
mov    0x48(%rdi),%rcx
mov    (%rsi,%rdx,4),%r11d
mov    (%rax,%rdx,8),%r10
mov    0x58(%rdi),%rax
mov    (%rcx,%rdx,8),%r9
lea    0x0(,%r11,4),%rbp
add    0xc8(%rdi),%rbp
add    0xe0(%rdi),%r11
mov    (%rax,%rdx,4),%ebx
test   %rbx,%rbx
je     53f1fe3 <executable_eh_frame_walk+0x93>
mov    $0x40,%ecx
mov    $0xffffffffffffffff,%rdx
xor    %eax,%eax
vpxor  %xmm0,%xmm0,%xmm0
mov    %ebx,%edi
mov    %ebx,%esi
data16 data16 data16 cs nopw 0x0(%rax,%rax,1)
sub    $0x40,%esi
mov    %eax,%r8d
cmovae %ecx,%edi
add    $0x40,%eax
bzhi   %rdi,%rdx,%rdi
kmovq  %rdi,%k1
mov    %esi,%edi
vmovdqu8 %zmm0,(%r14,%r8,1){%k1}
cmp    %ebx,%eax
jb     53f1fc0 <executable_eh_frame_walk+0x70>
test   %r9,%r9
setne  %al
test   %r10,%r10
sete   %cl
cmp    $0x8,%r10
setae  %dl
and    %al,%dl
cmp    $0x1,%dl
jne    53f2186 <executable_eh_frame_walk+0x236>
mov    $0x1,%r8d
mov    %r11,0x8(%rsp)
vpxor  %xmm1,%xmm1,%xmm1
xor    %r13d,%r13d
mov    %r10,%rsi
xor    %r15d,%r15d
xor    %edi,%edi
mov    %r9,0x18(%rsp)
mov    %r10,0x10(%rsp)
jmp    53f204d <executable_eh_frame_walk+0xfd>
nopw   0x0(%rax,%rax,1)
mov    $0x1,%al
mov    %r10,%r15
mov    %r10,%rsi
sub    %r15,%rsi
test   %al,%al
je     53f2190 <executable_eh_frame_walk+0x240>
cmp    $0x7,%rsi
jbe    53f2190 <executable_eh_frame_walk+0x240>
mov    (%r9,%r15,1),%rdx
test   %edx,%edx
je     53f2030 <executable_eh_frame_walk+0xe0>
mov    $0xffffffff,%ecx
cmp    $0x4,%edx
jb     53f21b2 <executable_eh_frame_walk+0x262>
add    $0xfffffffffffffffc,%rsi
mov    %edx,%r12d
cmp    %rsi,%r12
ja     53f21b2 <executable_eh_frame_walk+0x262>
mov    %rdx,%rax
shr    $0x20,%rax
je     53f20d0 <executable_eh_frame_walk+0x180>
cmp    %ebx,%r13d
jae    53f2160 <executable_eh_frame_walk+0x210>
neg    %rax
lea    -0x1(%r8),%esi
mov    %r13d,%r13d
lea    0x4(%r15,%rax,1),%rax
vpbroadcastq %rax,%zmm0
lea    0x8(%r15),%rax
vpcmpeqq %zmm0,%zmm1,%k0
kmovd  %k0,%ecx
and    %sil,%cl
nopl   0x0(%rax,%rax,1)
mov    0x0(%rbp,%r13,4),%esi
cmp    %rsi,%rax
jbe    53f2133 <executable_eh_frame_walk+0x1e3>
inc    %r13
cmp    %r13,%rbx
jne    53f20b0 <executable_eh_frame_walk+0x160>
xor    %eax,%eax
mov    %ebx,%r13d
jmp    53f2162 <executable_eh_frame_walk+0x212>
nopl   0x0(%rax)
cmp    $0xff,%r8d
ja     53f211d <executable_eh_frame_walk+0x1cd>
mov    %rdi,0x28(%rsp)
mov    %r9,%rdi
mov    %r15,%rsi
mov    %r8,0x20(%rsp)
vmovdqu64 %zmm1,0x30(%rsp)
vzeroupper
call   53f21d0 <executable_cie_indexable>
vmovdqu64 0x30(%rsp),%zmm1
mov    0x20(%rsp),%r8
mov    0x28(%rsp),%rdi
mov    0x10(%rsp),%r10
mov    0x18(%rsp),%r9
jmp    53f211f <executable_eh_frame_walk+0x1cf>
xor    %eax,%eax
kmovd  %r8d,%k1
add    %r8d,%r8d
vpbroadcastq %r15,%zmm1{%k1}
add    $0x4,%r15
jmp    53f2173 <executable_eh_frame_walk+0x223>
cmp    $0xc,%edx
jb     53f2160 <executable_eh_frame_walk+0x210>
test   %cl,%cl
je     53f2160 <executable_eh_frame_walk+0x210>
cmp    %rsi,%rax
jne    53f2160 <executable_eh_frame_walk+0x210>
mov    0x8(%rsp),%rax
movzbl (%rax,%r13,1),%eax
and    $0x7f,%al
cmp    $0x5,%al
sete   %al
jmp    53f2162 <executable_eh_frame_walk+0x212>
data16 data16 cs nopw 0x0(%rax,%rax,1)
xor    %eax,%eax
mov    %r13d,%ecx
add    $0x4,%r15
inc    %edi
inc    %r13d
movb   $0x1,(%r14,%rcx,1)
add    %r12,%r15
mov    %r10,%rsi
sub    %r15,%rsi
test   %al,%al
jne    53f2043 <executable_eh_frame_walk+0xf3>
jmp    53f2190 <executable_eh_frame_walk+0x240>
or     %cl,%al
xor    %edi,%edi
xor    %r15d,%r15d
mov    %r10,%rsi
mov    $0xffffffff,%ecx
test   %al,%al
je     53f21b2 <executable_eh_frame_walk+0x262>
cmp    %r10,%r15
jne    53f21a2 <executable_eh_frame_walk+0x252>
mov    %edi,%ecx
jmp    53f21b2 <executable_eh_frame_walk+0x262>
cmp    $0x4,%rsi
jb     53f21b2 <executable_eh_frame_walk+0x262>
xor    %eax,%eax
cmp    (%r9,%r15,1),%eax
sbb    %ecx,%ecx
or     %edi,%ecx
mov    %ecx,%eax
add    $0x78,%rsp
pop    %rbx
pop    %r12
pop    %r13
pop    %r14
pop    %r15
pop    %rbp
vzeroupper
ret
