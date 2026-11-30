
build/ci-2658-probe/vector-probe-test-generic:     file format elf64-x86-64


Disassembly of section .init:

0000000000001000 <_init>:
    1000:	48 83 ec 08          	sub    $0x8,%rsp
    1004:	48 8b 05 c5 4f 00 00 	mov    0x4fc5(%rip),%rax        # 5fd0 <__gmon_start__@Base>
    100b:	48 85 c0             	test   %rax,%rax
    100e:	74 02                	je     1012 <_init+0x12>
    1010:	ff d0                	call   *%rax
    1012:	48 83 c4 08          	add    $0x8,%rsp
    1016:	c3                   	ret

Disassembly of section .plt:

0000000000001020 <printf@plt-0x10>:
    1020:	ff 35 ca 4f 00 00    	push   0x4fca(%rip)        # 5ff0 <_GLOBAL_OFFSET_TABLE_+0x8>
    1026:	ff 25 cc 4f 00 00    	jmp    *0x4fcc(%rip)        # 5ff8 <_GLOBAL_OFFSET_TABLE_+0x10>
    102c:	0f 1f 40 00          	nopl   0x0(%rax)

0000000000001030 <printf@plt>:
    1030:	ff 25 ca 4f 00 00    	jmp    *0x4fca(%rip)        # 6000 <printf@GLIBC_2.2.5>
    1036:	68 00 00 00 00       	push   $0x0
    103b:	e9 e0 ff ff ff       	jmp    1020 <_init+0x20>

0000000000001040 <strcmp@plt>:
    1040:	ff 25 c2 4f 00 00    	jmp    *0x4fc2(%rip)        # 6008 <strcmp@GLIBC_2.2.5>
    1046:	68 01 00 00 00       	push   $0x1
    104b:	e9 d0 ff ff ff       	jmp    1020 <_init+0x20>

0000000000001050 <fprintf@plt>:
    1050:	ff 25 ba 4f 00 00    	jmp    *0x4fba(%rip)        # 6010 <fprintf@GLIBC_2.2.5>
    1056:	68 02 00 00 00       	push   $0x2
    105b:	e9 c0 ff ff ff       	jmp    1020 <_init+0x20>

0000000000001060 <fwrite@plt>:
    1060:	ff 25 b2 4f 00 00    	jmp    *0x4fb2(%rip)        # 6018 <fwrite@GLIBC_2.2.5>
    1066:	68 03 00 00 00       	push   $0x3
    106b:	e9 b0 ff ff ff       	jmp    1020 <_init+0x20>

Disassembly of section .plt.got:

0000000000001070 <__cxa_finalize@plt>:
    1070:	ff 25 6a 4f 00 00    	jmp    *0x4f6a(%rip)        # 5fe0 <__cxa_finalize@GLIBC_2.2.5>
    1076:	66 90                	xchg   %ax,%ax

Disassembly of section .text:

0000000000001080 <main>:
    1080:	41 57                	push   %r15
    1082:	41 56                	push   %r14
    1084:	41 55                	push   %r13
    1086:	41 54                	push   %r12
    1088:	4c 8d 25 71 32 00 00 	lea    0x3271(%rip),%r12        # 4300 <permutations.1+0x180>
    108f:	55                   	push   %rbp
    1090:	48 8d 2d 6d 2f 00 00 	lea    0x2f6d(%rip),%rbp        # 4004 <_IO_stdin_used+0x4>
    1097:	53                   	push   %rbx
    1098:	48 8d 1d e1 30 00 00 	lea    0x30e1(%rip),%rbx        # 4180 <permutations.1>
    109f:	4c 8d ab f0 00 00 00 	lea    0xf0(%rbx),%r13
    10a6:	48 83 ec 28          	sub    $0x28,%rsp
    10aa:	eb 0d                	jmp    10b9 <main+0x39>
    10ac:	0f 1f 40 00          	nopl   0x0(%rax)
    10b0:	48 83 c3 18          	add    $0x18,%rbx
    10b4:	49 39 dd             	cmp    %rbx,%r13
    10b7:	74 58                	je     1111 <main+0x91>
    10b9:	48 8b 03             	mov    (%rbx),%rax
    10bc:	48 8b 53 08          	mov    0x8(%rbx),%rdx
    10c0:	48 8b 4b 10          	mov    0x10(%rbx),%rcx
    10c4:	48 39 c2             	cmp    %rax,%rdx
    10c7:	72 09                	jb     10d2 <main+0x52>
    10c9:	48 89 d6             	mov    %rdx,%rsi
    10cc:	48 89 c2             	mov    %rax,%rdx
    10cf:	48 89 f0             	mov    %rsi,%rax
    10d2:	83 05 8b 4f 00 00 01 	addl   $0x1,0x4f8b(%rip)        # 6064 <checks>
    10d9:	48 39 c8             	cmp    %rcx,%rax
    10dc:	48 0f 47 c1          	cmova  %rcx,%rax
    10e0:	48 39 d0             	cmp    %rdx,%rax
    10e3:	48 0f 42 c2          	cmovb  %rdx,%rax
    10e7:	48 83 f8 02          	cmp    $0x2,%rax
    10eb:	74 c3                	je     10b0 <main+0x30>
    10ed:	48 8b 3d 4c 4f 00 00 	mov    0x4f4c(%rip),%rdi        # 6040 <stderr@GLIBC_2.2.5>
    10f4:	4c 89 e2             	mov    %r12,%rdx
    10f7:	48 89 ee             	mov    %rbp,%rsi
    10fa:	31 c0                	xor    %eax,%eax
    10fc:	48 83 c3 18          	add    $0x18,%rbx
    1100:	83 05 59 4f 00 00 01 	addl   $0x1,0x4f59(%rip)        # 6060 <failed>
    1107:	e8 44 ff ff ff       	call   1050 <fprintf@plt>
    110c:	49 39 dd             	cmp    %rbx,%r13
    110f:	75 a8                	jne    10b9 <main+0x39>
    1111:	66 0f 6f 2d 87 34 00 	movdqa 0x3487(%rip),%xmm5        # 45a0 <permutations.1+0x420>
    1118:	00 
    1119:	66 0f ef c0          	pxor   %xmm0,%xmm0
    111d:	48 89 e7             	mov    %rsp,%rdi
    1120:	48 89 e5             	mov    %rsp,%rbp
    1123:	66 0f 6f 35 85 34 00 	movdqa 0x3485(%rip),%xmm6        # 45b0 <permutations.1+0x430>
    112a:	00 
    112b:	0f 29 05 6e 4f 00 00 	movaps %xmm0,0x4f6e(%rip)        # 60a0 <fixture+0x20>
    1132:	0f 29 2d 47 4f 00 00 	movaps %xmm5,0x4f47(%rip)        # 6080 <fixture>
    1139:	0f 29 35 50 4f 00 00 	movaps %xmm6,0x4f50(%rip)        # 6090 <fixture+0x10>
    1140:	e8 5b 19 00 00       	call   2aa0 <probe_speed_measure>
    1145:	48 8d 35 dc 31 00 00 	lea    0x31dc(%rip),%rsi        # 4328 <permutations.1+0x1a8>
    114c:	4c 8b 24 24          	mov    (%rsp),%r12
    1150:	48 8b 5c 24 08       	mov    0x8(%rsp),%rbx
    1155:	0f b6 f8             	movzbl %al,%edi
    1158:	4c 8b 6c 24 10       	mov    0x10(%rsp),%r13
    115d:	e8 be 17 00 00       	call   2920 <probe_test_expect>
    1162:	31 ff                	xor    %edi,%edi
    1164:	83 3d 35 4f 00 00 31 	cmpl   $0x31,0x4f35(%rip)        # 60a0 <fixture+0x20>
    116b:	48 8d 35 d6 31 00 00 	lea    0x31d6(%rip),%rsi        # 4348 <permutations.1+0x1c8>
    1172:	40 0f 94 c7          	sete   %dil
    1176:	e8 a5 17 00 00       	call   2920 <probe_test_expect>
    117b:	49 81 fc 00 09 3d 00 	cmp    $0x3d0900,%r12
    1182:	0f 84 e5 02 00 00    	je     146d <main+0x3ed>
    1188:	31 ff                	xor    %edi,%edi
    118a:	48 8d 35 e7 31 00 00 	lea    0x31e7(%rip),%rsi        # 4378 <permutations.1+0x1f8>
    1191:	e8 8a 17 00 00       	call   2920 <probe_test_expect>
    1196:	4c 39 e3             	cmp    %r12,%rbx
    1199:	73 03                	jae    119e <main+0x11e>
    119b:	49 87 dc             	xchg   %rbx,%r12
    119e:	4c 39 eb             	cmp    %r13,%rbx
    11a1:	48 8d 35 00 32 00 00 	lea    0x3200(%rip),%rsi        # 43a8 <permutations.1+0x228>
    11a8:	4c 8d 3d 71 32 00 00 	lea    0x3271(%rip),%r15        # 4420 <permutations.1+0x2a0>
    11af:	49 0f 47 dd          	cmova  %r13,%rbx
    11b3:	4c 39 e3             	cmp    %r12,%rbx
    11b6:	49 0f 42 dc          	cmovb  %r12,%rbx
    11ba:	31 ff                	xor    %edi,%edi
    11bc:	4c 8d 25 bd 4e 00 00 	lea    0x4ebd(%rip),%r12        # 6080 <fixture>
    11c3:	48 81 fb 00 24 f4 00 	cmp    $0xf42400,%rbx
    11ca:	48 8d 1d 8f 2f 00 00 	lea    0x2f8f(%rip),%rbx        # 4160 <calls.0>
    11d1:	40 0f 94 c7          	sete   %dil
    11d5:	4c 8d 6b 0c          	lea    0xc(%rbx),%r13
    11d9:	e8 42 17 00 00       	call   2920 <probe_test_expect>
    11de:	31 ff                	xor    %edi,%edi
    11e0:	48 8d 35 01 32 00 00 	lea    0x3201(%rip),%rsi        # 43e8 <permutations.1+0x268>
    11e7:	48 b8 5e 3c 42 8c 7b 	movabs $0x4d3d997b8c423c5e,%rax
    11ee:	99 3d 4d 
    11f1:	48 39 44 24 18       	cmp    %rax,0x18(%rsp)
    11f6:	40 0f 94 c7          	sete   %dil
    11fa:	e8 21 17 00 00       	call   2920 <probe_test_expect>
    11ff:	66 0f 6f 1d 99 33 00 	movdqa 0x3399(%rip),%xmm3        # 45a0 <permutations.1+0x420>
    1206:	00 
    1207:	44 8b 33             	mov    (%rbx),%r14d
    120a:	66 0f ef c0          	pxor   %xmm0,%xmm0
    120e:	48 89 ef             	mov    %rbp,%rdi
    1211:	66 0f 6f 25 97 33 00 	movdqa 0x3397(%rip),%xmm4        # 45b0 <permutations.1+0x430>
    1218:	00 
    1219:	0f 29 05 80 4e 00 00 	movaps %xmm0,0x4e80(%rip)        # 60a0 <fixture+0x20>
    1220:	41 0f 29 1c 24       	movaps %xmm3,(%r12)
    1225:	c7 05 79 4e 00 00 01 	movl   $0x1,0x4e79(%rip)        # 60a8 <fixture+0x28>
    122c:	00 00 00 
    122f:	44 89 35 6e 4e 00 00 	mov    %r14d,0x4e6e(%rip)        # 60a4 <fixture+0x24>
    1236:	0f 29 25 53 4e 00 00 	movaps %xmm4,0x4e53(%rip)        # 6090 <fixture+0x10>
    123d:	e8 5e 18 00 00       	call   2aa0 <probe_speed_measure>
    1242:	89 c1                	mov    %eax,%ecx
    1244:	8b 05 1a 4e 00 00    	mov    0x4e1a(%rip),%eax        # 6064 <checks>
    124a:	83 c0 01             	add    $0x1,%eax
    124d:	84 c9                	test   %cl,%cl
    124f:	75 0d                	jne    125e <main+0x1de>
    1251:	44 3b 35 48 4e 00 00 	cmp    0x4e48(%rip),%r14d        # 60a0 <fixture+0x20>
    1258:	0f 84 04 02 00 00    	je     1462 <main+0x3e2>
    125e:	48 8b 3d db 4d 00 00 	mov    0x4ddb(%rip),%rdi        # 6040 <stderr@GLIBC_2.2.5>
    1265:	89 05 f9 4d 00 00    	mov    %eax,0x4df9(%rip)        # 6064 <checks>
    126b:	31 c0                	xor    %eax,%eax
    126d:	4c 89 fa             	mov    %r15,%rdx
    1270:	48 8d 35 8d 2d 00 00 	lea    0x2d8d(%rip),%rsi        # 4004 <_IO_stdin_used+0x4>
    1277:	83 05 e2 4d 00 00 01 	addl   $0x1,0x4de2(%rip)        # 6060 <failed>
    127e:	e8 cd fd ff ff       	call   1050 <fprintf@plt>
    1283:	48 83 c3 04          	add    $0x4,%rbx
    1287:	49 39 dd             	cmp    %rbx,%r13
    128a:	0f 85 6f ff ff ff    	jne    11ff <main+0x17f>
    1290:	bb 02 00 00 00       	mov    $0x2,%ebx
    1295:	4c 8d 35 d4 31 00 00 	lea    0x31d4(%rip),%r14        # 4470 <permutations.1+0x2f0>
    129c:	4c 8d 2d 61 2d 00 00 	lea    0x2d61(%rip),%r13        # 4004 <_IO_stdin_used+0x4>
    12a3:	eb 2c                	jmp    12d1 <main+0x251>
    12a5:	0f 1f 00             	nopl   (%rax)
    12a8:	48 8b 3d 91 4d 00 00 	mov    0x4d91(%rip),%rdi        # 6040 <stderr@GLIBC_2.2.5>
    12af:	4c 89 f2             	mov    %r14,%rdx
    12b2:	4c 89 ee             	mov    %r13,%rsi
    12b5:	83 c3 01             	add    $0x1,%ebx
    12b8:	89 05 a6 4d 00 00    	mov    %eax,0x4da6(%rip)        # 6064 <checks>
    12be:	31 c0                	xor    %eax,%eax
    12c0:	83 05 99 4d 00 00 01 	addl   $0x1,0x4d99(%rip)        # 6060 <failed>
    12c7:	e8 84 fd ff ff       	call   1050 <fprintf@plt>
    12cc:	83 fb 08             	cmp    $0x8,%ebx
    12cf:	74 6f                	je     1340 <main+0x2c0>
    12d1:	66 0f 6f 0d c7 32 00 	movdqa 0x32c7(%rip),%xmm1        # 45a0 <permutations.1+0x420>
    12d8:	00 
    12d9:	66 0f 6f 15 cf 32 00 	movdqa 0x32cf(%rip),%xmm2        # 45b0 <permutations.1+0x430>
    12e0:	00 
    12e1:	66 0f ef c0          	pxor   %xmm0,%xmm0
    12e5:	48 89 ef             	mov    %rbp,%rdi
    12e8:	0f 29 05 b1 4d 00 00 	movaps %xmm0,0x4db1(%rip)        # 60a0 <fixture+0x20>
    12ef:	41 0f 29 0c 24       	movaps %xmm1,(%r12)
    12f4:	89 1d ae 4d 00 00    	mov    %ebx,0x4dae(%rip)        # 60a8 <fixture+0x28>
    12fa:	c7 05 a0 4d 00 00 05 	movl   $0x5,0x4da0(%rip)        # 60a4 <fixture+0x24>
    1301:	00 00 00 
    1304:	0f 29 15 85 4d 00 00 	movaps %xmm2,0x4d85(%rip)        # 6090 <fixture+0x10>
    130b:	e8 90 17 00 00       	call   2aa0 <probe_speed_measure>
    1310:	89 c2                	mov    %eax,%edx
    1312:	8b 05 4c 4d 00 00    	mov    0x4d4c(%rip),%eax        # 6064 <checks>
    1318:	83 c0 01             	add    $0x1,%eax
    131b:	84 d2                	test   %dl,%dl
    131d:	75 89                	jne    12a8 <main+0x228>
    131f:	83 3d 7a 4d 00 00 05 	cmpl   $0x5,0x4d7a(%rip)        # 60a0 <fixture+0x20>
    1326:	75 80                	jne    12a8 <main+0x228>
    1328:	83 c3 01             	add    $0x1,%ebx
    132b:	89 05 33 4d 00 00    	mov    %eax,0x4d33(%rip)        # 6064 <checks>
    1331:	83 fb 08             	cmp    $0x8,%ebx
    1334:	75 9b                	jne    12d1 <main+0x251>
    1336:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
    133d:	00 00 00 
    1340:	66 0f ef c0          	pxor   %xmm0,%xmm0
    1344:	66 0f 6f 3d 64 32 00 	movdqa 0x3264(%rip),%xmm7        # 45b0 <permutations.1+0x430>
    134b:	00 
    134c:	48 89 ef             	mov    %rbp,%rdi
    134f:	0f 29 05 4a 4d 00 00 	movaps %xmm0,0x4d4a(%rip)        # 60a0 <fixture+0x20>
    1356:	66 0f 6f 05 62 32 00 	movdqa 0x3262(%rip),%xmm0        # 45c0 <permutations.1+0x440>
    135d:	00 
    135e:	0f 29 3d 2b 4d 00 00 	movaps %xmm7,0x4d2b(%rip)        # 6090 <fixture+0x10>
    1365:	0f 29 05 14 4d 00 00 	movaps %xmm0,0x4d14(%rip)        # 6080 <fixture>
    136c:	e8 2f 17 00 00       	call   2aa0 <probe_speed_measure>
    1371:	31 ff                	xor    %edi,%edi
    1373:	84 c0                	test   %al,%al
    1375:	75 0d                	jne    1384 <main+0x304>
    1377:	83 3d 22 4d 00 00 02 	cmpl   $0x2,0x4d22(%rip)        # 60a0 <fixture+0x20>
    137e:	0f 84 25 01 00 00    	je     14a9 <main+0x429>
    1384:	48 8d 35 1d 31 00 00 	lea    0x311d(%rip),%rsi        # 44a8 <permutations.1+0x328>
    138b:	e8 90 15 00 00       	call   2920 <probe_test_expect>
    1390:	66 0f ef c0          	pxor   %xmm0,%xmm0
    1394:	66 0f 6f 2d 34 32 00 	movdqa 0x3234(%rip),%xmm5        # 45d0 <permutations.1+0x450>
    139b:	00 
    139c:	48 89 ef             	mov    %rbp,%rdi
    139f:	0f 29 05 fa 4c 00 00 	movaps %xmm0,0x4cfa(%rip)        # 60a0 <fixture+0x20>
    13a6:	66 0f 6f 05 32 32 00 	movdqa 0x3232(%rip),%xmm0        # 45e0 <permutations.1+0x460>
    13ad:	00 
    13ae:	0f 29 2d cb 4c 00 00 	movaps %xmm5,0x4ccb(%rip)        # 6080 <fixture>
    13b5:	0f 29 05 d4 4c 00 00 	movaps %xmm0,0x4cd4(%rip)        # 6090 <fixture+0x10>
    13bc:	e8 df 16 00 00       	call   2aa0 <probe_speed_measure>
    13c1:	31 ff                	xor    %edi,%edi
    13c3:	84 c0                	test   %al,%al
    13c5:	74 0d                	je     13d4 <main+0x354>
    13c7:	31 ff                	xor    %edi,%edi
    13c9:	83 3d d0 4c 00 00 31 	cmpl   $0x31,0x4cd0(%rip)        # 60a0 <fixture+0x20>
    13d0:	40 0f 94 c7          	sete   %dil
    13d4:	48 8d 35 05 31 00 00 	lea    0x3105(%rip),%rsi        # 44e0 <permutations.1+0x360>
    13db:	e8 40 15 00 00       	call   2920 <probe_test_expect>
    13e0:	66 0f ef c0          	pxor   %xmm0,%xmm0
    13e4:	66 0f 6f 35 e4 31 00 	movdqa 0x31e4(%rip),%xmm6        # 45d0 <permutations.1+0x450>
    13eb:	00 
    13ec:	48 89 ef             	mov    %rbp,%rdi
    13ef:	0f 29 05 aa 4c 00 00 	movaps %xmm0,0x4caa(%rip)        # 60a0 <fixture+0x20>
    13f6:	66 0f 6f 05 f2 31 00 	movdqa 0x31f2(%rip),%xmm0        # 45f0 <permutations.1+0x470>
    13fd:	00 
    13fe:	0f 29 35 7b 4c 00 00 	movaps %xmm6,0x4c7b(%rip)        # 6080 <fixture>
    1405:	0f 29 05 84 4c 00 00 	movaps %xmm0,0x4c84(%rip)        # 6090 <fixture+0x10>
    140c:	e8 8f 16 00 00       	call   2aa0 <probe_speed_measure>
    1411:	31 ff                	xor    %edi,%edi
    1413:	84 c0                	test   %al,%al
    1415:	75 09                	jne    1420 <main+0x3a0>
    1417:	83 3d 82 4c 00 00 31 	cmpl   $0x31,0x4c82(%rip)        # 60a0 <fixture+0x20>
    141e:	74 78                	je     1498 <main+0x418>
    1420:	48 8d 35 01 31 00 00 	lea    0x3101(%rip),%rsi        # 4528 <permutations.1+0x3a8>
    1427:	e8 f4 14 00 00       	call   2920 <probe_test_expect>
    142c:	8b 15 2e 4c 00 00    	mov    0x4c2e(%rip),%edx        # 6060 <failed>
    1432:	31 c0                	xor    %eax,%eax
    1434:	8b 35 2a 4c 00 00    	mov    0x4c2a(%rip),%esi        # 6064 <checks>
    143a:	48 8d 3d 2f 31 00 00 	lea    0x312f(%rip),%rdi        # 4570 <permutations.1+0x3f0>
    1441:	e8 ea fb ff ff       	call   1030 <printf@plt>
    1446:	8b 15 14 4c 00 00    	mov    0x4c14(%rip),%edx        # 6060 <failed>
    144c:	31 c0                	xor    %eax,%eax
    144e:	85 d2                	test   %edx,%edx
    1450:	0f 95 c0             	setne  %al
    1453:	48 83 c4 28          	add    $0x28,%rsp
    1457:	5b                   	pop    %rbx
    1458:	5d                   	pop    %rbp
    1459:	41 5c                	pop    %r12
    145b:	41 5d                	pop    %r13
    145d:	41 5e                	pop    %r14
    145f:	41 5f                	pop    %r15
    1461:	c3                   	ret
    1462:	89 05 fc 4b 00 00    	mov    %eax,0x4bfc(%rip)        # 6064 <checks>
    1468:	e9 16 fe ff ff       	jmp    1283 <main+0x203>
    146d:	48 81 fb 00 48 e8 01 	cmp    $0x1e84800,%rbx
    1474:	0f 85 0e fd ff ff    	jne    1188 <main+0x108>
    147a:	31 ff                	xor    %edi,%edi
    147c:	49 81 fd 00 24 f4 00 	cmp    $0xf42400,%r13
    1483:	48 8d 35 ee 2e 00 00 	lea    0x2eee(%rip),%rsi        # 4378 <permutations.1+0x1f8>
    148a:	40 0f 94 c7          	sete   %dil
    148e:	e8 8d 14 00 00       	call   2920 <probe_test_expect>
    1493:	e9 06 fd ff ff       	jmp    119e <main+0x11e>
    1498:	31 ff                	xor    %edi,%edi
    149a:	48 83 7c 24 10 00    	cmpq   $0x0,0x10(%rsp)
    14a0:	40 0f 94 c7          	sete   %dil
    14a4:	e9 77 ff ff ff       	jmp    1420 <main+0x3a0>
    14a9:	31 ff                	xor    %edi,%edi
    14ab:	48 83 3c 24 00       	cmpq   $0x0,(%rsp)
    14b0:	40 0f 94 c7          	sete   %dil
    14b4:	e9 cb fe ff ff       	jmp    1384 <main+0x304>
    14b9:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)

