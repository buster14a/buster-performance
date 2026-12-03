
changed.o:     file format elf64-x86-64


Disassembly of section .text:

000000000000e390 <sqlite3GetVarint>:
    e390:	80 3f 00             	cmp    BYTE PTR [rdi],0x0
    e393:	7c 0c                	jl     e3a1 <sqlite3GetVarint+0x11>
    e395:	0f b6 07             	movzx  eax,BYTE PTR [rdi]
    e398:	48 89 06             	mov    QWORD PTR [rsi],rax
    e39b:	b8 01 00 00 00       	mov    eax,0x1
    e3a0:	c3                   	ret
    e3a1:	80 7f 01 00          	cmp    BYTE PTR [rdi+0x1],0x0
    e3a5:	7c 18                	jl     e3bf <sqlite3GetVarint+0x2f>
    e3a7:	0f b6 07             	movzx  eax,BYTE PTR [rdi]
    e3aa:	83 e0 7f             	and    eax,0x7f
    e3ad:	c1 e0 07             	shl    eax,0x7
    e3b0:	0f b6 4f 01          	movzx  ecx,BYTE PTR [rdi+0x1]
    e3b4:	0b c1                	or     eax,ecx
    e3b6:	48 89 06             	mov    QWORD PTR [rsi],rax
    e3b9:	b8 02 00 00 00       	mov    eax,0x2
    e3be:	c3                   	ret
    e3bf:	0f b6 07             	movzx  eax,BYTE PTR [rdi]
    e3c2:	c1 e0 0e             	shl    eax,0xe
    e3c5:	0f b6 4f 01          	movzx  ecx,BYTE PTR [rdi+0x1]
    e3c9:	48 8d 57 02          	lea    rdx,[rdi+0x2]
    e3cd:	44 0f b6 47 02       	movzx  r8d,BYTE PTR [rdi+0x2]
    e3d2:	41 0b c0             	or     eax,r8d
    e3d5:	a8 80                	test   al,0x80
    e3d7:	75 16                	jne    e3ef <sqlite3GetVarint+0x5f>
    e3d9:	25 7f c0 1f 00       	and    eax,0x1fc07f
    e3de:	83 e1 7f             	and    ecx,0x7f
    e3e1:	c1 e1 07             	shl    ecx,0x7
    e3e4:	0b c1                	or     eax,ecx
    e3e6:	48 89 06             	mov    QWORD PTR [rsi],rax
    e3e9:	b8 03 00 00 00       	mov    eax,0x3
    e3ee:	c3                   	ret
    e3ef:	25 7f c0 1f 00       	and    eax,0x1fc07f
    e3f4:	4c 8d 42 01          	lea    r8,[rdx+0x1]
    e3f8:	c1 e1 0e             	shl    ecx,0xe
    e3fb:	0f b6 7f 03          	movzx  edi,BYTE PTR [rdi+0x3]
    e3ff:	0b cf                	or     ecx,edi
    e401:	f6 c1 80             	test   cl,0x80
    e404:	75 14                	jne    e41a <sqlite3GetVarint+0x8a>
    e406:	81 e1 7f c0 1f 00    	and    ecx,0x1fc07f
    e40c:	c1 e0 07             	shl    eax,0x7
    e40f:	0b c1                	or     eax,ecx
    e411:	48 89 06             	mov    QWORD PTR [rsi],rax
    e414:	b8 04 00 00 00       	mov    eax,0x4
    e419:	c3                   	ret
    e41a:	81 e1 7f c0 1f 00    	and    ecx,0x1fc07f
    e420:	49 8d 78 01          	lea    rdi,[r8+0x1]
    e424:	44 8b c8             	mov    r9d,eax
    e427:	41 c1 e1 0e          	shl    r9d,0xe
    e42b:	0f b6 52 02          	movzx  edx,BYTE PTR [rdx+0x2]
    e42f:	44 0b ca             	or     r9d,edx
    e432:	41 f6 c1 80          	test   r9b,0x80
    e436:	75 19                	jne    e451 <sqlite3GetVarint+0xc1>
    e438:	c1 e1 07             	shl    ecx,0x7
    e43b:	44 0b c9             	or     r9d,ecx
    e43e:	c1 e8 12             	shr    eax,0x12
    e441:	48 c1 e0 20          	shl    rax,0x20
    e445:	49 0b c1             	or     rax,r9
    e448:	48 89 06             	mov    QWORD PTR [rsi],rax
    e44b:	b8 05 00 00 00       	mov    eax,0x5
    e450:	c3                   	ret
    e451:	c1 e0 07             	shl    eax,0x7
    e454:	0b c1                	or     eax,ecx
    e456:	48 8d 57 01          	lea    rdx,[rdi+0x1]
    e45a:	c1 e1 0e             	shl    ecx,0xe
    e45d:	45 0f b6 40 02       	movzx  r8d,BYTE PTR [r8+0x2]
    e462:	41 0b c8             	or     ecx,r8d
    e465:	f6 c1 80             	test   cl,0x80
    e468:	75 21                	jne    e48b <sqlite3GetVarint+0xfb>
    e46a:	41 81 e1 7f c0 1f 00 	and    r9d,0x1fc07f
    e471:	41 c1 e1 07          	shl    r9d,0x7
    e475:	44 0b c9             	or     r9d,ecx
    e478:	c1 e8 12             	shr    eax,0x12
    e47b:	48 c1 e0 20          	shl    rax,0x20
    e47f:	49 0b c1             	or     rax,r9
    e482:	48 89 06             	mov    QWORD PTR [rsi],rax
    e485:	b8 06 00 00 00       	mov    eax,0x6
    e48a:	c3                   	ret
    e48b:	4c 8d 42 01          	lea    r8,[rdx+0x1]
    e48f:	41 c1 e1 0e          	shl    r9d,0xe
    e493:	0f b6 7f 02          	movzx  edi,BYTE PTR [rdi+0x2]
    e497:	44 0b cf             	or     r9d,edi
    e49a:	41 f6 c1 80          	test   r9b,0x80
    e49e:	75 26                	jne    e4c6 <sqlite3GetVarint+0x136>
    e4a0:	41 81 e1 7f c0 1f f0 	and    r9d,0xf01fc07f
    e4a7:	81 e1 7f c0 1f 00    	and    ecx,0x1fc07f
    e4ad:	c1 e1 07             	shl    ecx,0x7
    e4b0:	44 0b c9             	or     r9d,ecx
    e4b3:	c1 e8 0b             	shr    eax,0xb
    e4b6:	48 c1 e0 20          	shl    rax,0x20
    e4ba:	49 0b c1             	or     rax,r9
    e4bd:	48 89 06             	mov    QWORD PTR [rsi],rax
    e4c0:	b8 07 00 00 00       	mov    eax,0x7
    e4c5:	c3                   	ret
    e4c6:	41 81 e1 7f c0 1f 00 	and    r9d,0x1fc07f
    e4cd:	49 8d 78 01          	lea    rdi,[r8+0x1]
    e4d1:	c1 e1 0e             	shl    ecx,0xe
    e4d4:	0f b6 52 02          	movzx  edx,BYTE PTR [rdx+0x2]
    e4d8:	0b ca                	or     ecx,edx
    e4da:	f6 c1 80             	test   cl,0x80
    e4dd:	75 20                	jne    e4ff <sqlite3GetVarint+0x16f>
    e4df:	81 e1 7f c0 1f f0    	and    ecx,0xf01fc07f
    e4e5:	41 c1 e1 07          	shl    r9d,0x7
    e4e9:	44 0b c9             	or     r9d,ecx
    e4ec:	c1 e8 04             	shr    eax,0x4
    e4ef:	48 c1 e0 20          	shl    rax,0x20
    e4f3:	49 0b c1             	or     rax,r9
    e4f6:	48 89 06             	mov    QWORD PTR [rsi],rax
    e4f9:	b8 08 00 00 00       	mov    eax,0x8
    e4fe:	c3                   	ret
    e4ff:	41 c1 e1 0f          	shl    r9d,0xf
    e503:	41 0f b6 50 02       	movzx  edx,BYTE PTR [r8+0x2]
    e508:	44 0b ca             	or     r9d,edx
    e50b:	81 e1 7f c0 1f 00    	and    ecx,0x1fc07f
    e511:	c1 e1 08             	shl    ecx,0x8
    e514:	44 0b c9             	or     r9d,ecx
    e517:	c1 e0 04             	shl    eax,0x4
    e51a:	0f b6 4f fd          	movzx  ecx,BYTE PTR [rdi-0x3]
    e51e:	83 e1 7f             	and    ecx,0x7f
    e521:	c1 e9 03             	shr    ecx,0x3
    e524:	0b c1                	or     eax,ecx
    e526:	48 c1 e0 20          	shl    rax,0x20
    e52a:	49 0b c1             	or     rax,r9
    e52d:	48 89 06             	mov    QWORD PTR [rsi],rax
    e530:	b8 09 00 00 00       	mov    eax,0x9
    e535:	c3                   	ret
