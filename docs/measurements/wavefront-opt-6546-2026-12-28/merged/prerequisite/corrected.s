
values-type_quals.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000001300 <tq_old>:
    1300:	rex push %rbp
    1302:	mov    %rsp,%rbp
    1305:	sub    $0x50,%rsp
    1309:	mov    %rdx,%rdi
    130c:	mov    %edi,-0x8(%rbp)
    130f:	mov    -0x8(%rbp),%eax
    1312:	and    $0x0,%eax
    1315:	add    $0x7,%eax
    1318:	leave
    1319:	ret
