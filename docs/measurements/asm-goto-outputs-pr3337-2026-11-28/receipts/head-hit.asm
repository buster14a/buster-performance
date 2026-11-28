
head.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000030 <hit>:
  30:	53                   	push   %rbx
  31:	55                   	push   %rbp
  32:	48 83 ec 28          	sub    $0x28,%rsp
  36:	48 8b df             	mov    %rdi,%rbx
  39:	48 8b ee             	mov    %rsi,%rbp
  3c:	6b c3 02             	imul   $0x2,%ebx,%eax
  3f:	89 04 24             	mov    %eax,(%rsp)
  42:	48 8d 44 24 08       	lea    0x8(%rsp),%rax
  47:	48 8d 0c 24          	lea    (%rsp),%rcx
  4b:	48 89 08             	mov    %rcx,(%rax)
  4e:	48 8d 44 24 08       	lea    0x8(%rsp),%rax
  53:	48 8b 00             	mov    (%rax),%rax
  56:	8b 00                	mov    (%rax),%eax
  58:	8b cb                	mov    %ebx,%ecx
  5a:	83 f9 05             	cmp    $0x5,%ecx
  5d:	74 0b                	je     6a <hit+0x3a>
  5f:	ff c0                	inc    %eax
  61:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
  66:	89 02                	mov    %eax,(%rdx)
  68:	eb 09                	jmp    73 <hit+0x43>
  6a:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
  6f:	89 02                	mov    %eax,(%rdx)
  71:	eb 0f                	jmp    82 <hit+0x52>
  73:	48 8b c5             	mov    %rbp,%rax
  76:	8b 0c 24             	mov    (%rsp),%ecx
  79:	89 08                	mov    %ecx,(%rax)
  7b:	48 8b c1             	mov    %rcx,%rax
  7e:	31 c0                	xor    %eax,%eax
  80:	eb 10                	jmp    92 <hit+0x62>
  82:	48 8b c5             	mov    %rbp,%rax
  85:	8b 0c 24             	mov    (%rsp),%ecx
  88:	89 08                	mov    %ecx,(%rax)
  8a:	48 8b c1             	mov    %rcx,%rax
  8d:	b8 05 00 00 00       	mov    $0x5,%eax
  92:	48 83 c4 28          	add    $0x28,%rsp
  96:	5d                   	pop    %rbp
  97:	5b                   	pop    %rbx
  98:	c3                   	ret
