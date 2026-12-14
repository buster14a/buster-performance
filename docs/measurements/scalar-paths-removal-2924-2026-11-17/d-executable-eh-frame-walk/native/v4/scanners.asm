0000000000001df0 <executable_eh_frame_walk_base>:
    1df0:	push   %rbp
    1df1:	push   %r15
    1df3:	push   %r14
    1df5:	push   %r13
    1df7:	push   %r12
    1df9:	push   %rbx
    1dfa:	sub    $0x88,%rsp
    1e01:	mov    %rdx,0x18(%rsp)
    1e06:	mov    0x48(%rdi),%rdx
    1e0a:	mov    0x38(%rdi),%rax
    1e0e:	mov    %esi,%r11d
    1e11:	mov    %rdi,%r10
    1e14:	mov    (%rdx,%r11,8),%rdi
    1e18:	mov    (%rax,%r11,8),%r14
    1e1c:	test   %rdi,%rdi
    1e1f:	setne  %al
    1e22:	test   %r14,%r14
    1e25:	setne  %sil
    1e29:	sete   %dl
    1e2c:	and    %al,%sil
    1e2f:	cmp    $0x1,%sil
    1e33:	jne    2119 <executable_eh_frame_walk_base+0x329>
    1e39:	mov    0x50(%r10),%rax
    1e3d:	sub    %rcx,%r8
    1e40:	mov    %rcx,0x20(%rsp)
    1e45:	xor    %edx,%edx
    1e47:	xor    %esi,%esi
    1e49:	xor    %ebp,%ebp
    1e4b:	xor    %r13d,%r13d
    1e4e:	mov    %r8,0x28(%rsp)
    1e53:	mov    (%rax,%r11,4),%r12d
    1e57:	mov    0x58(%r10),%rax
    1e5b:	mov    (%rax,%r11,4),%eax
    1e5f:	add    %r12d,%eax
    1e62:	mov    %eax,0xc(%rsp)
    1e66:	mov    %eax,%eax
    1e68:	mov    %rax,0x38(%rsp)
    1e6d:	nopl   (%rax)
    1e70:	mov    %r14,%rcx
    1e73:	sub    %rbp,%rcx
    1e76:	cmp    $0x4,%rcx
    1e7a:	jb     1ee0 <executable_eh_frame_walk_base+0xf0>
    1e7c:	mov    (%rdi,%rbp,1),%r15d
    1e80:	test   %r15,%r15
    1e83:	je     1eec <executable_eh_frame_walk_base+0xfc>
    1e85:	mov    $0x1,%bl
    1e87:	xor    %eax,%eax
    1e89:	cmp    $0x4,%r15d
    1e8d:	jb     20f0 <executable_eh_frame_walk_base+0x300>
    1e93:	add    $0xfffffffffffffffc,%rcx
    1e97:	cmp    %r15,%rcx
    1e9a:	jb     20f0 <executable_eh_frame_walk_base+0x300>
    1ea0:	mov    0x4(%rdi,%rbp,1),%ecx
    1ea4:	test   %rcx,%rcx
    1ea7:	je     1ef8 <executable_eh_frame_walk_base+0x108>
    1ea9:	lea    0x4(%rbp),%rax
    1ead:	mov    $0xffffffffffffffff,%rdx
    1eb4:	sub    %rcx,%rax
    1eb7:	cmovb  %rdx,%rax
    1ebb:	test   %esi,%esi
    1ebd:	je     1f3d <executable_eh_frame_walk_base+0x14d>
    1ebf:	mov    %esi,%r8d
    1ec2:	mov    %r8d,%edx
    1ec5:	and    $0x7,%edx
    1ec8:	mov    %esi,%r9d
    1ecb:	cmp    $0x8,%esi
    1ece:	jae    1f47 <executable_eh_frame_walk_base+0x157>
    1ed0:	xor    %esi,%esi
    1ed2:	xor    %ecx,%ecx
    1ed4:	jmp    1fb0 <executable_eh_frame_walk_base+0x1c0>
    1ed9:	nopl   0x0(%rax)
    1ee0:	mov    $0x1,%bl
    1ee2:	xor    %r15d,%r15d
    1ee5:	xor    %eax,%eax
    1ee7:	jmp    20f0 <executable_eh_frame_walk_base+0x300>
    1eec:	xor    %ebx,%ebx
    1eee:	mov    $0x1,%al
    1ef0:	xor    %r15d,%r15d
    1ef3:	jmp    20f0 <executable_eh_frame_walk_base+0x300>
    1ef8:	cmp    $0x7,%esi
    1efb:	ja     201f <executable_eh_frame_walk_base+0x22f>
    1f01:	mov    %esi,0x10(%rsp)
    1f05:	mov    %r13d,0x14(%rsp)
    1f0a:	mov    %rbp,%rsi
    1f0d:	mov    %r15d,%edx
    1f10:	mov    %r10,%r13
    1f13:	mov    %rdi,0x30(%rsp)
    1f18:	call   28e0 <executable_cie_indexable>
    1f1d:	mov    0x10(%rsp),%esi
    1f21:	mov    %r13,%r10
    1f24:	mov    0x30(%rsp),%rdi
    1f29:	mov    0x14(%rsp),%r13d
    1f2e:	xor    %edx,%edx
    1f30:	test   $0x1,%al
    1f32:	mov    %esi,%ecx
    1f34:	cmove  %rdx,%rcx
    1f38:	jmp    2023 <executable_eh_frame_walk_base+0x233>
    1f3d:	mov    %esi,%r9d
    1f40:	xor    %ecx,%ecx
    1f42:	jmp    1fdc <executable_eh_frame_walk_base+0x1ec>
    1f47:	and    $0xfffffff8,%r8d
    1f4b:	xor    %esi,%esi
    1f4d:	xor    %ecx,%ecx
    1f4f:	jmp    1f69 <executable_eh_frame_walk_base+0x179>
    1f51:	data16 data16 data16 data16 data16 cs nopw 0x0(%rax,%rax,1)
    1f60:	add    $0x8,%rsi
    1f64:	cmp    %rsi,%r8
    1f67:	je     1fab <executable_eh_frame_walk_base+0x1bb>
    1f69:	test   $0x1,%cl
    1f6c:	mov    $0x1,%cl
    1f6e:	jne    1f60 <executable_eh_frame_walk_base+0x170>
    1f70:	cmp    %rax,0x40(%rsp,%rsi,8)
    1f75:	je     1f60 <executable_eh_frame_walk_base+0x170>
    1f77:	cmp    %rax,0x48(%rsp,%rsi,8)
    1f7c:	je     1f60 <executable_eh_frame_walk_base+0x170>
    1f7e:	cmp    %rax,0x50(%rsp,%rsi,8)
    1f83:	je     1f60 <executable_eh_frame_walk_base+0x170>
    1f85:	cmp    %rax,0x58(%rsp,%rsi,8)
    1f8a:	je     1f60 <executable_eh_frame_walk_base+0x170>
    1f8c:	cmp    %rax,0x60(%rsp,%rsi,8)
    1f91:	je     1f60 <executable_eh_frame_walk_base+0x170>
    1f93:	cmp    %rax,0x68(%rsp,%rsi,8)
    1f98:	je     1f60 <executable_eh_frame_walk_base+0x170>
    1f9a:	cmp    %rax,0x70(%rsp,%rsi,8)
    1f9f:	je     1f60 <executable_eh_frame_walk_base+0x170>
    1fa1:	cmp    %rax,0x78(%rsp,%rsi,8)
    1fa6:	sete   %cl
    1fa9:	jmp    1f60 <executable_eh_frame_walk_base+0x170>
    1fab:	test   %rdx,%rdx
    1fae:	je     1fdc <executable_eh_frame_walk_base+0x1ec>
    1fb0:	lea    0x40(%rsp,%rsi,8),%rsi
    1fb5:	mov    %ecx,%r8d
    1fb8:	xor    %r11d,%r11d
    1fbb:	jmp    1fcb <executable_eh_frame_walk_base+0x1db>
    1fbd:	nopl   (%rax)
    1fc0:	inc    %r11
    1fc3:	mov    %ecx,%r8d
    1fc6:	cmp    %r11,%rdx
    1fc9:	je     1fdc <executable_eh_frame_walk_base+0x1ec>
    1fcb:	mov    $0x1,%cl
    1fcd:	test   $0x1,%r8b
    1fd1:	jne    1fc0 <executable_eh_frame_walk_base+0x1d0>
    1fd3:	cmp    %rax,(%rsi,%r11,8)
    1fd7:	sete   %cl
    1fda:	jmp    1fc0 <executable_eh_frame_walk_base+0x1d0>
    1fdc:	cmp    0xc(%rsp),%r12d
    1fe1:	jae    20d8 <executable_eh_frame_walk_base+0x2e8>
    1fe7:	mov    0xc8(%r10),%rdx
    1fee:	mov    0x38(%rsp),%r8
    1ff3:	lea    0x8(%rbp),%rax
    1ff7:	mov    %r12d,%r12d
    1ffa:	nopw   0x0(%rax,%rax,1)
    2000:	mov    (%rdx,%r12,4),%esi
    2004:	cmp    %rsi,%rax
    2007:	jbe    2038 <executable_eh_frame_walk_base+0x248>
    2009:	inc    %r12
    200c:	cmp    %r12,%r8
    200f:	jne    2000 <executable_eh_frame_walk_base+0x210>
    2011:	mov    0xc(%rsp),%ecx
    2015:	xor    %eax,%eax
    2017:	mov    %ecx,%r12d
    201a:	jmp    20da <executable_eh_frame_walk_base+0x2ea>
    201f:	xor    %eax,%eax
    2021:	xor    %ecx,%ecx
    2023:	movzbl %al,%r8d
    2027:	mov    %rbp,0x40(%rsp,%rcx,8)
    202c:	and    $0x1,%r8d
    2030:	add    %r8d,%esi
    2033:	jmp    20f0 <executable_eh_frame_walk_base+0x300>
    2038:	cmp    $0xc,%r15d
    203c:	setb   %dl
    203f:	xor    $0x1,%cl
    2042:	or     %dl,%cl
    2044:	jne    20d8 <executable_eh_frame_walk_base+0x2e8>
    204a:	cmp    %rsi,%rax
    204d:	jne    20d8 <executable_eh_frame_walk_base+0x2e8>
    2053:	mov    0xe0(%r10),%rax
    205a:	movzbl (%rax,%r12,1),%ecx
    205f:	mov    %ecx,%edx
    2061:	and    $0x7f,%dl
    2064:	cmp    $0x5,%dl
    2067:	sete   %al
    206a:	cmpq   $0x0,0x18(%rsp)
    2070:	je     20da <executable_eh_frame_walk_base+0x2ea>
    2072:	cmp    $0x5,%dl
    2075:	jne    20da <executable_eh_frame_walk_base+0x2ea>
    2077:	mov    0xd8(%r10),%rax
    207e:	movslq (%rax,%r12,4),%rax
    2082:	test   %cl,%cl
    2084:	jns    2093 <executable_eh_frame_walk_base+0x2a3>
    2086:	mov    0xf0(%r10),%rcx
    208d:	mov    %eax,%eax
    208f:	mov    (%rcx,%rax,8),%rax
    2093:	mov    0xd0(%r10),%rdx
    209a:	mov    0xb8(%r10),%rcx
    20a1:	mov    0x18(%rsp),%r8
    20a6:	mov    (%rdx,%r12,4),%edx
    20aa:	mov    (%rcx,%rdx,4),%ecx
    20ad:	sub    0x20(%rsp),%rcx
    20b2:	add    %rax,%rcx
    20b5:	movslq %ecx,%rsi
    20b8:	setno  %dl
    20bb:	cmp    %rcx,%rsi
    20be:	mov    %r13d,%ecx
    20c1:	mov    %esi,(%r8,%rcx,8)
    20c5:	sete   %al
    20c8:	and    %dl,%al
    20ca:	mov    0x28(%rsp),%rdx
    20cf:	add    %ebp,%edx
    20d1:	mov    %edx,0x4(%r8,%rcx,8)
    20d6:	jmp    20da <executable_eh_frame_walk_base+0x2ea>
    20d8:	xor    %eax,%eax
    20da:	movzbl %al,%ecx
    20dd:	xor    %edx,%edx
    20df:	mov    %r9d,%esi
    20e2:	add    %ecx,%r13d
    20e5:	data16 cs nopw 0x0(%rax,%rax,1)
    20f0:	mov    %r15d,%ecx
    20f3:	add    $0x4,%rcx
    20f7:	test   $0x1,%al
    20f9:	cmove  %rdx,%rcx
    20fd:	test   %bl,%bl
    20ff:	cmove  %rdx,%rcx
    2103:	test   $0x1,%al
    2105:	je     211e <executable_eh_frame_walk_base+0x32e>
    2107:	test   %bl,%bl
    2109:	je     211e <executable_eh_frame_walk_base+0x32e>
    210b:	add    %rcx,%rbp
    210e:	cmp    %r14,%rbp
    2111:	jb     1e70 <executable_eh_frame_walk_base+0x80>
    2117:	jmp    211e <executable_eh_frame_walk_base+0x32e>
    2119:	or     %dl,%al
    211b:	xor    %r13d,%r13d
    211e:	and    $0x1,%al
    2120:	cmp    $0x1,%al
    2122:	sbb    %eax,%eax
    2124:	or     %r13d,%eax
    2127:	add    $0x88,%rsp
    212e:	pop    %rbx
    212f:	pop    %r12
    2131:	pop    %r13
    2133:	pop    %r14
    2135:	pop    %r15
    2137:	pop    %rbp
    2138:	ret
    2139:	nopl   0x0(%rax)