00000000000014c0 <__cpu_indicator_init>:
    14c0:	f3 0f 1e fa          	endbr64
    14c4:	8b 05 f6 4b 00 00    	mov    0x4bf6(%rip),%eax        # 60c0 <__cpu_model>
    14ca:	85 c0                	test   %eax,%eax
    14cc:	0f 85 37 07 00 00    	jne    1c09 <__cpu_indicator_init+0x749>
    14d2:	41 57                	push   %r15
    14d4:	31 c0                	xor    %eax,%eax
    14d6:	41 56                	push   %r14
    14d8:	41 55                	push   %r13
    14da:	41 54                	push   %r12
    14dc:	55                   	push   %rbp
    14dd:	53                   	push   %rbx
    14de:	0f a2                	cpuid
    14e0:	85 c0                	test   %eax,%eax
    14e2:	0f 84 09 07 00 00    	je     1bf1 <__cpu_indicator_init+0x731>
    14e8:	31 c0                	xor    %eax,%eax
    14ea:	0f a2                	cpuid
    14ec:	41 89 db             	mov    %ebx,%r11d
    14ef:	89 c7                	mov    %eax,%edi
    14f1:	85 c0                	test   %eax,%eax
    14f3:	0f 8e f8 06 00 00    	jle    1bf1 <__cpu_indicator_init+0x731>
    14f9:	31 c0                	xor    %eax,%eax
    14fb:	0f a2                	cpuid
    14fd:	85 c0                	test   %eax,%eax
    14ff:	0f 84 ec 06 00 00    	je     1bf1 <__cpu_indicator_init+0x731>
    1505:	b8 01 00 00 00       	mov    $0x1,%eax
    150a:	0f a2                	cpuid
    150c:	41 89 c1             	mov    %eax,%r9d
    150f:	c1 e8 04             	shr    $0x4,%eax
    1512:	89 cb                	mov    %ecx,%ebx
    1514:	41 89 d7             	mov    %edx,%r15d
    1517:	83 e0 0f             	and    $0xf,%eax
    151a:	45 89 ca             	mov    %r9d,%r10d
    151d:	41 89 c8             	mov    %ecx,%r8d
    1520:	89 44 24 f8          	mov    %eax,-0x8(%rsp)
    1524:	44 89 c8             	mov    %r9d,%eax
    1527:	41 c1 ea 08          	shr    $0x8,%r10d
    152b:	c1 e8 0c             	shr    $0xc,%eax
    152e:	41 83 e2 0f          	and    $0xf,%r10d
    1532:	25 f0 00 00 00       	and    $0xf0,%eax
    1537:	89 44 24 fc          	mov    %eax,-0x4(%rsp)
    153b:	81 e3 00 00 00 08    	and    $0x8000000,%ebx
    1541:	0f 85 c5 06 00 00    	jne    1c0c <__cpu_indicator_init+0x74c>
    1547:	45 31 f6             	xor    %r14d,%r14d
    154a:	45 31 ed             	xor    %r13d,%r13d
    154d:	45 31 e4             	xor    %r12d,%r12d
    1550:	31 ed                	xor    %ebp,%ebp
    1552:	41 f7 c7 00 80 00 00 	test   $0x8000,%r15d
    1559:	74 07                	je     1562 <__cpu_indicator_init+0xa2>
    155b:	83 0d 6a 4b 00 00 01 	orl    $0x1,0x4b6a(%rip)        # 60cc <__cpu_model+0xc>
    1562:	41 f7 c7 00 00 80 00 	test   $0x800000,%r15d
    1569:	74 07                	je     1572 <__cpu_indicator_init+0xb2>
    156b:	83 0d 5a 4b 00 00 02 	orl    $0x2,0x4b5a(%rip)        # 60cc <__cpu_model+0xc>
    1572:	41 f7 c7 00 00 00 02 	test   $0x2000000,%r15d
    1579:	74 07                	je     1582 <__cpu_indicator_init+0xc2>
    157b:	83 0d 4a 4b 00 00 08 	orl    $0x8,0x4b4a(%rip)        # 60cc <__cpu_model+0xc>
    1582:	41 f7 c7 00 00 00 04 	test   $0x4000000,%r15d
    1589:	74 07                	je     1592 <__cpu_indicator_init+0xd2>
    158b:	83 0d 3a 4b 00 00 10 	orl    $0x10,0x4b3a(%rip)        # 60cc <__cpu_model+0xc>
    1592:	8b 35 18 4b 00 00    	mov    0x4b18(%rip),%esi        # 60b0 <__cpu_features2>
    1598:	41 f7 c7 00 01 00 00 	test   $0x100,%r15d
    159f:	0f 85 41 07 00 00    	jne    1ce6 <__cpu_indicator_init+0x826>
    15a5:	41 81 e7 00 00 00 01 	and    $0x1000000,%r15d
    15ac:	0f 85 56 07 00 00    	jne    1d08 <__cpu_indicator_init+0x848>
    15b2:	41 f7 c0 00 00 80 00 	test   $0x800000,%r8d
    15b9:	74 07                	je     15c2 <__cpu_indicator_init+0x102>
    15bb:	83 0d 0a 4b 00 00 04 	orl    $0x4,0x4b0a(%rip)        # 60cc <__cpu_model+0xc>
    15c2:	44 89 c0             	mov    %r8d,%eax
    15c5:	25 00 00 00 02       	and    $0x2000000,%eax
    15ca:	74 0a                	je     15d6 <__cpu_indicator_init+0x116>
    15cc:	81 0d f6 4a 00 00 00 	orl    $0x40000,0x4af6(%rip)        # 60cc <__cpu_model+0xc>
    15d3:	00 04 00 
    15d6:	41 f6 c0 02          	test   $0x2,%r8b
    15da:	74 0a                	je     15e6 <__cpu_indicator_init+0x126>
    15dc:	81 0d e6 4a 00 00 00 	orl    $0x80000,0x4ae6(%rip)        # 60cc <__cpu_model+0xc>
    15e3:	00 08 00 
    15e6:	41 f6 c0 01          	test   $0x1,%r8b
    15ea:	74 07                	je     15f3 <__cpu_indicator_init+0x133>
    15ec:	83 0d d9 4a 00 00 20 	orl    $0x20,0x4ad9(%rip)        # 60cc <__cpu_model+0xc>
    15f3:	41 f7 c0 00 02 00 00 	test   $0x200,%r8d
    15fa:	74 07                	je     1603 <__cpu_indicator_init+0x143>
    15fc:	83 0d c9 4a 00 00 40 	orl    $0x40,0x4ac9(%rip)        # 60cc <__cpu_model+0xc>
    1603:	41 f7 c0 00 00 08 00 	test   $0x80000,%r8d
    160a:	74 0a                	je     1616 <__cpu_indicator_init+0x156>
    160c:	81 0d b6 4a 00 00 80 	orl    $0x80,0x4ab6(%rip)        # 60cc <__cpu_model+0xc>
    1613:	00 00 00 
    1616:	41 f7 c0 00 00 10 00 	test   $0x100000,%r8d
    161d:	74 0a                	je     1629 <__cpu_indicator_init+0x169>
    161f:	81 0d a3 4a 00 00 00 	orl    $0x100,0x4aa3(%rip)        # 60cc <__cpu_model+0xc>
    1626:	01 00 00 
    1629:	85 db                	test   %ebx,%ebx
    162b:	0f 85 c6 06 00 00    	jne    1cf7 <__cpu_indicator_init+0x837>
    1631:	41 f7 c0 00 20 00 00 	test   $0x2000,%r8d
    1638:	0f 85 07 07 00 00    	jne    1d45 <__cpu_indicator_init+0x885>
    163e:	41 f7 c0 00 00 40 00 	test   $0x400000,%r8d
    1645:	0f 85 e9 06 00 00    	jne    1d34 <__cpu_indicator_init+0x874>
    164b:	85 c0                	test   %eax,%eax
    164d:	74 0a                	je     1659 <__cpu_indicator_init+0x199>
    164f:	81 0d 73 4a 00 00 00 	orl    $0x40000,0x4a73(%rip)        # 60cc <__cpu_model+0xc>
    1656:	00 04 00 
    1659:	41 f7 c0 00 00 00 40 	test   $0x40000000,%r8d
    1660:	0f 85 c2 06 00 00    	jne    1d28 <__cpu_indicator_init+0x868>
    1666:	41 f7 c0 00 00 00 04 	test   $0x4000000,%r8d
    166d:	0f 85 a6 06 00 00    	jne    1d19 <__cpu_indicator_init+0x859>
    1673:	85 ed                	test   %ebp,%ebp
    1675:	74 33                	je     16aa <__cpu_indicator_init+0x1ea>
    1677:	41 f7 c0 00 00 00 10 	test   $0x10000000,%r8d
    167e:	74 0a                	je     168a <__cpu_indicator_init+0x1ca>
    1680:	81 0d 42 4a 00 00 00 	orl    $0x200,0x4a42(%rip)        # 60cc <__cpu_model+0xc>
    1687:	02 00 00 
    168a:	41 f7 c0 00 10 00 00 	test   $0x1000,%r8d
    1691:	74 0a                	je     169d <__cpu_indicator_init+0x1dd>
    1693:	81 0d 2f 4a 00 00 00 	orl    $0x4000,0x4a2f(%rip)        # 60cc <__cpu_model+0xc>
    169a:	40 00 00 
    169d:	41 81 e0 00 00 00 20 	and    $0x20000000,%r8d
    16a4:	0f 85 fb 0d 00 00    	jne    24a5 <__cpu_indicator_init+0xfe5>
    16aa:	83 ff 06             	cmp    $0x6,%edi
    16ad:	0f 86 13 04 00 00    	jbe    1ac6 <__cpu_indicator_init+0x606>
    16b3:	b8 07 00 00 00       	mov    $0x7,%eax
    16b8:	31 c9                	xor    %ecx,%ecx
    16ba:	0f a2                	cpuid
    16bc:	41 89 c8             	mov    %ecx,%r8d
    16bf:	f6 c3 08             	test   $0x8,%bl
    16c2:	74 0a                	je     16ce <__cpu_indicator_init+0x20e>
    16c4:	81 0d fe 49 00 00 00 	orl    $0x10000,0x49fe(%rip)        # 60cc <__cpu_model+0xc>
    16cb:	00 01 00 
    16ce:	f6 c3 04             	test   $0x4,%bl
    16d1:	0f 85 bf 0d 00 00    	jne    2496 <__cpu_indicator_init+0xfd6>
    16d7:	f6 c3 10             	test   $0x10,%bl
    16da:	0f 85 c7 0c 00 00    	jne    23a7 <__cpu_indicator_init+0xee7>
    16e0:	f6 c7 08             	test   $0x8,%bh
    16e3:	0f 85 af 0c 00 00    	jne    2398 <__cpu_indicator_init+0xed8>
    16e9:	85 ed                	test   %ebp,%ebp
    16eb:	74 29                	je     1716 <__cpu_indicator_init+0x256>
    16ed:	f6 c3 20             	test   $0x20,%bl
    16f0:	74 0a                	je     16fc <__cpu_indicator_init+0x23c>
    16f2:	81 0d d0 49 00 00 00 	orl    $0x400,0x49d0(%rip)        # 60cc <__cpu_model+0xc>
    16f9:	04 00 00 
    16fc:	41 f7 c0 00 04 00 00 	test   $0x400,%r8d
    1703:	0f 85 84 08 00 00    	jne    1f8d <__cpu_indicator_init+0xacd>
    1709:	41 f7 c0 00 02 00 00 	test   $0x200,%r8d
    1710:	0f 85 68 08 00 00    	jne    1f7e <__cpu_indicator_init+0xabe>
    1716:	f6 c7 01             	test   $0x1,%bh
    1719:	74 0a                	je     1725 <__cpu_indicator_init+0x265>
    171b:	81 0d a7 49 00 00 00 	orl    $0x20000,0x49a7(%rip)        # 60cc <__cpu_model+0xc>
    1722:	00 02 00 
    1725:	f6 c3 01             	test   $0x1,%bl
    1728:	0f 85 a5 0c 00 00    	jne    23d3 <__cpu_indicator_init+0xf13>
    172e:	f7 c3 00 00 04 00    	test   $0x40000,%ebx
    1734:	0f 85 8d 0c 00 00    	jne    23c7 <__cpu_indicator_init+0xf07>
    173a:	f7 c3 00 00 08 00    	test   $0x80000,%ebx
    1740:	0f 85 53 0e 00 00    	jne    2599 <__cpu_indicator_init+0x10d9>
    1746:	f7 c3 00 00 00 20    	test   $0x20000000,%ebx
    174c:	0f 85 38 0e 00 00    	jne    258a <__cpu_indicator_init+0x10ca>
    1752:	f7 c3 00 00 80 00    	test   $0x800000,%ebx
    1758:	0f 85 1b 0e 00 00    	jne    2579 <__cpu_indicator_init+0x10b9>
    175e:	f7 c3 00 00 00 01    	test   $0x1000000,%ebx
    1764:	0f 85 fe 0d 00 00    	jne    2568 <__cpu_indicator_init+0x10a8>
    176a:	41 f6 c0 01          	test   $0x1,%r8b
    176e:	0f 85 e8 0d 00 00    	jne    255c <__cpu_indicator_init+0x109c>
    1774:	41 f6 c0 10          	test   $0x10,%r8b
    1778:	0f 85 d2 0d 00 00    	jne    2550 <__cpu_indicator_init+0x1090>
    177e:	41 f7 c0 00 00 40 00 	test   $0x400000,%r8d
    1785:	0f 85 b9 0d 00 00    	jne    2544 <__cpu_indicator_init+0x1084>
    178b:	41 f7 c0 00 01 00 00 	test   $0x100,%r8d
    1792:	0f 85 9e 0d 00 00    	jne    2536 <__cpu_indicator_init+0x1076>
    1798:	41 f7 c0 00 00 00 08 	test   $0x8000000,%r8d
    179f:	0f 85 80 0d 00 00    	jne    2525 <__cpu_indicator_init+0x1065>
    17a5:	41 f7 c0 00 00 00 10 	test   $0x10000000,%r8d
    17ac:	0f 85 62 0d 00 00    	jne    2514 <__cpu_indicator_init+0x1054>
    17b2:	41 f7 c0 00 00 00 20 	test   $0x20000000,%r8d
    17b9:	0f 85 44 0d 00 00    	jne    2503 <__cpu_indicator_init+0x1043>
    17bf:	41 f7 c0 00 00 00 02 	test   $0x2000000,%r8d
    17c6:	0f 85 26 0d 00 00    	jne    24f2 <__cpu_indicator_init+0x1032>
    17cc:	41 f6 c0 20          	test   $0x20,%r8b
    17d0:	0f 85 0d 0d 00 00    	jne    24e3 <__cpu_indicator_init+0x1023>
    17d6:	41 f6 c0 80          	test   $0x80,%r8b
    17da:	0f 85 f4 0c 00 00    	jne    24d4 <__cpu_indicator_init+0x1014>
    17e0:	f6 c6 40             	test   $0x40,%dh
    17e3:	0f 85 dc 0c 00 00    	jne    24c5 <__cpu_indicator_init+0x1005>
    17e9:	f7 c2 00 00 01 00    	test   $0x10000,%edx
    17ef:	0f 85 c1 0c 00 00    	jne    24b6 <__cpu_indicator_init+0xff6>
    17f5:	f7 c2 00 00 04 00    	test   $0x40000,%edx
    17fb:	0f 85 73 0c 00 00    	jne    2474 <__cpu_indicator_init+0xfb4>
    1801:	f7 c2 00 00 10 00    	test   $0x100000,%edx
    1807:	0f 85 56 0c 00 00    	jne    2463 <__cpu_indicator_init+0xfa3>
    180d:	f6 c2 20             	test   $0x20,%dl
    1810:	0f 85 a2 0b 00 00    	jne    23b8 <__cpu_indicator_init+0xef8>
    1816:	45 85 ed             	test   %r13d,%r13d
    1819:	74 24                	je     183f <__cpu_indicator_init+0x37f>
    181b:	f7 c2 00 00 00 01    	test   $0x1000000,%edx
    1821:	0f 85 fe 06 00 00    	jne    1f25 <__cpu_indicator_init+0xa65>
    1827:	f7 c2 00 00 00 02    	test   $0x2000000,%edx
    182d:	0f 85 c7 06 00 00    	jne    1efa <__cpu_indicator_init+0xa3a>
    1833:	f7 c2 00 00 40 00    	test   $0x400000,%edx
    1839:	0f 85 ac 06 00 00    	jne    1eeb <__cpu_indicator_init+0xa2b>
    183f:	45 85 e4             	test   %r12d,%r12d
    1842:	0f 84 06 01 00 00    	je     194e <__cpu_indicator_init+0x48e>
    1848:	f7 c3 00 00 01 00    	test   $0x10000,%ebx
    184e:	74 0a                	je     185a <__cpu_indicator_init+0x39a>
    1850:	81 0d 72 48 00 00 00 	orl    $0x8000,0x4872(%rip)        # 60cc <__cpu_model+0xc>
    1857:	80 00 00 
    185a:	85 db                	test   %ebx,%ebx
    185c:	0f 88 12 06 00 00    	js     1e74 <__cpu_indicator_init+0x9b4>
    1862:	f7 c3 00 00 00 40    	test   $0x40000000,%ebx
    1868:	74 0a                	je     1874 <__cpu_indicator_init+0x3b4>
    186a:	81 0d 58 48 00 00 00 	orl    $0x200000,0x4858(%rip)        # 60cc <__cpu_model+0xc>
    1871:	00 20 00 
    1874:	f7 c3 00 00 02 00    	test   $0x20000,%ebx
    187a:	74 0a                	je     1886 <__cpu_indicator_init+0x3c6>
    187c:	81 0d 46 48 00 00 00 	orl    $0x400000,0x4846(%rip)        # 60cc <__cpu_model+0xc>
    1883:	00 40 00 
    1886:	f7 c3 00 00 00 10    	test   $0x10000000,%ebx
    188c:	74 0a                	je     1898 <__cpu_indicator_init+0x3d8>
    188e:	81 0d 34 48 00 00 00 	orl    $0x800000,0x4834(%rip)        # 60cc <__cpu_model+0xc>
    1895:	00 80 00 
    1898:	f7 c3 00 00 00 04    	test   $0x4000000,%ebx
    189e:	74 0a                	je     18aa <__cpu_indicator_init+0x3ea>
    18a0:	81 0d 22 48 00 00 00 	orl    $0x2000000,0x4822(%rip)        # 60cc <__cpu_model+0xc>
    18a7:	00 00 02 
    18aa:	f7 c3 00 00 00 08    	test   $0x8000000,%ebx
    18b0:	74 0a                	je     18bc <__cpu_indicator_init+0x3fc>
    18b2:	81 0d 10 48 00 00 00 	orl    $0x1000000,0x4810(%rip)        # 60cc <__cpu_model+0xc>
    18b9:	00 00 01 
    18bc:	81 e3 00 00 20 00    	and    $0x200000,%ebx
    18c2:	74 0a                	je     18ce <__cpu_indicator_init+0x40e>
    18c4:	81 0d fe 47 00 00 00 	orl    $0x8000000,0x47fe(%rip)        # 60cc <__cpu_model+0xc>
    18cb:	00 00 08 
    18ce:	41 f6 c0 02          	test   $0x2,%r8b
    18d2:	74 0a                	je     18de <__cpu_indicator_init+0x41e>
    18d4:	81 0d ee 47 00 00 00 	orl    $0x4000000,0x47ee(%rip)        # 60cc <__cpu_model+0xc>
    18db:	00 00 04 
    18de:	41 f6 c0 40          	test   $0x40,%r8b
    18e2:	74 0a                	je     18ee <__cpu_indicator_init+0x42e>
    18e4:	81 0d de 47 00 00 00 	orl    $0x80000000,0x47de(%rip)        # 60cc <__cpu_model+0xc>
    18eb:	00 00 80 
    18ee:	41 f7 c0 00 08 00 00 	test   $0x800,%r8d
    18f5:	0f 85 1c 06 00 00    	jne    1f17 <__cpu_indicator_init+0xa57>
    18fb:	41 f7 c0 00 10 00 00 	test   $0x1000,%r8d
    1902:	0f 85 01 06 00 00    	jne    1f09 <__cpu_indicator_init+0xa49>
    1908:	41 f7 c0 00 40 00 00 	test   $0x4000,%r8d
    190f:	74 0a                	je     191b <__cpu_indicator_init+0x45b>
    1911:	81 0d b1 47 00 00 00 	orl    $0x40000000,0x47b1(%rip)        # 60cc <__cpu_model+0xc>
    1918:	00 00 40 
    191b:	f6 c2 04             	test   $0x4,%dl
    191e:	74 0a                	je     192a <__cpu_indicator_init+0x46a>
    1920:	81 0d a2 47 00 00 00 	orl    $0x10000000,0x47a2(%rip)        # 60cc <__cpu_model+0xc>
    1927:	00 00 10 
    192a:	f6 c2 08             	test   $0x8,%dl
    192d:	74 0a                	je     1939 <__cpu_indicator_init+0x479>
    192f:	81 0d 93 47 00 00 00 	orl    $0x20000000,0x4793(%rip)        # 60cc <__cpu_model+0xc>
    1936:	00 00 20 
    1939:	f6 c6 01             	test   $0x1,%dh
    193c:	0f 85 f2 05 00 00    	jne    1f34 <__cpu_indicator_init+0xa74>
    1942:	81 e2 00 00 80 00    	and    $0x800000,%edx
    1948:	0f 85 8e 05 00 00    	jne    1edc <__cpu_indicator_init+0xa1c>
    194e:	85 c0                	test   %eax,%eax
    1950:	0f 84 00 04 00 00    	je     1d56 <__cpu_indicator_init+0x896>
    1956:	b8 07 00 00 00       	mov    $0x7,%eax
    195b:	b9 01 00 00 00       	mov    $0x1,%ecx
    1960:	0f a2                	cpuid
    1962:	a9 00 00 40 00       	test   $0x400000,%eax
    1967:	0f 85 60 05 00 00    	jne    1ecd <__cpu_indicator_init+0xa0d>
    196d:	a8 80                	test   $0x80,%al
    196f:	0f 85 3b 05 00 00    	jne    1eb0 <__cpu_indicator_init+0x9f0>
    1975:	f6 c6 40             	test   $0x40,%dh
    1978:	0f 85 23 05 00 00    	jne    1ea1 <__cpu_indicator_init+0x9e1>
    197e:	a8 08                	test   $0x8,%al
    1980:	0f 85 0c 05 00 00    	jne    1e92 <__cpu_indicator_init+0x9d2>
    1986:	f6 c6 80             	test   $0x80,%dh
    1989:	0f 85 f4 04 00 00    	jne    1e83 <__cpu_indicator_init+0x9c3>
    198f:	85 ed                	test   %ebp,%ebp
    1991:	74 4c                	je     19df <__cpu_indicator_init+0x51f>
    1993:	a8 10                	test   $0x10,%al
    1995:	0f 85 cc 0c 00 00    	jne    2667 <__cpu_indicator_init+0x11a7>
    199b:	a9 00 00 80 00       	test   $0x800000,%eax
    19a0:	0f 85 b5 0c 00 00    	jne    265b <__cpu_indicator_init+0x119b>
    19a6:	f6 c2 10             	test   $0x10,%dl
    19a9:	0f 85 a0 0c 00 00    	jne    264f <__cpu_indicator_init+0x118f>
    19af:	f6 c2 20             	test   $0x20,%dl
    19b2:	0f 85 8b 0c 00 00    	jne    2643 <__cpu_indicator_init+0x1183>
    19b8:	f6 c6 04             	test   $0x4,%dh
    19bb:	0f 85 73 0c 00 00    	jne    2634 <__cpu_indicator_init+0x1174>
    19c1:	a8 02                	test   $0x2,%al
    19c3:	0f 85 5c 0c 00 00    	jne    2625 <__cpu_indicator_init+0x1165>
    19c9:	a8 01                	test   $0x1,%al
    19cb:	0f 85 45 0c 00 00    	jne    2616 <__cpu_indicator_init+0x1156>
    19d1:	a8 04                	test   $0x4,%al
    19d3:	74 0a                	je     19df <__cpu_indicator_init+0x51f>
    19d5:	81 0d d9 46 00 00 00 	orl    $0x4000,0x46d9(%rip)        # 60b8 <__cpu_features2+0x8>
    19dc:	40 00 00 
    19df:	45 85 e4             	test   %r12d,%r12d
    19e2:	74 13                	je     19f7 <__cpu_indicator_init+0x537>
    19e4:	a8 20                	test   $0x20,%al
    19e6:	0f 85 1c 0c 00 00    	jne    2608 <__cpu_indicator_init+0x1148>
    19ec:	41 89 d4             	mov    %edx,%r12d
    19ef:	41 c1 ec 13          	shr    $0x13,%r12d
    19f3:	41 83 e4 01          	and    $0x1,%r12d
    19f7:	45 85 ed             	test   %r13d,%r13d
    19fa:	74 1a                	je     1a16 <__cpu_indicator_init+0x556>
    19fc:	a9 00 00 20 00       	test   $0x200000,%eax
    1a01:	0f 85 f2 0b 00 00    	jne    25f9 <__cpu_indicator_init+0x1139>
    1a07:	f6 c6 01             	test   $0x1,%dh
    1a0a:	74 0a                	je     1a16 <__cpu_indicator_init+0x556>
    1a0c:	81 0d a2 46 00 00 00 	orl    $0x400,0x46a2(%rip)        # 60b8 <__cpu_features2+0x8>
    1a13:	04 00 00 
    1a16:	45 85 f6             	test   %r14d,%r14d
    1a19:	74 12                	je     1a2d <__cpu_indicator_init+0x56d>
    1a1b:	81 e2 00 00 20 00    	and    $0x200000,%edx
    1a21:	74 0a                	je     1a2d <__cpu_indicator_init+0x56d>
    1a23:	81 0d 8b 46 00 00 00 	orl    $0x8000,0x468b(%rip)        # 60b8 <__cpu_features2+0x8>
    1a2a:	80 00 00 
    1a2d:	83 ff 0c             	cmp    $0xc,%edi
    1a30:	0f 86 90 00 00 00    	jbe    1ac6 <__cpu_indicator_init+0x606>
    1a36:	b8 0d 00 00 00       	mov    $0xd,%eax
    1a3b:	b9 01 00 00 00       	mov    $0x1,%ecx
    1a40:	0f a2                	cpuid
    1a42:	a8 01                	test   $0x1,%al
    1a44:	0f 85 16 05 00 00    	jne    1f60 <__cpu_indicator_init+0xaa0>
    1a4a:	a8 02                	test   $0x2,%al
    1a4c:	0f 85 ff 04 00 00    	jne    1f51 <__cpu_indicator_init+0xa91>
    1a52:	a8 08                	test   $0x8,%al
    1a54:	0f 85 e8 04 00 00    	jne    1f42 <__cpu_indicator_init+0xa82>
    1a5a:	83 ff 13             	cmp    $0x13,%edi
    1a5d:	76 67                	jbe    1ac6 <__cpu_indicator_init+0x606>
    1a5f:	b8 14 00 00 00       	mov    $0x14,%eax
    1a64:	31 c9                	xor    %ecx,%ecx
    1a66:	0f a2                	cpuid
    1a68:	80 e3 10             	and    $0x10,%bl
    1a6b:	0f 85 47 0b 00 00    	jne    25b8 <__cpu_indicator_init+0x10f8>
    1a71:	83 ff 18             	cmp    $0x18,%edi
    1a74:	76 50                	jbe    1ac6 <__cpu_indicator_init+0x606>
    1a76:	b8 19 00 00 00       	mov    $0x19,%eax
    1a7b:	0f a2                	cpuid
    1a7d:	f6 c3 01             	test   $0x1,%bl
    1a80:	0f 85 44 05 00 00    	jne    1fca <__cpu_indicator_init+0xb0a>
    1a86:	83 ff 23             	cmp    $0x23,%edi
    1a89:	76 3b                	jbe    1ac6 <__cpu_indicator_init+0x606>
    1a8b:	45 85 e4             	test   %r12d,%r12d
    1a8e:	74 36                	je     1ac6 <__cpu_indicator_init+0x606>
    1a90:	b8 24 00 00 00       	mov    $0x24,%eax
    1a95:	31 c9                	xor    %ecx,%ecx
    1a97:	0f a2                	cpuid
    1a99:	89 d8                	mov    %ebx,%eax
    1a9b:	25 00 00 04 00       	and    $0x40000,%eax
    1aa0:	81 e3 00 00 02 00    	and    $0x20000,%ebx
    1aa6:	0f 84 96 01 00 00    	je     1c42 <__cpu_indicator_init+0x782>
    1aac:	8b 15 06 46 00 00    	mov    0x4606(%rip),%edx        # 60b8 <__cpu_features2+0x8>
    1ab2:	81 ca 00 00 02 00    	or     $0x20000,%edx
    1ab8:	89 15 fa 45 00 00    	mov    %edx,0x45fa(%rip)        # 60b8 <__cpu_features2+0x8>
    1abe:	85 c0                	test   %eax,%eax
    1ac0:	0f 85 84 01 00 00    	jne    1c4a <__cpu_indicator_init+0x78a>
    1ac6:	b8 00 00 00 80       	mov    $0x80000000,%eax
    1acb:	0f a2                	cpuid
    1acd:	89 c7                	mov    %eax,%edi
    1acf:	3d 00 00 00 80       	cmp    $0x80000000,%eax
    1ad4:	0f 86 bc 00 00 00    	jbe    1b96 <__cpu_indicator_init+0x6d6>
    1ada:	b8 01 00 00 80       	mov    $0x80000001,%eax
    1adf:	0f a2                	cpuid
    1ae1:	f6 c1 40             	test   $0x40,%cl
    1ae4:	74 0a                	je     1af0 <__cpu_indicator_init+0x630>
    1ae6:	81 0d dc 45 00 00 00 	orl    $0x800,0x45dc(%rip)        # 60cc <__cpu_model+0xc>
    1aed:	08 00 00 
    1af0:	f6 c1 01             	test   $0x1,%cl
    1af3:	0f 85 8c 09 00 00    	jne    2485 <__cpu_indicator_init+0xfc5>
    1af9:	89 c8                	mov    %ecx,%eax
    1afb:	83 e0 20             	and    $0x20,%eax
    1afe:	0f 85 4e 09 00 00    	jne    2452 <__cpu_indicator_init+0xf92>
    1b04:	f6 c5 80             	test   $0x80,%ch
    1b07:	0f 85 34 09 00 00    	jne    2441 <__cpu_indicator_init+0xf81>
    1b0d:	f7 c1 00 00 20 00    	test   $0x200000,%ecx
    1b13:	0f 85 19 09 00 00    	jne    2432 <__cpu_indicator_init+0xf72>
    1b19:	85 c0                	test   %eax,%eax
    1b1b:	0f 85 00 09 00 00    	jne    2421 <__cpu_indicator_init+0xf61>
    1b21:	f6 c5 01             	test   $0x1,%ch
    1b24:	0f 85 eb 08 00 00    	jne    2415 <__cpu_indicator_init+0xf55>
    1b2a:	f7 c1 00 00 00 20    	test   $0x20000000,%ecx
    1b30:	0f 85 ce 08 00 00    	jne    2404 <__cpu_indicator_init+0xf44>
    1b36:	f7 c2 00 00 00 20    	test   $0x20000000,%edx
    1b3c:	0f 85 b1 08 00 00    	jne    23f3 <__cpu_indicator_init+0xf33>
    1b42:	f7 c2 00 00 00 40    	test   $0x40000000,%edx
    1b48:	0f 85 96 08 00 00    	jne    23e4 <__cpu_indicator_init+0xf24>
    1b4e:	85 d2                	test   %edx,%edx
    1b50:	0f 88 54 0a 00 00    	js     25aa <__cpu_indicator_init+0x10ea>
    1b56:	85 ed                	test   %ebp,%ebp
    1b58:	74 1b                	je     1b75 <__cpu_indicator_init+0x6b5>
    1b5a:	f7 c1 00 00 01 00    	test   $0x10000,%ecx
    1b60:	74 0a                	je     1b6c <__cpu_indicator_init+0x6ac>
    1b62:	81 0d 60 45 00 00 00 	orl    $0x1000,0x4560(%rip)        # 60cc <__cpu_model+0xc>
    1b69:	10 00 00 
    1b6c:	80 e5 08             	and    $0x8,%ch
    1b6f:	0f 85 f0 02 00 00    	jne    1e65 <__cpu_indicator_init+0x9a5>
    1b75:	81 ff 07 00 00 80    	cmp    $0x80000007,%edi
    1b7b:	76 19                	jbe    1b96 <__cpu_indicator_init+0x6d6>
    1b7d:	b8 08 00 00 80       	mov    $0x80000008,%eax
    1b82:	0f a2                	cpuid
    1b84:	f6 c3 01             	test   $0x1,%bl
    1b87:	0f 85 2f 03 00 00    	jne    1ebc <__cpu_indicator_init+0x9fc>
    1b8d:	80 e7 02             	and    $0x2,%bh
    1b90:	0f 85 d9 03 00 00    	jne    1f6f <__cpu_indicator_init+0xaaf>
    1b96:	41 81 fb 47 65 6e 75 	cmp    $0x756e6547,%r11d
    1b9d:	0f 84 b6 00 00 00    	je     1c59 <__cpu_indicator_init+0x799>
    1ba3:	41 81 fb 41 75 74 68 	cmp    $0x68747541,%r11d
    1baa:	0f 84 ae 01 00 00    	je     1d5e <__cpu_indicator_init+0x89e>
    1bb0:	41 81 fb 43 65 6e 74 	cmp    $0x746e6543,%r11d
    1bb7:	0f 94 c2             	sete   %dl
    1bba:	41 83 fa 06          	cmp    $0x6,%r10d
    1bbe:	0f 87 ae 01 00 00    	ja     1d72 <__cpu_indicator_init+0x8b2>
    1bc4:	b8 05 00 00 00       	mov    $0x5,%eax
    1bc9:	84 d2                	test   %dl,%dl
    1bcb:	0f 84 a1 01 00 00    	je     1d72 <__cpu_indicator_init+0x8b2>
    1bd1:	89 05 e9 44 00 00    	mov    %eax,0x44e9(%rip)        # 60c0 <__cpu_model>
    1bd7:	f7 c6 00 00 80 00    	test   $0x800000,%esi
    1bdd:	74 0e                	je     1bed <__cpu_indicator_init+0x72d>
    1bdf:	8b 05 e7 44 00 00    	mov    0x44e7(%rip),%eax        # 60cc <__cpu_model+0xc>
    1be5:	a8 10                	test   $0x10,%al
    1be7:	0f 85 be 01 00 00    	jne    1dab <__cpu_indicator_init+0x8eb>
    1bed:	31 c0                	xor    %eax,%eax
    1bef:	eb 0d                	jmp    1bfe <__cpu_indicator_init+0x73e>
    1bf1:	c7 05 c5 44 00 00 04 	movl   $0x4,0x44c5(%rip)        # 60c0 <__cpu_model>
    1bf8:	00 00 00 
    1bfb:	83 c8 ff             	or     $0xffffffff,%eax
    1bfe:	5b                   	pop    %rbx
    1bff:	5d                   	pop    %rbp
    1c00:	41 5c                	pop    %r12
    1c02:	41 5d                	pop    %r13
    1c04:	41 5e                	pop    %r14
    1c06:	41 5f                	pop    %r15
    1c08:	c3                   	ret
    1c09:	31 c0                	xor    %eax,%eax
    1c0b:	c3                   	ret
    1c0c:	31 c9                	xor    %ecx,%ecx
    1c0e:	0f 01 d0             	xgetbv
    1c11:	89 c2                	mov    %eax,%edx
    1c13:	f7 d2                	not    %edx
    1c15:	80 e2 06             	and    $0x6,%dl
    1c18:	0f 84 62 07 00 00    	je     2380 <__cpu_indicator_init+0xec0>
    1c1e:	45 31 e4             	xor    %r12d,%r12d
    1c21:	31 ed                	xor    %ebp,%ebp
    1c23:	89 c2                	mov    %eax,%edx
    1c25:	45 31 ed             	xor    %r13d,%r13d
    1c28:	f7 d2                	not    %edx
    1c2a:	81 e2 00 00 06 00    	and    $0x60000,%edx
    1c30:	41 0f 94 c5          	sete   %r13b
    1c34:	c1 e8 13             	shr    $0x13,%eax
    1c37:	83 e0 01             	and    $0x1,%eax
    1c3a:	41 89 c6             	mov    %eax,%r14d
    1c3d:	e9 10 f9 ff ff       	jmp    1552 <__cpu_indicator_init+0x92>
    1c42:	85 c0                	test   %eax,%eax
    1c44:	0f 84 7c fe ff ff    	je     1ac6 <__cpu_indicator_init+0x606>
    1c4a:	81 0d 64 44 00 00 00 	orl    $0x40000,0x4464(%rip)        # 60b8 <__cpu_features2+0x8>
    1c51:	00 04 00 
    1c54:	e9 6d fe ff ff       	jmp    1ac6 <__cpu_indicator_init+0x606>
    1c59:	41 83 fa 06          	cmp    $0x6,%r10d
    1c5d:	75 7d                	jne    1cdc <__cpu_indicator_init+0x81c>
    1c5f:	8b 4c 24 f8          	mov    -0x8(%rsp),%ecx
    1c63:	8b 44 24 fc          	mov    -0x4(%rsp),%eax
    1c67:	09 c1                	or     %eax,%ecx
    1c69:	81 f9 b6 00 00 00    	cmp    $0xb6,%ecx
    1c6f:	77 22                	ja     1c93 <__cpu_indicator_init+0x7d3>
    1c71:	83 f9 46             	cmp    $0x46,%ecx
    1c74:	0f 86 87 03 00 00    	jbe    2001 <__cpu_indicator_init+0xb41>
    1c7a:	83 e9 47             	sub    $0x47,%ecx
    1c7d:	83 f9 6f             	cmp    $0x6f,%ecx
    1c80:	77 5a                	ja     1cdc <__cpu_indicator_init+0x81c>
    1c82:	48 8d 15 77 29 00 00 	lea    0x2977(%rip),%rdx        # 4600 <permutations.1+0x480>
    1c89:	48 63 04 8a          	movslq (%rdx,%rcx,4),%rax
    1c8d:	48 01 d0             	add    %rdx,%rax
    1c90:	3e ff e0             	notrack jmp *%rax
    1c93:	81 f9 cc 00 00 00    	cmp    $0xcc,%ecx
    1c99:	0f 84 16 0b 00 00    	je     27b5 <__cpu_indicator_init+0x12f5>
    1c9f:	0f 87 38 0a 00 00    	ja     26dd <__cpu_indicator_init+0x121d>
    1ca5:	81 e9 b7 00 00 00    	sub    $0xb7,%ecx
    1cab:	83 f9 0f             	cmp    $0xf,%ecx
    1cae:	77 2c                	ja     1cdc <__cpu_indicator_init+0x81c>
    1cb0:	b8 01 00 00 00       	mov    $0x1,%eax
    1cb5:	48 d3 e0             	shl    %cl,%rax
    1cb8:	a9 89 01 00 00       	test   $0x189,%eax
    1cbd:	0f 85 d7 04 00 00    	jne    219a <__cpu_indicator_init+0xcda>
    1cc3:	a9 40 80 00 00       	test   $0x8040,%eax
    1cc8:	0f 84 10 06 00 00    	je     22de <__cpu_indicator_init+0xe1e>
    1cce:	48 8b 05 eb 2b 00 00 	mov    0x2beb(%rip),%rax        # 48c0 <permutations.1+0x740>
    1cd5:	48 89 05 e8 43 00 00 	mov    %rax,0x43e8(%rip)        # 60c4 <__cpu_model+0x4>
    1cdc:	b8 01 00 00 00       	mov    $0x1,%eax
    1ce1:	e9 eb fe ff ff       	jmp    1bd1 <__cpu_indicator_init+0x711>
    1ce6:	81 ce 00 80 00 00    	or     $0x8000,%esi
    1cec:	89 35 be 43 00 00    	mov    %esi,0x43be(%rip)        # 60b0 <__cpu_features2>
    1cf2:	e9 ae f8 ff ff       	jmp    15a5 <__cpu_indicator_init+0xe5>
    1cf7:	81 ce 00 00 00 40    	or     $0x40000000,%esi
    1cfd:	89 35 ad 43 00 00    	mov    %esi,0x43ad(%rip)        # 60b0 <__cpu_features2>
    1d03:	e9 29 f9 ff ff       	jmp    1631 <__cpu_indicator_init+0x171>
    1d08:	81 ce 00 00 08 00    	or     $0x80000,%esi
    1d0e:	89 35 9c 43 00 00    	mov    %esi,0x439c(%rip)        # 60b0 <__cpu_features2>
    1d14:	e9 99 f8 ff ff       	jmp    15b2 <__cpu_indicator_init+0xf2>
    1d19:	81 0d 91 43 00 00 00 	orl    $0x20000,0x4391(%rip)        # 60b4 <__cpu_features2+0x4>
    1d20:	00 02 00 
    1d23:	e9 4b f9 ff ff       	jmp    1673 <__cpu_indicator_init+0x1b3>
    1d28:	83 0d 85 43 00 00 20 	orl    $0x20,0x4385(%rip)        # 60b4 <__cpu_features2+0x4>
    1d2f:	e9 32 f9 ff ff       	jmp    1666 <__cpu_indicator_init+0x1a6>
    1d34:	81 ce 00 00 00 04    	or     $0x4000000,%esi
    1d3a:	89 35 70 43 00 00    	mov    %esi,0x4370(%rip)        # 60b0 <__cpu_features2>
    1d40:	e9 06 f9 ff ff       	jmp    164b <__cpu_indicator_init+0x18b>
    1d45:	81 ce 00 40 00 00    	or     $0x4000,%esi
    1d4b:	89 35 5f 43 00 00    	mov    %esi,0x435f(%rip)        # 60b0 <__cpu_features2>
    1d51:	e9 e8 f8 ff ff       	jmp    163e <__cpu_indicator_init+0x17e>
    1d56:	45 31 e4             	xor    %r12d,%r12d
    1d59:	e9 cf fc ff ff       	jmp    1a2d <__cpu_indicator_init+0x56d>
    1d5e:	41 83 fa 0f          	cmp    $0xf,%r10d
    1d62:	0f 84 33 02 00 00    	je     1f9b <__cpu_indicator_init+0xadb>
    1d68:	b8 02 00 00 00       	mov    $0x2,%eax
    1d6d:	e9 5f fe ff ff       	jmp    1bd1 <__cpu_indicator_init+0x711>
    1d72:	41 81 fb 20 20 53 68 	cmp    $0x68532020,%r11d
    1d79:	0f 84 b1 02 00 00    	je     2030 <__cpu_indicator_init+0xb70>
    1d7f:	84 d2                	test   %dl,%dl
    1d81:	0f 85 a9 02 00 00    	jne    2030 <__cpu_indicator_init+0xb70>
    1d87:	41 81 fb 43 79 72 69 	cmp    $0x69727943,%r11d
    1d8e:	0f 84 e2 08 00 00    	je     2676 <__cpu_indicator_init+0x11b6>
    1d94:	41 81 fb 47 65 6f 64 	cmp    $0x646f6547,%r11d
    1d9b:	0f 84 df 08 00 00    	je     2680 <__cpu_indicator_init+0x11c0>
    1da1:	b8 04 00 00 00       	mov    $0x4,%eax
    1da6:	e9 26 fe ff ff       	jmp    1bd1 <__cpu_indicator_init+0x711>
    1dab:	81 0d ff 42 00 00 00 	orl    $0x80000000,0x42ff(%rip)        # 60b4 <__cpu_features2+0x4>
    1db2:	00 00 80 
    1db5:	f7 c6 00 40 00 00    	test   $0x4000,%esi
    1dbb:	0f 84 2c fe ff ff    	je     1bed <__cpu_indicator_init+0x72d>
    1dc1:	a8 04                	test   $0x4,%al
    1dc3:	0f 84 24 fe ff ff    	je     1bed <__cpu_indicator_init+0x72d>
    1dc9:	f7 c6 00 00 40 00    	test   $0x400000,%esi
    1dcf:	0f 84 18 fe ff ff    	je     1bed <__cpu_indicator_init+0x72d>
    1dd5:	f6 c4 01             	test   $0x1,%ah
    1dd8:	0f 84 0f fe ff ff    	je     1bed <__cpu_indicator_init+0x72d>
    1dde:	8b 15 d4 42 00 00    	mov    0x42d4(%rip),%edx        # 60b8 <__cpu_features2+0x8>
    1de4:	89 d1                	mov    %edx,%ecx
    1de6:	83 c9 01             	or     $0x1,%ecx
    1de9:	89 0d c9 42 00 00    	mov    %ecx,0x42c9(%rip)        # 60b8 <__cpu_features2+0x8>
    1def:	89 c1                	mov    %eax,%ecx
    1df1:	f7 d1                	not    %ecx
    1df3:	81 e1 00 04 01 00    	and    $0x10400,%ecx
    1df9:	0f 85 ee fd ff ff    	jne    1bed <__cpu_indicator_init+0x72d>
    1dff:	a9 00 00 02 00       	test   $0x20000,%eax
    1e04:	0f 84 e3 fd ff ff    	je     1bed <__cpu_indicator_init+0x72d>
    1e0a:	f7 c6 00 00 02 00    	test   $0x20000,%esi
    1e10:	0f 84 d7 fd ff ff    	je     1bed <__cpu_indicator_init+0x72d>
    1e16:	f6 c4 40             	test   $0x40,%ah
    1e19:	0f 84 ce fd ff ff    	je     1bed <__cpu_indicator_init+0x72d>
    1e1f:	f7 d6                	not    %esi
    1e21:	81 e6 00 00 00 06    	and    $0x6000000,%esi
    1e27:	0f 85 c0 fd ff ff    	jne    1bed <__cpu_indicator_init+0x72d>
    1e2d:	89 d1                	mov    %edx,%ecx
    1e2f:	83 c9 03             	or     $0x3,%ecx
    1e32:	89 0d 80 42 00 00    	mov    %ecx,0x4280(%rip)        # 60b8 <__cpu_features2+0x8>
    1e38:	89 c1                	mov    %eax,%ecx
    1e3a:	f7 d1                	not    %ecx
    1e3c:	f7 c1 00 00 a0 00    	test   $0xa00000,%ecx
    1e42:	0f 85 a5 fd ff ff    	jne    1bed <__cpu_indicator_init+0x72d>
    1e48:	89 c8                	mov    %ecx,%eax
    1e4a:	a9 00 00 50 00       	test   $0x500000,%eax
    1e4f:	0f 85 98 fd ff ff    	jne    1bed <__cpu_indicator_init+0x72d>
    1e55:	83 ca 07             	or     $0x7,%edx
    1e58:	31 c0                	xor    %eax,%eax
    1e5a:	89 15 58 42 00 00    	mov    %edx,0x4258(%rip)        # 60b8 <__cpu_features2+0x8>
    1e60:	e9 99 fd ff ff       	jmp    1bfe <__cpu_indicator_init+0x73e>
    1e65:	81 0d 5d 42 00 00 00 	orl    $0x2000,0x425d(%rip)        # 60cc <__cpu_model+0xc>
    1e6c:	20 00 00 
    1e6f:	e9 01 fd ff ff       	jmp    1b75 <__cpu_indicator_init+0x6b5>
    1e74:	81 0d 4e 42 00 00 00 	orl    $0x100000,0x424e(%rip)        # 60cc <__cpu_model+0xc>
    1e7b:	00 10 00 
    1e7e:	e9 df f9 ff ff       	jmp    1862 <__cpu_indicator_init+0x3a2>
    1e83:	81 0d 2b 42 00 00 00 	orl    $0x10000,0x422b(%rip)        # 60b8 <__cpu_features2+0x8>
    1e8a:	00 01 00 
    1e8d:	e9 fd fa ff ff       	jmp    198f <__cpu_indicator_init+0x4cf>
    1e92:	81 0d 1c 42 00 00 00 	orl    $0x200,0x421c(%rip)        # 60b8 <__cpu_features2+0x8>
    1e99:	02 00 00 
    1e9c:	e9 e5 fa ff ff       	jmp    1986 <__cpu_indicator_init+0x4c6>
    1ea1:	81 0d 0d 42 00 00 00 	orl    $0x100,0x420d(%rip)        # 60b8 <__cpu_features2+0x8>
    1ea8:	01 00 00 
    1eab:	e9 ce fa ff ff       	jmp    197e <__cpu_indicator_init+0x4be>
    1eb0:	83 0d 01 42 00 00 40 	orl    $0x40,0x4201(%rip)        # 60b8 <__cpu_features2+0x8>
    1eb7:	e9 b9 fa ff ff       	jmp    1975 <__cpu_indicator_init+0x4b5>
    1ebc:	81 ce 00 20 00 00    	or     $0x2000,%esi
    1ec2:	89 35 e8 41 00 00    	mov    %esi,0x41e8(%rip)        # 60b0 <__cpu_features2>
    1ec8:	e9 c0 fc ff ff       	jmp    1b8d <__cpu_indicator_init+0x6cd>
    1ecd:	81 0d dd 41 00 00 00 	orl    $0x2000000,0x41dd(%rip)        # 60b4 <__cpu_features2+0x4>
    1ed4:	00 00 02 
    1ed7:	e9 91 fa ff ff       	jmp    196d <__cpu_indicator_init+0x4ad>
    1edc:	81 0d ce 41 00 00 00 	orl    $0x40000000,0x41ce(%rip)        # 60b4 <__cpu_features2+0x4>
    1ee3:	00 00 40 
    1ee6:	e9 63 fa ff ff       	jmp    194e <__cpu_indicator_init+0x48e>
    1eeb:	81 0d bf 41 00 00 00 	orl    $0x800000,0x41bf(%rip)        # 60b4 <__cpu_features2+0x4>
    1ef2:	00 80 00 
    1ef5:	e9 45 f9 ff ff       	jmp    183f <__cpu_indicator_init+0x37f>
    1efa:	81 0d b0 41 00 00 00 	orl    $0x400000,0x41b0(%rip)        # 60b4 <__cpu_features2+0x4>
    1f01:	00 40 00 
    1f04:	e9 2a f9 ff ff       	jmp    1833 <__cpu_indicator_init+0x373>
    1f09:	83 ce 08             	or     $0x8,%esi
    1f0c:	89 35 9e 41 00 00    	mov    %esi,0x419e(%rip)        # 60b0 <__cpu_features2>
    1f12:	e9 f1 f9 ff ff       	jmp    1908 <__cpu_indicator_init+0x448>
    1f17:	83 ce 04             	or     $0x4,%esi
    1f1a:	89 35 90 41 00 00    	mov    %esi,0x4190(%rip)        # 60b0 <__cpu_features2>
    1f20:	e9 d6 f9 ff ff       	jmp    18fb <__cpu_indicator_init+0x43b>
    1f25:	81 0d 85 41 00 00 00 	orl    $0x200000,0x4185(%rip)        # 60b4 <__cpu_features2+0x4>
    1f2c:	00 20 00 
    1f2f:	e9 f3 f8 ff ff       	jmp    1827 <__cpu_indicator_init+0x367>
    1f34:	83 ce 20             	or     $0x20,%esi
    1f37:	89 35 73 41 00 00    	mov    %esi,0x4173(%rip)        # 60b0 <__cpu_features2>
    1f3d:	e9 00 fa ff ff       	jmp    1942 <__cpu_indicator_init+0x482>
    1f42:	81 0d 68 41 00 00 00 	orl    $0x100000,0x4168(%rip)        # 60b4 <__cpu_features2+0x4>
    1f49:	00 10 00 
    1f4c:	e9 09 fb ff ff       	jmp    1a5a <__cpu_indicator_init+0x59a>
    1f51:	81 0d 59 41 00 00 00 	orl    $0x40000,0x4159(%rip)        # 60b4 <__cpu_features2+0x4>
    1f58:	00 04 00 
    1f5b:	e9 f2 fa ff ff       	jmp    1a52 <__cpu_indicator_init+0x592>
    1f60:	81 0d 4a 41 00 00 00 	orl    $0x80000,0x414a(%rip)        # 60b4 <__cpu_features2+0x4>
    1f67:	00 08 00 
    1f6a:	e9 db fa ff ff       	jmp    1a4a <__cpu_indicator_init+0x58a>
    1f6f:	81 0d 3b 41 00 00 00 	orl    $0x10000,0x413b(%rip)        # 60b4 <__cpu_features2+0x4>
    1f76:	00 01 00 
    1f79:	e9 18 fc ff ff       	jmp    1b96 <__cpu_indicator_init+0x6d6>
    1f7e:	81 0d 2c 41 00 00 00 	orl    $0x4000,0x412c(%rip)        # 60b4 <__cpu_features2+0x4>
    1f85:	40 00 00 
    1f88:	e9 89 f7 ff ff       	jmp    1716 <__cpu_indicator_init+0x256>
    1f8d:	83 ce 02             	or     $0x2,%esi
    1f90:	89 35 1a 41 00 00    	mov    %esi,0x411a(%rip)        # 60b0 <__cpu_features2>
    1f96:	e9 6e f7 ff ff       	jmp    1709 <__cpu_indicator_init+0x249>
    1f9b:	8b 44 24 fc          	mov    -0x4(%rsp),%eax
    1f9f:	8b 54 24 f8          	mov    -0x8(%rsp),%edx
    1fa3:	41 c1 e9 14          	shr    $0x14,%r9d
    1fa7:	09 c2                	or     %eax,%edx
    1fa9:	41 0f b6 c1          	movzbl %r9b,%eax
    1fad:	83 e8 01             	sub    $0x1,%eax
    1fb0:	83 f8 0a             	cmp    $0xa,%eax
    1fb3:	0f 87 af fd ff ff    	ja     1d68 <__cpu_indicator_init+0x8a8>
    1fb9:	48 8d 0d 00 28 00 00 	lea    0x2800(%rip),%rcx        # 47c0 <permutations.1+0x640>
    1fc0:	48 63 04 81          	movslq (%rcx,%rax,4),%rax
    1fc4:	48 01 c8             	add    %rcx,%rax
    1fc7:	3e ff e0             	notrack jmp *%rax
    1fca:	80 e3 04             	and    $0x4,%bl
    1fcd:	8b 05 e1 40 00 00    	mov    0x40e1(%rip),%eax        # 60b4 <__cpu_features2+0x4>
    1fd3:	0f 85 b1 06 00 00    	jne    268a <__cpu_indicator_init+0x11ca>
    1fd9:	0d 00 00 00 08       	or     $0x8000000,%eax
    1fde:	41 81 e0 00 00 80 00 	and    $0x800000,%r8d
    1fe5:	89 05 c9 40 00 00    	mov    %eax,0x40c9(%rip)        # 60b4 <__cpu_features2+0x4>
    1feb:	0f 84 95 fa ff ff    	je     1a86 <__cpu_indicator_init+0x5c6>
    1ff1:	0d 00 00 00 04       	or     $0x4000000,%eax
    1ff6:	89 05 b8 40 00 00    	mov    %eax,0x40b8(%rip)        # 60b4 <__cpu_features2+0x4>
    1ffc:	e9 85 fa ff ff       	jmp    1a86 <__cpu_indicator_init+0x5c6>
    2001:	83 f9 37             	cmp    $0x37,%ecx
    2004:	0f 87 8a 06 00 00    	ja     2694 <__cpu_indicator_init+0x11d4>
    200a:	83 f9 24             	cmp    $0x24,%ecx
    200d:	0f 86 2f 03 00 00    	jbe    2342 <__cpu_indicator_init+0xe82>
    2013:	83 e9 25             	sub    $0x25,%ecx
    2016:	83 f9 12             	cmp    $0x12,%ecx
    2019:	0f 87 bd fc ff ff    	ja     1cdc <__cpu_indicator_init+0x81c>
    201f:	48 8d 15 c6 27 00 00 	lea    0x27c6(%rip),%rdx        # 47ec <permutations.1+0x66c>
    2026:	48 63 04 8a          	movslq (%rdx,%rcx,4),%rax
    202a:	48 01 d0             	add    %rdx,%rax
    202d:	3e ff e0             	notrack jmp *%rax
    2030:	41 83 fa 07          	cmp    $0x7,%r10d
    2034:	0f 84 8a 05 00 00    	je     25c4 <__cpu_indicator_init+0x1104>
    203a:	b8 03 00 00 00       	mov    $0x3,%eax
    203f:	e9 8d fb ff ff       	jmp    1bd1 <__cpu_indicator_init+0x711>
    2044:	48 8b 05 1d 28 00 00 	mov    0x281d(%rip),%rax        # 4868 <permutations.1+0x6e8>
    204b:	48 89 05 72 40 00 00 	mov    %rax,0x4072(%rip)        # 60c4 <__cpu_model+0x4>
    2052:	e9 85 fc ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    2057:	c7 05 63 40 00 00 06 	movl   $0x6,0x4063(%rip)        # 60c4 <__cpu_model+0x4>
    205e:	00 00 00 
    2061:	e9 76 fc ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    2066:	c7 05 54 40 00 00 14 	movl   $0x14,0x4054(%rip)        # 60c4 <__cpu_model+0x4>
    206d:	00 00 00 
    2070:	83 fa 77             	cmp    $0x77,%edx
    2073:	76 0a                	jbe    207f <__cpu_indicator_init+0xbbf>
    2075:	40 f6 c6 20          	test   $0x20,%sil
    2079:	0f 84 e9 fc ff ff    	je     1d68 <__cpu_indicator_init+0x8a8>
    207f:	c7 05 3f 40 00 00 24 	movl   $0x24,0x403f(%rip)        # 60c8 <__cpu_model+0x8>
    2086:	00 00 00 
    2089:	e9 da fc ff ff       	jmp    1d68 <__cpu_indicator_init+0x8a8>
    208e:	c7 05 2c 40 00 00 0f 	movl   $0xf,0x402c(%rip)        # 60c4 <__cpu_model+0x4>
    2095:	00 00 00 
    2098:	83 fa 0f             	cmp    $0xf,%edx
    209b:	76 32                	jbe    20cf <__cpu_indicator_init+0xc0f>
    209d:	8d 42 f0             	lea    -0x10(%rdx),%eax
    20a0:	83 f8 0f             	cmp    $0xf,%eax
    20a3:	0f 86 80 06 00 00    	jbe    2729 <__cpu_indicator_init+0x1269>
    20a9:	83 ea 60             	sub    $0x60,%edx
    20ac:	83 fa 4f             	cmp    $0x4f,%edx
    20af:	0f 86 74 06 00 00    	jbe    2729 <__cpu_indicator_init+0x1269>
    20b5:	f6 05 11 40 00 00 80 	testb  $0x80,0x4011(%rip)        # 60cd <__cpu_model+0xd>
    20bc:	0f 85 67 06 00 00    	jne    2729 <__cpu_indicator_init+0x1269>
    20c2:	f6 05 ec 3f 00 00 40 	testb  $0x40,0x3fec(%rip)        # 60b5 <__cpu_features2+0x5>
    20c9:	0f 84 99 fc ff ff    	je     1d68 <__cpu_indicator_init+0x8a8>
    20cf:	c7 05 ef 3f 00 00 1a 	movl   $0x1a,0x3fef(%rip)        # 60c8 <__cpu_model+0x8>
    20d6:	00 00 00 
    20d9:	e9 8a fc ff ff       	jmp    1d68 <__cpu_indicator_init+0x8a8>
    20de:	c7 05 dc 3f 00 00 0a 	movl   $0xa,0x3fdc(%rip)        # 60c4 <__cpu_model+0x4>
    20e5:	00 00 00 
    20e8:	83 fa 1f             	cmp    $0x1f,%edx
    20eb:	76 21                	jbe    210e <__cpu_indicator_init+0xc4e>
    20ed:	83 fa 2f             	cmp    $0x2f,%edx
    20f0:	0f 87 42 06 00 00    	ja     2738 <__cpu_indicator_init+0x1278>
    20f6:	f7 c6 00 10 00 00    	test   $0x1000,%esi
    20fc:	0f 85 36 06 00 00    	jne    2738 <__cpu_indicator_init+0x1278>
    2102:	f7 c6 00 20 00 00    	test   $0x2000,%esi
    2108:	0f 84 5a fc ff ff    	je     1d68 <__cpu_indicator_init+0x8a8>
    210e:	c7 05 b0 3f 00 00 0b 	movl   $0xb,0x3fb0(%rip)        # 60c8 <__cpu_model+0x8>
    2115:	00 00 00 
    2118:	e9 4b fc ff ff       	jmp    1d68 <__cpu_indicator_init+0x8a8>
    211d:	c7 05 9d 3f 00 00 09 	movl   $0x9,0x3f9d(%rip)        # 60c4 <__cpu_model+0x4>
    2124:	00 00 00 
    2127:	e9 3c fc ff ff       	jmp    1d68 <__cpu_indicator_init+0x8a8>
    212c:	c7 05 8e 3f 00 00 05 	movl   $0x5,0x3f8e(%rip)        # 60c4 <__cpu_model+0x4>
    2133:	00 00 00 
    2136:	83 fa 02             	cmp    $0x2,%edx
    2139:	0f 84 8f 05 00 00    	je     26ce <__cpu_indicator_init+0x120e>
    213f:	83 fa 0f             	cmp    $0xf,%edx
    2142:	0f 87 ff 05 00 00    	ja     2747 <__cpu_indicator_init+0x1287>
    2148:	c7 05 76 3f 00 00 07 	movl   $0x7,0x3f76(%rip)        # 60c8 <__cpu_model+0x8>
    214f:	00 00 00 
    2152:	e9 11 fc ff ff       	jmp    1d68 <__cpu_indicator_init+0x8a8>
    2157:	c7 05 63 3f 00 00 08 	movl   $0x8,0x3f63(%rip)        # 60c4 <__cpu_model+0x4>
    215e:	00 00 00 
    2161:	e9 02 fc ff ff       	jmp    1d68 <__cpu_indicator_init+0x8a8>
    2166:	c7 05 54 3f 00 00 04 	movl   $0x4,0x3f54(%rip)        # 60c4 <__cpu_model+0x4>
    216d:	00 00 00 
    2170:	83 fa 04             	cmp    $0x4,%edx
    2173:	0f 84 5e 06 00 00    	je     27d7 <__cpu_indicator_init+0x1317>
    2179:	83 fa 08             	cmp    $0x8,%edx
    217c:	0f 84 46 06 00 00    	je     27c8 <__cpu_indicator_init+0x1308>
    2182:	83 fa 02             	cmp    $0x2,%edx
    2185:	0f 85 dd fb ff ff    	jne    1d68 <__cpu_indicator_init+0x8a8>
    218b:	c7 05 33 3f 00 00 04 	movl   $0x4,0x3f33(%rip)        # 60c8 <__cpu_model+0x8>
    2192:	00 00 00 
    2195:	e9 ce fb ff ff       	jmp    1d68 <__cpu_indicator_init+0x8a8>
    219a:	48 8b 05 f7 26 00 00 	mov    0x26f7(%rip),%rax        # 4898 <permutations.1+0x718>
    21a1:	48 89 05 1c 3f 00 00 	mov    %rax,0x3f1c(%rip)        # 60c4 <__cpu_model+0x4>
    21a8:	e9 2f fb ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    21ad:	83 f9 03             	cmp    $0x3,%ecx
    21b0:	0f 85 26 fb ff ff    	jne    1cdc <__cpu_indicator_init+0x81c>
    21b6:	48 8b 05 a3 26 00 00 	mov    0x26a3(%rip),%rax        # 4860 <permutations.1+0x6e0>
    21bd:	48 89 05 00 3f 00 00 	mov    %rax,0x3f00(%rip)        # 60c4 <__cpu_model+0x4>
    21c4:	e9 13 fb ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    21c9:	c7 05 f1 3e 00 00 0e 	movl   $0xe,0x3ef1(%rip)        # 60c4 <__cpu_model+0x4>
    21d0:	00 00 00 
    21d3:	e9 04 fb ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    21d8:	48 8b 05 a9 26 00 00 	mov    0x26a9(%rip),%rax        # 4888 <permutations.1+0x708>
    21df:	48 89 05 de 3e 00 00 	mov    %rax,0x3ede(%rip)        # 60c4 <__cpu_model+0x4>
    21e6:	e9 f1 fa ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    21eb:	48 8b 05 4e 26 00 00 	mov    0x264e(%rip),%rax        # 4840 <permutations.1+0x6c0>
    21f2:	48 89 05 cb 3e 00 00 	mov    %rax,0x3ecb(%rip)        # 60c4 <__cpu_model+0x4>
    21f9:	e9 de fa ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    21fe:	48 8b 05 8b 26 00 00 	mov    0x268b(%rip),%rax        # 4890 <permutations.1+0x710>
    2205:	48 89 05 b8 3e 00 00 	mov    %rax,0x3eb8(%rip)        # 60c4 <__cpu_model+0x4>
    220c:	e9 cb fa ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    2211:	48 8b 05 68 26 00 00 	mov    0x2668(%rip),%rax        # 4880 <permutations.1+0x700>
    2218:	48 89 05 a5 3e 00 00 	mov    %rax,0x3ea5(%rip)        # 60c4 <__cpu_model+0x4>
    221f:	e9 b8 fa ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    2224:	c7 05 96 3e 00 00 0c 	movl   $0xc,0x3e96(%rip)        # 60c4 <__cpu_model+0x4>
    222b:	00 00 00 
    222e:	e9 a9 fa ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    2233:	48 8b 05 0e 26 00 00 	mov    0x260e(%rip),%rax        # 4848 <permutations.1+0x6c8>
    223a:	48 89 05 83 3e 00 00 	mov    %rax,0x3e83(%rip)        # 60c4 <__cpu_model+0x4>
    2241:	e9 96 fa ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    2246:	48 8b 05 53 26 00 00 	mov    0x2653(%rip),%rax        # 48a0 <permutations.1+0x720>
    224d:	48 89 05 70 3e 00 00 	mov    %rax,0x3e70(%rip)        # 60c4 <__cpu_model+0x4>
    2254:	e9 83 fa ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    2259:	48 8b 05 18 26 00 00 	mov    0x2618(%rip),%rax        # 4878 <permutations.1+0x6f8>
    2260:	48 89 05 5d 3e 00 00 	mov    %rax,0x3e5d(%rip)        # 60c4 <__cpu_model+0x4>
    2267:	e9 70 fa ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    226c:	c7 05 4e 3e 00 00 07 	movl   $0x7,0x3e4e(%rip)        # 60c4 <__cpu_model+0x4>
    2273:	00 00 00 
    2276:	e9 61 fa ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    227b:	c7 05 3f 3e 00 00 0b 	movl   $0xb,0x3e3f(%rip)        # 60c4 <__cpu_model+0x4>
    2282:	00 00 00 
    2285:	e9 52 fa ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    228a:	c7 05 30 3e 00 00 0d 	movl   $0xd,0x3e30(%rip)        # 60c4 <__cpu_model+0x4>
    2291:	00 00 00 
    2294:	e9 43 fa ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    2299:	48 8b 05 d0 25 00 00 	mov    0x25d0(%rip),%rax        # 4870 <permutations.1+0x6f0>
    22a0:	48 89 05 1d 3e 00 00 	mov    %rax,0x3e1d(%rip)        # 60c4 <__cpu_model+0x4>
    22a7:	e9 30 fa ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    22ac:	c7 05 0e 3e 00 00 03 	movl   $0x3,0x3e0e(%rip)        # 60c4 <__cpu_model+0x4>
    22b3:	00 00 00 
    22b6:	40 f6 c6 10          	test   $0x10,%sil
    22ba:	0f 84 26 05 00 00    	je     27e6 <__cpu_indicator_init+0x1326>
    22c0:	c7 05 fe 3d 00 00 17 	movl   $0x17,0x3dfe(%rip)        # 60c8 <__cpu_model+0x8>
    22c7:	00 00 00 
    22ca:	e9 0d fa ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    22cf:	c7 05 eb 3d 00 00 12 	movl   $0x12,0x3deb(%rip)        # 60c4 <__cpu_model+0x4>
    22d6:	00 00 00 
    22d9:	e9 fe f9 ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    22de:	83 f9 0e             	cmp    $0xe,%ecx
    22e1:	0f 85 f5 f9 ff ff    	jne    1cdc <__cpu_indicator_init+0x81c>
    22e7:	48 8b 05 ca 25 00 00 	mov    0x25ca(%rip),%rax        # 48b8 <permutations.1+0x738>
    22ee:	48 89 05 cf 3d 00 00 	mov    %rax,0x3dcf(%rip)        # 60c4 <__cpu_model+0x4>
    22f5:	e9 e2 f9 ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    22fa:	c7 05 c0 3d 00 00 11 	movl   $0x11,0x3dc0(%rip)        # 60c4 <__cpu_model+0x4>
    2301:	00 00 00 
    2304:	e9 d3 f9 ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    2309:	48 8b 05 a0 25 00 00 	mov    0x25a0(%rip),%rax        # 48b0 <permutations.1+0x730>
    2310:	48 89 05 ad 3d 00 00 	mov    %rax,0x3dad(%rip)        # 60c4 <__cpu_model+0x4>
    2317:	e9 c0 f9 ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    231c:	48 8b 05 85 25 00 00 	mov    0x2585(%rip),%rax        # 48a8 <permutations.1+0x728>
    2323:	48 89 05 9a 3d 00 00 	mov    %rax,0x3d9a(%rip)        # 60c4 <__cpu_model+0x4>
    232a:	e9 ad f9 ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    232f:	48 8b 05 02 25 00 00 	mov    0x2502(%rip),%rax        # 4838 <permutations.1+0x6b8>
    2336:	48 89 05 87 3d 00 00 	mov    %rax,0x3d87(%rip)        # 60c4 <__cpu_model+0x4>
    233d:	e9 9a f9 ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    2342:	8d 41 f1             	lea    -0xf(%rcx),%eax
    2345:	83 f8 10             	cmp    $0x10,%eax
    2348:	0f 87 8e f9 ff ff    	ja     1cdc <__cpu_indicator_init+0x81c>
    234e:	b8 01 00 00 00       	mov    $0x1,%eax
    2353:	48 d3 e0             	shl    %cl,%rax
    2356:	a9 00 80 80 20       	test   $0x20808000,%eax
    235b:	0f 85 32 04 00 00    	jne    2793 <__cpu_indicator_init+0x12d3>
    2361:	a9 00 00 00 c4       	test   $0xc4000000,%eax
    2366:	75 c7                	jne    232f <__cpu_indicator_init+0xe6f>
    2368:	83 f9 1c             	cmp    $0x1c,%ecx
    236b:	0f 85 6b f9 ff ff    	jne    1cdc <__cpu_indicator_init+0x81c>
    2371:	c7 05 49 3d 00 00 01 	movl   $0x1,0x3d49(%rip)        # 60c4 <__cpu_model+0x4>
    2378:	00 00 00 
    237b:	e9 5c f9 ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    2380:	89 c2                	mov    %eax,%edx
    2382:	45 31 e4             	xor    %r12d,%r12d
    2385:	bd 01 00 00 00       	mov    $0x1,%ebp
    238a:	f7 d2                	not    %edx
    238c:	80 e2 e6             	and    $0xe6,%dl
    238f:	41 0f 94 c4          	sete   %r12b
    2393:	e9 8b f8 ff ff       	jmp    1c23 <__cpu_indicator_init+0x763>
    2398:	81 0d 12 3d 00 00 80 	orl    $0x80,0x3d12(%rip)        # 60b4 <__cpu_features2+0x4>
    239f:	00 00 00 
    23a2:	e9 42 f3 ff ff       	jmp    16e9 <__cpu_indicator_init+0x229>
    23a7:	81 ce 00 00 10 00    	or     $0x100000,%esi
    23ad:	89 35 fd 3c 00 00    	mov    %esi,0x3cfd(%rip)        # 60b0 <__cpu_features2>
    23b3:	e9 28 f3 ff ff       	jmp    16e0 <__cpu_indicator_init+0x220>
    23b8:	81 0d f2 3c 00 00 00 	orl    $0x1000000,0x3cf2(%rip)        # 60b4 <__cpu_features2+0x4>
    23bf:	00 00 01 
    23c2:	e9 4f f4 ff ff       	jmp    1816 <__cpu_indicator_init+0x356>
    23c7:	83 0d e6 3c 00 00 40 	orl    $0x40,0x3ce6(%rip)        # 60b4 <__cpu_features2+0x4>
    23ce:	e9 67 f3 ff ff       	jmp    173a <__cpu_indicator_init+0x27a>
    23d3:	81 ce 00 00 04 00    	or     $0x40000,%esi
    23d9:	89 35 d1 3c 00 00    	mov    %esi,0x3cd1(%rip)        # 60b0 <__cpu_features2>
    23df:	e9 4a f3 ff ff       	jmp    172e <__cpu_indicator_init+0x26e>
    23e4:	40 80 ce 80          	or     $0x80,%sil
    23e8:	89 35 c2 3c 00 00    	mov    %esi,0x3cc2(%rip)        # 60b0 <__cpu_features2>
    23ee:	e9 5b f7 ff ff       	jmp    1b4e <__cpu_indicator_init+0x68e>
    23f3:	81 ce 00 00 80 00    	or     $0x800000,%esi
    23f9:	89 35 b1 3c 00 00    	mov    %esi,0x3cb1(%rip)        # 60b0 <__cpu_features2>
    23ff:	e9 3e f7 ff ff       	jmp    1b42 <__cpu_indicator_init+0x682>
    2404:	81 ce 00 00 00 20    	or     $0x20000000,%esi
    240a:	89 35 a0 3c 00 00    	mov    %esi,0x3ca0(%rip)        # 60b0 <__cpu_features2>
    2410:	e9 21 f7 ff ff       	jmp    1b36 <__cpu_indicator_init+0x676>
    2415:	83 0d 98 3c 00 00 04 	orl    $0x4,0x3c98(%rip)        # 60b4 <__cpu_features2+0x4>
    241c:	e9 09 f7 ff ff       	jmp    1b2a <__cpu_indicator_init+0x66a>
    2421:	81 ce 00 00 00 02    	or     $0x2000000,%esi
    2427:	89 35 83 3c 00 00    	mov    %esi,0x3c83(%rip)        # 60b0 <__cpu_features2>
    242d:	e9 ef f6 ff ff       	jmp    1b21 <__cpu_indicator_init+0x661>
    2432:	81 0d 78 3c 00 00 00 	orl    $0x1000,0x3c78(%rip)        # 60b4 <__cpu_features2+0x4>
    2439:	10 00 00 
    243c:	e9 d8 f6 ff ff       	jmp    1b19 <__cpu_indicator_init+0x659>
    2441:	81 ce 00 00 00 01    	or     $0x1000000,%esi
    2447:	89 35 63 3c 00 00    	mov    %esi,0x3c63(%rip)        # 60b0 <__cpu_features2>
    244d:	e9 bb f6 ff ff       	jmp    1b0d <__cpu_indicator_init+0x64d>
    2452:	81 ce 00 02 00 00    	or     $0x200,%esi
    2458:	89 35 52 3c 00 00    	mov    %esi,0x3c52(%rip)        # 60b0 <__cpu_features2>
    245e:	e9 a1 f6 ff ff       	jmp    1b04 <__cpu_indicator_init+0x644>
    2463:	81 ce 00 00 20 00    	or     $0x200000,%esi
    2469:	89 35 41 3c 00 00    	mov    %esi,0x3c41(%rip)        # 60b0 <__cpu_features2>
    246f:	e9 99 f3 ff ff       	jmp    180d <__cpu_indicator_init+0x34d>
    2474:	81 ce 00 00 00 80    	or     $0x80000000,%esi
    247a:	89 35 30 3c 00 00    	mov    %esi,0x3c30(%rip)        # 60b0 <__cpu_features2>
    2480:	e9 7c f3 ff ff       	jmp    1801 <__cpu_indicator_init+0x341>
    2485:	81 ce 00 00 40 00    	or     $0x400000,%esi
    248b:	89 35 1f 3c 00 00    	mov    %esi,0x3c1f(%rip)        # 60b0 <__cpu_features2>
    2491:	e9 63 f6 ff ff       	jmp    1af9 <__cpu_indicator_init+0x639>
    2496:	81 0d 14 3c 00 00 00 	orl    $0x200,0x3c14(%rip)        # 60b4 <__cpu_features2+0x4>
    249d:	02 00 00 
    24a0:	e9 32 f2 ff ff       	jmp    16d7 <__cpu_indicator_init+0x217>
    24a5:	81 ce 00 00 02 00    	or     $0x20000,%esi
    24ab:	89 35 ff 3b 00 00    	mov    %esi,0x3bff(%rip)        # 60b0 <__cpu_features2>
    24b1:	e9 f4 f1 ff ff       	jmp    16aa <__cpu_indicator_init+0x1ea>
    24b6:	81 0d f4 3b 00 00 00 	orl    $0x2000,0x3bf4(%rip)        # 60b4 <__cpu_features2+0x4>
    24bd:	20 00 00 
    24c0:	e9 30 f3 ff ff       	jmp    17f5 <__cpu_indicator_init+0x335>
    24c5:	81 0d e5 3b 00 00 00 	orl    $0x100,0x3be5(%rip)        # 60b4 <__cpu_features2+0x4>
    24cc:	01 00 00 
    24cf:	e9 15 f3 ff ff       	jmp    17e9 <__cpu_indicator_init+0x329>
    24d4:	81 0d d6 3b 00 00 00 	orl    $0x800,0x3bd6(%rip)        # 60b4 <__cpu_features2+0x4>
    24db:	08 00 00 
    24de:	e9 fd f2 ff ff       	jmp    17e0 <__cpu_indicator_init+0x320>
    24e3:	81 0d c7 3b 00 00 00 	orl    $0x8000,0x3bc7(%rip)        # 60b4 <__cpu_features2+0x4>
    24ea:	80 00 00 
    24ed:	e9 e4 f2 ff ff       	jmp    17d6 <__cpu_indicator_init+0x316>
    24f2:	81 ce 00 04 00 00    	or     $0x400,%esi
    24f8:	89 35 b2 3b 00 00    	mov    %esi,0x3bb2(%rip)        # 60b0 <__cpu_features2>
    24fe:	e9 c9 f2 ff ff       	jmp    17cc <__cpu_indicator_init+0x30c>
    2503:	81 ce 00 00 01 00    	or     $0x10000,%esi
    2509:	89 35 a1 3b 00 00    	mov    %esi,0x3ba1(%rip)        # 60b0 <__cpu_features2>
    250f:	e9 ab f2 ff ff       	jmp    17bf <__cpu_indicator_init+0x2ff>
    2514:	81 ce 00 00 00 08    	or     $0x8000000,%esi
    251a:	89 35 90 3b 00 00    	mov    %esi,0x3b90(%rip)        # 60b0 <__cpu_features2>
    2520:	e9 8d f2 ff ff       	jmp    17b2 <__cpu_indicator_init+0x2f2>
    2525:	81 ce 00 00 00 10    	or     $0x10000000,%esi
    252b:	89 35 7f 3b 00 00    	mov    %esi,0x3b7f(%rip)        # 60b0 <__cpu_features2>
    2531:	e9 6f f2 ff ff       	jmp    17a5 <__cpu_indicator_init+0x2e5>
    2536:	83 ce 01             	or     $0x1,%esi
    2539:	89 35 71 3b 00 00    	mov    %esi,0x3b71(%rip)        # 60b0 <__cpu_features2>
    253f:	e9 54 f2 ff ff       	jmp    1798 <__cpu_indicator_init+0x2d8>
    2544:	83 0d 69 3b 00 00 10 	orl    $0x10,0x3b69(%rip)        # 60b4 <__cpu_features2+0x4>
    254b:	e9 3b f2 ff ff       	jmp    178b <__cpu_indicator_init+0x2cb>
    2550:	83 0d 5d 3b 00 00 01 	orl    $0x1,0x3b5d(%rip)        # 60b4 <__cpu_features2+0x4>
    2557:	e9 22 f2 ff ff       	jmp    177e <__cpu_indicator_init+0x2be>
    255c:	83 0d 51 3b 00 00 02 	orl    $0x2,0x3b51(%rip)        # 60b4 <__cpu_features2+0x4>
    2563:	e9 0c f2 ff ff       	jmp    1774 <__cpu_indicator_init+0x2b4>
    2568:	81 ce 00 10 00 00    	or     $0x1000,%esi
    256e:	89 35 3c 3b 00 00    	mov    %esi,0x3b3c(%rip)        # 60b0 <__cpu_features2>
    2574:	e9 f1 f1 ff ff       	jmp    176a <__cpu_indicator_init+0x2aa>
    2579:	81 ce 00 08 00 00    	or     $0x800,%esi
    257f:	89 35 2b 3b 00 00    	mov    %esi,0x3b2b(%rip)        # 60b0 <__cpu_features2>
    2585:	e9 d4 f1 ff ff       	jmp    175e <__cpu_indicator_init+0x29e>
    258a:	81 0d 20 3b 00 00 00 	orl    $0x400,0x3b20(%rip)        # 60b4 <__cpu_features2+0x4>
    2591:	04 00 00 
    2594:	e9 b9 f1 ff ff       	jmp    1752 <__cpu_indicator_init+0x292>
    2599:	81 ce 00 01 00 00    	or     $0x100,%esi
    259f:	89 35 0b 3b 00 00    	mov    %esi,0x3b0b(%rip)        # 60b0 <__cpu_features2>
    25a5:	e9 9c f1 ff ff       	jmp    1746 <__cpu_indicator_init+0x286>
    25aa:	83 ce 40             	or     $0x40,%esi
    25ad:	89 35 fd 3a 00 00    	mov    %esi,0x3afd(%rip)        # 60b0 <__cpu_features2>
    25b3:	e9 9e f5 ff ff       	jmp    1b56 <__cpu_indicator_init+0x696>
    25b8:	83 0d f5 3a 00 00 08 	orl    $0x8,0x3af5(%rip)        # 60b4 <__cpu_features2+0x4>
    25bf:	e9 ad f4 ff ff       	jmp    1a71 <__cpu_indicator_init+0x5b1>
    25c4:	8b 44 24 f8          	mov    -0x8(%rsp),%eax
    25c8:	8b 7c 24 fc          	mov    -0x4(%rsp),%edi
    25cc:	c7 05 ee 3a 00 00 10 	movl   $0x10,0x3aee(%rip)        # 60c4 <__cpu_model+0x4>
    25d3:	00 00 00 
    25d6:	09 f8                	or     %edi,%eax
    25d8:	83 f8 3b             	cmp    $0x3b,%eax
    25db:	0f 84 23 01 00 00    	je     2704 <__cpu_indicator_init+0x1244>
    25e1:	83 f8 5a             	cmp    $0x5a,%eax
    25e4:	0f 86 50 fa ff ff    	jbe    203a <__cpu_indicator_init+0xb7a>
    25ea:	c7 05 d4 3a 00 00 23 	movl   $0x23,0x3ad4(%rip)        # 60c8 <__cpu_model+0x8>
    25f1:	00 00 00 
    25f4:	e9 41 fa ff ff       	jmp    203a <__cpu_indicator_init+0xb7a>
    25f9:	81 0d b5 3a 00 00 80 	orl    $0x80,0x3ab5(%rip)        # 60b8 <__cpu_features2+0x8>
    2600:	00 00 00 
    2603:	e9 ff f3 ff ff       	jmp    1a07 <__cpu_indicator_init+0x547>
    2608:	83 ce 10             	or     $0x10,%esi
    260b:	89 35 9f 3a 00 00    	mov    %esi,0x3a9f(%rip)        # 60b0 <__cpu_features2>
    2611:	e9 d6 f3 ff ff       	jmp    19ec <__cpu_indicator_init+0x52c>
    2616:	81 0d 98 3a 00 00 00 	orl    $0x2000,0x3a98(%rip)        # 60b8 <__cpu_features2+0x8>
    261d:	20 00 00 
    2620:	e9 ac f3 ff ff       	jmp    19d1 <__cpu_indicator_init+0x511>
    2625:	81 0d 89 3a 00 00 00 	orl    $0x1000,0x3a89(%rip)        # 60b8 <__cpu_features2+0x8>
    262c:	10 00 00 
    262f:	e9 95 f3 ff ff       	jmp    19c9 <__cpu_indicator_init+0x509>
    2634:	81 0d 7a 3a 00 00 00 	orl    $0x800,0x3a7a(%rip)        # 60b8 <__cpu_features2+0x8>
    263b:	08 00 00 
    263e:	e9 7e f3 ff ff       	jmp    19c1 <__cpu_indicator_init+0x501>
    2643:	83 0d 6e 3a 00 00 20 	orl    $0x20,0x3a6e(%rip)        # 60b8 <__cpu_features2+0x8>
    264a:	e9 69 f3 ff ff       	jmp    19b8 <__cpu_indicator_init+0x4f8>
    264f:	83 0d 62 3a 00 00 10 	orl    $0x10,0x3a62(%rip)        # 60b8 <__cpu_features2+0x8>
    2656:	e9 54 f3 ff ff       	jmp    19af <__cpu_indicator_init+0x4ef>
    265b:	83 0d 56 3a 00 00 08 	orl    $0x8,0x3a56(%rip)        # 60b8 <__cpu_features2+0x8>
    2662:	e9 3f f3 ff ff       	jmp    19a6 <__cpu_indicator_init+0x4e6>
    2667:	81 0d 43 3a 00 00 00 	orl    $0x20000000,0x3a43(%rip)        # 60b4 <__cpu_features2+0x4>
    266e:	00 00 20 
    2671:	e9 25 f3 ff ff       	jmp    199b <__cpu_indicator_init+0x4db>
    2676:	b8 06 00 00 00       	mov    $0x6,%eax
    267b:	e9 51 f5 ff ff       	jmp    1bd1 <__cpu_indicator_init+0x711>
    2680:	b8 07 00 00 00       	mov    $0x7,%eax
    2685:	e9 47 f5 ff ff       	jmp    1bd1 <__cpu_indicator_init+0x711>
    268a:	0d 00 00 00 18       	or     $0x18000000,%eax
    268f:	e9 4a f9 ff ff       	jmp    1fde <__cpu_indicator_init+0xb1e>
    2694:	83 e9 3a             	sub    $0x3a,%ecx
    2697:	83 f9 0c             	cmp    $0xc,%ecx
    269a:	0f 87 3c f6 ff ff    	ja     1cdc <__cpu_indicator_init+0x81c>
    26a0:	b8 01 00 00 00       	mov    $0x1,%eax
    26a5:	48 d3 e0             	shl    %cl,%rax
    26a8:	a9 24 18 00 00       	test   $0x1824,%eax
    26ad:	0f 85 ef 00 00 00    	jne    27a2 <__cpu_indicator_init+0x12e2>
    26b3:	a8 11                	test   $0x11,%al
    26b5:	0f 84 f2 fa ff ff    	je     21ad <__cpu_indicator_init+0xced>
    26bb:	48 8b 05 8e 21 00 00 	mov    0x218e(%rip),%rax        # 4850 <permutations.1+0x6d0>
    26c2:	48 89 05 fb 39 00 00 	mov    %rax,0x39fb(%rip)        # 60c4 <__cpu_model+0x4>
    26c9:	e9 0e f6 ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    26ce:	c7 05 f0 39 00 00 08 	movl   $0x8,0x39f0(%rip)        # 60c8 <__cpu_model+0x8>
    26d5:	00 00 00 
    26d8:	e9 8b f6 ff ff       	jmp    1d68 <__cpu_indicator_init+0x8a8>
    26dd:	81 f9 cf 00 00 00    	cmp    $0xcf,%ecx
    26e3:	0f 84 5d fb ff ff    	je     2246 <__cpu_indicator_init+0xd86>
    26e9:	81 f9 dd 00 00 00    	cmp    $0xdd,%ecx
    26ef:	0f 85 e7 f5 ff ff    	jne    1cdc <__cpu_indicator_init+0x81c>
    26f5:	c7 05 c5 39 00 00 13 	movl   $0x13,0x39c5(%rip)        # 60c4 <__cpu_model+0x4>
    26fc:	00 00 00 
    26ff:	e9 d8 f5 ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    2704:	81 25 be 39 00 00 ff 	andl   $0xfffffdff,0x39be(%rip)        # 60cc <__cpu_model+0xc>
    270b:	fd ff ff 
    270e:	81 e6 ff ff fd ff    	and    $0xfffdffff,%esi
    2714:	89 35 96 39 00 00    	mov    %esi,0x3996(%rip)        # 60b0 <__cpu_features2>
    271a:	c7 05 a4 39 00 00 1c 	movl   $0x1c,0x39a4(%rip)        # 60c8 <__cpu_model+0x8>
    2721:	00 00 00 
    2724:	e9 11 f9 ff ff       	jmp    203a <__cpu_indicator_init+0xb7a>
    2729:	c7 05 95 39 00 00 1d 	movl   $0x1d,0x3995(%rip)        # 60c8 <__cpu_model+0x8>
    2730:	00 00 00 
    2733:	e9 30 f6 ff ff       	jmp    1d68 <__cpu_indicator_init+0x8a8>
    2738:	c7 05 86 39 00 00 14 	movl   $0x14,0x3986(%rip)        # 60c8 <__cpu_model+0x8>
    273f:	00 00 00 
    2742:	e9 21 f6 ff ff       	jmp    1d68 <__cpu_indicator_init+0x8a8>
    2747:	83 fa 2f             	cmp    $0x2f,%edx
    274a:	76 82                	jbe    26ce <__cpu_indicator_init+0x120e>
    274c:	83 fa 4f             	cmp    $0x4f,%edx
    274f:	0f 86 a6 00 00 00    	jbe    27fb <__cpu_indicator_init+0x133b>
    2755:	83 fa 7f             	cmp    $0x7f,%edx
    2758:	0f 86 bb 00 00 00    	jbe    2819 <__cpu_indicator_init+0x1359>
    275e:	8b 05 68 39 00 00    	mov    0x3968(%rip),%eax        # 60cc <__cpu_model+0xc>
    2764:	f6 c4 04             	test   $0x4,%ah
    2767:	0f 85 ac 00 00 00    	jne    2819 <__cpu_indicator_init+0x1359>
    276d:	f6 05 42 39 00 00 08 	testb  $0x8,0x3942(%rip)        # 60b6 <__cpu_features2+0x6>
    2774:	0f 85 81 00 00 00    	jne    27fb <__cpu_indicator_init+0x133b>
    277a:	a9 00 00 01 00       	test   $0x10000,%eax
    277f:	0f 85 49 ff ff ff    	jne    26ce <__cpu_indicator_init+0x120e>
    2785:	f6 c4 20             	test   $0x20,%ah
    2788:	0f 85 ba f9 ff ff    	jne    2148 <__cpu_indicator_init+0xc88>
    278e:	e9 d5 f5 ff ff       	jmp    1d68 <__cpu_indicator_init+0x8a8>
    2793:	c7 05 27 39 00 00 02 	movl   $0x2,0x3927(%rip)        # 60c4 <__cpu_model+0x4>
    279a:	00 00 00 
    279d:	e9 3a f5 ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    27a2:	48 8b 05 af 20 00 00 	mov    0x20af(%rip),%rax        # 4858 <permutations.1+0x6d8>
    27a9:	48 89 05 14 39 00 00 	mov    %rax,0x3914(%rip)        # 60c4 <__cpu_model+0x4>
    27b0:	e9 27 f5 ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    27b5:	48 8b 05 0c 21 00 00 	mov    0x210c(%rip),%rax        # 48c8 <permutations.1+0x748>
    27bc:	48 89 05 01 39 00 00 	mov    %rax,0x3901(%rip)        # 60c4 <__cpu_model+0x4>
    27c3:	e9 14 f5 ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    27c8:	c7 05 f6 38 00 00 06 	movl   $0x6,0x38f6(%rip)        # 60c8 <__cpu_model+0x8>
    27cf:	00 00 00 
    27d2:	e9 91 f5 ff ff       	jmp    1d68 <__cpu_indicator_init+0x8a8>
    27d7:	c7 05 e7 38 00 00 05 	movl   $0x5,0x38e7(%rip)        # 60c8 <__cpu_model+0x8>
    27de:	00 00 00 
    27e1:	e9 82 f5 ff ff       	jmp    1d68 <__cpu_indicator_init+0x8a8>
    27e6:	40 f6 c6 04          	test   $0x4,%sil
    27ea:	74 1e                	je     280a <__cpu_indicator_init+0x134a>
    27ec:	c7 05 d2 38 00 00 15 	movl   $0x15,0x38d2(%rip)        # 60c8 <__cpu_model+0x8>
    27f3:	00 00 00 
    27f6:	e9 e1 f4 ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    27fb:	c7 05 c3 38 00 00 09 	movl   $0x9,0x38c3(%rip)        # 60c8 <__cpu_model+0x8>
    2802:	00 00 00 
    2805:	e9 5e f5 ff ff       	jmp    1d68 <__cpu_indicator_init+0x8a8>
    280a:	c7 05 b4 38 00 00 10 	movl   $0x10,0x38b4(%rip)        # 60c8 <__cpu_model+0x8>
    2811:	00 00 00 
    2814:	e9 c3 f4 ff ff       	jmp    1cdc <__cpu_indicator_init+0x81c>
    2819:	c7 05 a5 38 00 00 0a 	movl   $0xa,0x38a5(%rip)        # 60c8 <__cpu_model+0x8>
    2820:	00 00 00 
    2823:	e9 40 f5 ff ff       	jmp    1d68 <__cpu_indicator_init+0x8a8>
    2828:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
    282f:	00 

0000000000002830 <_start>:
    2830:	31 ed                	xor    %ebp,%ebp
    2832:	49 89 d1             	mov    %rdx,%r9
    2835:	5e                   	pop    %rsi
    2836:	48 89 e2             	mov    %rsp,%rdx
    2839:	48 83 e4 f0          	and    $0xfffffffffffffff0,%rsp
    283d:	50                   	push   %rax
    283e:	54                   	push   %rsp
    283f:	45 31 c0             	xor    %r8d,%r8d
    2842:	31 c9                	xor    %ecx,%ecx
    2844:	48 8d 3d 35 e8 ff ff 	lea    -0x17cb(%rip),%rdi        # 1080 <main>
    284b:	ff 15 6f 37 00 00    	call   *0x376f(%rip)        # 5fc0 <__libc_start_main@GLIBC_2.34>
    2851:	f4                   	hlt
    2852:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
    2859:	00 00 00 
    285c:	0f 1f 40 00          	nopl   0x0(%rax)

0000000000002860 <deregister_tm_clones>:
    2860:	48 8d 3d c9 37 00 00 	lea    0x37c9(%rip),%rdi        # 6030 <__TMC_END__>
    2867:	48 8d 05 c2 37 00 00 	lea    0x37c2(%rip),%rax        # 6030 <__TMC_END__>
    286e:	48 39 f8             	cmp    %rdi,%rax
    2871:	74 15                	je     2888 <deregister_tm_clones+0x28>
    2873:	48 8b 05 4e 37 00 00 	mov    0x374e(%rip),%rax        # 5fc8 <_ITM_deregisterTMCloneTable@Base>
    287a:	48 85 c0             	test   %rax,%rax
    287d:	74 09                	je     2888 <deregister_tm_clones+0x28>
    287f:	ff e0                	jmp    *%rax
    2881:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
    2888:	c3                   	ret
    2889:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)

