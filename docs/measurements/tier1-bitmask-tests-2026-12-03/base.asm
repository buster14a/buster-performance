
base.o:     file format elf64-x86-64


Disassembly of section .text:

000000000000e580 <sqlite3GetVarint>:
    e580:	80 3f 00             	cmp    BYTE PTR [rdi],0x0
    e583:	7c 0c                	jl     e591 <sqlite3GetVarint+0x11>
    e585:	0f b6 07             	movzx  eax,BYTE PTR [rdi]
    e588:	48 89 06             	mov    QWORD PTR [rsi],rax
    e58b:	b8 01 00 00 00       	mov    eax,0x1
    e590:	c3                   	ret
    e591:	80 7f 01 00          	cmp    BYTE PTR [rdi+0x1],0x0
    e595:	7c 18                	jl     e5af <sqlite3GetVarint+0x2f>
    e597:	0f b6 07             	movzx  eax,BYTE PTR [rdi]
    e59a:	83 e0 7f             	and    eax,0x7f
    e59d:	c1 e0 07             	shl    eax,0x7
    e5a0:	0f b6 4f 01          	movzx  ecx,BYTE PTR [rdi+0x1]
    e5a4:	0b c1                	or     eax,ecx
    e5a6:	48 89 06             	mov    QWORD PTR [rsi],rax
    e5a9:	b8 02 00 00 00       	mov    eax,0x2
    e5ae:	c3                   	ret
    e5af:	0f b6 07             	movzx  eax,BYTE PTR [rdi]
    e5b2:	c1 e0 0e             	shl    eax,0xe
    e5b5:	0f b6 4f 01          	movzx  ecx,BYTE PTR [rdi+0x1]
    e5b9:	48 8d 57 02          	lea    rdx,[rdi+0x2]
    e5bd:	44 0f b6 47 02       	movzx  r8d,BYTE PTR [rdi+0x2]
    e5c2:	41 0b c0             	or     eax,r8d
    e5c5:	44 8b c0             	mov    r8d,eax
    e5c8:	41 81 e0 80 00 00 00 	and    r8d,0x80
    e5cf:	45 85 c0             	test   r8d,r8d
    e5d2:	75 16                	jne    e5ea <sqlite3GetVarint+0x6a>
    e5d4:	25 7f c0 1f 00       	and    eax,0x1fc07f
    e5d9:	83 e1 7f             	and    ecx,0x7f
    e5dc:	c1 e1 07             	shl    ecx,0x7
    e5df:	0b c1                	or     eax,ecx
    e5e1:	48 89 06             	mov    QWORD PTR [rsi],rax
    e5e4:	b8 03 00 00 00       	mov    eax,0x3
    e5e9:	c3                   	ret
    e5ea:	25 7f c0 1f 00       	and    eax,0x1fc07f
    e5ef:	4c 8d 42 01          	lea    r8,[rdx+0x1]
    e5f3:	c1 e1 0e             	shl    ecx,0xe
    e5f6:	0f b6 7f 03          	movzx  edi,BYTE PTR [rdi+0x3]
    e5fa:	0b cf                	or     ecx,edi
    e5fc:	8b f9                	mov    edi,ecx
    e5fe:	81 e7 80 00 00 00    	and    edi,0x80
    e604:	85 ff                	test   edi,edi
    e606:	75 14                	jne    e61c <sqlite3GetVarint+0x9c>
    e608:	81 e1 7f c0 1f 00    	and    ecx,0x1fc07f
    e60e:	c1 e0 07             	shl    eax,0x7
    e611:	0b c1                	or     eax,ecx
    e613:	48 89 06             	mov    QWORD PTR [rsi],rax
    e616:	b8 04 00 00 00       	mov    eax,0x4
    e61b:	c3                   	ret
    e61c:	81 e1 7f c0 1f 00    	and    ecx,0x1fc07f
    e622:	49 8d 78 01          	lea    rdi,[r8+0x1]
    e626:	44 8b c8             	mov    r9d,eax
    e629:	41 c1 e1 0e          	shl    r9d,0xe
    e62d:	0f b6 52 02          	movzx  edx,BYTE PTR [rdx+0x2]
    e631:	44 0b ca             	or     r9d,edx
    e634:	41 8b d1             	mov    edx,r9d
    e637:	81 e2 80 00 00 00    	and    edx,0x80
    e63d:	85 d2                	test   edx,edx
    e63f:	75 19                	jne    e65a <sqlite3GetVarint+0xda>
    e641:	c1 e1 07             	shl    ecx,0x7
    e644:	44 0b c9             	or     r9d,ecx
    e647:	c1 e8 12             	shr    eax,0x12
    e64a:	48 c1 e0 20          	shl    rax,0x20
    e64e:	49 0b c1             	or     rax,r9
    e651:	48 89 06             	mov    QWORD PTR [rsi],rax
    e654:	b8 05 00 00 00       	mov    eax,0x5
    e659:	c3                   	ret
    e65a:	c1 e0 07             	shl    eax,0x7
    e65d:	0b c1                	or     eax,ecx
    e65f:	48 8d 57 01          	lea    rdx,[rdi+0x1]
    e663:	c1 e1 0e             	shl    ecx,0xe
    e666:	45 0f b6 40 02       	movzx  r8d,BYTE PTR [r8+0x2]
    e66b:	41 0b c8             	or     ecx,r8d
    e66e:	44 8b c1             	mov    r8d,ecx
    e671:	41 81 e0 80 00 00 00 	and    r8d,0x80
    e678:	45 85 c0             	test   r8d,r8d
    e67b:	75 21                	jne    e69e <sqlite3GetVarint+0x11e>
    e67d:	41 81 e1 7f c0 1f 00 	and    r9d,0x1fc07f
    e684:	41 c1 e1 07          	shl    r9d,0x7
    e688:	44 0b c9             	or     r9d,ecx
    e68b:	c1 e8 12             	shr    eax,0x12
    e68e:	48 c1 e0 20          	shl    rax,0x20
    e692:	49 0b c1             	or     rax,r9
    e695:	48 89 06             	mov    QWORD PTR [rsi],rax
    e698:	b8 06 00 00 00       	mov    eax,0x6
    e69d:	c3                   	ret
    e69e:	4c 8d 42 01          	lea    r8,[rdx+0x1]
    e6a2:	41 c1 e1 0e          	shl    r9d,0xe
    e6a6:	0f b6 7f 02          	movzx  edi,BYTE PTR [rdi+0x2]
    e6aa:	44 0b cf             	or     r9d,edi
    e6ad:	41 8b f9             	mov    edi,r9d
    e6b0:	81 e7 80 00 00 00    	and    edi,0x80
    e6b6:	85 ff                	test   edi,edi
    e6b8:	75 26                	jne    e6e0 <sqlite3GetVarint+0x160>
    e6ba:	41 81 e1 7f c0 1f f0 	and    r9d,0xf01fc07f
    e6c1:	81 e1 7f c0 1f 00    	and    ecx,0x1fc07f
    e6c7:	c1 e1 07             	shl    ecx,0x7
    e6ca:	44 0b c9             	or     r9d,ecx
    e6cd:	c1 e8 0b             	shr    eax,0xb
    e6d0:	48 c1 e0 20          	shl    rax,0x20
    e6d4:	49 0b c1             	or     rax,r9
    e6d7:	48 89 06             	mov    QWORD PTR [rsi],rax
    e6da:	b8 07 00 00 00       	mov    eax,0x7
    e6df:	c3                   	ret
    e6e0:	41 81 e1 7f c0 1f 00 	and    r9d,0x1fc07f
    e6e7:	49 8d 78 01          	lea    rdi,[r8+0x1]
    e6eb:	c1 e1 0e             	shl    ecx,0xe
    e6ee:	0f b6 52 02          	movzx  edx,BYTE PTR [rdx+0x2]
    e6f2:	0b ca                	or     ecx,edx
    e6f4:	8b d1                	mov    edx,ecx
    e6f6:	81 e2 80 00 00 00    	and    edx,0x80
    e6fc:	85 d2                	test   edx,edx
    e6fe:	75 20                	jne    e720 <sqlite3GetVarint+0x1a0>
    e700:	81 e1 7f c0 1f f0    	and    ecx,0xf01fc07f
    e706:	41 c1 e1 07          	shl    r9d,0x7
    e70a:	44 0b c9             	or     r9d,ecx
    e70d:	c1 e8 04             	shr    eax,0x4
    e710:	48 c1 e0 20          	shl    rax,0x20
    e714:	49 0b c1             	or     rax,r9
    e717:	48 89 06             	mov    QWORD PTR [rsi],rax
    e71a:	b8 08 00 00 00       	mov    eax,0x8
    e71f:	c3                   	ret
    e720:	41 c1 e1 0f          	shl    r9d,0xf
    e724:	41 0f b6 50 02       	movzx  edx,BYTE PTR [r8+0x2]
    e729:	44 0b ca             	or     r9d,edx
    e72c:	81 e1 7f c0 1f 00    	and    ecx,0x1fc07f
    e732:	c1 e1 08             	shl    ecx,0x8
    e735:	44 0b c9             	or     r9d,ecx
    e738:	c1 e0 04             	shl    eax,0x4
    e73b:	0f b6 4f fd          	movzx  ecx,BYTE PTR [rdi-0x3]
    e73f:	83 e1 7f             	and    ecx,0x7f
    e742:	c1 e9 03             	shr    ecx,0x3
    e745:	0b c1                	or     eax,ecx
    e747:	48 c1 e0 20          	shl    rax,0x20
    e74b:	49 0b c1             	or     rax,r9
    e74e:	48 89 06             	mov    QWORD PTR [rsi],rax
    e751:	b8 09 00 00 00       	mov    eax,0x9
    e756:	c3                   	ret