0000000000002140 <executable_eh_frame_walk_head>:
    2140:	push   %rbp
    2141:	push   %r15
    2143:	push   %r14
    2145:	push   %r13
    2147:	push   %r12
    2149:	push   %rbx
    214a:	sub    $0x98,%rsp
    2151:	mov    0x48(%rdi),%r10
    2155:	mov    0x38(%rdi),%rax
    2159:	mov    %esi,%r9d
    215c:	mov    (%r10,%r9,8),%r15
    2160:	mov    (%rax,%r9,8),%r11
    2164:	test   %r15,%r15
    2167:	setne  %al
    216a:	test   %r11,%r11
    216d:	sete   %r10b
    2171:	cmp    $0x8,%r11
    2175:	setae  %sil
    2179:	and    %al,%sil
    217c:	cmp    $0x1,%sil
    2180:	jne    23ce <executable_eh_frame_walk_head+0x28e>
    2186:	mov    %rdx,0x8(%rsp)
    218b:	mov    0x50(%rdi),%rsi
    218f:	mov    0x58(%rdi),%rdx
    2193:	mov    0xe0(%rdi),%rax
    219a:	mov    0xc8(%rdi),%r14
    21a1:	sub    %rcx,%r8
    21a4:	mov    %rdi,0x18(%rsp)
    21a9:	mov    %rcx,0x20(%rsp)
    21ae:	xor    %ebp,%ebp
    21b0:	vpxor  %xmm1,%xmm1,%xmm1
    21b4:	xor    %edi,%edi
    21b6:	mov    %r11,0x38(%rsp)
    21bb:	mov    %r8,0x28(%rsp)
    21c0:	mov    $0x1,%r8d
    21c6:	mov    (%rsi,%r9,4),%r13d
    21ca:	mov    (%rdx,%r9,4),%r9d
    21ce:	mov    %rax,0x30(%rsp)
    21d3:	mov    %r11,%rsi
    21d6:	add    %r13d,%r9d
    21d9:	mov    %r9d,%r12d
    21dc:	mov    %r9d,0x14(%rsp)
    21e1:	jmp    220d <executable_eh_frame_walk_head+0xcd>
    21e3:	data16 data16 data16 cs nopw 0x0(%rax,%rax,1)
    21f0:	mov    $0x1,%al
    21f2:	mov    %r11,%rbp
    21f5:	mov    %r11,%rsi
    21f8:	sub    %rbp,%rsi
    21fb:	test   %al,%al
    21fd:	je     23d8 <executable_eh_frame_walk_head+0x298>
    2203:	cmp    $0x7,%rsi
    2207:	jbe    23d8 <executable_eh_frame_walk_head+0x298>
    220d:	mov    (%r15,%rbp,1),%rdx
    2211:	test   %edx,%edx
    2213:	je     21f0 <executable_eh_frame_walk_head+0xb0>
    2215:	mov    $0xffffffff,%ecx
    221a:	cmp    $0x4,%edx
    221d:	jb     23fa <executable_eh_frame_walk_head+0x2ba>
    2223:	add    $0xfffffffffffffffc,%rsi
    2227:	mov    %edx,%ebx
    2229:	cmp    %rsi,%rbx
    222c:	ja     23fa <executable_eh_frame_walk_head+0x2ba>
    2232:	mov    %rdx,%rax
    2235:	shr    $0x20,%rax
    2239:	je     2290 <executable_eh_frame_walk_head+0x150>
    223b:	cmp    %r9d,%r13d
    223e:	jae    23b0 <executable_eh_frame_walk_head+0x270>
    2244:	neg    %rax
    2247:	lea    -0x1(%r8),%esi
    224b:	mov    %r13d,%r13d
    224e:	lea    0x4(%rbp,%rax,1),%rax
    2253:	vpbroadcastq %rax,%zmm0
    2259:	lea    0x8(%rbp),%rax
    225d:	vpcmpeqq %zmm0,%zmm1,%k0
    2263:	kmovd  %k0,%ecx
    2267:	and    %sil,%cl
    226a:	nopw   0x0(%rax,%rax,1)
    2270:	mov    (%r14,%r13,4),%esi
    2274:	cmp    %rsi,%rax
    2277:	jbe    22f6 <executable_eh_frame_walk_head+0x1b6>
    2279:	inc    %r13
    227c:	cmp    %r13,%r12
    227f:	jne    2270 <executable_eh_frame_walk_head+0x130>
    2281:	xor    %eax,%eax
    2283:	mov    %r9d,%r13d
    2286:	jmp    23b2 <executable_eh_frame_walk_head+0x272>
    228b:	nopl   0x0(%rax,%rax,1)
    2290:	cmp    $0xff,%r8d
    2297:	ja     22dd <executable_eh_frame_walk_head+0x19d>
    2299:	mov    %rdi,0x48(%rsp)
    229e:	mov    %r15,%rdi
    22a1:	mov    %rbp,%rsi
    22a4:	mov    %r8,0x40(%rsp)
    22a9:	vmovdqu64 %zmm1,0x50(%rsp)
    22b4:	vzeroupper
    22b7:	call   28e0 <executable_cie_indexable>
    22bc:	vmovdqu64 0x50(%rsp),%zmm1
    22c7:	mov    0x40(%rsp),%r8
    22cc:	mov    0x14(%rsp),%r9d
    22d1:	mov    0x48(%rsp),%rdi
    22d6:	mov    0x38(%rsp),%r11
    22db:	jmp    22df <executable_eh_frame_walk_head+0x19f>
    22dd:	xor    %eax,%eax
    22df:	kmovd  %r8d,%k1
    22e4:	add    %r8d,%r8d
    22e7:	vpbroadcastq %rbp,%zmm1{%k1}
    22ed:	add    $0x4,%rbp
    22f1:	jmp    23bb <executable_eh_frame_walk_head+0x27b>
    22f6:	cmp    $0xc,%edx
    22f9:	jb     23b0 <executable_eh_frame_walk_head+0x270>
    22ff:	test   %cl,%cl
    2301:	je     23b0 <executable_eh_frame_walk_head+0x270>
    2307:	cmp    %rsi,%rax
    230a:	jne    23b0 <executable_eh_frame_walk_head+0x270>
    2310:	mov    0x30(%rsp),%rax
    2315:	movzbl (%rax,%r13,1),%eax
    231a:	and    $0x7f,%al
    231c:	cmp    $0x5,%al
    231e:	sete   %al
    2321:	jne    23b2 <executable_eh_frame_walk_head+0x272>
    2327:	cmpq   $0x0,0x8(%rsp)
    232d:	je     23b2 <executable_eh_frame_walk_head+0x272>
    2333:	mov    0x18(%rsp),%rdx
    2338:	mov    0xd8(%rdx),%rax
    233f:	mov    0xe0(%rdx),%rcx
    2346:	movslq (%rax,%r13,4),%rax
    234a:	cmpb   $0x0,(%rcx,%r13,1)
    234f:	jns    235e <executable_eh_frame_walk_head+0x21e>
    2351:	mov    0xf0(%rdx),%rcx
    2358:	mov    %eax,%eax
    235a:	mov    (%rcx,%rax,8),%rax
    235e:	mov    0xb8(%rdx),%rcx
    2365:	mov    0xd0(%rdx),%rdx
    236c:	mov    (%rdx,%r13,4),%edx
    2370:	mov    (%rcx,%rdx,4),%ecx
    2373:	sub    0x20(%rsp),%rcx
    2378:	add    %rax,%rcx
    237b:	movslq %ecx,%rsi
    237e:	setno  %dl
    2381:	cmp    %rcx,%rsi
    2384:	sete   %al
    2387:	and    %dl,%al
    2389:	mov    0x28(%rsp),%rdx
    238e:	lea    (%rdx,%rbp,1),%ecx
    2391:	mov    %esi,%edx
    2393:	mov    0x8(%rsp),%rsi
    2398:	shl    $0x20,%rcx
    239c:	or     %rcx,%rdx
    239f:	mov    %rdx,(%rsi)
    23a2:	add    $0x8,%rsi
    23a6:	mov    %rsi,0x8(%rsp)
    23ab:	jmp    23b2 <executable_eh_frame_walk_head+0x272>
    23ad:	nopl   (%rax)
    23b0:	xor    %eax,%eax
    23b2:	add    $0x4,%rbp
    23b6:	inc    %edi
    23b8:	inc    %r13d
    23bb:	add    %rbx,%rbp
    23be:	mov    %r11,%rsi
    23c1:	sub    %rbp,%rsi
    23c4:	test   %al,%al
    23c6:	jne    2203 <executable_eh_frame_walk_head+0xc3>
    23cc:	jmp    23d8 <executable_eh_frame_walk_head+0x298>
    23ce:	or     %r10b,%al
    23d1:	xor    %edi,%edi
    23d3:	xor    %ebp,%ebp
    23d5:	mov    %r11,%rsi
    23d8:	mov    $0xffffffff,%ecx
    23dd:	test   %al,%al
    23df:	je     23fa <executable_eh_frame_walk_head+0x2ba>
    23e1:	cmp    %r11,%rbp
    23e4:	jne    23ea <executable_eh_frame_walk_head+0x2aa>
    23e6:	mov    %edi,%ecx
    23e8:	jmp    23fa <executable_eh_frame_walk_head+0x2ba>
    23ea:	cmp    $0x4,%rsi
    23ee:	jb     23fa <executable_eh_frame_walk_head+0x2ba>
    23f0:	xor    %eax,%eax
    23f2:	cmp    (%r15,%rbp,1),%eax
    23f6:	sbb    %ecx,%ecx
    23f8:	or     %edi,%ecx
    23fa:	mov    %ecx,%eax
    23fc:	add    $0x98,%rsp
    2403:	pop    %rbx
    2404:	pop    %r12
    2406:	pop    %r13
    2408:	pop    %r14
    240a:	pop    %r15
    240c:	pop    %rbp
    240d:	vzeroupper
    2410:	ret
    2411:	data16 data16 data16 data16 data16 cs nopw 0x0(%rax,%rax,1)