0000000000002890 <register_tm_clones>:
    2890:	48 8d 3d 99 37 00 00 	lea    0x3799(%rip),%rdi        # 6030 <__TMC_END__>
    2897:	48 8d 35 92 37 00 00 	lea    0x3792(%rip),%rsi        # 6030 <__TMC_END__>
    289e:	48 29 fe             	sub    %rdi,%rsi
    28a1:	48 89 f0             	mov    %rsi,%rax
    28a4:	48 c1 ee 3f          	shr    $0x3f,%rsi
    28a8:	48 c1 f8 03          	sar    $0x3,%rax
    28ac:	48 01 c6             	add    %rax,%rsi
    28af:	48 d1 fe             	sar    $1,%rsi
    28b2:	74 14                	je     28c8 <register_tm_clones+0x38>
    28b4:	48 8b 05 1d 37 00 00 	mov    0x371d(%rip),%rax        # 5fd8 <_ITM_registerTMCloneTable@Base>
    28bb:	48 85 c0             	test   %rax,%rax
    28be:	74 08                	je     28c8 <register_tm_clones+0x38>
    28c0:	ff e0                	jmp    *%rax
    28c2:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
    28c8:	c3                   	ret
    28c9:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)

00000000000028d0 <__do_global_dtors_aux>:
    28d0:	f3 0f 1e fa          	endbr64
    28d4:	80 3d 6d 37 00 00 00 	cmpb   $0x0,0x376d(%rip)        # 6048 <completed.0>
    28db:	75 2b                	jne    2908 <__do_global_dtors_aux+0x38>
    28dd:	55                   	push   %rbp
    28de:	48 83 3d fa 36 00 00 	cmpq   $0x0,0x36fa(%rip)        # 5fe0 <__cxa_finalize@GLIBC_2.2.5>
    28e5:	00 
    28e6:	48 89 e5             	mov    %rsp,%rbp
    28e9:	74 0c                	je     28f7 <__do_global_dtors_aux+0x27>
    28eb:	48 8b 3d 36 37 00 00 	mov    0x3736(%rip),%rdi        # 6028 <__dso_handle>
    28f2:	e8 79 e7 ff ff       	call   1070 <__cxa_finalize@plt>
    28f7:	e8 64 ff ff ff       	call   2860 <deregister_tm_clones>
    28fc:	c6 05 45 37 00 00 01 	movb   $0x1,0x3745(%rip)        # 6048 <completed.0>
    2903:	5d                   	pop    %rbp
    2904:	c3                   	ret
    2905:	0f 1f 00             	nopl   (%rax)
    2908:	c3                   	ret
    2909:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)

0000000000002910 <frame_dummy>:
    2910:	f3 0f 1e fa          	endbr64
    2914:	e9 77 ff ff ff       	jmp    2890 <register_tm_clones>
    2919:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)

0000000000002920 <probe_test_expect>:
    2920:	83 05 3d 37 00 00 01 	addl   $0x1,0x373d(%rip)        # 6064 <checks>
    2927:	40 84 ff             	test   %dil,%dil
    292a:	74 04                	je     2930 <probe_test_expect+0x10>
    292c:	c3                   	ret
    292d:	0f 1f 00             	nopl   (%rax)
    2930:	83 05 29 37 00 00 01 	addl   $0x1,0x3729(%rip)        # 6060 <failed>
    2937:	48 8b 3d 02 37 00 00 	mov    0x3702(%rip),%rdi        # 6040 <stderr@GLIBC_2.2.5>
    293e:	48 89 f2             	mov    %rsi,%rdx
    2941:	31 c0                	xor    %eax,%eax
    2943:	48 8d 35 ba 16 00 00 	lea    0x16ba(%rip),%rsi        # 4004 <_IO_stdin_used+0x4>
    294a:	e9 01 e7 ff ff       	jmp    1050 <fprintf@plt>
    294f:	90                   	nop

0000000000002950 <probe_clock_ns.constprop.0>:
    2950:	4c 8b 0d 29 37 00 00 	mov    0x3729(%rip),%r9        # 6080 <fixture>
    2957:	8b 05 43 37 00 00    	mov    0x3743(%rip),%eax        # 60a0 <fixture+0x20>
    295d:	49 89 f8             	mov    %rdi,%r8
    2960:	4c 89 cf             	mov    %r9,%rdi
    2963:	85 c0                	test   %eax,%eax
    2965:	74 24                	je     298b <probe_clock_ns.constprop.0+0x3b>
    2967:	8d 50 ff             	lea    -0x1(%rax),%edx
    296a:	b9 02 00 00 00       	mov    $0x2,%ecx
    296f:	c1 ea 04             	shr    $0x4,%edx
    2972:	39 ca                	cmp    %ecx,%edx
    2974:	48 0f 47 d1          	cmova  %rcx,%rdx
    2978:	48 8d 0d 01 37 00 00 	lea    0x3701(%rip),%rcx        # 6080 <fixture>
    297f:	48 03 7c d1 08       	add    0x8(%rcx,%rdx,8),%rdi
    2984:	48 89 3d f5 36 00 00 	mov    %rdi,0x36f5(%rip)        # 6080 <fixture>
    298b:	48 89 fa             	mov    %rdi,%rdx
    298e:	8d 70 01             	lea    0x1(%rax),%esi
    2991:	48 b8 53 5a 9b a0 2f 	movabs $0x44b82fa09b5a53,%rax
    2998:	b8 44 00 
    299b:	48 c1 ea 09          	shr    $0x9,%rdx
    299f:	89 35 fb 36 00 00    	mov    %esi,0x36fb(%rip)        # 60a0 <fixture+0x20>
    29a5:	48 f7 e2             	mul    %rdx
    29a8:	48 89 d1             	mov    %rdx,%rcx
    29ab:	48 c1 e9 0b          	shr    $0xb,%rcx
    29af:	48 69 c1 00 ca 9a 3b 	imul   $0x3b9aca00,%rcx,%rax
    29b6:	48 29 c7             	sub    %rax,%rdi
    29b9:	3b 35 e5 36 00 00    	cmp    0x36e5(%rip),%esi        # 60a4 <fixture+0x24>
    29bf:	74 47                	je     2a08 <probe_clock_ns.constprop.0+0xb8>
    29c1:	48 b8 53 5a 9b a0 2f 	movabs $0x44b82fa09b5a53,%rax
    29c8:	b8 44 00 
    29cb:	48 89 fa             	mov    %rdi,%rdx
    29ce:	48 f7 d2             	not    %rdx
    29d1:	48 c1 ea 09          	shr    $0x9,%rdx
    29d5:	48 f7 e2             	mul    %rdx
    29d8:	31 c0                	xor    %eax,%eax
    29da:	48 c1 ea 0b          	shr    $0xb,%rdx
    29de:	48 39 ca             	cmp    %rcx,%rdx
    29e1:	72 1f                	jb     2a02 <probe_clock_ns.constprop.0+0xb2>
    29e3:	48 69 c9 00 ca 9a 3b 	imul   $0x3b9aca00,%rcx,%rcx
    29ea:	b8 01 00 00 00       	mov    $0x1,%eax
    29ef:	48 01 f9             	add    %rdi,%rcx
    29f2:	49 89 08             	mov    %rcx,(%r8)
    29f5:	c3                   	ret
    29f6:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
    29fd:	00 00 00 
    2a00:	31 c0                	xor    %eax,%eax
    2a02:	c3                   	ret
    2a03:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
    2a08:	83 3d 99 36 00 00 07 	cmpl   $0x7,0x3699(%rip)        # 60a8 <fixture+0x28>
    2a0f:	77 7d                	ja     2a8e <probe_clock_ns.constprop.0+0x13e>
    2a11:	8b 05 91 36 00 00    	mov    0x3691(%rip),%eax        # 60a8 <fixture+0x28>
    2a17:	48 8d 15 22 17 00 00 	lea    0x1722(%rip),%rdx        # 4140 <_IO_stdin_used+0x140>
    2a1e:	48 63 04 82          	movslq (%rdx,%rax,4),%rax
    2a22:	48 01 d0             	add    %rdx,%rax
    2a25:	ff e0                	jmp    *%rax
    2a27:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
    2a2e:	00 00 
    2a30:	48 b8 53 5a 9b a0 2f 	movabs $0x44b82fa09b5a53,%rax
    2a37:	b8 44 00 
    2a3a:	4c 89 ca             	mov    %r9,%rdx
    2a3d:	4c 89 cf             	mov    %r9,%rdi
    2a40:	48 c1 ea 09          	shr    $0x9,%rdx
    2a44:	48 f7 e2             	mul    %rdx
    2a47:	48 89 d1             	mov    %rdx,%rcx
    2a4a:	48 c1 e9 0b          	shr    $0xb,%rcx
    2a4e:	48 69 c1 00 ca 9a 3b 	imul   $0x3b9aca00,%rcx,%rax
    2a55:	48 29 c7             	sub    %rax,%rdi
    2a58:	e9 64 ff ff ff       	jmp    29c1 <probe_clock_ns.constprop.0+0x71>
    2a5d:	0f 1f 00             	nopl   (%rax)
    2a60:	48 b8 53 5a 9b a0 2f 	movabs $0x44b82fa09b5a53,%rax
    2a67:	b8 44 00 
    2a6a:	49 8d 79 ff          	lea    -0x1(%r9),%rdi
    2a6e:	48 89 fa             	mov    %rdi,%rdx
    2a71:	48 c1 ea 09          	shr    $0x9,%rdx
    2a75:	48 f7 e2             	mul    %rdx
    2a78:	48 c1 ea 0b          	shr    $0xb,%rdx
    2a7c:	48 69 c2 00 ca 9a 3b 	imul   $0x3b9aca00,%rdx,%rax
    2a83:	48 29 c7             	sub    %rax,%rdi
    2a86:	48 89 d1             	mov    %rdx,%rcx
    2a89:	e9 33 ff ff ff       	jmp    29c1 <probe_clock_ns.constprop.0+0x71>
    2a8e:	48 89 ca             	mov    %rcx,%rdx
    2a91:	eb f3                	jmp    2a86 <probe_clock_ns.constprop.0+0x136>
    2a93:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    2a9a:	00 00 00 00 
    2a9e:	66 90                	xchg   %ax,%ax

