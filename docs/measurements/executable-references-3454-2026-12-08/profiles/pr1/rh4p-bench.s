
rf/compiler-rh4p:     file format elf64-x86-64


Disassembly of section .text.buster_start:

Disassembly of section .text.buster_checker:

Disassembly of section .text:

0000000004e91e60 <executable_benchmark_references>:
 4e91e60:	push   %rbp
 4e91e61:	mov    %rsp,%rbp
 4e91e64:	push   %r15
 4e91e66:	push   %r14
 4e91e68:	push   %r13
 4e91e6a:	push   %r12
 4e91e6c:	push   %rbx
 4e91e6d:	and    $0xffffffffffffffc0,%rsp
 4e91e71:	sub    $0x480,%rsp
 4e91e78:	mov    %edx,0x3c(%rsp)
 4e91e7c:	mov    %esi,0x40(%rsp)
 4e91e80:	mov    %edi,0x38(%rsp)
 4e91e84:	lea    0x1c0(%rsp),%rdi
 4e91e8c:	mov    $0x29914,%esi
 4e91e91:	mov    $0x10000,%edx
 4e91e96:	call   4ea3e80 <arena_reserve_small>
 4e91e9b:	lea    0x258(%rsp),%rdi
 4e91ea3:	mov    $0x1000,%esi
 4e91ea8:	mov    $0x10000,%edx
 4e91ead:	call   4ea3e80 <arena_reserve_small>
 4e91eb2:	mov    %fs:0x0,%rax
 4e91ebb:	cmpq   $0x0,%fs:0xffffffffffffc738
 4e91ec5:	lea    -0x38c8(%rax),%rbx
 4e91ecc:	jne    4e91f0d <executable_benchmark_references+0xad>
 4e91ece:	lea    0x48(%rsp),%rdi
 4e91ed3:	movabs $0x1000000000,%rsi
 4e91edd:	mov    $0x400000,%edx
 4e91ee2:	call   4ea3e80 <arena_reserve_small>
 4e91ee7:	vmovdqu64 0x70(%rsp),%zmm1
 4e91ef2:	vmovupd 0x48(%rsp),%zmm0
 4e91efd:	vmovdqu64 %zmm1,0x28(%rbx)
 4e91f07:	vmovupd %zmm0,(%rbx)
 4e91f0d:	mov    %fs:0xffffffffffffc740,%rax
 4e91f16:	mov    $0x1eb0,%esi
 4e91f1b:	mov    $0x8,%edx
 4e91f20:	mov    %rbx,%rdi
 4e91f23:	mov    %rax,(%rsp)
 4e91f27:	vzeroupper
 4e91f2a:	call   4ea3540 <arena_push>
 4e91f2f:	mov    $0x1f48,%esi
 4e91f34:	mov    $0x8,%edx
 4e91f39:	mov    %rbx,%rdi
 4e91f3c:	mov    %rax,%r13
 4e91f3f:	call   4ea3540 <arena_push>
 4e91f44:	mov    $0x210,%esi
 4e91f49:	mov    $0x8,%edx
 4e91f4e:	mov    %rbx,%rdi
 4e91f51:	mov    %rax,%r14
 4e91f54:	call   4ea3540 <arena_push>
 4e91f59:	mov    $0x210,%esi
 4e91f5e:	mov    $0x8,%edx
 4e91f63:	mov    %rbx,%rdi
 4e91f66:	mov    %rax,%r15
 4e91f69:	call   4ea3540 <arena_push>
 4e91f6e:	mov    $0x210,%esi
 4e91f73:	mov    $0x8,%edx
 4e91f78:	mov    %rbx,%rdi
 4e91f7b:	mov    %rax,%r12
 4e91f7e:	call   4ea3540 <arena_push>
 4e91f83:	mov    $0x8008,%esi
 4e91f88:	mov    $0x1,%edx
 4e91f8d:	mov    %rbx,%rdi
 4e91f90:	mov    %rax,%rbx
 4e91f93:	call   4ea3540 <arena_push>
 4e91f98:	cmpq   $0x0,0x1c0(%rsp)
 4e91fa1:	setne  %cl
 4e91fa4:	cmpq   $0x0,0x258(%rsp)
 4e91fad:	setne  %dl
 4e91fb0:	and    %cl,%dl
 4e91fb2:	test   %r13,%r13
 4e91fb5:	setne  %cl
 4e91fb8:	and    %dl,%cl
 4e91fba:	test   %r14,%r14
 4e91fbd:	setne  %dl
 4e91fc0:	test   %r15,%r15
 4e91fc3:	setne  %sil
 4e91fc7:	and    %dl,%sil
 4e91fca:	and    %cl,%sil
 4e91fcd:	test   %r12,%r12
 4e91fd0:	setne  %cl
 4e91fd3:	test   %rbx,%rbx
 4e91fd6:	setne  %dl
 4e91fd9:	and    %cl,%dl
 4e91fdb:	test   %rax,%rax
 4e91fde:	setne  %cl
 4e91fe1:	and    %dl,%cl
 4e91fe3:	and    %sil,%cl
 4e91fe6:	cmp    $0x1,%cl
 4e91fe9:	jne    4e9301a <executable_benchmark_references+0x11ba>
 4e91fef:	mov    %r14,0x28(%rsp)
 4e91ff4:	mov    %r13,0x18(%rsp)
 4e91ff9:	mov    %rax,0x20(%rsp)
 4e91ffe:	sub    $0x20,%rsp
 4e92002:	vmovupd -0x431962a(%rip),%xmm0        # b789e0 <executable_pointer_bytes.bytes+0x40>
 4e9200a:	lea    0x68(%rsp),%rdi
 4e9200f:	lea    0x1e0(%rsp),%rsi
 4e92017:	lea    0x278(%rsp),%rdx
 4e9201f:	vmovupd %xmm0,(%rsp)
 4e92024:	movq   $0x4,0x10(%rsp)
 4e9202d:	call   4ea2b10 <link_initialize>
 4e92032:	add    $0x20,%rsp
 4e92036:	test   %al,%al
 4e92038:	je     4e9301a <executable_benchmark_references+0x11ba>
 4e9203e:	mov    0x18(%rsp),%rdi
 4e92043:	mov    $0x1eb0,%edx
 4e92048:	xor    %esi,%esi
 4e9204a:	call   57060e0 <memset>
 4e9204f:	mov    0x28(%rsp),%rdi
 4e92054:	mov    $0x1f48,%edx
 4e92059:	xor    %esi,%esi
 4e9205b:	call   57060e0 <memset>
 4e92060:	vxorpd %xmm0,%xmm0,%xmm0
 4e92064:	vmovupd %zmm0,0x1c0(%r15)
 4e9206b:	vmovupd %zmm0,(%r15)
 4e92071:	vmovupd %zmm0,0x40(%r15)
 4e92078:	vmovupd %zmm0,0x80(%r15)
 4e9207f:	vmovupd %zmm0,0xc0(%r15)
 4e92086:	vmovupd %zmm0,0x100(%r15)
 4e9208d:	vmovupd %zmm0,0x140(%r15)
 4e92094:	vmovupd %zmm0,0x180(%r15)
 4e9209b:	vmovupd %zmm0,0x1d0(%r15)
 4e920a5:	vmovupd %zmm0,0x1c0(%r12)
 4e920ad:	vmovupd %zmm0,(%r12)
 4e920b4:	vmovupd %zmm0,0x40(%r12)
 4e920bc:	vmovupd %zmm0,0x80(%r12)
 4e920c4:	vmovupd %zmm0,0xc0(%r12)
 4e920cc:	vmovupd %zmm0,0x100(%r12)
 4e920d4:	vmovupd %zmm0,0x140(%r12)
 4e920dc:	vmovupd %zmm0,0x180(%r12)
 4e920e4:	vmovupd %zmm0,0x1d0(%r12)
 4e920ef:	vmovupd %zmm0,0x1c0(%rbx)
 4e920f6:	vmovupd %zmm0,(%rbx)
 4e920fc:	vmovupd %zmm0,0x40(%rbx)
 4e92103:	vmovupd %zmm0,0x80(%rbx)
 4e9210a:	vmovupd %zmm0,0xc0(%rbx)
 4e92111:	vmovupd %zmm0,0x100(%rbx)
 4e92118:	vmovupd %zmm0,0x140(%rbx)
 4e9211f:	vmovupd %zmm0,0x180(%rbx)
 4e92126:	vmovupd %zmm0,0x1d0(%rbx)
 4e92130:	mov    0xb0(%rsp),%r8d
 4e92138:	cmp    0xb4(%rsp),%r8d
 4e92140:	jne    4e92159 <executable_benchmark_references+0x2f9>
 4e92142:	cmpl   $0x0,0x180(%rsp)
 4e9214a:	mov    (%rsp),%r14
 4e9214e:	jne    4e929de <executable_benchmark_references+0xb7e>
 4e92154:	jmp    4e929d3 <executable_benchmark_references+0xb73>
 4e92159:	mov    0x68(%rsp),%rax
 4e9215e:	mov    %r8,%rcx
 4e92161:	shl    $0x4,%rcx
 4e92165:	vxorpd %xmm0,%xmm0,%xmm0
 4e92169:	mov    (%rsp),%r14
 4e9216d:	mov    %rbx,0x10(%rsp)
 4e92172:	xor    %ebx,%ebx
 4e92174:	movb   $0xd,(%rax,%r8,1)
 4e92179:	mov    0x70(%rsp),%rax
 4e9217e:	movb   $0x3,(%rax,%r8,1)
 4e92183:	mov    0x78(%rsp),%rax
 4e92188:	movl   $0x0,(%rax,%r8,4)
 4e92190:	mov    0x80(%rsp),%rax
 4e92198:	movq   $0x1000,(%rax,%r8,8)
 4e921a0:	mov    0x88(%rsp),%rax
 4e921a8:	vmovupd %xmm0,(%rax,%rcx,1)
 4e921ad:	mov    0x90(%rsp),%rax
 4e921b5:	movq   $0x0,(%rax,%r8,8)
 4e921bd:	mov    0x98(%rsp),%rax
 4e921c5:	movl   $0x0,(%rax,%r8,4)
 4e921cd:	mov    0xa0(%rsp),%rax
 4e921d5:	movl   $0x0,(%rax,%r8,4)
 4e921dd:	mov    0xa8(%rsp),%rax
 4e921e5:	movq   $0x0,(%rax,%r8,8)
 4e921ed:	incl   0xb0(%rsp)
 4e921f4:	test   %r8d,%r8d
 4e921f7:	je     4e929de <executable_benchmark_references+0xb7e>
 4e921fd:	mov    0xa8(%rsp),%rax
 4e92205:	mov    $0x11000,%ecx
 4e9220a:	movq   $0x10000,(%rax,%r8,8)
 4e92212:	mov    $0x1,%eax
 4e92217:	mov    0xb0(%rsp),%edx
 4e9221e:	cmp    0xb4(%rsp),%edx
 4e92225:	je     4e929c9 <executable_benchmark_references+0xb69>
 4e9222b:	nopl   0x0(%rax,%rax,1)
 4e92230:	mov    0x68(%rsp),%rdi
 4e92235:	xor    %esi,%esi
 4e92237:	cmp    $0x3c,%rax
 4e9223b:	setb   %sil
 4e9223f:	lea    0x8(%rsi,%rsi,4),%esi
 4e92243:	mov    %sil,(%rdi,%rdx,1)
 4e92247:	mov    %rdx,%rdi
 4e9224a:	shl    $0x4,%rdi
 4e9224e:	mov    0x70(%rsp),%rsi
 4e92253:	movb   $0x3,(%rsi,%rdx,1)
 4e92257:	mov    0x78(%rsp),%rsi
 4e9225c:	movl   $0x0,(%rsi,%rdx,4)
 4e92263:	mov    0x80(%rsp),%rsi
 4e9226b:	movq   $0x1000,(%rsi,%rdx,8)
 4e92273:	mov    0x88(%rsp),%rsi
 4e9227b:	vmovupd %xmm0,(%rsi,%rdi,1)
 4e92280:	mov    0x90(%rsp),%rsi
 4e92288:	movq   $0x0,(%rsi,%rdx,8)
 4e92290:	mov    0x98(%rsp),%rsi
 4e92298:	movl   $0x0,(%rsi,%rdx,4)
 4e9229f:	mov    0xa0(%rsp),%rsi
 4e922a7:	movl   $0x0,(%rsi,%rdx,4)
 4e922ae:	mov    0xa8(%rsp),%rsi
 4e922b6:	movq   $0x0,(%rsi,%rdx,8)
 4e922be:	incl   0xb0(%rsp)
 4e922c5:	test   %rdx,%rdx
 4e922c8:	je     4e929de <executable_benchmark_references+0xb7e>
 4e922ce:	mov    0xa8(%rsp),%rsi
 4e922d6:	cmp    $0x3c,%rax
 4e922da:	cmove  %edx,%ebx
 4e922dd:	mov    %rcx,(%rsi,%rdx,8)
 4e922e1:	cmp    $0x3e,%rax
 4e922e5:	ja     4e923db <executable_benchmark_references+0x57b>
 4e922eb:	mov    0xb0(%rsp),%edx
 4e922f2:	cmp    0xb4(%rsp),%edx
 4e922f9:	je     4e929c9 <executable_benchmark_references+0xb69>
 4e922ff:	mov    0x68(%rsp),%rdi
 4e92304:	xor    %esi,%esi
 4e92306:	cmp    $0x3b,%rax
 4e9230a:	setb   %sil
 4e9230e:	lea    0x8(%rsi,%rsi,4),%esi
 4e92312:	mov    %sil,(%rdi,%rdx,1)
 4e92316:	mov    %rdx,%rdi
 4e92319:	shl    $0x4,%rdi
 4e9231d:	mov    0x70(%rsp),%rsi
 4e92322:	movb   $0x3,(%rsi,%rdx,1)
 4e92326:	mov    0x78(%rsp),%rsi
 4e9232b:	movl   $0x0,(%rsi,%rdx,4)
 4e92332:	mov    0x80(%rsp),%rsi
 4e9233a:	movq   $0x1000,(%rsi,%rdx,8)
 4e92342:	mov    0x88(%rsp),%rsi
 4e9234a:	vmovupd %xmm0,(%rsi,%rdi,1)
 4e9234f:	mov    0x90(%rsp),%rsi
 4e92357:	movq   $0x0,(%rsi,%rdx,8)
 4e9235f:	mov    0x98(%rsp),%rsi
 4e92367:	movl   $0x0,(%rsi,%rdx,4)
 4e9236e:	mov    0xa0(%rsp),%rsi
 4e92376:	movl   $0x0,(%rsi,%rdx,4)
 4e9237d:	mov    0xa8(%rsp),%rsi
 4e92385:	movq   $0x0,(%rsi,%rdx,8)
 4e9238d:	incl   0xb0(%rsp)
 4e92394:	test   %rdx,%rdx
 4e92397:	je     4e929de <executable_benchmark_references+0xb7e>
 4e9239d:	mov    0xa8(%rsp),%rdi
 4e923a5:	cmp    $0x3b,%rax
 4e923a9:	lea    0x1000(%rcx),%rsi
 4e923b0:	cmove  %edx,%ebx
 4e923b3:	add    $0x2000,%rcx
 4e923ba:	add    $0x2,%rax
 4e923be:	mov    %rsi,(%rdi,%rdx,8)
 4e923c2:	mov    0xb0(%rsp),%edx
 4e923c9:	cmp    0xb4(%rsp),%edx
 4e923d0:	jne    4e92230 <executable_benchmark_references+0x3d0>
 4e923d6:	jmp    4e929c9 <executable_benchmark_references+0xb69>
 4e923db:	mov    0x60(%rsp),%eax
 4e923df:	cmp    0x64(%rsp),%eax
 4e923e3:	je     4e929c9 <executable_benchmark_references+0xb69>
 4e923e9:	mov    0x178(%rsp),%rdi
 4e923f1:	mov    $0x5,%esi
 4e923f6:	mov    $0x1,%edx
 4e923fb:	mov    %r8,%r13
 4e923fe:	vzeroupper
 4e92401:	call   4ea3540 <arena_push>
 4e92406:	test   %rax,%rax
 4e92409:	je     4e929c9 <executable_benchmark_references+0xb69>
 4e9240f:	movl   $0x646e655f,(%rax)
 4e92415:	movb   $0x0,0x4(%rax)
 4e92419:	mov    0x60(%rsp),%esi
 4e9241d:	mov    0x48(%rsp),%rcx
 4e92422:	mov    %rax,(%rcx,%rsi,8)
 4e92426:	movabs $0xfca4470a66bc37c3,%rcx
 4e92430:	mov    0x50(%rsp),%rax
 4e92435:	movl   $0x4,(%rax,%rsi,4)
 4e9243c:	mov    0x58(%rsp),%rax
 4e92441:	mov    %rcx,(%rax,%rsi,8)
 4e92445:	incl   0x60(%rsp)
 4e92449:	test   %rsi,%rsi
 4e9244c:	je     4e929de <executable_benchmark_references+0xb7e>
 4e92452:	mov    $0x400000,%edi
 4e92457:	xor    %r8d,%r8d
 4e9245a:	xor    %r10d,%r10d
 4e9245d:	mov    %r13,%r11
 4e92460:	mov    %r10d,%ecx
 4e92463:	shr    $0x4,%ecx
 4e92466:	xor    %edx,%edx
 4e92468:	mov    %r10d,%r14d
 4e9246b:	mov    %r11,%r9
 4e9246e:	mov    %ecx,%eax
 4e92470:	divl   0x3c(%rsp)
 4e92474:	sub    %ecx,%r14d
 4e92477:	mov    0x38(%rsp),%r11d
 4e9247c:	and    $0xf,%r14d
 4e92480:	mov    %r14d,%r13d
 4e92483:	test   %edx,%edx
 4e92485:	mov    0x40(%rsp),%edx
 4e92489:	sete   %al
 4e9248c:	inc    %r14d
 4e9248f:	imul   %edx,%r13d
 4e92493:	imul   %edx,%r14d
 4e92497:	shr    $0x4,%r13d
 4e9249b:	shr    $0x4,%r14d
 4e9249f:	cmp    %r13d,%r14d
 4e924a2:	mov    %r11d,%r14d
 4e924a5:	setne  %dl
 4e924a8:	cmp    $0x5,%r11d
 4e924ac:	jne    4e924c2 <executable_benchmark_references+0x662>
 4e924ae:	add    %ecx,%r13d
 4e924b1:	lea    -0x4315d88(%rip),%rcx        # b7c730 <executable_benchmark_references.runtime_mix>
 4e924b8:	and    $0xf,%r13d
 4e924bc:	movzbl 0x0(%r13,%rcx,1),%r14d
 4e924c2:	mov    $0x88888889,%r11d
 4e924c8:	mov    %r10d,%ecx
 4e924cb:	imul   %r11,%rcx
 4e924cf:	mov    %r9,%r11
 4e924d2:	shr    $0x25,%rcx
 4e924d6:	imul   $0x3c,%ecx,%r13d
 4e924da:	mov    %r11d,%ecx
 4e924dd:	sub    %r13d,%ecx
 4e924e0:	and    %dl,%al
 4e924e2:	je     4e925c2 <executable_benchmark_references+0x762>
 4e924e8:	cmp    $0x3,%r14b
 4e924ec:	ja     4e92942 <executable_benchmark_references+0xae2>
 4e924f2:	movzbl %r14b,%eax
 4e924f6:	lea    -0x4315d65(%rip),%r9        # b7c798 <executable_class_most_log2+0x28>
 4e924fd:	movslq (%r9,%rax,4),%rax
 4e92501:	add    %r9,%rax
 4e92504:	jmp    *%rax
 4e92506:	mov    0x108(%rsp),%eax
 4e9250d:	cmp    0x10c(%rsp),%eax
 4e92514:	je     4e92fee <executable_benchmark_references+0x118e>
 4e9251a:	cmpl   $0x0,0x60(%rsp)
 4e9251f:	je     4e93005 <executable_benchmark_references+0x11a5>
 4e92525:	mov    %r10d,%ecx
 4e92528:	and    $0x3,%ecx
 4e9252b:	mov    %rbx,%rdx
 4e9252e:	add    %edx,%ecx
 4e92530:	cmp    0xb0(%rsp),%ecx
 4e92537:	jae    4e93005 <executable_benchmark_references+0x11a5>
 4e9253d:	mov    %r8d,%edx
 4e92540:	and    $0xff8,%edx
 4e92546:	test   %ecx,%ecx
 4e92548:	je     4e92579 <executable_benchmark_references+0x719>
 4e9254a:	mov    0x80(%rsp),%r13
 4e92552:	mov    %ecx,%r14d
 4e92555:	cmp    %rdx,0x0(%r13,%r14,8)
 4e9255a:	jb     4e92fd7 <executable_benchmark_references+0x1177>
 4e92560:	mov    0x68(%rsp),%r13
 4e92565:	movzbl 0x0(%r13,%r14,1),%r14d
 4e9256b:	add    $0xf7,%r14b
 4e9256f:	cmp    $0xfd,%r14b
 4e92573:	jbe    4e92fd7 <executable_benchmark_references+0x1177>
 4e92579:	mov    0xb8(%rsp),%r14
 4e92581:	movl   $0x0,(%r14,%rax,4)
 4e92589:	mov    0xc0(%rsp),%r14
 4e92591:	mov    %ecx,(%r14,%rax,4)
 4e92595:	mov    0xc8(%rsp),%rcx
 4e9259d:	mov    %rdx,(%rcx,%rax,8)
 4e925a1:	mov    0xd0(%rsp),%rcx
 4e925a9:	movq   $0x0,(%rcx,%rax,8)
 4e925b1:	mov    0xd8(%rsp),%rcx
 4e925b9:	movb   $0x16,(%rcx,%rax,1)
 4e925bd:	jmp    4e9266e <executable_benchmark_references+0x80e>
 4e925c2:	mov    0x108(%rsp),%eax
 4e925c9:	cmp    0x10c(%rsp),%eax
 4e925d0:	je     4e92fee <executable_benchmark_references+0x118e>
 4e925d6:	cmpl   $0x0,0x60(%rsp)
 4e925db:	je     4e93005 <executable_benchmark_references+0x11a5>
 4e925e1:	cmp    0xb0(%rsp),%ecx
 4e925e8:	jae    4e93005 <executable_benchmark_references+0x11a5>
 4e925ee:	mov    %r8d,%edx
 4e925f1:	and    $0xff8,%edx
 4e925f7:	test   %ecx,%ecx
 4e925f9:	je     4e9262a <executable_benchmark_references+0x7ca>
 4e925fb:	mov    0x80(%rsp),%r13
 4e92603:	mov    %ecx,%r14d
 4e92606:	cmp    %rdx,0x0(%r13,%r14,8)
 4e9260b:	jb     4e92fd7 <executable_benchmark_references+0x1177>
 4e92611:	mov    0x68(%rsp),%r13
 4e92616:	movzbl 0x0(%r13,%r14,1),%r14d
 4e9261c:	add    $0xf9,%r14b
 4e92620:	cmp    $0x1,%r14b
 4e92624:	jbe    4e92fd7 <executable_benchmark_references+0x1177>
 4e9262a:	mov    0xb8(%rsp),%r14
 4e92632:	movl   $0x0,(%r14,%rax,4)
 4e9263a:	mov    0xc0(%rsp),%r14
 4e92642:	mov    %ecx,(%r14,%rax,4)
 4e92646:	mov    0xc8(%rsp),%rcx
 4e9264e:	mov    %rdx,(%rcx,%rax,8)
 4e92652:	mov    0xd0(%rsp),%rcx
 4e9265a:	movq   $0x0,(%rcx,%rax,8)
 4e92662:	mov    0xd8(%rsp),%rcx
 4e9266a:	movb   $0x11,(%rcx,%rax,1)
 4e9266e:	mov    0xe0(%rsp),%rcx
 4e92676:	mov    (%rsp),%r14
 4e9267a:	movb   $0x1,(%rcx,%rax,1)
 4e9267e:	mov    0xe8(%rsp),%rcx
 4e92686:	movl   $0x0,(%rcx,%rax,4)
 4e9268d:	mov    0xf0(%rsp),%rcx
 4e92695:	movl   $0x0,(%rcx,%rax,4)
 4e9269c:	mov    0xf8(%rsp),%rcx
 4e926a4:	movw   $0x0,(%rcx,%rax,2)
 4e926aa:	mov    0x100(%rsp),%rcx
 4e926b2:	movl   $0x0,(%rcx,%rax,4)
 4e926b9:	incl   0x108(%rsp)
 4e926c0:	test   %eax,%eax
 4e926c2:	mov    %r10d,%edx
 4e926c5:	setne  %cl
 4e926c8:	and    $0x7,%edx
 4e926cb:	cmp    $0x3,%edx
 4e926ce:	sete   %dl
 4e926d1:	and    %cl,%dl
 4e926d3:	cmp    $0x1,%dl
 4e926d6:	jne    4e926e7 <executable_benchmark_references+0x887>
 4e926d8:	mov    0xe8(%rsp),%rcx
 4e926e0:	mov    %eax,%edx
 4e926e2:	mov    %eax,(%rcx,%rdx,4)
 4e926e5:	mov    $0x1,%cl
 4e926e7:	test   %cl,%cl
 4e926e9:	je     4e92a12 <executable_benchmark_references+0xbb2>
 4e926ef:	inc    %r11d
 4e926f2:	add    $0x8,%r8
 4e926f6:	add    $0x10,%rdi
 4e926fa:	cmp    $0xfff,%r10
 4e92701:	lea    0x1(%r10),%r10
 4e92705:	jb     4e92460 <executable_benchmark_references+0x600>
 4e9270b:	jmp    4e92a12 <executable_benchmark_references+0xbb2>
 4e92710:	mov    0x108(%rsp),%eax
 4e92717:	mov    (%rsp),%r14
 4e9271b:	cmp    0x10c(%rsp),%eax
 4e92722:	je     4e929c9 <executable_benchmark_references+0xb69>
 4e92728:	cmpl   $0x0,0x60(%rsp)
 4e9272d:	je     4e93240 <executable_benchmark_references+0x13e0>
 4e92733:	cmpl   $0x0,0xb0(%rsp)
 4e9273b:	je     4e93240 <executable_benchmark_references+0x13e0>
 4e92741:	mov    0xb8(%rsp),%rcx
 4e92749:	movl   $0x0,(%rcx,%rax,4)
 4e92750:	mov    0xc0(%rsp),%rcx
 4e92758:	movl   $0x0,(%rcx,%rax,4)
 4e9275f:	mov    0xc8(%rsp),%rcx
 4e92767:	mov    %rdi,(%rcx,%rax,8)
 4e9276b:	mov    0xd0(%rsp),%rcx
 4e92773:	movq   $0x0,(%rcx,%rax,8)
 4e9277b:	mov    0xd8(%rsp),%rcx
 4e92783:	movb   $0x10,(%rcx,%rax,1)
 4e92787:	mov    0xe0(%rsp),%rcx
 4e9278f:	movb   $0x7,(%rcx,%rax,1)
 4e92793:	jmp    4e9267e <executable_benchmark_references+0x81e>
 4e92798:	mov    0x108(%rsp),%eax
 4e9279f:	cmp    0x10c(%rsp),%eax
 4e927a6:	je     4e92fee <executable_benchmark_references+0x118e>
 4e927ac:	cmpl   $0x0,0x60(%rsp)
 4e927b1:	je     4e93005 <executable_benchmark_references+0x11a5>
 4e927b7:	cmp    0xb0(%rsp),%ecx
 4e927be:	jae    4e93005 <executable_benchmark_references+0x11a5>
 4e927c4:	mov    %r8d,%edx
 4e927c7:	and    $0xff8,%edx
 4e927cd:	test   %ecx,%ecx
 4e927cf:	je     4e92800 <executable_benchmark_references+0x9a0>
 4e927d1:	mov    0x80(%rsp),%r13
 4e927d9:	mov    %ecx,%r14d
 4e927dc:	cmp    %rdx,0x0(%r13,%r14,8)
 4e927e1:	jb     4e92fd7 <executable_benchmark_references+0x1177>
 4e927e7:	mov    0x68(%rsp),%r13
 4e927ec:	movzbl 0x0(%r13,%r14,1),%r14d
 4e927f2:	add    $0xf9,%r14b
 4e927f6:	cmp    $0x1,%r14b
 4e927fa:	jbe    4e92fd7 <executable_benchmark_references+0x1177>
 4e92800:	mov    0xb8(%rsp),%r14
 4e92808:	movl   $0x0,(%r14,%rax,4)
 4e92810:	mov    0xc0(%rsp),%r14
 4e92818:	mov    %ecx,(%r14,%rax,4)
 4e9281c:	mov    0xc8(%rsp),%rcx
 4e92824:	mov    %rdx,(%rcx,%rax,8)
 4e92828:	mov    0xd0(%rsp),%rcx
 4e92830:	movq   $0x0,(%rcx,%rax,8)
 4e92838:	mov    0xd8(%rsp),%rcx
 4e92840:	movb   $0x1a,(%rcx,%rax,1)
 4e92844:	mov    0xe0(%rsp),%rcx
 4e9284c:	movb   $0x1,(%rcx,%rax,1)
 4e92850:	mov    0xe8(%rsp),%rcx
 4e92858:	movl   $0x0,(%rcx,%rax,4)
 4e9285f:	mov    0xf0(%rsp),%rcx
 4e92867:	movl   $0x0,(%rcx,%rax,4)
 4e9286e:	mov    0xf8(%rsp),%rcx
 4e92876:	movw   $0x0,(%rcx,%rax,2)
 4e9287c:	mov    0x100(%rsp),%rcx
 4e92884:	movl   $0x0,(%rcx,%rax,4)
 4e9288b:	incl   0x108(%rsp)
 4e92892:	test   %eax,%eax
 4e92894:	je     4e9301a <executable_benchmark_references+0x11ba>
 4e9289a:	mov    $0x1,%ecx
 4e9289f:	mov    %eax,%edx
 4e928a1:	shr    $0x6,%edx
 4e928a4:	mov    (%rsp),%r14
 4e928a8:	shlx   %rax,%rcx,%rcx
 4e928ad:	or     %rcx,(%r15,%rdx,8)
 4e928b1:	jmp    4e926c0 <executable_benchmark_references+0x860>
 4e928b6:	mov    0x108(%rsp),%eax
 4e928bd:	mov    (%rsp),%r14
 4e928c1:	cmp    0x10c(%rsp),%eax
 4e928c8:	je     4e929c9 <executable_benchmark_references+0xb69>
 4e928ce:	cmpl   $0x0,0x60(%rsp)
 4e928d3:	je     4e93240 <executable_benchmark_references+0x13e0>
 4e928d9:	cmpl   $0x0,0xb0(%rsp)
 4e928e1:	je     4e93240 <executable_benchmark_references+0x13e0>
 4e928e7:	mov    0xb8(%rsp),%rcx
 4e928ef:	movl   $0x0,(%rcx,%rax,4)
 4e928f6:	mov    0xc0(%rsp),%rcx
 4e928fe:	movl   $0x0,(%rcx,%rax,4)
 4e92905:	mov    0xc8(%rsp),%rcx
 4e9290d:	movq   $0x0,(%rcx,%rax,8)
 4e92915:	mov    0xd0(%rsp),%rcx
 4e9291d:	movq   $0x0,(%rcx,%rax,8)
 4e92925:	mov    0xd8(%rsp),%rcx
 4e9292d:	movb   $0x22,(%rcx,%rax,1)
 4e92931:	mov    0xe0(%rsp),%rcx
 4e92939:	movb   $0x0,(%rcx,%rax,1)
 4e9293d:	jmp    4e9267e <executable_benchmark_references+0x81e>
 4e92942:	mov    0x108(%rsp),%eax
 4e92949:	cmp    0x10c(%rsp),%eax
 4e92950:	je     4e92fee <executable_benchmark_references+0x118e>
 4e92956:	mov    (%rsp),%r14
 4e9295a:	cmp    0x60(%rsp),%esi
 4e9295e:	jae    4e93240 <executable_benchmark_references+0x13e0>
 4e92964:	cmpl   $0x0,0xb0(%rsp)
 4e9296c:	je     4e93240 <executable_benchmark_references+0x13e0>
 4e92972:	mov    0xb8(%rsp),%rcx
 4e9297a:	mov    %esi,(%rcx,%rax,4)
 4e9297d:	mov    0xc0(%rsp),%rcx
 4e92985:	movl   $0x0,(%rcx,%rax,4)
 4e9298c:	mov    0xc8(%rsp),%rcx
 4e92994:	movq   $0x0,(%rcx,%rax,8)
 4e9299c:	mov    0xd0(%rsp),%rcx
 4e929a4:	movq   $0x0,(%rcx,%rax,8)
 4e929ac:	mov    0xd8(%rsp),%rcx
 4e929b4:	movb   $0x10,(%rcx,%rax,1)
 4e929b8:	mov    0xe0(%rsp),%rcx
 4e929c0:	movb   $0x6,(%rcx,%rax,1)
 4e929c4:	jmp    4e9267e <executable_benchmark_references+0x81e>
 4e929c9:	cmpl   $0x0,0x180(%rsp)
 4e929d1:	jne    4e929de <executable_benchmark_references+0xb7e>
 4e929d3:	movl   $0x1,0x180(%rsp)
 4e929de:	xor    %r13d,%r13d
 4e929e1:	cmp    %fs:0xffffffffffffc740,%r14
 4e929ea:	jbe    4e93030 <executable_benchmark_references+0x11d0>
 4e929f0:	lea    -0x4310cca(%rip),%rdi        # b81d2d <executable_class_flags+0x518d>
 4e929f7:	lea    -0x4310cb9(%rip),%rsi        # b81d45 <executable_class_flags+0x51a5>
 4e929fe:	lea    -0x4310ca5(%rip),%rcx        # b81d60 <executable_class_flags+0x51c0>
 4e92a05:	mov    $0x909,%edx
 4e92a0a:	vzeroupper
 4e92a0d:	call   566b8f0 <__assert_fail>
 4e92a12:	xor    %r13d,%r13d
 4e92a15:	test   %cl,%cl
 4e92a17:	je     4e93021 <executable_benchmark_references+0x11c1>
 4e92a1d:	mov    0x20(%rsp),%rax
 4e92a22:	mov    0x18(%rsp),%rcx
 4e92a27:	lea    0x2c0(%rsp),%rbx
 4e92a2f:	vxorpd %xmm0,%xmm0,%xmm0
 4e92a33:	mov    %rax,0x340(%rcx)
 4e92a3a:	mov    0x10(%rsp),%rax
 4e92a3f:	movw   $0x1,0x12(%rcx)
 4e92a45:	mov    %r15,0x40(%rcx)
 4e92a49:	mov    %r12,0x98(%rcx)
 4e92a50:	mov    %rax,0x70(%rcx)
 4e92a54:	mov    0x28(%rsp),%rax
 4e92a59:	movq   $0x42,0x318(%rcx)
 4e92a64:	movq   $0x400000,0x8(%rax)
 4e92a6c:	movq   $0x4c000,0x3f0(%rax)
 4e92a77:	movq   $0x4000,0x990(%rax)
 4e92a82:	movq   $0x50000,0x1f18(%rax)
 4e92a8d:	xor    %eax,%eax
 4e92a8f:	vmovapd %zmm0,0x340(%rsp)
 4e92a97:	jmp    4e92af5 <executable_benchmark_references+0xc95>
 4e92a99:	lea    0x2c0(%rsp),%rbx
 4e92aa1:	mov    $0x1,%edi
 4e92aa6:	mov    %rbx,%rsi
 4e92aa9:	vzeroupper
 4e92aac:	call   56c9570 <clock_gettime>
 4e92ab1:	vmovdqa 0x2c0(%rsp),%xmm0
 4e92aba:	vpsubq 0x240(%rsp),%xmm0,%xmm0
 4e92ac3:	vmovq  %xmm0,%rax
 4e92ac8:	vpextrq $0x1,%xmm0,%rcx
 4e92ace:	imul   $0x3b9aca00,%rax,%rax
 4e92ad5:	add    %rax,%rcx
 4e92ad8:	mov    0x188(%rsp),%rax
 4e92ae0:	mov    %rcx,0x3a0(%rsp,%rax,8)
 4e92ae8:	inc    %rax
 4e92aeb:	cmp    $0xb,%rax
 4e92aef:	je     4e93215 <executable_benchmark_references+0x13b5>
 4e92af5:	mov    $0x1,%edi
 4e92afa:	mov    %rbx,%rsi
 4e92afd:	mov    %rax,0x188(%rsp)
 4e92b05:	vzeroupper
 4e92b08:	call   56c9570 <clock_gettime>
 4e92b0d:	vmovdqa 0x2c0(%rsp),%xmm0
 4e92b16:	mov    0x108(%rsp),%r9d
 4e92b1e:	mov    0x18(%rsp),%rsi
 4e92b23:	mov    0x28(%rsp),%r13
 4e92b28:	vmovdqa %xmm0,0x240(%rsp)
 4e92b31:	cmp    $0x2,%r9d
 4e92b35:	jb     4e92a99 <executable_benchmark_references+0xc39>
 4e92b3b:	movl   $0x0,0x34(%rsp)
 4e92b43:	mov    0xc0(%rsp),%rax
 4e92b4b:	mov    0xb4(%rsp),%ecx
 4e92b52:	vpbroadcastq -0x4317834(%rip),%zmm0        # b7b328 <import_section_pattern_masks+0x168>
 4e92b5c:	vpbroadcastq -0x4317836(%rip),%zmm1        # b7b330 <import_section_pattern_masks+0x170>
 4e92b66:	mov    $0x7fffffff,%edx
 4e92b6b:	mov    0xe8(%rsp),%r15
 4e92b73:	mov    0x100(%rsp),%rbx
 4e92b7b:	mov    0x340(%rsi),%r10
 4e92b82:	mov    0x1e0(%rsi),%r14
 4e92b89:	mov    %rax,0x1b8(%rsp)
 4e92b91:	mov    0xc8(%rsp),%rax
 4e92b99:	mov    %rax,0x1a8(%rsp)
 4e92ba1:	mov    0x68(%rsp),%rax
 4e92ba6:	mov    %rax,0x1b0(%rsp)
 4e92bae:	mov    0xa8(%rsp),%rax
 4e92bb6:	mov    %rax,0x1a0(%rsp)
 4e92bbe:	movzbl 0x12(%rsi),%eax
 4e92bc2:	mov    %al,0xf(%rsp)
 4e92bc6:	movzbl 0x13(%rsi),%eax
 4e92bca:	mov    %al,0xe(%rsp)
 4e92bce:	lea    -0x3(%rcx),%eax
 4e92bd1:	cmp    $0x7fffffff,%eax
 4e92bd6:	cmovae %edx,%eax
 4e92bd9:	mov    0x8(%r13),%rdx
 4e92bdd:	cmp    $0x4,%ecx
 4e92be0:	mov    $0x0,%ecx
 4e92be5:	vmovdqa64 %zmm0,0x2c0(%rsp)
 4e92bed:	vmovdqa64 %zmm1,0x300(%rsp)
 4e92bf5:	cmovb  %ecx,%eax
 4e92bf8:	cmp    $0x2,%r9d
 4e92bfc:	jb     4e92fb7 <executable_benchmark_references+0x1157>
 4e92c02:	vpbroadcastd %eax,%zmm4
 4e92c08:	mov    $0x1,%r12d
 4e92c0e:	mov    %rdx,0x190(%rsp)
 4e92c16:	mov    %r9d,0x44(%rsp)
 4e92c1b:	mov    %r10,0x198(%rsp)
 4e92c23:	vmovdqa64 %zmm4,0x400(%rsp)
 4e92c2b:	jmp    4e92c8d <executable_benchmark_references+0xe2d>
 4e92c2d:	nopl   (%rax)
 4e92c30:	movzwl %r8w,%eax
 4e92c34:	mov    %r13d,%r8d
 4e92c37:	mov    0x28(%rsp),%r13
 4e92c3c:	movzwl %dx,%r9d
 4e92c40:	lea    0x340(%rsp),%r11
 4e92c48:	lea    0x48(%rsp),%rdi
 4e92c4d:	mov    %r12d,%ecx
 4e92c50:	mov    %r13,%rdx
 4e92c53:	push   %r11
 4e92c55:	lea    0x2c8(%rsp),%r11
 4e92c5d:	push   %r11
 4e92c5f:	push   %r10
 4e92c61:	push   %rax
 4e92c62:	call   4ea5870 <executable_resolve_mixed>
 4e92c67:	vmovdqa64 0x420(%rsp),%zmm4
 4e92c72:	mov    0x38(%rsp),%rsi
 4e92c77:	add    $0x20,%rsp
 4e92c7b:	mov    0x44(%rsp),%r9d
 4e92c80:	add    $0x10,%r12d
 4e92c84:	cmp    %r9d,%r12d
 4e92c87:	jae    4e92fb7 <executable_benchmark_references+0x1157>
 4e92c8d:	mov    %r9d,%ecx
 4e92c90:	sub    %r12d,%ecx
 4e92c93:	mov    $0xffffffff,%eax
 4e92c98:	mov    $0x0,%r10d
 4e92c9e:	mov    %r12d,%r12d
 4e92ca1:	cmp    $0x10,%ecx
 4e92ca4:	shlx   %ecx,%eax,%ecx
 4e92ca9:	mov    $0xffff,%eax
 4e92cae:	not    %ecx
 4e92cb0:	cmovae %eax,%ecx
 4e92cb3:	xor    %eax,%eax
 4e92cb5:	cmpb   $0x0,0xf(%rsp)
 4e92cba:	movzwl %cx,%r13d
 4e92cbe:	je     4e92d13 <executable_benchmark_references+0xeb3>
 4e92cc0:	mov    0x40(%rsi),%r8
 4e92cc4:	mov    0x318(%rsi),%r9
 4e92ccb:	mov    %r12d,%edi
 4e92cce:	shr    $0x6,%edi
 4e92cd1:	mov    %r12d,%edx
 4e92cd4:	cmp    %r9,%rdi
 4e92cd7:	jae    4e92cf0 <executable_benchmark_references+0xe90>
 4e92cd9:	shrx   %r12,(%r8,%rdi,8),%r10
 4e92cdf:	and    $0x3f,%edx
 4e92ce2:	cmp    $0x31,%edx
 4e92ce5:	jae    4e92cfb <executable_benchmark_references+0xe9b>
 4e92ce7:	jmp    4e92d10 <executable_benchmark_references+0xeb0>
 4e92ce9:	nopl   0x0(%rax)
 4e92cf0:	xor    %r10d,%r10d
 4e92cf3:	and    $0x3f,%edx
 4e92cf6:	cmp    $0x31,%edx
 4e92cf9:	jb     4e92d10 <executable_benchmark_references+0xeb0>
 4e92cfb:	lea    0x1(%rdi),%r11
 4e92cff:	cmp    %r9,%r11
 4e92d02:	jae    4e92d10 <executable_benchmark_references+0xeb0>
 4e92d04:	neg    %dl
 4e92d06:	shlx   %rdx,0x8(%r8,%rdi,8),%rdx
 4e92d0d:	or     %rdx,%r10
 4e92d10:	and    %r13d,%r10d
 4e92d13:	cmpb   $0x2,0xe(%rsp)
 4e92d18:	jne    4e92d50 <executable_benchmark_references+0xef0>
 4e92d1a:	mov    0x318(%rsi),%rdx
 4e92d21:	mov    0x48(%rsi),%r8
 4e92d25:	mov    %r12d,%edi
 4e92d28:	shr    $0x6,%edi
 4e92d2b:	mov    %r12d,%r11d
 4e92d2e:	mov    %rdx,0x10(%rsp)
 4e92d33:	cmp    %rdx,%rdi
 4e92d36:	jae    4e92d60 <executable_benchmark_references+0xf00>
 4e92d38:	shrx   %r12,(%r8,%rdi,8),%rdx
 4e92d3e:	and    $0x3f,%r11d
 4e92d42:	cmp    $0x31,%r11d
 4e92d46:	jae    4e92d6c <executable_benchmark_references+0xf0c>
 4e92d48:	jmp    4e92d87 <executable_benchmark_references+0xf27>
 4e92d4a:	nopw   0x0(%rax,%rax,1)
 4e92d50:	mov    %ecx,%r9d
 4e92d53:	jmp    4e92ddc <executable_benchmark_references+0xf7c>
 4e92d58:	nopl   0x0(%rax,%rax,1)
 4e92d60:	xor    %edx,%edx
 4e92d62:	and    $0x3f,%r11d
 4e92d66:	cmp    $0x31,%r11d
 4e92d6a:	jb     4e92d87 <executable_benchmark_references+0xf27>
 4e92d6c:	lea    0x1(%rdi),%r9
 4e92d70:	cmp    0x10(%rsp),%r9
 4e92d75:	jae    4e92d87 <executable_benchmark_references+0xf27>
 4e92d77:	mov    %r11d,%r9d
 4e92d7a:	neg    %r9b
 4e92d7d:	shlx   %r9,0x8(%r8,%rdi,8),%r8
 4e92d84:	or     %r8,%rdx
 4e92d87:	mov    0x18(%rsp),%rsi
 4e92d8c:	and    %r13d,%edx
 4e92d8f:	mov    %ecx,%r9d
 4e92d92:	je     4e92ddc <executable_benchmark_references+0xf7c>
 4e92d94:	mov    0x98(%rsi),%r9
 4e92d9b:	cmp    0x10(%rsp),%rdi
 4e92da0:	jae    4e92db0 <executable_benchmark_references+0xf50>
 4e92da2:	shrx   %r12,(%r9,%rdi,8),%rax
 4e92da8:	cmp    $0x31,%r11d
 4e92dac:	jae    4e92db8 <executable_benchmark_references+0xf58>
 4e92dae:	jmp    4e92dd5 <executable_benchmark_references+0xf75>
 4e92db0:	xor    %eax,%eax
 4e92db2:	cmp    $0x31,%r11d
 4e92db6:	jb     4e92dd5 <executable_benchmark_references+0xf75>
 4e92db8:	lea    0x1(%rdi),%r8
 4e92dbc:	cmp    0x10(%rsp),%r8
 4e92dc1:	jae    4e92dd0 <executable_benchmark_references+0xf70>
 4e92dc3:	neg    %r11b
 4e92dc6:	shlx   %r11,0x8(%r9,%rdi,8),%rsi
 4e92dcd:	or     %rsi,%rax
 4e92dd0:	mov    0x18(%rsp),%rsi
 4e92dd5:	and    %edx,%eax
 4e92dd7:	andn   %ecx,%edx,%r9d
 4e92ddc:	mov    0x1b8(%rsp),%rdx
 4e92de4:	kmovd  %ecx,%k1
 4e92de8:	vpxor  %xmm1,%xmm1,%xmm1
 4e92dec:	vmovdqu32 (%rdx,%r12,4),%zmm0{%k1}{z}
 4e92df3:	mov    0x1b0(%rsp),%rdx
 4e92dfb:	vpcmpltud %zmm4,%zmm0,%k2
 4e92e02:	vptestmd %zmm0,%zmm0,%k0{%k2}
 4e92e08:	kandw  %k1,%k0,%k1
 4e92e0c:	kmovq  %k1,%k2
 4e92e11:	vpgatherdd (%rdx,%zmm0,1),%zmm1{%k2}
 4e92e18:	vpandd -0x4317352(%rip){1to16},%zmm1,%zmm1        # b7bad0 <link_program_emit_worker.forms+0x30>
 4e92e22:	kmovd  %k1,%edx
 4e92e26:	vpaddd -0x4317368(%rip){1to16},%zmm1,%zmm1        # b7bac8 <link_program_emit_worker.forms+0x28>
 4e92e30:	vpcmpltud -0x431736f(%rip){1to16},%zmm1,%k0{%k1}        # b7bacc <link_program_emit_worker.forms+0x2c>
 4e92e3b:	kmovd  %k0,%edi
 4e92e3f:	mov    %edi,%r8d
 4e92e42:	or     %r10d,%edi
 4e92e45:	andn   %edx,%edi,%edi
 4e92e4a:	cmp    %cx,%di
 4e92e4d:	jne    4e92c30 <executable_benchmark_references+0xdd0>
 4e92e53:	mov    0x1a8(%rsp),%rdi
 4e92e5b:	mov    0x1a0(%rsp),%r8
 4e92e63:	kmovd  %ecx,%k1
 4e92e67:	mov    %r13d,%edx
 4e92e6a:	vpxor  %xmm1,%xmm1,%xmm1
 4e92e6e:	shr    $0x8,%edx
 4e92e71:	andn   %ecx,%eax,%ecx
 4e92e76:	mov    0x198(%rsp),%r10
 4e92e7e:	mov    0x190(%rsp),%r11
 4e92e86:	vmovdqu64 (%rdi,%r12,8),%zmm2{%k1}{z}
 4e92e8d:	vpgatherdq (%r8,%ymm0,8),%zmm1{%k1}
 4e92e94:	kmovd  %edx,%k1
 4e92e98:	mov    %r13d,0x10(%rsp)
 4e92e9d:	vextracti64x4 $0x1,%zmm0,%ymm0
 4e92ea4:	mov    0x28(%rsp),%r13
 4e92ea9:	vmovdqu64 0x40(%rdi,%r12,8),%zmm3{%k1}{z}
 4e92eb1:	vpaddq %zmm1,%zmm2,%zmm1
 4e92eb7:	vpxor  %xmm2,%xmm2,%xmm2
 4e92ebb:	vpgatherdq (%r8,%ymm0,8),%zmm2{%k1}
 4e92ec2:	kmovd  %ecx,%k1
 4e92ec6:	mov    $0xffffffff,%r8d
 4e92ecc:	vpmovqd %zmm1,%ymm1
 4e92ed2:	vpaddq %zmm2,%zmm3,%zmm0
 4e92ed8:	vpmovqd %zmm0,%ymm0
 4e92ede:	vinserti64x4 $0x1,%ymm0,%zmm1,%zmm0
 4e92ee5:	vmovdqu32 %zmm0,(%rbx,%r12,4){%k1}
 4e92eec:	kmovd  %r9d,%k1
 4e92ef1:	mov    0x44(%rsp),%r9d
 4e92ef6:	vmovdqu32 (%r15,%r12,4),%zmm0{%k1}{z}
 4e92efd:	vptestmd %zmm0,%zmm0,%k0
 4e92f03:	ktestw %k1,%k0
 4e92f07:	je     4e92f60 <executable_benchmark_references+0x1100>
 4e92f09:	kandw  %k1,%k0,%k0
 4e92f0d:	kmovd  %k0,%ecx
 4e92f11:	movzwl %cx,%ecx
 4e92f14:	jmp    4e92f36 <executable_benchmark_references+0x10d6>
 4e92f16:	cs nopw 0x0(%rax,%rax,1)
 4e92f20:	movslq (%rbx,%rdx,4),%rdi
 4e92f24:	add    %r11,%rdi
 4e92f27:	mov    (%r15,%rdx,4),%edx
 4e92f2b:	blsr   %ecx,%ecx
 4e92f30:	mov    %rdi,(%r10,%rdx,8)
 4e92f34:	je     4e92f60 <executable_benchmark_references+0x1100>
 4e92f36:	mov    0x348(%rsi),%rdi
 4e92f3d:	xor    %edx,%edx
 4e92f3f:	tzcnt  %ecx,%edx
 4e92f43:	add    %r12d,%edx
 4e92f46:	test   %rdi,%rdi
 4e92f49:	je     4e92f20 <executable_benchmark_references+0x10c0>
 4e92f4b:	mov    (%rdi,%rdx,8),%rdi
 4e92f4f:	test   %rdi,%rdi
 4e92f52:	jne    4e92f27 <executable_benchmark_references+0x10c7>
 4e92f54:	jmp    4e92f20 <executable_benchmark_references+0x10c0>
 4e92f56:	cs nopw 0x0(%rax,%rax,1)
 4e92f60:	and    0x10(%rsp),%eax
 4e92f64:	je     4e92c80 <executable_benchmark_references+0xe20>
 4e92f6a:	nopw   0x0(%rax,%rax,1)
 4e92f70:	xor    %ecx,%ecx
 4e92f72:	tzcnt  %eax,%ecx
 4e92f76:	mov    0x4b0(%r13),%edi
 4e92f7d:	add    %r12d,%ecx
 4e92f80:	mov    (%rbx,%rcx,4),%edx
 4e92f83:	mov    (%r15,%rcx,4),%ecx
 4e92f87:	sub    %edx,%edi
 4e92f89:	sub    0x3d0(%r13),%rdx
 4e92f90:	add    %r8d,%edi
 4e92f93:	blsr   %eax,%eax
 4e92f98:	lea    -0x5(%rdi,%rcx,8),%ecx
 4e92f9c:	movw   $0x25ff,(%r14,%rdx,1)
 4e92fa3:	mov    %ecx,0x2(%r14,%rdx,1)
 4e92fa8:	movw   $0x9066,0x6(%r14,%rdx,1)
 4e92fb0:	jne    4e92f70 <executable_benchmark_references+0x1110>
 4e92fb2:	jmp    4e92c80 <executable_benchmark_references+0xe20>
 4e92fb7:	mov    0x34(%rsp),%eax
 4e92fbb:	inc    %eax
 4e92fbd:	cmp    $0x10,%eax
 4e92fc0:	je     4e92a99 <executable_benchmark_references+0xc39>
 4e92fc6:	mov    0x108(%rsp),%r9d
 4e92fce:	mov    %eax,0x34(%rsp)
 4e92fd2:	jmp    4e92b43 <executable_benchmark_references+0xce3>
 4e92fd7:	cmpl   $0x0,0x180(%rsp)
 4e92fdf:	jne    4e9301a <executable_benchmark_references+0x11ba>
 4e92fe1:	movl   $0x3,0x180(%rsp)
 4e92fec:	jmp    4e9301a <executable_benchmark_references+0x11ba>
 4e92fee:	cmpl   $0x0,0x180(%rsp)
 4e92ff6:	jne    4e9301a <executable_benchmark_references+0x11ba>
 4e92ff8:	movl   $0x1,0x180(%rsp)
 4e93003:	jmp    4e9301a <executable_benchmark_references+0x11ba>
 4e93005:	cmpl   $0x0,0x180(%rsp)
 4e9300d:	jne    4e9301a <executable_benchmark_references+0x11ba>
 4e9300f:	movl   $0x2,0x180(%rsp)
 4e9301a:	xor    %r13d,%r13d
 4e9301d:	mov    (%rsp),%r14
 4e93021:	cmp    %fs:0xffffffffffffc740,%r14
 4e9302a:	ja     4e929f0 <executable_benchmark_references+0xb90>
 4e93030:	mov    0x1c0(%rsp),%rdi
 4e93038:	mov    %r14,%fs:0xffffffffffffc740
 4e93041:	test   %rdi,%rdi
 4e93044:	je     4e9310e <executable_benchmark_references+0x12ae>
 4e9304a:	cmpb   $0x1,0x209(%rsp)
 4e93052:	jne    4e93099 <executable_benchmark_references+0x1239>
 4e93054:	sub    0x1d8(%rsp),%rdi
 4e9305c:	movabs $0xffffef0000000000,%rbx
 4e93066:	lea    0x7b8b613(%rip),%r14        # ca1e680 <arena_slots>
 4e9306d:	add    %rdi,%rbx
 4e93070:	shr    $0x22,%rbx
 4e93074:	mov    (%r14,%rbx,8),%rax
 4e93078:	mov    0x1f8(%rsp),%rsi
 4e93080:	cmp    %rsi,%rax
 4e93083:	cmova  %rax,%rsi
 4e93087:	vzeroupper
 4e9308a:	call   3272590 <munmap>
 4e9308f:	movq   $0x0,(%r14,%rbx,8)
 4e93097:	jmp    4e9310e <executable_benchmark_references+0x12ae>
 4e93099:	movzbl 0x20a(%rsp),%ebx
 4e930a1:	test   %rbx,%rbx
 4e930a4:	je     4e930f1 <executable_benchmark_references+0x1291>
 4e930a6:	sub    0x1d8(%rsp),%rdi
 4e930ae:	mov    0x1f8(%rsp),%rsi
 4e930b6:	mov    $0xffffffff,%eax
 4e930bb:	lea    0x7b935c6(%rip),%r15        # ca26688 <arena_warm>
 4e930c2:	add    %ebx,%eax
 4e930c4:	lea    (%rax,%rax,2),%r14
 4e930c8:	shl    $0x4,%r14
 4e930cc:	vzeroupper
 4e930cf:	call   3272590 <munmap>
 4e930d4:	dec    %bl
 4e930d6:	mov    $0xfffffffe,%eax
 4e930db:	movq   $0x0,0x18(%r14,%r15,1)
 4e930e4:	mov    %ebx,%ecx
 4e930e6:	rol    %cl,%eax
 4e930e8:	lock and %eax,0x7b9359d(%rip)        # ca2668c <arena_warm+0x4>
 4e930ef:	jmp    4e9310e <executable_benchmark_references+0x12ae>
 4e930f1:	mov    0x1f8(%rsp),%rsi
 4e930f9:	test   %rsi,%rsi
 4e930fc:	je     4e9310e <executable_benchmark_references+0x12ae>
 4e930fe:	sub    0x1d8(%rsp),%rdi
 4e93106:	vzeroupper
 4e93109:	call   3272590 <munmap>
 4e9310e:	mov    0x258(%rsp),%rdi
 4e93116:	vxorpd %xmm0,%xmm0,%xmm0
 4e9311a:	vmovupd %zmm0,0x1e8(%rsp)
 4e93125:	vmovapd %zmm0,0x1c0(%rsp)
 4e9312d:	test   %rdi,%rdi
 4e93130:	je     4e93200 <executable_benchmark_references+0x13a0>
 4e93136:	cmpb   $0x1,0x2a1(%rsp)
 4e9313e:	jne    4e93185 <executable_benchmark_references+0x1325>
 4e93140:	sub    0x270(%rsp),%rdi
 4e93148:	movabs $0xffffef0000000000,%rbx
 4e93152:	lea    0x7b8b527(%rip),%r14        # ca1e680 <arena_slots>
 4e93159:	add    %rdi,%rbx
 4e9315c:	shr    $0x22,%rbx
 4e93160:	mov    (%r14,%rbx,8),%rax
 4e93164:	mov    0x290(%rsp),%rsi
 4e9316c:	cmp    %rsi,%rax
 4e9316f:	cmova  %rax,%rsi
 4e93173:	vzeroupper
 4e93176:	call   3272590 <munmap>
 4e9317b:	movq   $0x0,(%r14,%rbx,8)
 4e93183:	jmp    4e93200 <executable_benchmark_references+0x13a0>
 4e93185:	movzbl 0x2a2(%rsp),%eax
 4e9318d:	test   %rax,%rax
 4e93190:	je     4e931e3 <executable_benchmark_references+0x1383>
 4e93192:	sub    0x270(%rsp),%rdi
 4e9319a:	mov    0x290(%rsp),%rsi
 4e931a2:	mov    $0xffffffff,%ecx
 4e931a7:	lea    0x7b934da(%rip),%r14        # ca26688 <arena_warm>
 4e931ae:	add    %ecx,%eax
 4e931b0:	lea    (%rax,%rax,2),%rbx
 4e931b4:	shl    $0x4,%rbx
 4e931b8:	vzeroupper
 4e931bb:	call   3272590 <munmap>
 4e931c0:	movq   $0x0,0x18(%rbx,%r14,1)
 4e931c9:	mov    $0xfffffffe,%eax
 4e931ce:	movzbl 0x2a2(%rsp),%ecx
 4e931d6:	dec    %cl
 4e931d8:	rol    %cl,%eax
 4e931da:	lock and %eax,0x7b934ab(%rip)        # ca2668c <arena_warm+0x4>
 4e931e1:	jmp    4e93200 <executable_benchmark_references+0x13a0>
 4e931e3:	mov    0x290(%rsp),%rsi
 4e931eb:	test   %rsi,%rsi
 4e931ee:	je     4e93200 <executable_benchmark_references+0x13a0>
 4e931f0:	sub    0x270(%rsp),%rdi
 4e931f8:	vzeroupper
 4e931fb:	call   3272590 <munmap>
 4e93200:	mov    %r13d,%eax
 4e93203:	lea    -0x28(%rbp),%rsp
 4e93207:	pop    %rbx
 4e93208:	pop    %r12
 4e9320a:	pop    %r13
 4e9320c:	pop    %r14
 4e9320e:	pop    %r15
 4e93210:	pop    %rbp
 4e93211:	vzeroupper
 4e93214:	ret
 4e93215:	mov    0x108(%rsp),%eax
 4e9321c:	cmp    $0x2,%rax
 4e93220:	jb     4e93270 <executable_benchmark_references+0x1410>
 4e93222:	mov    0x100(%rsp),%rcx
 4e9322a:	cmp    $0x9,%eax
 4e9322d:	jae    4e93277 <executable_benchmark_references+0x1417>
 4e9322f:	mov    0x20(%rsp),%r8
 4e93234:	mov    $0x1,%edx
 4e93239:	xor    %ebx,%ebx
 4e9323b:	jmp    4e933d0 <executable_benchmark_references+0x1570>
 4e93240:	cmpl   $0x0,0x180(%rsp)
 4e93248:	jne    4e929de <executable_benchmark_references+0xb7e>
 4e9324e:	movl   $0x2,0x180(%rsp)
 4e93259:	xor    %r13d,%r13d
 4e9325c:	cmp    %fs:0xffffffffffffc740,%r14
 4e93265:	jbe    4e93030 <executable_benchmark_references+0x11d0>
 4e9326b:	jmp    4e929f0 <executable_benchmark_references+0xb90>
 4e93270:	xor    %ebx,%ebx
 4e93272:	jmp    4e933e2 <executable_benchmark_references+0x1582>
 4e93277:	lea    -0x1(%rax),%rsi
 4e9327b:	cmp    $0x21,%eax
 4e9327e:	jae    4e9328e <executable_benchmark_references+0x142e>
 4e93280:	mov    0x20(%rsp),%r8
 4e93285:	xor    %edi,%edi
 4e93287:	xor    %ebx,%ebx
 4e93289:	jmp    4e93371 <executable_benchmark_references+0x1511>
 4e9328e:	mov    0x20(%rsp),%r9
 4e93293:	mov    %rsi,%rdi
 4e93296:	and    $0xffffffffffffffe0,%rdi
 4e9329a:	vpxor  %xmm0,%xmm0,%xmm0
 4e9329e:	xor    %r8d,%r8d
 4e932a1:	vpxor  %xmm1,%xmm1,%xmm1
 4e932a5:	vpxor  %xmm2,%xmm2,%xmm2
 4e932a9:	vpxor  %xmm3,%xmm3,%xmm3
 4e932ad:	lea    0x1(%rdi),%rdx
 4e932b1:	vpmovzxdq 0x4(%rcx,%r8,4),%zmm4
 4e932bc:	vpmovzxdq 0x24(%rcx,%r8,4),%zmm5
 4e932c7:	vpmovzxdq 0x44(%rcx,%r8,4),%zmm6
 4e932d2:	vpmovzxdq 0x64(%rcx,%r8,4),%zmm7
 4e932dd:	vpaddq 0x8(%r9,%r8,8),%zmm0,%zmm0
 4e932e8:	vpaddq 0x48(%r9,%r8,8),%zmm1,%zmm1
 4e932f3:	vpaddq 0x88(%r9,%r8,8),%zmm2,%zmm2
 4e932fe:	vpaddq 0xc8(%r9,%r8,8),%zmm3,%zmm3
 4e93309:	add    $0x20,%r8
 4e9330d:	vpaddq %zmm4,%zmm0,%zmm0
 4e93313:	vpaddq %zmm5,%zmm1,%zmm1
 4e93319:	vpaddq %zmm6,%zmm2,%zmm2
 4e9331f:	vpaddq %zmm7,%zmm3,%zmm3
 4e93325:	cmp    %r8,%rdi
 4e93328:	jne    4e932b1 <executable_benchmark_references+0x1451>
 4e9332a:	vpaddq %zmm0,%zmm1,%zmm0
 4e93330:	vpaddq %zmm0,%zmm2,%zmm0
 4e93336:	vpaddq %zmm0,%zmm3,%zmm0
 4e9333c:	vextracti64x4 $0x1,%zmm0,%ymm1
 4e93343:	vpaddq %zmm1,%zmm0,%zmm0
 4e93349:	vextracti128 $0x1,%ymm0,%xmm1
 4e9334f:	vpaddq %xmm1,%xmm0,%xmm0
 4e93353:	vpshufd $0xee,%xmm0,%xmm1
 4e93358:	vpaddq %xmm1,%xmm0,%xmm0
 4e9335c:	vmovq  %xmm0,%rbx
 4e93361:	cmp    %rdi,%rsi
 4e93364:	je     4e933e2 <executable_benchmark_references+0x1582>
 4e93366:	mov    0x20(%rsp),%r8
 4e9336b:	test   $0x18,%sil
 4e9336f:	je     4e933d0 <executable_benchmark_references+0x1570>
 4e93371:	mov    %rsi,%r9
 4e93374:	and    $0xfffffffffffffff8,%r9
 4e93378:	vmovq  %rbx,%xmm0
 4e9337d:	lea    0x1(%r9),%rdx
 4e93381:	vpmovzxdq 0x4(%rcx,%rdi,4),%zmm1
 4e9338c:	vpaddq 0x8(%r8,%rdi,8),%zmm0,%zmm0
 4e93397:	add    $0x8,%rdi
 4e9339b:	vpaddq %zmm1,%zmm0,%zmm0
 4e933a1:	cmp    %rdi,%r9
 4e933a4:	jne    4e93381 <executable_benchmark_references+0x1521>
 4e933a6:	vextracti64x4 $0x1,%zmm0,%ymm1
 4e933ad:	vpaddq %zmm1,%zmm0,%zmm0
 4e933b3:	vextracti128 $0x1,%ymm0,%xmm1
 4e933b9:	vpaddq %xmm1,%xmm0,%xmm0
 4e933bd:	vpshufd $0xee,%xmm0,%xmm1
 4e933c2:	vpaddq %xmm1,%xmm0,%xmm0
 4e933c6:	vmovq  %xmm0,%rbx
 4e933cb:	cmp    %r9,%rsi
 4e933ce:	je     4e933e2 <executable_benchmark_references+0x1582>
 4e933d0:	mov    (%rcx,%rdx,4),%esi
 4e933d3:	add    (%r8,%rdx,8),%rbx
 4e933d7:	inc    %rdx
 4e933da:	add    %rsi,%rbx
 4e933dd:	cmp    %rdx,%rax
 4e933e0:	jne    4e933d0 <executable_benchmark_references+0x1570>
 4e933e2:	mov    0x38(%rsp),%eax
 4e933e6:	lea    -0x431a9f5(%rip),%rcx        # b789f8 <executable_benchmark_reference_kinds.rel>
 4e933ed:	lea    -0x43112f0(%rip),%r15        # b82104 <executable_class_flags+0x5564>
 4e933f4:	lea    -0x43112e5(%rip),%r12        # b82116 <executable_class_flags+0x5576>
 4e933fb:	lea    0x3a0(%rsp),%rdi
 4e93403:	mov    $0xb,%esi
 4e93408:	mov    $0x8,%edx
 4e9340d:	movslq (%rcx,%rax,4),%r14
 4e93411:	lea    -0x4311320(%rip),%rax        # b820f8 <executable_class_flags+0x5558>
 4e93418:	add    %rcx,%r14
 4e9341b:	cmpl   $0x1,0x3c(%rsp)
 4e93420:	lea    0xf6d9(%rip),%rcx        # 4ea2b00 <executable_benchmark_compare>
 4e93427:	cmove  %rax,%r15
 4e9342b:	cmpl   $0x0,0x340(%rsp)
 4e93433:	lea    -0x431629e(%rip),%rax        # b7d19c <executable_class_flags+0x5fc>
 4e9343a:	sete   %r13b
 4e9343e:	cmove  %rax,%r12
 4e93442:	vzeroupper
 4e93445:	call   5673b80 <qsort>
 4e9344a:	vcvtusi2sdq 0x3c8(%rsp),%xmm15,%xmm0
 4e93452:	mov    0x40(%rsp),%edx
 4e93456:	lea    -0x43113ae(%rip),%rdi        # b820af <executable_class_flags+0x550f>
 4e9345d:	mov    $0x1,%al
 4e9345f:	mov    %r14,%rsi
 4e93462:	mov    %r15,%rcx
 4e93465:	mov    %rbx,%r8
 4e93468:	mov    %r12,%r9
 4e9346b:	vmulsd -0x431813b(%rip),%xmm0,%xmm0        # b7b338 <import_section_pattern_masks+0x178>
 4e93473:	call   5675fd0 <_IO_printf>
 4e93478:	jmp    4e9301d <executable_benchmark_references+0x11bd>

Disassembly of section .init:

Disassembly of section .fini:

Disassembly of section .iplt:
