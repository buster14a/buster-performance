
changed.o:     file format elf64-x86-64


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
    c701:	e9 3f 05 00 00       	jmp    cc45 <sqlite3_randomness+0x685>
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
    c75f:	e9 57 04 00 00       	jmp    cbbb <sqlite3_randomness+0x5fb>
    c764:	41 8b 0f             	mov    ecx,DWORD PTR [r15]
    c767:	41 03 4f 10          	add    ecx,DWORD PTR [r15+0x10]
    c76b:	41 89 0f             	mov    DWORD PTR [r15],ecx
    c76e:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    c772:	41 33 0f             	xor    ecx,DWORD PTR [r15]
    c775:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    c779:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    c77d:	c1 c1 10             	rol    ecx,0x10
    c780:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    c784:	41 8b 4f 20          	mov    ecx,DWORD PTR [r15+0x20]
    c788:	41 03 4f 30          	add    ecx,DWORD PTR [r15+0x30]
    c78c:	41 89 4f 20          	mov    DWORD PTR [r15+0x20],ecx
    c790:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    c794:	41 33 4f 20          	xor    ecx,DWORD PTR [r15+0x20]
    c798:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    c79c:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    c7a0:	c1 c1 0c             	rol    ecx,0xc
    c7a3:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    c7a7:	41 8b 0f             	mov    ecx,DWORD PTR [r15]
    c7aa:	41 03 4f 10          	add    ecx,DWORD PTR [r15+0x10]
    c7ae:	41 89 0f             	mov    DWORD PTR [r15],ecx
    c7b1:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    c7b5:	41 33 0f             	xor    ecx,DWORD PTR [r15]
    c7b8:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    c7bc:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    c7c0:	c1 c1 08             	rol    ecx,0x8
    c7c3:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    c7c7:	41 8b 4f 20          	mov    ecx,DWORD PTR [r15+0x20]
    c7cb:	41 03 4f 30          	add    ecx,DWORD PTR [r15+0x30]
    c7cf:	41 89 4f 20          	mov    DWORD PTR [r15+0x20],ecx
    c7d3:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    c7d7:	41 33 4f 20          	xor    ecx,DWORD PTR [r15+0x20]
    c7db:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    c7df:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    c7e3:	c1 c1 07             	rol    ecx,0x7
    c7e6:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    c7ea:	41 8b 4f 04          	mov    ecx,DWORD PTR [r15+0x4]
    c7ee:	41 03 4f 14          	add    ecx,DWORD PTR [r15+0x14]
    c7f2:	41 89 4f 04          	mov    DWORD PTR [r15+0x4],ecx
    c7f6:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    c7fa:	41 33 4f 04          	xor    ecx,DWORD PTR [r15+0x4]
    c7fe:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    c802:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    c806:	c1 c1 10             	rol    ecx,0x10
    c809:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    c80d:	41 8b 4f 24          	mov    ecx,DWORD PTR [r15+0x24]
    c811:	41 03 4f 34          	add    ecx,DWORD PTR [r15+0x34]
    c815:	41 89 4f 24          	mov    DWORD PTR [r15+0x24],ecx
    c819:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    c81d:	41 33 4f 24          	xor    ecx,DWORD PTR [r15+0x24]
    c821:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    c825:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    c829:	c1 c1 0c             	rol    ecx,0xc
    c82c:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    c830:	41 8b 4f 04          	mov    ecx,DWORD PTR [r15+0x4]
    c834:	41 03 4f 14          	add    ecx,DWORD PTR [r15+0x14]
    c838:	41 89 4f 04          	mov    DWORD PTR [r15+0x4],ecx
    c83c:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    c840:	41 33 4f 04          	xor    ecx,DWORD PTR [r15+0x4]
    c844:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    c848:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    c84c:	c1 c1 08             	rol    ecx,0x8
    c84f:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    c853:	41 8b 4f 24          	mov    ecx,DWORD PTR [r15+0x24]
    c857:	41 03 4f 34          	add    ecx,DWORD PTR [r15+0x34]
    c85b:	41 89 4f 24          	mov    DWORD PTR [r15+0x24],ecx
    c85f:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    c863:	41 33 4f 24          	xor    ecx,DWORD PTR [r15+0x24]
    c867:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    c86b:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    c86f:	c1 c1 07             	rol    ecx,0x7
    c872:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    c876:	41 8b 4f 08          	mov    ecx,DWORD PTR [r15+0x8]
    c87a:	41 03 4f 18          	add    ecx,DWORD PTR [r15+0x18]
    c87e:	41 89 4f 08          	mov    DWORD PTR [r15+0x8],ecx
    c882:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    c886:	41 33 4f 08          	xor    ecx,DWORD PTR [r15+0x8]
    c88a:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    c88e:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    c892:	c1 c1 10             	rol    ecx,0x10
    c895:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    c899:	41 8b 4f 28          	mov    ecx,DWORD PTR [r15+0x28]
    c89d:	41 03 4f 38          	add    ecx,DWORD PTR [r15+0x38]
    c8a1:	41 89 4f 28          	mov    DWORD PTR [r15+0x28],ecx
    c8a5:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    c8a9:	41 33 4f 28          	xor    ecx,DWORD PTR [r15+0x28]
    c8ad:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    c8b1:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    c8b5:	c1 c1 0c             	rol    ecx,0xc
    c8b8:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    c8bc:	41 8b 4f 08          	mov    ecx,DWORD PTR [r15+0x8]
    c8c0:	41 03 4f 18          	add    ecx,DWORD PTR [r15+0x18]
    c8c4:	41 89 4f 08          	mov    DWORD PTR [r15+0x8],ecx
    c8c8:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    c8cc:	41 33 4f 08          	xor    ecx,DWORD PTR [r15+0x8]
    c8d0:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    c8d4:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    c8d8:	c1 c1 08             	rol    ecx,0x8
    c8db:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    c8df:	41 8b 4f 28          	mov    ecx,DWORD PTR [r15+0x28]
    c8e3:	41 03 4f 38          	add    ecx,DWORD PTR [r15+0x38]
    c8e7:	41 89 4f 28          	mov    DWORD PTR [r15+0x28],ecx
    c8eb:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    c8ef:	41 33 4f 28          	xor    ecx,DWORD PTR [r15+0x28]
    c8f3:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    c8f7:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    c8fb:	c1 c1 07             	rol    ecx,0x7
    c8fe:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    c902:	41 8b 4f 0c          	mov    ecx,DWORD PTR [r15+0xc]
    c906:	41 03 4f 1c          	add    ecx,DWORD PTR [r15+0x1c]
    c90a:	41 89 4f 0c          	mov    DWORD PTR [r15+0xc],ecx
    c90e:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    c912:	41 33 4f 0c          	xor    ecx,DWORD PTR [r15+0xc]
    c916:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    c91a:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    c91e:	c1 c1 10             	rol    ecx,0x10
    c921:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    c925:	41 8b 4f 2c          	mov    ecx,DWORD PTR [r15+0x2c]
    c929:	41 03 4f 3c          	add    ecx,DWORD PTR [r15+0x3c]
    c92d:	41 89 4f 2c          	mov    DWORD PTR [r15+0x2c],ecx
    c931:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    c935:	41 33 4f 2c          	xor    ecx,DWORD PTR [r15+0x2c]
    c939:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    c93d:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    c941:	c1 c1 0c             	rol    ecx,0xc
    c944:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    c948:	41 8b 4f 0c          	mov    ecx,DWORD PTR [r15+0xc]
    c94c:	41 03 4f 1c          	add    ecx,DWORD PTR [r15+0x1c]
    c950:	41 89 4f 0c          	mov    DWORD PTR [r15+0xc],ecx
    c954:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    c958:	41 33 4f 0c          	xor    ecx,DWORD PTR [r15+0xc]
    c95c:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    c960:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    c964:	c1 c1 08             	rol    ecx,0x8
    c967:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    c96b:	41 8b 4f 2c          	mov    ecx,DWORD PTR [r15+0x2c]
    c96f:	41 03 4f 3c          	add    ecx,DWORD PTR [r15+0x3c]
    c973:	41 89 4f 2c          	mov    DWORD PTR [r15+0x2c],ecx
    c977:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    c97b:	41 33 4f 2c          	xor    ecx,DWORD PTR [r15+0x2c]
    c97f:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    c983:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    c987:	c1 c1 07             	rol    ecx,0x7
    c98a:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    c98e:	41 8b 0f             	mov    ecx,DWORD PTR [r15]
    c991:	41 03 4f 14          	add    ecx,DWORD PTR [r15+0x14]
    c995:	41 89 0f             	mov    DWORD PTR [r15],ecx
    c998:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    c99c:	41 33 0f             	xor    ecx,DWORD PTR [r15]
    c99f:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    c9a3:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    c9a7:	c1 c1 10             	rol    ecx,0x10
    c9aa:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    c9ae:	41 8b 4f 28          	mov    ecx,DWORD PTR [r15+0x28]
    c9b2:	41 03 4f 3c          	add    ecx,DWORD PTR [r15+0x3c]
    c9b6:	41 89 4f 28          	mov    DWORD PTR [r15+0x28],ecx
    c9ba:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    c9be:	41 33 4f 28          	xor    ecx,DWORD PTR [r15+0x28]
    c9c2:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    c9c6:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    c9ca:	c1 c1 0c             	rol    ecx,0xc
    c9cd:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    c9d1:	41 8b 0f             	mov    ecx,DWORD PTR [r15]
    c9d4:	41 03 4f 14          	add    ecx,DWORD PTR [r15+0x14]
    c9d8:	41 89 0f             	mov    DWORD PTR [r15],ecx
    c9db:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    c9df:	41 33 0f             	xor    ecx,DWORD PTR [r15]
    c9e2:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    c9e6:	41 8b 4f 3c          	mov    ecx,DWORD PTR [r15+0x3c]
    c9ea:	c1 c1 08             	rol    ecx,0x8
    c9ed:	41 89 4f 3c          	mov    DWORD PTR [r15+0x3c],ecx
    c9f1:	41 8b 4f 28          	mov    ecx,DWORD PTR [r15+0x28]
    c9f5:	41 03 4f 3c          	add    ecx,DWORD PTR [r15+0x3c]
    c9f9:	41 89 4f 28          	mov    DWORD PTR [r15+0x28],ecx
    c9fd:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    ca01:	41 33 4f 28          	xor    ecx,DWORD PTR [r15+0x28]
    ca05:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    ca09:	41 8b 4f 14          	mov    ecx,DWORD PTR [r15+0x14]
    ca0d:	c1 c1 07             	rol    ecx,0x7
    ca10:	41 89 4f 14          	mov    DWORD PTR [r15+0x14],ecx
    ca14:	41 8b 4f 04          	mov    ecx,DWORD PTR [r15+0x4]
    ca18:	41 03 4f 18          	add    ecx,DWORD PTR [r15+0x18]
    ca1c:	41 89 4f 04          	mov    DWORD PTR [r15+0x4],ecx
    ca20:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    ca24:	41 33 4f 04          	xor    ecx,DWORD PTR [r15+0x4]
    ca28:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    ca2c:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    ca30:	c1 c1 10             	rol    ecx,0x10
    ca33:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    ca37:	41 8b 4f 2c          	mov    ecx,DWORD PTR [r15+0x2c]
    ca3b:	41 03 4f 30          	add    ecx,DWORD PTR [r15+0x30]
    ca3f:	41 89 4f 2c          	mov    DWORD PTR [r15+0x2c],ecx
    ca43:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    ca47:	41 33 4f 2c          	xor    ecx,DWORD PTR [r15+0x2c]
    ca4b:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    ca4f:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    ca53:	c1 c1 0c             	rol    ecx,0xc
    ca56:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    ca5a:	41 8b 4f 04          	mov    ecx,DWORD PTR [r15+0x4]
    ca5e:	41 03 4f 18          	add    ecx,DWORD PTR [r15+0x18]
    ca62:	41 89 4f 04          	mov    DWORD PTR [r15+0x4],ecx
    ca66:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    ca6a:	41 33 4f 04          	xor    ecx,DWORD PTR [r15+0x4]
    ca6e:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    ca72:	41 8b 4f 30          	mov    ecx,DWORD PTR [r15+0x30]
    ca76:	c1 c1 08             	rol    ecx,0x8
    ca79:	41 89 4f 30          	mov    DWORD PTR [r15+0x30],ecx
    ca7d:	41 8b 4f 2c          	mov    ecx,DWORD PTR [r15+0x2c]
    ca81:	41 03 4f 30          	add    ecx,DWORD PTR [r15+0x30]
    ca85:	41 89 4f 2c          	mov    DWORD PTR [r15+0x2c],ecx
    ca89:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    ca8d:	41 33 4f 2c          	xor    ecx,DWORD PTR [r15+0x2c]
    ca91:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    ca95:	41 8b 4f 18          	mov    ecx,DWORD PTR [r15+0x18]
    ca99:	c1 c1 07             	rol    ecx,0x7
    ca9c:	41 89 4f 18          	mov    DWORD PTR [r15+0x18],ecx
    caa0:	41 8b 4f 08          	mov    ecx,DWORD PTR [r15+0x8]
    caa4:	41 03 4f 1c          	add    ecx,DWORD PTR [r15+0x1c]
    caa8:	41 89 4f 08          	mov    DWORD PTR [r15+0x8],ecx
    caac:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    cab0:	41 33 4f 08          	xor    ecx,DWORD PTR [r15+0x8]
    cab4:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    cab8:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    cabc:	c1 c1 10             	rol    ecx,0x10
    cabf:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    cac3:	41 8b 4f 20          	mov    ecx,DWORD PTR [r15+0x20]
    cac7:	41 03 4f 34          	add    ecx,DWORD PTR [r15+0x34]
    cacb:	41 89 4f 20          	mov    DWORD PTR [r15+0x20],ecx
    cacf:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    cad3:	41 33 4f 20          	xor    ecx,DWORD PTR [r15+0x20]
    cad7:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    cadb:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    cadf:	c1 c1 0c             	rol    ecx,0xc
    cae2:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    cae6:	41 8b 4f 08          	mov    ecx,DWORD PTR [r15+0x8]
    caea:	41 03 4f 1c          	add    ecx,DWORD PTR [r15+0x1c]
    caee:	41 89 4f 08          	mov    DWORD PTR [r15+0x8],ecx
    caf2:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    caf6:	41 33 4f 08          	xor    ecx,DWORD PTR [r15+0x8]
    cafa:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    cafe:	41 8b 4f 34          	mov    ecx,DWORD PTR [r15+0x34]
    cb02:	c1 c1 08             	rol    ecx,0x8
    cb05:	41 89 4f 34          	mov    DWORD PTR [r15+0x34],ecx
    cb09:	41 8b 4f 20          	mov    ecx,DWORD PTR [r15+0x20]
    cb0d:	41 03 4f 34          	add    ecx,DWORD PTR [r15+0x34]
    cb11:	41 89 4f 20          	mov    DWORD PTR [r15+0x20],ecx
    cb15:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    cb19:	41 33 4f 20          	xor    ecx,DWORD PTR [r15+0x20]
    cb1d:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    cb21:	41 8b 4f 1c          	mov    ecx,DWORD PTR [r15+0x1c]
    cb25:	c1 c1 07             	rol    ecx,0x7
    cb28:	41 89 4f 1c          	mov    DWORD PTR [r15+0x1c],ecx
    cb2c:	41 8b 4f 0c          	mov    ecx,DWORD PTR [r15+0xc]
    cb30:	41 03 4f 10          	add    ecx,DWORD PTR [r15+0x10]
    cb34:	41 89 4f 0c          	mov    DWORD PTR [r15+0xc],ecx
    cb38:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    cb3c:	41 33 4f 0c          	xor    ecx,DWORD PTR [r15+0xc]
    cb40:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    cb44:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    cb48:	c1 c1 10             	rol    ecx,0x10
    cb4b:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    cb4f:	41 8b 4f 24          	mov    ecx,DWORD PTR [r15+0x24]
    cb53:	41 03 4f 38          	add    ecx,DWORD PTR [r15+0x38]
    cb57:	41 89 4f 24          	mov    DWORD PTR [r15+0x24],ecx
    cb5b:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    cb5f:	41 33 4f 24          	xor    ecx,DWORD PTR [r15+0x24]
    cb63:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    cb67:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    cb6b:	c1 c1 0c             	rol    ecx,0xc
    cb6e:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    cb72:	41 8b 4f 0c          	mov    ecx,DWORD PTR [r15+0xc]
    cb76:	41 03 4f 10          	add    ecx,DWORD PTR [r15+0x10]
    cb7a:	41 89 4f 0c          	mov    DWORD PTR [r15+0xc],ecx
    cb7e:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    cb82:	41 33 4f 0c          	xor    ecx,DWORD PTR [r15+0xc]
    cb86:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    cb8a:	41 8b 4f 38          	mov    ecx,DWORD PTR [r15+0x38]
    cb8e:	c1 c1 08             	rol    ecx,0x8
    cb91:	41 89 4f 38          	mov    DWORD PTR [r15+0x38],ecx
    cb95:	41 8b 4f 24          	mov    ecx,DWORD PTR [r15+0x24]
    cb99:	41 03 4f 38          	add    ecx,DWORD PTR [r15+0x38]
    cb9d:	41 89 4f 24          	mov    DWORD PTR [r15+0x24],ecx
    cba1:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    cba5:	41 33 4f 24          	xor    ecx,DWORD PTR [r15+0x24]
    cba9:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    cbad:	41 8b 4f 10          	mov    ecx,DWORD PTR [r15+0x10]
    cbb1:	c1 c1 07             	rol    ecx,0x7
    cbb4:	41 89 4f 10          	mov    DWORD PTR [r15+0x10],ecx
    cbb8:	83 c0 01             	add    eax,0x1
    cbbb:	83 f8 0a             	cmp    eax,0xa
    cbbe:	0f 8c a0 fb ff ff    	jl     c764 <sqlite3_randomness+0x1a4>
    cbc4:	31 c0                	xor    eax,eax
    cbc6:	49 8b cd             	mov    rcx,r13
    cbc9:	49 8b d7             	mov    rdx,r15
    cbcc:	49 8b f6             	mov    rsi,r14
    cbcf:	bf 10 00 00 00       	mov    edi,0x10
    cbd4:	4c 8b c1             	mov    r8,rcx
    cbd7:	4d 8b c8             	mov    r9,r8
    cbda:	4c 8b d2             	mov    r10,rdx
    cbdd:	4d 2b d1             	sub    r10,r9
    cbe0:	49 83 ea 40          	sub    r10,0x40
    cbe4:	45 33 c9             	xor    r9d,r9d
    cbe7:	49 83 fa 80          	cmp    r10,0xffffffffffffff80
    cbeb:	41 0f 96 c1          	setbe  r9b
    cbef:	4c 8b d6             	mov    r10,rsi
    cbf2:	4d 2b d0             	sub    r10,r8
    cbf5:	49 83 ea 40          	sub    r10,0x40
    cbf9:	45 33 c0             	xor    r8d,r8d
    cbfc:	49 83 fa 80          	cmp    r10,0xffffffffffffff80
    cc00:	41 0f 96 c0          	setbe  r8b
    cc04:	45 23 c8             	and    r9d,r8d
    cc07:	45 85 c9             	test   r9d,r9d
    cc0a:	74 2d                	je     cc39 <sqlite3_randomness+0x679>
    cc0c:	0f 10 04 82          	movups xmm0,XMMWORD PTR [rdx+rax*4]
    cc10:	0f 10 0c 86          	movups xmm1,XMMWORD PTR [rsi+rax*4]
    cc14:	66 0f fe c8          	paddd  xmm1,xmm0
    cc18:	0f 11 0c 81          	movups XMMWORD PTR [rcx+rax*4],xmm1
    cc1c:	83 c0 04             	add    eax,0x4
    cc1f:	83 f8 10             	cmp    eax,0x10
    cc22:	7c e8                	jl     cc0c <sqlite3_randomness+0x64c>
    cc24:	48 8b c7             	mov    rax,rdi
    cc27:	eb 10                	jmp    cc39 <sqlite3_randomness+0x679>
    cc29:	41 8b 0c 87          	mov    ecx,DWORD PTR [r15+rax*4]
    cc2d:	41 03 0c 86          	add    ecx,DWORD PTR [r14+rax*4]
    cc31:	41 89 4c 85 00       	mov    DWORD PTR [r13+rax*4+0x0],ecx
    cc36:	83 c0 01             	add    eax,0x1
    cc39:	83 f8 10             	cmp    eax,0x10
    cc3c:	7c eb                	jl     cc29 <sqlite3_randomness+0x669>
    cc3e:	c6 05 00 00 00 00 40 	mov    BYTE PTR [rip+0x0],0x40        # cc45 <sqlite3_randomness+0x685>
    cc45:	0f b6 05 00 00 00 00 	movzx  eax,BYTE PTR [rip+0x0]        # cc4c <sqlite3_randomness+0x68c>
    cc4c:	3b e8                	cmp    ebp,eax
    cc4e:	0f 8f b2 fa ff ff    	jg     c706 <sqlite3_randomness+0x146>
    cc54:	0f b6 05 00 00 00 00 	movzx  eax,BYTE PTR [rip+0x0]        # cc5b <sqlite3_randomness+0x69b>
    cc5b:	2b c5                	sub    eax,ebp
    cc5d:	48 63 c0             	movsxd rax,eax
    cc60:	48 8d 74 03 40       	lea    rsi,[rbx+rax*1+0x40]
    cc65:	48 63 d5             	movsxd rdx,ebp
    cc68:	49 8b fc             	mov    rdi,r12
    cc6b:	e8 00 00 00 00       	call   cc70 <sqlite3_randomness+0x6b0>
    cc70:	0f b6 83 80 00 00 00 	movzx  eax,BYTE PTR [rbx+0x80]
    cc77:	2b c5                	sub    eax,ebp
    cc79:	88 83 80 00 00 00    	mov    BYTE PTR [rbx+0x80],al
    cc7f:	48 83 c4 58          	add    rsp,0x58
    cc83:	41 5f                	pop    r15
    cc85:	41 5e                	pop    r14
    cc87:	41 5d                	pop    r13
    cc89:	41 5c                	pop    r12
    cc8b:	5d                   	pop    rbp
    cc8c:	5b                   	pop    rbx
    cc8d:	c3                   	ret