0000000000002aa0 <probe_speed_measure>:
    2aa0:	41 57                	push   %r15
    2aa2:	66 0f ef c0          	pxor   %xmm0,%xmm0
    2aa6:	49 89 fb             	mov    %rdi,%r11
    2aa9:	41 56                	push   %r14
    2aab:	41 55                	push   %r13
    2aad:	41 54                	push   %r12
    2aaf:	55                   	push   %rbp
    2ab0:	53                   	push   %rbx
    2ab1:	48 83 ec 20          	sub    $0x20,%rsp
    2ab5:	0f 11 07             	movups %xmm0,(%rdi)
    2ab8:	0f 11 47 10          	movups %xmm0,0x10(%rdi)
    2abc:	48 8d 7c 24 10       	lea    0x10(%rsp),%rdi
    2ac1:	48 c7 44 24 10 00 00 	movq   $0x0,0x10(%rsp)
    2ac8:	00 00 
    2aca:	e8 81 fe ff ff       	call   2950 <probe_clock_ns.constprop.0>
    2acf:	84 c0                	test   %al,%al
    2ad1:	0f 84 a7 00 00 00    	je     2b7e <probe_speed_measure+0xde>
    2ad7:	49 8d 43 18          	lea    0x18(%r11),%rax
    2adb:	4c 8b 6c 24 10       	mov    0x10(%rsp),%r13
    2ae0:	4c 89 dd             	mov    %r11,%rbp
    2ae3:	4c 8d 54 24 18       	lea    0x18(%rsp),%r10
    2ae8:	49 bf 87 ca eb 85 b1 	movabs $0x9e3779b185ebca87,%r15
    2aef:	79 37 9e 
    2af2:	48 89 44 24 08       	mov    %rax,0x8(%rsp)
    2af7:	4d 89 ec             	mov    %r13,%r12
    2afa:	4c 89 e3             	mov    %r12,%rbx
    2afd:	41 be 10 00 00 00    	mov    $0x10,%r14d
    2b03:	48 ba d3 08 a3 85 88 	movabs $0x243f6a8885a308d3,%rdx
    2b0a:	6a 3f 24 
    2b0d:	be 00 00 10 00       	mov    $0x100000,%esi
    2b12:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    2b19:	00 00 00 00 
    2b1d:	0f 1f 00             	nopl   (%rax)
    2b20:	48 89 d0             	mov    %rdx,%rax
    2b23:	48 c1 e8 17          	shr    $0x17,%rax
    2b27:	48 31 d0             	xor    %rdx,%rax
    2b2a:	49 0f af c7          	imul   %r15,%rax
    2b2e:	48 89 c2             	mov    %rax,%rdx
    2b31:	48 c1 e2 11          	shl    $0x11,%rdx
    2b35:	48 31 c2             	xor    %rax,%rdx
    2b38:	83 ee 01             	sub    $0x1,%esi
    2b3b:	75 e3                	jne    2b20 <probe_speed_measure+0x80>
    2b3d:	4c 89 d7             	mov    %r10,%rdi
    2b40:	48 89 14 24          	mov    %rdx,(%rsp)
    2b44:	48 c7 44 24 18 00 00 	movq   $0x0,0x18(%rsp)
    2b4b:	00 00 
    2b4d:	e8 fe fd ff ff       	call   2950 <probe_clock_ns.constprop.0>
    2b52:	84 c0                	test   %al,%al
    2b54:	74 28                	je     2b7e <probe_speed_measure+0xde>
    2b56:	48 8b 74 24 18       	mov    0x18(%rsp),%rsi
    2b5b:	48 39 f3             	cmp    %rsi,%rbx
    2b5e:	73 1e                	jae    2b7e <probe_speed_measure+0xde>
    2b60:	48 89 f7             	mov    %rsi,%rdi
    2b63:	4c 29 ef             	sub    %r13,%rdi
    2b66:	48 81 ff 00 94 35 77 	cmp    $0x77359400,%rdi
    2b6d:	77 0f                	ja     2b7e <probe_speed_measure+0xde>
    2b6f:	41 83 ee 01          	sub    $0x1,%r14d
    2b73:	48 8b 14 24          	mov    (%rsp),%rdx
    2b77:	74 16                	je     2b8f <probe_speed_measure+0xef>
    2b79:	48 89 f3             	mov    %rsi,%rbx
    2b7c:	eb 8f                	jmp    2b0d <probe_speed_measure+0x6d>
    2b7e:	31 c0                	xor    %eax,%eax
    2b80:	48 83 c4 20          	add    $0x20,%rsp
    2b84:	5b                   	pop    %rbx
    2b85:	5d                   	pop    %rbp
    2b86:	41 5c                	pop    %r12
    2b88:	41 5d                	pop    %r13
    2b8a:	41 5e                	pop    %r14
    2b8c:	41 5f                	pop    %r15
    2b8e:	c3                   	ret
    2b8f:	48 89 f7             	mov    %rsi,%rdi
    2b92:	48 83 c5 08          	add    $0x8,%rbp
    2b96:	4c 29 e7             	sub    %r12,%rdi
    2b99:	48 89 7d f8          	mov    %rdi,-0x8(%rbp)
    2b9d:	49 89 53 18          	mov    %rdx,0x18(%r11)
    2ba1:	48 39 6c 24 08       	cmp    %rbp,0x8(%rsp)
    2ba6:	74 d8                	je     2b80 <probe_speed_measure+0xe0>
    2ba8:	49 89 f4             	mov    %rsi,%r12
    2bab:	e9 4a ff ff ff       	jmp    2afa <probe_speed_measure+0x5a>

