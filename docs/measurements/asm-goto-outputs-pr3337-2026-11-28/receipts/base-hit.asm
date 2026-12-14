
base.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000030 <hit>:
  30:	53                   	push   %rbx
  31:	55                   	push   %rbp
  32:	41 54                	push   %r12
  34:	48 83 ec 20          	sub    $0x20,%rsp
  38:	48 8b df             	mov    %rdi,%rbx
  3b:	48 8b ee             	mov    %rsi,%rbp
  3e:	6b c3 02             	imul   $0x2,%ebx,%eax
  41:	89 04 24             	mov    %eax,(%rsp)
  44:	48 8d 44 24 08       	lea    0x8(%rsp),%rax
  49:	48 8d 0c 24          	lea    (%rsp),%rcx
  4d:	48 89 08             	mov    %rcx,(%rax)
  50:	48 8d 44 24 08       	lea    0x8(%rsp),%rax
  55:	48 8b 00             	mov    (%rax),%rax
  58:	8b 00                	mov    (%rax),%eax
  5a:	8b cb                	mov    %ebx,%ecx
  5c:	83 f9 05             	cmp    $0x5,%ecx
  5f:	74 09                	je     6a <hit+0x3a>
  61:	ff c0                	inc    %eax
  63:	be 00 00 00 00       	mov    $0x0,%esi
  68:	eb 05                	jmp    6f <hit+0x3f>
  6a:	be 01 00 00 00       	mov    $0x1,%esi
  6f:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
  74:	89 02                	mov    %eax,(%rdx)
  76:	8b c6                	mov    %esi,%eax
  78:	41 89 c4             	mov    %eax,%r12d
  7b:	41 83 fc 01          	cmp    $0x1,%r12d
  7f:	74 0f                	je     90 <hit+0x60>
  81:	48 8b c5             	mov    %rbp,%rax
  84:	8b 0c 24             	mov    (%rsp),%ecx
  87:	89 08                	mov    %ecx,(%rax)
  89:	48 8b c1             	mov    %rcx,%rax
  8c:	31 c0                	xor    %eax,%eax
  8e:	eb 10                	jmp    a0 <hit+0x70>
  90:	48 8b c5             	mov    %rbp,%rax
  93:	8b 0c 24             	mov    (%rsp),%ecx
  96:	89 08                	mov    %ecx,(%rax)
  98:	48 8b c1             	mov    %rcx,%rax
  9b:	b8 05 00 00 00       	mov    $0x5,%eax
  a0:	48 83 c4 20          	add    $0x20,%rsp
  a4:	41 5c                	pop    %r12
  a6:	5d                   	pop    %rbp
  a7:	5b                   	pop    %rbx
  a8:	c3                   	ret
