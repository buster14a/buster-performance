
wrap.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <.text>:
   0:	40 55                	rex push %rbp
   2:	48 89 e5             	mov    %rsp,%rbp
   5:	85 ff                	test   %edi,%edi
   7:	74 37                	je     0x40
   9:	76 75                	jbe    0x80
   b:	0f 88 af 00 00 00    	js     0xc0
  11:	c9                   	leave
  12:	e9 00 00 00 00       	jmp    0x17
  17:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  20:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  29:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  32:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  3b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
  40:	c9                   	leave
  41:	41 ff e3             	jmp    *%r11
  44:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  4d:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  56:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  5f:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  68:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  71:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  7a:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
  80:	c9                   	leave
  81:	c3                   	ret
  82:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  8b:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  94:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  9d:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  a6:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  af:	66 0f 1f 84 00 00 00 00 00 	nopw   0x0(%rax,%rax,1)
  b8:	0f 1f 84 00 00 00 00 00 	nopl   0x0(%rax,%rax,1)
  c0:	c9                   	leave
  c1:	c3                   	ret