0000000000002bb0 <probe_feature_main>:
    2bb0:	41 57                	push   %r15
    2bb2:	41 56                	push   %r14
    2bb4:	41 55                	push   %r13
    2bb6:	41 54                	push   %r12
    2bb8:	55                   	push   %rbp
    2bb9:	53                   	push   %rbx
    2bba:	48 83 ec 78          	sub    $0x78,%rsp
    2bbe:	83 ff 02             	cmp    $0x2,%edi
    2bc1:	0f 84 59 05 00 00    	je     3120 <probe_feature_main+0x570>
    2bc7:	45 31 ed             	xor    %r13d,%r13d
    2bca:	83 ff 01             	cmp    $0x1,%edi
    2bcd:	0f 85 61 05 00 00    	jne    3134 <probe_feature_main+0x584>
    2bd3:	e8 e8 e8 ff ff       	call   14c0 <__cpu_indicator_init>
    2bd8:	4c 8d 35 d1 34 00 00 	lea    0x34d1(%rip),%r14        # 60b0 <__cpu_features2>
    2bdf:	48 8d 2d 38 14 00 00 	lea    0x1438(%rip),%rbp        # 401e <_IO_stdin_used+0x1e>
    2be6:	48 8d 15 35 14 00 00 	lea    0x1435(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2bed:	48 8d 1d 43 14 00 00 	lea    0x1443(%rip),%rbx        # 4037 <_IO_stdin_used+0x37>
    2bf4:	48 8d 35 32 14 00 00 	lea    0x1432(%rip),%rsi        # 402d <_IO_stdin_used+0x2d>
    2bfb:	41 8b 46 08          	mov    0x8(%r14),%eax
    2bff:	48 89 df             	mov    %rbx,%rdi
    2c02:	83 e0 04             	and    $0x4,%eax
    2c05:	48 0f 45 d5          	cmovne %rbp,%rdx
    2c09:	89 44 24 04          	mov    %eax,0x4(%rsp)
    2c0d:	31 c0                	xor    %eax,%eax
    2c0f:	e8 1c e4 ff ff       	call   1030 <printf@plt>
    2c14:	4c 8d 25 a5 34 00 00 	lea    0x34a5(%rip),%r12        # 60c0 <__cpu_model>
    2c1b:	48 8d 15 00 14 00 00 	lea    0x1400(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2c22:	48 89 df             	mov    %rbx,%rdi
    2c25:	48 8d 35 12 14 00 00 	lea    0x1412(%rip),%rsi        # 403e <_IO_stdin_used+0x3e>
    2c2c:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    2c31:	25 00 80 00 00       	and    $0x8000,%eax
    2c36:	48 0f 45 d5          	cmovne %rbp,%rdx
    2c3a:	89 44 24 08          	mov    %eax,0x8(%rsp)
    2c3e:	31 c0                	xor    %eax,%eax
    2c40:	e8 eb e3 ff ff       	call   1030 <printf@plt>
    2c45:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    2c4a:	48 8d 15 d1 13 00 00 	lea    0x13d1(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2c51:	48 89 df             	mov    %rbx,%rdi
    2c54:	48 8d 35 eb 13 00 00 	lea    0x13eb(%rip),%rsi        # 4046 <_IO_stdin_used+0x46>
    2c5b:	25 00 00 20 00       	and    $0x200000,%eax
    2c60:	48 0f 45 d5          	cmovne %rbp,%rdx
    2c64:	89 44 24 0c          	mov    %eax,0xc(%rsp)
    2c68:	31 c0                	xor    %eax,%eax
    2c6a:	e8 c1 e3 ff ff       	call   1030 <printf@plt>
    2c6f:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    2c74:	48 8d 15 a7 13 00 00 	lea    0x13a7(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2c7b:	48 89 df             	mov    %rbx,%rdi
    2c7e:	48 8d 35 ca 13 00 00 	lea    0x13ca(%rip),%rsi        # 404f <_IO_stdin_used+0x4f>
    2c85:	25 00 00 10 00       	and    $0x100000,%eax
    2c8a:	48 0f 45 d5          	cmovne %rbp,%rdx
    2c8e:	89 44 24 10          	mov    %eax,0x10(%rsp)
    2c92:	31 c0                	xor    %eax,%eax
    2c94:	e8 97 e3 ff ff       	call   1030 <printf@plt>
    2c99:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    2c9e:	48 8d 15 7d 13 00 00 	lea    0x137d(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2ca5:	48 89 df             	mov    %rbx,%rdi
    2ca8:	48 8d 35 a9 13 00 00 	lea    0x13a9(%rip),%rsi        # 4058 <_IO_stdin_used+0x58>
    2caf:	25 00 00 40 00       	and    $0x400000,%eax
    2cb4:	48 0f 45 d5          	cmovne %rbp,%rdx
    2cb8:	89 44 24 14          	mov    %eax,0x14(%rsp)
    2cbc:	31 c0                	xor    %eax,%eax
    2cbe:	e8 6d e3 ff ff       	call   1030 <printf@plt>
    2cc3:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    2cc8:	48 8d 15 53 13 00 00 	lea    0x1353(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2ccf:	48 89 df             	mov    %rbx,%rdi
    2cd2:	48 8d 35 88 13 00 00 	lea    0x1388(%rip),%rsi        # 4061 <_IO_stdin_used+0x61>
    2cd9:	25 00 00 80 00       	and    $0x800000,%eax
    2cde:	48 0f 45 d5          	cmovne %rbp,%rdx
    2ce2:	89 44 24 18          	mov    %eax,0x18(%rsp)
    2ce6:	31 c0                	xor    %eax,%eax
    2ce8:	e8 43 e3 ff ff       	call   1030 <printf@plt>
    2ced:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    2cf2:	48 8d 15 29 13 00 00 	lea    0x1329(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2cf9:	48 89 df             	mov    %rbx,%rdi
    2cfc:	48 8d 35 67 13 00 00 	lea    0x1367(%rip),%rsi        # 406a <_IO_stdin_used+0x6a>
    2d03:	25 00 00 00 04       	and    $0x4000000,%eax
    2d08:	48 0f 45 d5          	cmovne %rbp,%rdx
    2d0c:	89 44 24 1c          	mov    %eax,0x1c(%rsp)
    2d10:	31 c0                	xor    %eax,%eax
    2d12:	e8 19 e3 ff ff       	call   1030 <printf@plt>
    2d17:	45 8b 7c 24 0c       	mov    0xc(%r12),%r15d
    2d1c:	48 8d 15 ff 12 00 00 	lea    0x12ff(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2d23:	48 89 df             	mov    %rbx,%rdi
    2d26:	48 8d 35 48 13 00 00 	lea    0x1348(%rip),%rsi        # 4075 <_IO_stdin_used+0x75>
    2d2d:	45 85 ff             	test   %r15d,%r15d
    2d30:	48 0f 48 d5          	cmovs  %rbp,%rdx
    2d34:	31 c0                	xor    %eax,%eax
    2d36:	e8 f5 e2 ff ff       	call   1030 <printf@plt>
    2d3b:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    2d40:	48 8d 15 db 12 00 00 	lea    0x12db(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2d47:	48 89 df             	mov    %rbx,%rdi
    2d4a:	48 8d 35 30 13 00 00 	lea    0x1330(%rip),%rsi        # 4081 <_IO_stdin_used+0x81>
    2d51:	25 00 00 00 40       	and    $0x40000000,%eax
    2d56:	48 0f 45 d5          	cmovne %rbp,%rdx
    2d5a:	89 44 24 20          	mov    %eax,0x20(%rsp)
    2d5e:	31 c0                	xor    %eax,%eax
    2d60:	e8 cb e2 ff ff       	call   1030 <printf@plt>
    2d65:	41 8b 06             	mov    (%r14),%eax
    2d68:	48 8d 15 b3 12 00 00 	lea    0x12b3(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2d6f:	48 89 df             	mov    %rbx,%rdi
    2d72:	48 8d 35 18 13 00 00 	lea    0x1318(%rip),%rsi        # 4091 <_IO_stdin_used+0x91>
    2d79:	83 e0 08             	and    $0x8,%eax
    2d7c:	48 0f 45 d5          	cmovne %rbp,%rdx
    2d80:	89 44 24 24          	mov    %eax,0x24(%rsp)
    2d84:	31 c0                	xor    %eax,%eax
    2d86:	e8 a5 e2 ff ff       	call   1030 <printf@plt>
    2d8b:	41 8b 06             	mov    (%r14),%eax
    2d8e:	48 8d 15 8d 12 00 00 	lea    0x128d(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2d95:	48 89 df             	mov    %rbx,%rdi
    2d98:	48 8d 35 ff 12 00 00 	lea    0x12ff(%rip),%rsi        # 409e <_IO_stdin_used+0x9e>
    2d9f:	83 e0 04             	and    $0x4,%eax
    2da2:	48 0f 45 d5          	cmovne %rbp,%rdx
    2da6:	89 44 24 28          	mov    %eax,0x28(%rsp)
    2daa:	31 c0                	xor    %eax,%eax
    2dac:	e8 7f e2 ff ff       	call   1030 <printf@plt>
    2db1:	41 8b 06             	mov    (%r14),%eax
    2db4:	48 8d 15 67 12 00 00 	lea    0x1267(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2dbb:	48 89 df             	mov    %rbx,%rdi
    2dbe:	48 8d 35 e4 12 00 00 	lea    0x12e4(%rip),%rsi        # 40a9 <_IO_stdin_used+0xa9>
    2dc5:	83 e0 01             	and    $0x1,%eax
    2dc8:	48 0f 45 d5          	cmovne %rbp,%rdx
    2dcc:	89 44 24 2c          	mov    %eax,0x2c(%rsp)
    2dd0:	31 c0                	xor    %eax,%eax
    2dd2:	e8 59 e2 ff ff       	call   1030 <printf@plt>
    2dd7:	41 8b 46 04          	mov    0x4(%r14),%eax
    2ddb:	48 8d 15 40 12 00 00 	lea    0x1240(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2de2:	48 89 df             	mov    %rbx,%rdi
    2de5:	48 8d 35 c2 12 00 00 	lea    0x12c2(%rip),%rsi        # 40ae <_IO_stdin_used+0xae>
    2dec:	25 00 40 00 00       	and    $0x4000,%eax
    2df1:	48 0f 45 d5          	cmovne %rbp,%rdx
    2df5:	89 44 24 30          	mov    %eax,0x30(%rsp)
    2df9:	31 c0                	xor    %eax,%eax
    2dfb:	e8 30 e2 ff ff       	call   1030 <printf@plt>
    2e00:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    2e05:	48 8d 15 16 12 00 00 	lea    0x1216(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2e0c:	48 89 df             	mov    %rbx,%rdi
    2e0f:	48 8d 35 99 12 00 00 	lea    0x1299(%rip),%rsi        # 40af <_IO_stdin_used+0xaf>
    2e16:	25 00 00 04 00       	and    $0x40000,%eax
    2e1b:	48 0f 45 d5          	cmovne %rbp,%rdx
    2e1f:	89 44 24 34          	mov    %eax,0x34(%rsp)
    2e23:	31 c0                	xor    %eax,%eax
    2e25:	e8 06 e2 ff ff       	call   1030 <printf@plt>
    2e2a:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    2e2f:	48 8d 15 ec 11 00 00 	lea    0x11ec(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2e36:	48 89 df             	mov    %rbx,%rdi
    2e39:	48 8d 35 31 12 00 00 	lea    0x1231(%rip),%rsi        # 4071 <_IO_stdin_used+0x71>
    2e40:	25 00 00 01 00       	and    $0x10000,%eax
    2e45:	48 0f 45 d5          	cmovne %rbp,%rdx
    2e49:	89 44 24 38          	mov    %eax,0x38(%rsp)
    2e4d:	31 c0                	xor    %eax,%eax
    2e4f:	e8 dc e1 ff ff       	call   1030 <printf@plt>
    2e54:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    2e59:	48 8d 15 c2 11 00 00 	lea    0x11c2(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2e60:	48 89 df             	mov    %rbx,%rdi
    2e63:	48 8d 35 12 12 00 00 	lea    0x1212(%rip),%rsi        # 407c <_IO_stdin_used+0x7c>
    2e6a:	25 00 00 02 00       	and    $0x20000,%eax
    2e6f:	48 0f 45 d5          	cmovne %rbp,%rdx
    2e73:	89 44 24 3c          	mov    %eax,0x3c(%rsp)
    2e77:	31 c0                	xor    %eax,%eax
    2e79:	e8 b2 e1 ff ff       	call   1030 <printf@plt>
    2e7e:	41 8b 06             	mov    (%r14),%eax
    2e81:	48 8d 15 9a 11 00 00 	lea    0x119a(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2e88:	48 89 df             	mov    %rbx,%rdi
    2e8b:	48 8d 35 21 12 00 00 	lea    0x1221(%rip),%rsi        # 40b3 <_IO_stdin_used+0xb3>
    2e92:	25 00 00 00 02       	and    $0x2000000,%eax
    2e97:	48 0f 45 d5          	cmovne %rbp,%rdx
    2e9b:	89 44 24 40          	mov    %eax,0x40(%rsp)
    2e9f:	31 c0                	xor    %eax,%eax
    2ea1:	e8 8a e1 ff ff       	call   1030 <printf@plt>
    2ea6:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    2eab:	48 8d 15 70 11 00 00 	lea    0x1170(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2eb2:	48 89 df             	mov    %rbx,%rdi
    2eb5:	48 8d 35 fd 11 00 00 	lea    0x11fd(%rip),%rsi        # 40b9 <_IO_stdin_used+0xb9>
    2ebc:	83 e0 04             	and    $0x4,%eax
    2ebf:	48 0f 45 d5          	cmovne %rbp,%rdx
    2ec3:	89 44 24 44          	mov    %eax,0x44(%rsp)
    2ec7:	31 c0                	xor    %eax,%eax
    2ec9:	e8 62 e1 ff ff       	call   1030 <printf@plt>
    2ece:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    2ed3:	48 8d 15 48 11 00 00 	lea    0x1148(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2eda:	48 89 df             	mov    %rbx,%rdi
    2edd:	48 8d 35 dc 11 00 00 	lea    0x11dc(%rip),%rsi        # 40c0 <_IO_stdin_used+0xc0>
    2ee4:	25 00 04 00 00       	and    $0x400,%eax
    2ee9:	48 0f 45 d5          	cmovne %rbp,%rdx
    2eed:	89 44 24 48          	mov    %eax,0x48(%rsp)
    2ef1:	31 c0                	xor    %eax,%eax
    2ef3:	e8 38 e1 ff ff       	call   1030 <printf@plt>
    2ef8:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    2efd:	48 8d 15 1e 11 00 00 	lea    0x111e(%rip),%rdx        # 4022 <_IO_stdin_used+0x22>
    2f04:	48 89 df             	mov    %rbx,%rdi
    2f07:	48 8d 35 b7 11 00 00 	lea    0x11b7(%rip),%rsi        # 40c5 <_IO_stdin_used+0xc5>
    2f0e:	83 e0 40             	and    $0x40,%eax
    2f11:	48 0f 45 d5          	cmovne %rbp,%rdx
    2f15:	89 44 24 4c          	mov    %eax,0x4c(%rsp)
    2f19:	31 c0                	xor    %eax,%eax
    2f1b:	e8 10 e1 ff ff       	call   1030 <printf@plt>
    2f20:	41 f6 44 24 0c 80    	testb  $0x80,0xc(%r12)
    2f26:	0f 84 a4 01 00 00    	je     30d0 <probe_feature_main+0x520>
    2f2c:	31 c0                	xor    %eax,%eax
    2f2e:	48 89 ea             	mov    %rbp,%rdx
    2f31:	48 8d 35 93 11 00 00 	lea    0x1193(%rip),%rsi        # 40cb <_IO_stdin_used+0xcb>
    2f38:	48 89 df             	mov    %rbx,%rdi
    2f3b:	e8 f0 e0 ff ff       	call   1030 <printf@plt>
    2f40:	41 f6 46 06 02       	testb  $0x2,0x6(%r14)
    2f45:	0f 84 55 02 00 00    	je     31a0 <probe_feature_main+0x5f0>
    2f4b:	8b 54 24 24          	mov    0x24(%rsp),%edx
    2f4f:	8b 44 24 28          	mov    0x28(%rsp),%eax
    2f53:	48 89 df             	mov    %rbx,%rdi
    2f56:	8b 4c 24 20          	mov    0x20(%rsp),%ecx
    2f5a:	8b 74 24 30          	mov    0x30(%rsp),%esi
    2f5e:	c1 ea 03             	shr    $0x3,%edx
    2f61:	c1 e8 02             	shr    $0x2,%eax
    2f64:	21 d0                	and    %edx,%eax
    2f66:	c1 e9 1e             	shr    $0x1e,%ecx
    2f69:	44 89 fa             	mov    %r15d,%edx
    2f6c:	44 8b 7c 24 48       	mov    0x48(%rsp),%r15d
    2f71:	21 c8                	and    %ecx,%eax
    2f73:	c1 ea 1f             	shr    $0x1f,%edx
    2f76:	8b 4c 24 1c          	mov    0x1c(%rsp),%ecx
    2f7a:	21 d0                	and    %edx,%eax
    2f7c:	8b 54 24 18          	mov    0x18(%rsp),%edx
    2f80:	41 c1 ef 0a          	shr    $0xa,%r15d
    2f84:	c1 e9 1a             	shr    $0x1a,%ecx
    2f87:	21 c8                	and    %ecx,%eax
    2f89:	c1 ea 17             	shr    $0x17,%edx
    2f8c:	8b 4c 24 2c          	mov    0x2c(%rsp),%ecx
    2f90:	21 d0                	and    %edx,%eax
    2f92:	8b 54 24 14          	mov    0x14(%rsp),%edx
    2f96:	c1 ea 16             	shr    $0x16,%edx
    2f99:	21 d0                	and    %edx,%eax
    2f9b:	8b 54 24 10          	mov    0x10(%rsp),%edx
    2f9f:	c1 ea 14             	shr    $0x14,%edx
    2fa2:	21 d0                	and    %edx,%eax
    2fa4:	8b 54 24 0c          	mov    0xc(%rsp),%edx
    2fa8:	c1 ea 15             	shr    $0x15,%edx
    2fab:	21 d0                	and    %edx,%eax
    2fad:	8b 54 24 08          	mov    0x8(%rsp),%edx
    2fb1:	c1 ea 0f             	shr    $0xf,%edx
    2fb4:	21 d0                	and    %edx,%eax
    2fb6:	8b 54 24 04          	mov    0x4(%rsp),%edx
    2fba:	c1 ea 02             	shr    $0x2,%edx
    2fbd:	21 c2                	and    %eax,%edx
    2fbf:	8b 44 24 4c          	mov    0x4c(%rsp),%eax
    2fc3:	c1 e8 06             	shr    $0x6,%eax
    2fc6:	44 21 f8             	and    %r15d,%eax
    2fc9:	21 c8                	and    %ecx,%eax
    2fcb:	8b 4c 24 44          	mov    0x44(%rsp),%ecx
    2fcf:	c1 e9 02             	shr    $0x2,%ecx
    2fd2:	21 c8                	and    %ecx,%eax
    2fd4:	8b 4c 24 40          	mov    0x40(%rsp),%ecx
    2fd8:	c1 e9 19             	shr    $0x19,%ecx
    2fdb:	21 c8                	and    %ecx,%eax
    2fdd:	8b 4c 24 3c          	mov    0x3c(%rsp),%ecx
    2fe1:	c1 e9 11             	shr    $0x11,%ecx
    2fe4:	21 c8                	and    %ecx,%eax
    2fe6:	8b 4c 24 38          	mov    0x38(%rsp),%ecx
    2fea:	c1 e9 10             	shr    $0x10,%ecx
    2fed:	21 c8                	and    %ecx,%eax
    2fef:	8b 4c 24 34          	mov    0x34(%rsp),%ecx
    2ff3:	c1 ee 0e             	shr    $0xe,%esi
    2ff6:	c1 e9 12             	shr    $0x12,%ecx
    2ff9:	21 f1                	and    %esi,%ecx
    2ffb:	48 8d 35 d0 10 00 00 	lea    0x10d0(%rip),%rsi        # 40d2 <_IO_stdin_used+0xd2>
    3002:	21 c8                	and    %ecx,%eax
    3004:	21 d0                	and    %edx,%eax
    3006:	48 89 ea             	mov    %rbp,%rdx
    3009:	41 89 c4             	mov    %eax,%r12d
    300c:	31 c0                	xor    %eax,%eax
    300e:	e8 1d e0 ff ff       	call   1030 <printf@plt>
    3013:	45 85 ec             	test   %r13d,%r12d
    3016:	0f 84 ad 01 00 00    	je     31c9 <probe_feature_main+0x619>
    301c:	48 8d 6c 24 50       	lea    0x50(%rsp),%rbp
    3021:	48 89 ef             	mov    %rbp,%rdi
    3024:	e8 77 fa ff ff       	call   2aa0 <probe_speed_measure>
    3029:	84 c0                	test   %al,%al
    302b:	0f 84 47 01 00 00    	je     3178 <probe_feature_main+0x5c8>
    3031:	bb 01 00 00 00       	mov    $0x1,%ebx
    3036:	4c 8d 25 9b 10 00 00 	lea    0x109b(%rip),%r12        # 40d8 <_IO_stdin_used+0xd8>
    303d:	48 8b 54 dd f8       	mov    -0x8(%rbp,%rbx,8),%rdx
    3042:	89 de                	mov    %ebx,%esi
    3044:	4c 89 e7             	mov    %r12,%rdi
    3047:	31 c0                	xor    %eax,%eax
    3049:	48 83 c3 01          	add    $0x1,%rbx
    304d:	e8 de df ff ff       	call   1030 <printf@plt>
    3052:	48 83 fb 04          	cmp    $0x4,%rbx
    3056:	75 e5                	jne    303d <probe_feature_main+0x48d>
    3058:	be 00 00 00 01       	mov    $0x1000000,%esi
    305d:	48 8d 3d 8c 10 00 00 	lea    0x108c(%rip),%rdi        # 40f0 <_IO_stdin_used+0xf0>
    3064:	31 c0                	xor    %eax,%eax
    3066:	e8 c5 df ff ff       	call   1030 <printf@plt>
    306b:	48 8b 74 24 68       	mov    0x68(%rsp),%rsi
    3070:	48 8d 3d 8a 10 00 00 	lea    0x108a(%rip),%rdi        # 4101 <_IO_stdin_used+0x101>
    3077:	31 c0                	xor    %eax,%eax
    3079:	e8 b2 df ff ff       	call   1030 <printf@plt>
    307e:	48 8b 54 24 50       	mov    0x50(%rsp),%rdx
    3083:	48 8b 44 24 58       	mov    0x58(%rsp),%rax
    3088:	48 8b 74 24 60       	mov    0x60(%rsp),%rsi
    308d:	48 39 d0             	cmp    %rdx,%rax
    3090:	72 09                	jb     309b <probe_feature_main+0x4eb>
    3092:	48 89 c1             	mov    %rax,%rcx
    3095:	48 89 d0             	mov    %rdx,%rax
    3098:	48 89 ca             	mov    %rcx,%rdx
    309b:	48 39 d6             	cmp    %rdx,%rsi
    309e:	48 8d 3d 70 10 00 00 	lea    0x1070(%rip),%rdi        # 4115 <_IO_stdin_used+0x115>
    30a5:	48 0f 47 f2          	cmova  %rdx,%rsi
    30a9:	48 39 c6             	cmp    %rax,%rsi
    30ac:	48 0f 42 f0          	cmovb  %rax,%rsi
    30b0:	31 c0                	xor    %eax,%eax
    30b2:	e8 79 df ff ff       	call   1030 <printf@plt>
    30b7:	48 83 c4 78          	add    $0x78,%rsp
    30bb:	31 c0                	xor    %eax,%eax
    30bd:	5b                   	pop    %rbx
    30be:	5d                   	pop    %rbp
    30bf:	41 5c                	pop    %r12
    30c1:	41 5d                	pop    %r13
    30c3:	41 5e                	pop    %r14
    30c5:	41 5f                	pop    %r15
    30c7:	c3                   	ret
    30c8:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
    30cf:	00 
    30d0:	4c 8d 25 4b 0f 00 00 	lea    0xf4b(%rip),%r12        # 4022 <_IO_stdin_used+0x22>
    30d7:	31 c0                	xor    %eax,%eax
    30d9:	48 8d 35 eb 0f 00 00 	lea    0xfeb(%rip),%rsi        # 40cb <_IO_stdin_used+0xcb>
    30e0:	48 89 df             	mov    %rbx,%rdi
    30e3:	4c 89 e2             	mov    %r12,%rdx
    30e6:	e8 45 df ff ff       	call   1030 <printf@plt>
    30eb:	41 f6 46 06 02       	testb  $0x2,0x6(%r14)
    30f0:	0f 85 ba 00 00 00    	jne    31b0 <probe_feature_main+0x600>
    30f6:	4c 89 e2             	mov    %r12,%rdx
    30f9:	48 8d 35 d2 0f 00 00 	lea    0xfd2(%rip),%rsi        # 40d2 <_IO_stdin_used+0xd2>
    3100:	48 89 df             	mov    %rbx,%rdi
    3103:	31 c0                	xor    %eax,%eax
    3105:	e8 26 df ff ff       	call   1030 <printf@plt>
    310a:	48 83 c4 78          	add    $0x78,%rsp
    310e:	b8 01 00 00 00       	mov    $0x1,%eax
    3113:	5b                   	pop    %rbx
    3114:	5d                   	pop    %rbp
    3115:	41 5c                	pop    %r12
    3117:	41 5d                	pop    %r13
    3119:	41 5e                	pop    %r14
    311b:	41 5f                	pop    %r15
    311d:	c3                   	ret
    311e:	66 90                	xchg   %ax,%ax
    3120:	48 8b 7e 08          	mov    0x8(%rsi),%rdi
    3124:	48 8d 35 fa 0e 00 00 	lea    0xefa(%rip),%rsi        # 4025 <_IO_stdin_used+0x25>
    312b:	e8 10 df ff ff       	call   1040 <strcmp@plt>
    3130:	85 c0                	test   %eax,%eax
    3132:	74 34                	je     3168 <probe_feature_main+0x5b8>
    3134:	48 8b 0d 05 2f 00 00 	mov    0x2f05(%rip),%rcx        # 6040 <stderr@GLIBC_2.2.5>
    313b:	ba 1e 00 00 00       	mov    $0x1e,%edx
    3140:	be 01 00 00 00       	mov    $0x1,%esi
    3145:	48 8d 3d 94 11 00 00 	lea    0x1194(%rip),%rdi        # 42e0 <permutations.1+0x160>
    314c:	e8 0f df ff ff       	call   1060 <fwrite@plt>
    3151:	b8 02 00 00 00       	mov    $0x2,%eax
    3156:	48 83 c4 78          	add    $0x78,%rsp
    315a:	5b                   	pop    %rbx
    315b:	5d                   	pop    %rbp
    315c:	41 5c                	pop    %r12
    315e:	41 5d                	pop    %r13
    3160:	41 5e                	pop    %r14
    3162:	41 5f                	pop    %r15
    3164:	c3                   	ret
    3165:	0f 1f 00             	nopl   (%rax)
    3168:	41 bd 01 00 00 00    	mov    $0x1,%r13d
    316e:	e9 60 fa ff ff       	jmp    2bd3 <probe_feature_main+0x23>
    3173:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
    3178:	48 8b 0d c1 2e 00 00 	mov    0x2ec1(%rip),%rcx        # 6040 <stderr@GLIBC_2.2.5>
    317f:	ba 6a 00 00 00       	mov    $0x6a,%edx
    3184:	be 01 00 00 00       	mov    $0x1,%esi
    3189:	48 8d 3d e0 10 00 00 	lea    0x10e0(%rip),%rdi        # 4270 <permutations.1+0xf0>
    3190:	e8 cb de ff ff       	call   1060 <fwrite@plt>
    3195:	b8 02 00 00 00       	mov    $0x2,%eax
    319a:	eb ba                	jmp    3156 <probe_feature_main+0x5a6>
    319c:	0f 1f 40 00          	nopl   0x0(%rax)
    31a0:	4c 8d 25 7b 0e 00 00 	lea    0xe7b(%rip),%r12        # 4022 <_IO_stdin_used+0x22>
    31a7:	e9 4a ff ff ff       	jmp    30f6 <probe_feature_main+0x546>
    31ac:	0f 1f 40 00          	nopl   0x0(%rax)
    31b0:	48 89 ea             	mov    %rbp,%rdx
    31b3:	48 8d 35 18 0f 00 00 	lea    0xf18(%rip),%rsi        # 40d2 <_IO_stdin_used+0xd2>
    31ba:	48 89 df             	mov    %rbx,%rdi
    31bd:	31 c0                	xor    %eax,%eax
    31bf:	e8 6c de ff ff       	call   1030 <printf@plt>
    31c4:	e9 41 ff ff ff       	jmp    310a <probe_feature_main+0x55a>
    31c9:	44 89 e0             	mov    %r12d,%eax
    31cc:	83 f0 01             	xor    $0x1,%eax
    31cf:	eb 85                	jmp    3156 <probe_feature_main+0x5a6>

Disassembly of section .fini:

00000000000031d4 <_fini>:
    31d4:	48 83 ec 08          	sub    $0x8,%rsp
    31d8:	48 83 c4 08          	add    $0x8,%rsp
    31dc:	c3                   	ret
