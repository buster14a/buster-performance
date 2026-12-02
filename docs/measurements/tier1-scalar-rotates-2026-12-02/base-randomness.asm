
base.o:     file format elf64-x86-64


Disassembly of section .text:

000000000000c5c0 <sqlite3_randomness>:
    c5c0:	53                   	push   rbx
    c5c1:	55                   	push   rbp
    c5c2:	41 54                	push   r12
    c5c4:	41 55                	push   r13
    c5c6:	41 56                	push   r14
    c5c8:	41 57                	push   r15
    c5ca:	48 83 ec 58          	sub    rsp,0x58
    c5ce:	48 89 74 24 40       	mov    QWORD PTR [rsp+0x40],rsi
    c5d3:	48 89 7c 24 48       	mov    QWORD PTR [rsp+0x48],rdi
    c5d8:	e8 00 00 00 00       	call   c5dd <sqlite3_randomness+0x1d>
    c5dd:	48 8b 74 24 40       	mov    rsi,QWORD PTR [rsp+0x40]
    c5e2:	48 8b 7c 24 48       	mov    rdi,QWORD PTR [rsp+0x48]
    c5e7:	85 c0                	test   eax,eax
    c5e9:	74 0f                	je     c5fa <sqlite3_randomness+0x3a>
    c5eb:	48 83 c4 58          	add    rsp,0x58
    c5ef:	41 5f                	pop    r15
    c5f1:	41 5e                	pop    r14
    c5f3:	41 5d                	pop    r13
    c5f5:	41 5c                	pop    r12
    c5f7:	5d                   	pop    rbp
    c5f8:	5b                   	pop    rbx
    c5f9:	c3                   	ret
    c5fa:	85 ff                	test   edi,edi
    c5fc:	7e 05                	jle    c603 <sqlite3_randomness+0x43>
    c5fe:	48 85 f6             	test   rsi,rsi
    c601:	75 19                	jne    c61c <sqlite3_randomness+0x5c>
    c603:	c7 05 00 00 00 00 00 	mov    DWORD PTR [rip+0x0],0x0        # c60d <sqlite3_randomness+0x4d>
    c60a:	00 00 00 
    c60d:	48 83 c4 58          	add    rsp,0x58
    c611:	41 5f                	pop    r15
    c613:	41 5e                	pop    r14
    c615:	41 5d                	pop    r13
    c617:	41 5c                	pop    r12
    c619:	5d                   	pop    rbp
    c61a:	5b                   	pop    rbx
    c61b:	c3                   	ret
    c61c:	48 8d 1d 00 00 00 00 	lea    rbx,[rip+0x0]        # c623 <sqlite3_randomness+0x63>
    c623:	83 3d 00 00 00 00 00 	cmp    DWORD PTR [rip+0x0],0x0        # c62a <sqlite3_randomness+0x6a>
    c62a:	0f 85 cb 00 00 00    	jne    c6fb <sqlite3_randomness+0x13b>
    c630:	31 c0                	xor    eax,eax
    c632:	48 8b f8             	mov    rdi,rax
    c635:	e8 00 00 00 00       	call   c63a <sqlite3_randomness+0x7a>
    c63a:	48 8b 0d 00 00 00 00 	mov    rcx,QWORD PTR [rip+0x0]        # c641 <sqlite3_randomness+0x81>
    c641:	48 89 0b             	mov    QWORD PTR [rbx],rcx
    c644:	48 8b 0d 00 00 00 00 	mov    rcx,QWORD PTR [rip+0x0]        # c64b <sqlite3_randomness+0x8b>
    c64b:	48 89 4b 08          	mov    QWORD PTR [rbx+0x8],rcx
    c64f:	48 8b 74 24 40       	mov    rsi,QWORD PTR [rsp+0x40]
    c654:	48 8b 7c 24 48       	mov    rdi,QWORD PTR [rsp+0x48]
    c659:	48 85 c0             	test   rax,rax
    c65c:	75 22                	jne    c680 <sqlite3_randomness+0xc0>
    c65e:	48 8d 43 10          	lea    rax,[rbx+0x10]
    c662:	31 c9                	xor    ecx,ecx
    c664:	ba 2c 00 00 00       	mov    edx,0x2c
    c669:	48 8b f8             	mov    rdi,rax
    c66c:	48 8b f1             	mov    rsi,rcx
    c66f:	e8 00 00 00 00       	call   c674 <sqlite3_randomness+0xb4>
    c674:	48 8b 74 24 40       	mov    rsi,QWORD PTR [rsp+0x40]
    c679:	48 8b 7c 24 48       	mov    rdi,QWORD PTR [rsp+0x48]
    c67e:	eb 61                	jmp    c6e1 <sqlite3_randomness+0x121>
    c680:	b9 2c 00 00 00       	mov    ecx,0x2c
    c685:	48 8d 6b 10          	lea    rbp,[rbx+0x10]
    c689:	83 3d 00 00 00 00 00 	cmp    DWORD PTR [rip+0x0],0x0        # c690 <sqlite3_randomness+0xd0>
    c690:	74 35                	je     c6c7 <sqlite3_randomness+0x107>
    c692:	31 c0                	xor    eax,eax
    c694:	ba 2c 00 00 00       	mov    edx,0x2c
    c699:	48 8b fd             	mov    rdi,rbp
    c69c:	48 8b f0             	mov    rsi,rax
    c69f:	e8 00 00 00 00       	call   c6a4 <sqlite3_randomness+0xe4>
    c6a4:	48 8d 05 00 00 00 00 	lea    rax,[rip+0x0]        # c6ab <sqlite3_randomness+0xeb>
    c6ab:	ba 04 00 00 00       	mov    edx,0x4
    c6b0:	48 8b fd             	mov    rdi,rbp
    c6b3:	48 8b f0             	mov    rsi,rax
    c6b6:	e8 00 00 00 00       	call   c6bb <sqlite3_randomness+0xfb>
    c6bb:	48 8b 74 24 40       	mov    rsi,QWORD PTR [rsp+0x40]
    c6c0:	48 8b 7c 24 48       	mov    rdi,QWORD PTR [rsp+0x48]
    c6c5:	eb 1a                	jmp    c6e1 <sqlite3_randomness+0x121>
    c6c7:	4c 8b 50 68          	mov    r10,QWORD PTR [rax+0x68]
    c6cb:	48 8b f8             	mov    rdi,rax
    c6ce:	48 8b f1             	mov    rsi,rcx
    c6d1:	48 8b d5             	mov    rdx,rbp
    c6d4:	41 ff d2             	call   r10
    c6d7:	48 8b 74 24 40       	mov    rsi,QWORD PTR [rsp+0x40]
    c6dc:	48 8b 7c 24 48       	mov    rdi,QWORD PTR [rsp+0x48]
    c6e1:	8b 05 00 00 00 00    	mov    eax,DWORD PTR [rip+0x0]        # c6e7 <sqlite3_randomness+0x127>
    c6e7:	89 43 3c             	mov    DWORD PTR [rbx+0x3c],eax
    c6ea:	c7 05 00 00 00 00 00 	mov    DWORD PTR [rip+0x0],0x0        # c6f4 <sqlite3_randomness+0x134>
    c6f1:	00 00 00 
    c6f4:	c6 05 00 00 00 00 00 	mov    BYTE PTR [rip+0x0],0x0        # c6fb <sqlite3_randomness+0x13b>
    c6fb:	48 8b ef             	mov    rbp,rdi
    c6fe:	4c 8b e6             	mov    r12,rsi
    c701:	e9 5f 06 00 00       	jmp    cd65 <sqlite3_randomness+0x7a5>
    c706:	80 3d 00 00 00 00 00 	cmp    BYTE PTR [rip+0x0],0x0        # c70d <sqlite3_randomness+0x14d>
    c70d:	76 26                	jbe    c735 <sqlite3_randomness+0x175>
    c70f:	48 8d 73 40          	lea    rsi,[rbx+0x40]
    c713:	0f b6 15 00 00 00 00 	movzx  edx,BYTE PTR [rip+0x0]        # c71a <sqlite3_randomness+0x15a>
    c71a:	49 8b fc             	mov    rdi,r12
    c71d:	e8 00 00 00 00       	call   c722 <sqlite3_randomness+0x162>
    c722:	0f b6 05 00 00 00 00 	movzx  eax,BYTE PTR [rip+0x0]        # c729 <sqlite3_randomness+0x169>
    c729:	2b e8                	sub    ebp,eax
    c72b:	0f b6 05 00 00 00 00 	movzx  eax,BYTE PTR [rip+0x0]        # c732 <sqlite3_randomness+0x172>
    c732:	4c 03 e0             	add    r12,rax
    c735:	8b 43 30             	mov    eax,DWORD PTR [rbx+0x30]
    c738:	83 c0 01             	add    eax,0x1
    c73b:	89 43 30             	mov    DWORD PTR [rbx+0x30],eax
    c73e:	4c 8d 6b 40          	lea    r13,[rbx+0x40]
    c742:	4c 8d 35 00 00 00 00 	lea    r14,[rip+0x0]        # c749 <sqlite3_randomness+0x189>
    c749:	4c 8d 3c 24          	lea    r15,[rsp]
    c74d:	49 8b ff             	mov    rdi,r15
    c750:	ba 40 00 00 00       	mov    edx,0x40
    c755:	49 8b f6             	mov    rsi,r14
    c758:	e8 00 00 00 00       	call   c75d <sqlite3_randomness+0x19d>
    c75d:	31 c0                	xor    eax,eax
    c75f:	e9 77 05 00 00       	jmp    ccdb <sqlite3_randomness+0x71b>
    c764:	41 8b 0f             	mov    ecx,DWORD PTR [r15]
    c767:	41 03 4f 10          	add    ecx,DWORD PTR [r15+0x10]
    c76b:	41 89 0f             	mov    DWORD PTR [r15],ecx
    c76e:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    c772:	41 33 0f             	xor    ecx,DWORD PTR [r15]
    c775:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    c779:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    c77d:	c1 e1 10             	shl    ecx,0x10
    c780:	41 8b 57 30          	mov    edx,DWORD PTR [r15+0x30]
    c784:	c1 ea 10             	shr    edx,0x10
    c787:	0b ca                	or     ecx,edx
    c789:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    c78d:	41 8b 4f 20          	mov    ecx,DWORD PTR [r15+0x20]
    c791:	41 03 4f 30          	add    ecx,DWORD PTR [r15+0x30]
    c795:	41 89 4f 20          	mov    DWORD PTR [r15+0x20],ecx
    c799:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    c79d:	41 33 4f 20          	xor    ecx,DWORD PTR [r15+0x20]
    c7a1:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    c7a5:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    c7a9:	c1 e1 0c             	shl    ecx,0xc
    c7ac:	41 8b 57 10          	mov    edx,DWORD PTR [r15+0x10]
    c7b0:	c1 ea 14             	shr    edx,0x14
    c7b3:	0b ca                	or     ecx,edx
    c7b5:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    c7b9:	41 8b 0f             	mov    ecx,DWORD PTR [r15]
    c7bc:	41 03 4f 10          	add    ecx,DWORD PTR [r15+0x10]
    c7c0:	41 89 0f             	mov    DWORD PTR [r15],ecx
    c7c3:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    c7c7:	41 33 0f             	xor    ecx,DWORD PTR [r15]
    c7ca:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    c7ce:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    c7d2:	c1 e1 08             	shl    ecx,0x8
    c7d5:	41 8b 57 30          	mov    edx,DWORD PTR [r15+0x30]
    c7d9:	c1 ea 18             	shr    edx,0x18
    c7dc:	0b ca                	or     ecx,edx
    c7de:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    c7e2:	41 8b 4f 20          	mov    ecx,DWORD PTR [r15+0x20]
    c7e6:	41 03 4f 30          	add    ecx,DWORD PTR [r15+0x30]
    c7ea:	41 89 4f 20          	mov    DWORD PTR [r15+0x20],ecx
    c7ee:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    c7f2:	41 33 4f 20          	xor    ecx,DWORD PTR [r15+0x20]
    c7f6:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    c7fa:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    c7fe:	c1 e1 07             	shl    ecx,0x7
    c801:	41 8b 57 10          	mov    edx,DWORD PTR [r15+0x10]
    c805:	c1 ea 19             	shr    edx,0x19
    c808:	0b ca                	or     ecx,edx
    c80a:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    c80e:	41 8b 4f 04          	mov    ecx,DWORD PTR [r15+0x4]
    c812:	41 03 4f 14          	add    ecx,DWORD PTR [r15+0x14]
    c816:	41 89 4f 04          	mov    DWORD PTR [r15+0x4],ecx
    c81a:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    c81e:	41 33 4f 04          	xor    ecx,DWORD PTR [r15+0x4]
    c822:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    c826:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    c82a:	c1 e1 10             	shl    ecx,0x10
    c82d:	41 8b 57 34          	mov    edx,DWORD PTR [r15+0x34]
    c831:	c1 ea 10             	shr    edx,0x10
    c834:	0b ca                	or     ecx,edx
    c836:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    c83a:	41 8b 4f 24          	mov    ecx,DWORD PTR [r15+0x24]
    c83e:	41 03 4f 34          	add    ecx,DWORD PTR [r15+0x34]
    c842:	41 89 4f 24          	mov    DWORD PTR [r15+0x24],ecx
    c846:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    c84a:	41 33 4f 24          	xor    ecx,DWORD PTR [r15+0x24]
    c84e:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    c852:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    c856:	c1 e1 0c             	shl    ecx,0xc
    c859:	41 8b 57 14          	mov    edx,DWORD PTR [r15+0x14]
    c85d:	c1 ea 14             	shr    edx,0x14
    c860:	0b ca                	or     ecx,edx
    c862:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    c866:	41 8b 4f 04          	mov    ecx,DWORD PTR [r15+0x4]
    c86a:	41 03 4f 14          	add    ecx,DWORD PTR [r15+0x14]
    c86e:	41 89 4f 04          	mov    DWORD PTR [r15+0x4],ecx
    c872:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    c876:	41 33 4f 04          	xor    ecx,DWORD PTR [r15+0x4]
    c87a:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    c87e:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    c882:	c1 e1 08             	shl    ecx,0x8
    c885:	41 8b 57 34          	mov    edx,DWORD PTR [r15+0x34]
    c889:	c1 ea 18             	shr    edx,0x18
    c88c:	0b ca                	or     ecx,edx
    c88e:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    c892:	41 8b 4f 24          	mov    ecx,DWORD PTR [r15+0x24]
    c896:	41 03 4f 34          	add    ecx,DWORD PTR [r15+0x34]
    c89a:	41 89 4f 24          	mov    DWORD PTR [r15+0x24],ecx
    c89e:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    c8a2:	41 33 4f 24          	xor    ecx,DWORD PTR [r15+0x24]
    c8a6:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    c8aa:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    c8ae:	c1 e1 07             	shl    ecx,0x7
    c8b1:	41 8b 57 14          	mov    edx,DWORD PTR [r15+0x14]
    c8b5:	c1 ea 19             	shr    edx,0x19
    c8b8:	0b ca                	or     ecx,edx
    c8ba:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    c8be:	41 8b 4f 08          	mov    ecx,DWORD PTR [r15+0x8]
    c8c2:	41 03 4f 18          	add    ecx,DWORD PTR [r15+0x18]
    c8c6:	41 89 4f 08          	mov    DWORD PTR [r15+0x8],ecx
    c8ca:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    c8ce:	41 33 4f 08          	xor    ecx,DWORD PTR [r15+0x8]
    c8d2:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    c8d6:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    c8da:	c1 e1 10             	shl    ecx,0x10
    c8dd:	41 8b 57 38          	mov    edx,DWORD PTR [r15+0x38]
    c8e1:	c1 ea 10             	shr    edx,0x10
    c8e4:	0b ca                	or     ecx,edx
    c8e6:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    c8ea:	41 8b 4f 28          	mov    ecx,DWORD PTR [r15+0x28]
    c8ee:	41 03 4f 38          	add    ecx,DWORD PTR [r15+0x38]
    c8f2:	41 89 4f 28          	mov    DWORD PTR [r15+0x28],ecx
    c8f6:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    c8fa:	41 33 4f 28          	xor    ecx,DWORD PTR [r15+0x28]
    c8fe:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    c902:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    c906:	c1 e1 0c             	shl    ecx,0xc
    c909:	41 8b 57 18          	mov    edx,DWORD PTR [r15+0x18]
    c90d:	c1 ea 14             	shr    edx,0x14
    c910:	0b ca                	or     ecx,edx
    c912:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    c916:	41 8b 4f 08          	mov    ecx,DWORD PTR [r15+0x8]
    c91a:	41 03 4f 18          	add    ecx,DWORD PTR [r15+0x18]
    c91e:	41 89 4f 08          	mov    DWORD PTR [r15+0x8],ecx
    c922:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    c926:	41 33 4f 08          	xor    ecx,DWORD PTR [r15+0x8]
    c92a:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    c92e:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    c932:	c1 e1 08             	shl    ecx,0x8
    c935:	41 8b 57 38          	mov    edx,DWORD PTR [r15+0x38]
    c939:	c1 ea 18             	shr    edx,0x18
    c93c:	0b ca                	or     ecx,edx
    c93e:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    c942:	41 8b 4f 28          	mov    ecx,DWORD PTR [r15+0x28]
    c946:	41 03 4f 38          	add    ecx,DWORD PTR [r15+0x38]
    c94a:	41 89 4f 28          	mov    DWORD PTR [r15+0x28],ecx
    c94e:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    c952:	41 33 4f 28          	xor    ecx,DWORD PTR [r15+0x28]
    c956:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    c95a:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    c95e:	c1 e1 07             	shl    ecx,0x7
    c961:	41 8b 57 18          	mov    edx,DWORD PTR [r15+0x18]
    c965:	c1 ea 19             	shr    edx,0x19
    c968:	0b ca                	or     ecx,edx
    c96a:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    c96e:	41 8b 4f 0c          	mov    ecx,DWORD PTR [r15+0xc]
    c972:	41 03 4f 1c          	add    ecx,DWORD PTR [r15+0x1c]
    c976:	41 89 4f 0c          	mov    DWORD PTR [r15+0xc],ecx
    c97a:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    c97e:	41 33 4f 0c          	xor    ecx,DWORD PTR [r15+0xc]
    c982:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    c986:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    c98a:	c1 e1 10             	shl    ecx,0x10
    c98d:	41 8b 57 3c          	mov    edx,DWORD PTR [r15+0x3c]
    c991:	c1 ea 10             	shr    edx,0x10
    c994:	0b ca                	or     ecx,edx
    c996:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    c99a:	41 8b 4f 2c          	mov    ecx,DWORD PTR [r15+0x2c]
    c99e:	41 03 4f 3c          	add    ecx,DWORD PTR [r15+0x3c]
    c9a2:	41 89 4f 2c          	mov    DWORD PTR [r15+0x2c],ecx
    c9a6:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    c9aa:	41 33 4f 2c          	xor    ecx,DWORD PTR [r15+0x2c]
    c9ae:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    c9b2:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    c9b6:	c1 e1 0c             	shl    ecx,0xc
    c9b9:	41 8b 57 1c          	mov    edx,DWORD PTR [r15+0x1c]
    c9bd:	c1 ea 14             	shr    edx,0x14
    c9c0:	0b ca                	or     ecx,edx
    c9c2:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    c9c6:	41 8b 4f 0c          	mov    ecx,DWORD PTR [r15+0xc]
    c9ca:	41 03 4f 1c          	add    ecx,DWORD PTR [r15+0x1c]
    c9ce:	41 89 4f 0c          	mov    DWORD PTR [r15+0xc],ecx
    c9d2:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    c9d6:	41 33 4f 0c          	xor    ecx,DWORD PTR [r15+0xc]
    c9da:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    c9de:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    c9e2:	c1 e1 08             	shl    ecx,0x8
    c9e5:	41 8b 57 3c          	mov    edx,DWORD PTR [r15+0x3c]
    c9e9:	c1 ea 18             	shr    edx,0x18
    c9ec:	0b ca                	or     ecx,edx
    c9ee:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    c9f2:	41 8b 4f 2c          	mov    ecx,DWORD PTR [r15+0x2c]
    c9f6:	41 03 4f 3c          	add    ecx,DWORD PTR [r15+0x3c]
    c9fa:	41 89 4f 2c          	mov    DWORD PTR [r15+0x2c],ecx
    c9fe:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    ca02:	41 33 4f 2c          	xor    ecx,DWORD PTR [r15+0x2c]
    ca06:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    ca0a:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    ca0e:	c1 e1 07             	shl    ecx,0x7
    ca11:	41 8b 57 1c          	mov    edx,DWORD PTR [r15+0x1c]
    ca15:	c1 ea 19             	shr    edx,0x19
    ca18:	0b ca                	or     ecx,edx
    ca1a:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    ca1e:	41 8b 0f             	mov    ecx,DWORD PTR [r15]
    ca21:	41 03 4f 14          	add    ecx,DWORD PTR [r15+0x14]
    ca25:	41 89 0f             	mov    DWORD PTR [r15],ecx
    ca28:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    ca2c:	41 33 0f             	xor    ecx,DWORD PTR [r15]
    ca2f:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    ca33:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    ca37:	c1 e1 10             	shl    ecx,0x10
    ca3a:	41 8b 57 3c          	mov    edx,DWORD PTR [r15+0x3c]
    ca3e:	c1 ea 10             	shr    edx,0x10
    ca41:	0b ca                	or     ecx,edx
    ca43:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    ca47:	41 8b 4f 28          	mov    ecx,DWORD PTR [r15+0x28]
    ca4b:	41 03 4f 3c          	add    ecx,DWORD PTR [r15+0x3c]
    ca4f:	41 89 4f 28          	mov    DWORD PTR [r15+0x28],ecx
    ca53:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    ca57:	41 33 4f 28          	xor    ecx,DWORD PTR [r15+0x28]
    ca5b:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    ca5f:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    ca63:	c1 e1 0c             	shl    ecx,0xc
    ca66:	41 8b 57 14          	mov    edx,DWORD PTR [r15+0x14]
    ca6a:	c1 ea 14             	shr    edx,0x14
    ca6d:	0b ca                	or     ecx,edx
    ca6f:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    ca73:	41 8b 0f             	mov    ecx,DWORD PTR [r15]
    ca76:	41 03 4f 14          	add    ecx,DWORD PTR [r15+0x14]
    ca7a:	41 89 0f             	mov    DWORD PTR [r15],ecx
    ca7d:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    ca81:	41 33 0f             	xor    ecx,DWORD PTR [r15]
    ca84:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    ca88:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    ca8c:	c1 e1 08             	shl    ecx,0x8
    ca8f:	41 8b 57 3c          	mov    edx,DWORD PTR [r15+0x3c]
    ca93:	c1 ea 18             	shr    edx,0x18
    ca96:	0b ca                	or     ecx,edx
    ca98:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    ca9c:	41 8b 4f 28          	mov    ecx,DWORD PTR [r15+0x28]
    caa0:	41 03 4f 3c          	add    ecx,DWORD PTR [r15+0x3c]
    caa4:	41 89 4f 28          	mov    DWORD PTR [r15+0x28],ecx
    caa8:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    caac:	41 33 4f 28          	xor    ecx,DWORD PTR [r15+0x28]
    cab0:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    cab4:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    cab8:	c1 e1 07             	shl    ecx,0x7
    cabb:	41 8b 57 14          	mov    edx,DWORD PTR [r15+0x14]
    cabf:	c1 ea 19             	shr    edx,0x19
    cac2:	0b ca                	or     ecx,edx
    cac4:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    cac8:	41 8b 4f 04          	mov    ecx,DWORD PTR [r15+0x4]
    cacc:	41 03 4f 18          	add    ecx,DWORD PTR [r15+0x18]
    cad0:	41 89 4f 04          	mov    DWORD PTR [r15+0x4],ecx
    cad4:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    cad8:	41 33 4f 04          	xor    ecx,DWORD PTR [r15+0x4]
    cadc:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    cae0:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    cae4:	c1 e1 10             	shl    ecx,0x10
    cae7:	41 8b 57 30          	mov    edx,DWORD PTR [r15+0x30]
    caeb:	c1 ea 10             	shr    edx,0x10
    caee:	0b ca                	or     ecx,edx
    caf0:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    caf4:	41 8b 4f 2c          	mov    ecx,DWORD PTR [r15+0x2c]
    caf8:	41 03 4f 30          	add    ecx,DWORD PTR [r15+0x30]
    cafc:	41 89 4f 2c          	mov    DWORD PTR [r15+0x2c],ecx
    cb00:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    cb04:	41 33 4f 2c          	xor    ecx,DWORD PTR [r15+0x2c]
    cb08:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    cb0c:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    cb10:	c1 e1 0c             	shl    ecx,0xc
    cb13:	41 8b 57 18          	mov    edx,DWORD PTR [r15+0x18]
    cb17:	c1 ea 14             	shr    edx,0x14
    cb1a:	0b ca                	or     ecx,edx
    cb1c:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    cb20:	41 8b 4f 04          	mov    ecx,DWORD PTR [r15+0x4]
    cb24:	41 03 4f 18          	add    ecx,DWORD PTR [r15+0x18]
    cb28:	41 89 4f 04          	mov    DWORD PTR [r15+0x4],ecx
    cb2c:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    cb30:	41 33 4f 04          	xor    ecx,DWORD PTR [r15+0x4]
    cb34:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    cb38:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    cb3c:	c1 e1 08             	shl    ecx,0x8
    cb3f:	41 8b 57 30          	mov    edx,DWORD PTR [r15+0x30]
    cb43:	c1 ea 18             	shr    edx,0x18
    cb46:	0b ca                	or     ecx,edx
    cb48:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    cb4c:	41 8b 4f 2c          	mov    ecx,DWORD PTR [r15+0x2c]
    cb50:	41 03 4f 30          	add    ecx,DWORD PTR [r15+0x30]
    cb54:	41 89 4f 2c          	mov    DWORD PTR [r15+0x2c],ecx
    cb58:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    cb5c:	41 33 4f 2c          	xor    ecx,DWORD PTR [r15+0x2c]
    cb60:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    cb64:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    cb68:	c1 e1 07             	shl    ecx,0x7
    cb6b:	41 8b 57 18          	mov    edx,DWORD PTR [r15+0x18]
    cb6f:	c1 ea 19             	shr    edx,0x19
    cb72:	0b ca                	or     ecx,edx
    cb74:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    cb78:	41 8b 4f 08          	mov    ecx,DWORD PTR [r15+0x8]
    cb7c:	41 03 4f 1c          	add    ecx,DWORD PTR [r15+0x1c]
    cb80:	41 89 4f 08          	mov    DWORD PTR [r15+0x8],ecx
    cb84:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    cb88:	41 33 4f 08          	xor    ecx,DWORD PTR [r15+0x8]
    cb8c:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    cb90:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    cb94:	c1 e1 10             	shl    ecx,0x10
    cb97:	41 8b 57 34          	mov    edx,DWORD PTR [r15+0x34]
    cb9b:	c1 ea 10             	shr    edx,0x10
    cb9e:	0b ca                	or     ecx,edx
    cba0:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    cba4:	41 8b 4f 20          	mov    ecx,DWORD PTR [r15+0x20]
    cba8:	41 03 4f 34          	add    ecx,DWORD PTR [r15+0x34]
    cbac:	41 89 4f 20          	mov    DWORD PTR [r15+0x20],ecx
    cbb0:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    cbb4:	41 33 4f 20          	xor    ecx,DWORD PTR [r15+0x20]
    cbb8:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    cbbc:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    cbc0:	c1 e1 0c             	shl    ecx,0xc
    cbc3:	41 8b 57 1c          	mov    edx,DWORD PTR [r15+0x1c]
    cbc7:	c1 ea 14             	shr    edx,0x14
    cbca:	0b ca                	or     ecx,edx
    cbcc:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    cbd0:	41 8b 4f 08          	mov    ecx,DWORD PTR [r15+0x8]
    cbd4:	41 03 4f 1c          	add    ecx,DWORD PTR [r15+0x1c]
    cbd8:	41 89 4f 08          	mov    DWORD PTR [r15+0x8],ecx
    cbdc:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    cbe0:	41 33 4f 08          	xor    ecx,DWORD PTR [r15+0x8]
    cbe4:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    cbe8:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    cbec:	c1 e1 08             	shl    ecx,0x8
    cbef:	41 8b 57 34          	mov    edx,DWORD PTR [r15+0x34]
    cbf3:	c1 ea 18             	shr    edx,0x18
    cbf6:	0b ca                	or     ecx,edx
    cbf8:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    cbfc:	41 8b 4f 20          	mov    ecx,DWORD PTR [r15+0x20]
    cc00:	41 03 4f 34          	add    ecx,DWORD PTR [r15+0x34]
    cc04:	41 89 4f 20          	mov    DWORD PTR [r15+0x20],ecx
    cc08:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    cc0c:	41 33 4f 20          	xor    ecx,DWORD PTR [r15+0x20]
    cc10:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    cc14:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    cc18:	c1 e1 07             	shl    ecx,0x7
    cc1b:	41 8b 57 1c          	mov    edx,DWORD PTR [r15+0x1c]
    cc1f:	c1 ea 19             	shr    edx,0x19
    cc22:	0b ca                	or     ecx,edx
    cc24:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    cc28:	41 8b 4f 0c          	mov    ecx,DWORD PTR [r15+0xc]
    cc2c:	41 03 4f 10          	add    ecx,DWORD PTR [r15+0x10]
    cc30:	41 89 4f 0c          	mov    DWORD PTR [r15+0xc],ecx
    cc34:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    cc38:	41 33 4f 0c          	xor    ecx,DWORD PTR [r15+0xc]
    cc3c:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    cc40:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    cc44:	c1 e1 10             	shl    ecx,0x10
    cc47:	41 8b 57 38          	mov    edx,DWORD PTR [r15+0x38]
    cc4b:	c1 ea 10             	shr    edx,0x10
    cc4e:	0b ca                	or     ecx,edx
    cc50:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    cc54:	41 8b 4f 24          	mov    ecx,DWORD PTR [r15+0x24]
    cc58:	41 03 4f 38          	add    ecx,DWORD PTR [r15+0x38]
    cc5c:	41 89 4f 24          	mov    DWORD PTR [r15+0x24],ecx
    cc60:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    cc64:	41 33 4f 24          	xor    ecx,DWORD PTR [r15+0x24]
    cc68:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    cc6c:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    cc70:	c1 e1 0c             	shl    ecx,0xc
    cc73:	41 8b 57 10          	mov    edx,DWORD PTR [r15+0x10]
    cc77:	c1 ea 14             	shr    edx,0x14
    cc7a:	0b ca                	or     ecx,edx
    cc7c:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    cc80:	41 8b 4f 0c          	mov    ecx,DWORD PTR [r15+0xc]
    cc84:	41 03 4f 10          	add    ecx,DWORD PTR [r15+0x10]
    cc88:	41 89 4f 0c          	mov    DWORD PTR [r15+0xc],ecx
    cc8c:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    cc90:	41 33 4f 0c          	xor    ecx,DWORD PTR [r15+0xc]
    cc94:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    cc98:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    cc9c:	c1 e1 08             	shl    ecx,0x8
    cc9f:	41 8b 57 38          	mov    edx,DWORD PTR [r15+0x38]
    cca3:	c1 ea 18             	shr    edx,0x18
    cca6:	0b ca                	or     ecx,edx
    cca8:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    ccac:	41 8b 4f 24          	mov    ecx,DWORD PTR [r15+0x24]
    ccb0:	41 03 4f 38          	add    ecx,DWORD PTR [r15+0x38]
    ccb4:	41 89 4f 24          	mov    DWORD PTR [r15+0x24],ecx
    ccb8:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    ccbc:	41 33 4f 24          	xor    ecx,DWORD PTR [r15+0x24]
    ccc0:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    ccc4:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    ccc8:	c1 e1 07             	shl    ecx,0x7
    cccb:	41 8b 57 10          	mov    edx,DWORD PTR [r15+0x10]
    cccf:	c1 ea 19             	shr    edx,0x19
    ccd2:	0b ca                	or     ecx,edx
    ccd4:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    ccd8:	83 c0 01             	add    eax,0x1
    ccdb:	83 f8 0a             	cmp    eax,0xa
    ccde:	0f 8c 80 fa ff ff    	jl     c764 <sqlite3_randomness+0x1a4>
    cce4:	31 c0                	xor    eax,eax
    cce6:	49 8b cd             	mov    rcx,r13
    cce9:	49 8b d7             	mov    rdx,r15
    ccec:	49 8b f6             	mov    rsi,r14
    ccef:	bf 10 00 00 00       	mov    edi,0x10
    ccf4:	4c 8b c1             	mov    r8,rcx
    ccf7:	4d 8b c8             	mov    r9,r8
    ccfa:	4c 8b d2             	mov    r10,rdx
    ccfd:	4d 2b d1             	sub    r10,r9
    cd00:	49 83 ea 40          	sub    r10,0x40
    cd04:	45 33 c9             	xor    r9d,r9d
    cd07:	49 83 fa 80          	cmp    r10,0xffffffffffffff80
    cd0b:	41 0f 96 c1          	setbe  r9b
    cd0f:	4c 8b d6             	mov    r10,rsi
    cd12:	4d 2b d0             	sub    r10,r8
    cd15:	49 83 ea 40          	sub    r10,0x40
    cd19:	45 33 c0             	xor    r8d,r8d
    cd1c:	49 83 fa 80          	cmp    r10,0xffffffffffffff80
    cd20:	41 0f 96 c0          	setbe  r8b
    cd24:	45 23 c8             	and    r9d,r8d
    cd27:	45 85 c9             	test   r9d,r9d
    cd2a:	74 2d                	je     cd59 <sqlite3_randomness+0x799>
    cd2c:	0f 10 04 82          	movups xmm0,XMMWORD PTR [rdx+rax*4]
    cd30:	0f 10 0c 86          	movups xmm1,XMMWORD PTR [rsi+rax*4]
    cd34:	66 0f fe c8          	paddd  xmm1,xmm0
    cd38:	0f 11 0c 81          	movups XMMWORD PTR [rcx+rax*4],xmm1
    cd3c:	83 c0 04             	add    eax,0x4
    cd3f:	83 f8 10             	cmp    eax,0x10
    cd42:	7c e8                	jl     cd2c <sqlite3_randomness+0x76c>
    cd44:	48 8b c7             	mov    rax,rdi
    cd47:	eb 10                	jmp    cd59 <sqlite3_randomness+0x799>
    cd49:	41 8b 0c 87          	mov    ecx,DWORD PTR [r15+rax*4]
    cd4d:	41 03 0c 86          	add    ecx,DWORD PTR [r14+rax*4]
    cd51:	41 89 4c 85 00       	mov    DWORD PTR [r13+rax*4+0x0],ecx
    cd56:	83 c0 01             	add    eax,0x1
    cd59:	83 f8 10             	cmp    eax,0x10
    cd5c:	7c eb                	jl     cd49 <sqlite3_randomness+0x789>
    cd5e:	c6 05 00 00 00 00 40 	mov    BYTE PTR [rip+0x0],0x40        # cd65 <sqlite3_randomness+0x7a5>
    cd65:	0f b6 05 00 00 00 00 	movzx  eax,BYTE PTR [rip+0x0]        # cd6c <sqlite3_randomness+0x7ac>
    cd6c:	3b e8                	cmp    ebp,eax
    cd6e:	0f 8f 92 f9 ff ff    	jg     c706 <sqlite3_randomness+0x146>
    cd74:	0f b6 05 00 00 00 00 	movzx  eax,BYTE PTR [rip+0x0]        # cd7b <sqlite3_randomness+0x7bb>
    cd7b:	2b c5                	sub    eax,ebp
    cd7d:	48 63 c0             	movsxd rax,eax
    cd80:	48 8d 74 03 40       	lea    rsi,[rbx+rax*1+0x40]
    cd85:	48 63 d5             	movsxd rdx,ebp
    cd88:	49 8b fc             	mov    rdi,r12
    cd8b:	e8 00 00 00 00       	call   cd90 <sqlite3_randomness+0x7d0>
    cd90:	0f b6 83 80 00 00 00 	movzx  eax,BYTE PTR [rbx+0x80]
    cd97:	2b c5                	sub    eax,ebp
    cd99:	88 83 80 00 00 00    	mov    BYTE PTR [rbx+0x80],al
    cd9f:	48 83 c4 58          	add    rsp,0x58
    cda3:	41 5f                	pop    r15
    cda5:	41 5e                	pop    r14
    cda7:	41 5d                	pop    r13
    cda9:	41 5c                	pop    r12
    cdab:	5d                   	pop    rbp
    cdac:	5b                   	pop    rbx
    cdad:	c3                   	ret
