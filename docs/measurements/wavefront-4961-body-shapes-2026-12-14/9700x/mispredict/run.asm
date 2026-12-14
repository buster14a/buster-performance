0000000000002250 <run_4>:
    2250:	push   %rbx
    2251:	mov    %edi,%edi
    2253:	mov    %edi,%r8d
    2256:	and    $0x7ffffe,%r8d
    225d:	movabs $0x9e3779b97f4a7c15,%r9
    2267:	lea    0x2e12(%rip),%rdx        # 5080 <chain>
    226e:	xor    %eax,%eax
    2270:	xor    %ecx,%ecx
    2272:	jmp    229b <run_4+0x4b>
    2274:	data16 data16 cs nopw 0x0(%rax,%rax,1)
    2280:	addq   $0x3,0x102e10(%rip)        # 105098 <arm_b>
    2288:	add    %r10,%rax
    228b:	add    $0x2,%rcx
    228f:	add    %r11,%rax
    2292:	cmp    %rcx,%r8
    2295:	je     2363 <run_4+0x113>
    229b:	mov    %r9,%r10
    229e:	shl    $0xd,%r10
    22a2:	xor    %r9,%r10
    22a5:	mov    %r10,%r11
    22a8:	shr    $0x7,%r11
    22ac:	xor    %r10,%r11
    22af:	mov    %r11,%r9
    22b2:	shl    $0x11,%r9
    22b6:	xor    %r11,%r9
    22b9:	mov    %r9,%r10
    22bc:	shr    $0x14,%r10
    22c0:	and    %esi,%r10d
    22c3:	mov    (%rdx,%r10,4),%r10d
    22c7:	mov    0x4000(%rdx,%r10,4),%r10d
    22cf:	mov    0x8000(%rdx,%r10,4),%r10d
    22d7:	mov    0xc000(%rdx,%r10,4),%r10d
    22df:	test   $0x1,%r10b
    22e3:	jne    22f0 <run_4+0xa0>
    22e5:	addq   $0x3,0x102dab(%rip)        # 105098 <arm_b>
    22ed:	jmp    22fe <run_4+0xae>
    22ef:	nop
    22f0:	incq   0x102d91(%rip)        # 105088 <arm_a>
    22f7:	mov    %rcx,0x102d92(%rip)        # 105090 <arm_c>
    22fe:	mov    %r9,%r11
    2301:	shl    $0xd,%r11
    2305:	xor    %r9,%r11
    2308:	mov    %r11,%rbx
    230b:	shr    $0x7,%rbx
    230f:	xor    %r11,%rbx
    2312:	mov    %rbx,%r9
    2315:	shl    $0x11,%r9
    2319:	xor    %rbx,%r9
    231c:	mov    %r9,%r11
    231f:	shr    $0x14,%r11
    2323:	and    %esi,%r11d
    2326:	mov    (%rdx,%r11,4),%r11d
    232a:	mov    0x4000(%rdx,%r11,4),%r11d
    2332:	mov    0x8000(%rdx,%r11,4),%r11d
    233a:	mov    0xc000(%rdx,%r11,4),%r11d
    2342:	test   $0x1,%r11b
    2346:	je     2280 <run_4+0x30>
    234c:	incq   0x102d35(%rip)        # 105088 <arm_a>
    2353:	lea    0x1(%rcx),%rbx
    2357:	mov    %rbx,0x102d32(%rip)        # 105090 <arm_c>
    235e:	jmp    2288 <run_4+0x38>
    2363:	test   $0x1,%dil
    2367:	je     23c5 <run_4+0x175>
    2369:	mov    %r9,%rdi
    236c:	shl    $0xd,%rdi
    2370:	xor    %r9,%rdi
    2373:	mov    %rdi,%r8
    2376:	shr    $0x7,%r8
    237a:	xor    %rdi,%r8
    237d:	mov    %r8,%rdi
    2380:	shl    $0x11,%rdi
    2384:	xor    %r8,%rdi
    2387:	shr    $0x14,%rdi
    238b:	and    %edi,%esi
    238d:	mov    (%rdx,%rsi,4),%esi
    2390:	mov    0x4000(%rdx,%rsi,4),%esi
    2397:	mov    0x8000(%rdx,%rsi,4),%esi
    239e:	mov    0xc000(%rdx,%rsi,4),%edx
    23a5:	test   $0x1,%dl
    23a8:	jne    23b4 <run_4+0x164>
    23aa:	addq   $0x3,0x102ce6(%rip)        # 105098 <arm_b>
    23b2:	jmp    23c2 <run_4+0x172>
    23b4:	incq   0x102ccd(%rip)        # 105088 <arm_a>
    23bb:	mov    %rcx,0x102cce(%rip)        # 105090 <arm_c>
    23c2:	add    %rdx,%rax
    23c5:	pop    %rbx
    23c6:	ret
