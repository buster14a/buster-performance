
build/ci-2658-probe/vector-probe:     file format elf64-x86-64


Disassembly of section .init:

0000000000001000 <_init>:
    1000:	48 83 ec 08          	sub    $0x8,%rsp
    1004:	48 8b 05 c5 3f 00 00 	mov    0x3fc5(%rip),%rax        # 4fd0 <__gmon_start__@Base>
    100b:	48 85 c0             	test   %rax,%rax
    100e:	74 02                	je     1012 <_init+0x12>
    1010:	ff d0                	call   *%rax
    1012:	48 83 c4 08          	add    $0x8,%rsp
    1016:	c3                   	ret

Disassembly of section .plt:

0000000000001020 <clock_gettime@plt-0x10>:
    1020:	ff 35 ca 3f 00 00    	push   0x3fca(%rip)        # 4ff0 <_GLOBAL_OFFSET_TABLE_+0x8>
    1026:	ff 25 cc 3f 00 00    	jmp    *0x3fcc(%rip)        # 4ff8 <_GLOBAL_OFFSET_TABLE_+0x10>
    102c:	0f 1f 40 00          	nopl   0x0(%rax)

0000000000001030 <clock_gettime@plt>:
    1030:	ff 25 ca 3f 00 00    	jmp    *0x3fca(%rip)        # 5000 <clock_gettime@GLIBC_2.17>
    1036:	68 00 00 00 00       	push   $0x0
    103b:	e9 e0 ff ff ff       	jmp    1020 <_init+0x20>

0000000000001040 <printf@plt>:
    1040:	ff 25 c2 3f 00 00    	jmp    *0x3fc2(%rip)        # 5008 <printf@GLIBC_2.2.5>
    1046:	68 01 00 00 00       	push   $0x1
    104b:	e9 d0 ff ff ff       	jmp    1020 <_init+0x20>

0000000000001050 <strcmp@plt>:
    1050:	ff 25 ba 3f 00 00    	jmp    *0x3fba(%rip)        # 5010 <strcmp@GLIBC_2.2.5>
    1056:	68 02 00 00 00       	push   $0x2
    105b:	e9 c0 ff ff ff       	jmp    1020 <_init+0x20>

0000000000001060 <fwrite@plt>:
    1060:	ff 25 b2 3f 00 00    	jmp    *0x3fb2(%rip)        # 5018 <fwrite@GLIBC_2.2.5>
    1066:	68 03 00 00 00       	push   $0x3
    106b:	e9 b0 ff ff ff       	jmp    1020 <_init+0x20>

Disassembly of section .plt.got:

0000000000001070 <__cxa_finalize@plt>:
    1070:	ff 25 6a 3f 00 00    	jmp    *0x3f6a(%rip)        # 4fe0 <__cxa_finalize@GLIBC_2.2.5>
    1076:	66 90                	xchg   %ax,%ax

Disassembly of section .text:

0000000000001080 <main>:
    1080:	55                   	push   %rbp
    1081:	48 89 e5             	mov    %rsp,%rbp
    1084:	41 57                	push   %r15
    1086:	41 56                	push   %r14
    1088:	41 55                	push   %r13
    108a:	41 54                	push   %r12
    108c:	53                   	push   %rbx
    108d:	48 81 ec 98 00 00 00 	sub    $0x98,%rsp
    1094:	83 ff 02             	cmp    $0x2,%edi
    1097:	0f 84 a6 05 00 00    	je     1643 <main+0x5c3>
    109d:	89 f8                	mov    %edi,%eax
    109f:	83 e8 01             	sub    $0x1,%eax
    10a2:	0f 85 af 05 00 00    	jne    1657 <main+0x5d7>
    10a8:	45 31 ff             	xor    %r15d,%r15d
    10ab:	e8 50 07 00 00       	call   1800 <__cpu_indicator_init>
    10b0:	4c 8d 2d 99 3f 00 00 	lea    0x3f99(%rip),%r13        # 5050 <__cpu_features2>
    10b7:	48 8d 15 4a 1f 00 00 	lea    0x1f4a(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    10be:	41 8b 45 08          	mov    0x8(%r13),%eax
    10c2:	83 e0 04             	and    $0x4,%eax
    10c5:	89 44 24 58          	mov    %eax,0x58(%rsp)
    10c9:	74 07                	je     10d2 <main+0x52>
    10cb:	48 8d 15 32 1f 00 00 	lea    0x1f32(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    10d2:	48 8d 1d 44 1f 00 00 	lea    0x1f44(%rip),%rbx        # 301d <_IO_stdin_used+0x1d>
    10d9:	31 c0                	xor    %eax,%eax
    10db:	48 8d 35 31 1f 00 00 	lea    0x1f31(%rip),%rsi        # 3013 <_IO_stdin_used+0x13>
    10e2:	48 89 df             	mov    %rbx,%rdi
    10e5:	e8 56 ff ff ff       	call   1040 <printf@plt>
    10ea:	4c 8d 25 6f 3f 00 00 	lea    0x3f6f(%rip),%r12        # 5060 <__cpu_model>
    10f1:	48 8d 15 10 1f 00 00 	lea    0x1f10(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    10f8:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    10fd:	25 00 80 00 00       	and    $0x8000,%eax
    1102:	89 44 24 50          	mov    %eax,0x50(%rsp)
    1106:	74 07                	je     110f <main+0x8f>
    1108:	48 8d 15 f5 1e 00 00 	lea    0x1ef5(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    110f:	31 c0                	xor    %eax,%eax
    1111:	48 8d 35 0c 1f 00 00 	lea    0x1f0c(%rip),%rsi        # 3024 <_IO_stdin_used+0x24>
    1118:	48 89 df             	mov    %rbx,%rdi
    111b:	e8 20 ff ff ff       	call   1040 <printf@plt>
    1120:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    1125:	48 8d 15 dc 1e 00 00 	lea    0x1edc(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    112c:	25 00 00 20 00       	and    $0x200000,%eax
    1131:	89 44 24 48          	mov    %eax,0x48(%rsp)
    1135:	74 07                	je     113e <main+0xbe>
    1137:	48 8d 15 c6 1e 00 00 	lea    0x1ec6(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    113e:	31 c0                	xor    %eax,%eax
    1140:	48 8d 35 e5 1e 00 00 	lea    0x1ee5(%rip),%rsi        # 302c <_IO_stdin_used+0x2c>
    1147:	48 89 df             	mov    %rbx,%rdi
    114a:	e8 f1 fe ff ff       	call   1040 <printf@plt>
    114f:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    1154:	48 8d 15 ad 1e 00 00 	lea    0x1ead(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    115b:	25 00 00 10 00       	and    $0x100000,%eax
    1160:	89 44 24 44          	mov    %eax,0x44(%rsp)
    1164:	74 07                	je     116d <main+0xed>
    1166:	48 8d 15 97 1e 00 00 	lea    0x1e97(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    116d:	31 c0                	xor    %eax,%eax
    116f:	48 8d 35 bf 1e 00 00 	lea    0x1ebf(%rip),%rsi        # 3035 <_IO_stdin_used+0x35>
    1176:	48 89 df             	mov    %rbx,%rdi
    1179:	e8 c2 fe ff ff       	call   1040 <printf@plt>
    117e:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    1183:	48 8d 15 7e 1e 00 00 	lea    0x1e7e(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    118a:	25 00 00 40 00       	and    $0x400000,%eax
    118f:	89 44 24 40          	mov    %eax,0x40(%rsp)
    1193:	74 07                	je     119c <main+0x11c>
    1195:	48 8d 15 68 1e 00 00 	lea    0x1e68(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    119c:	31 c0                	xor    %eax,%eax
    119e:	48 8d 35 99 1e 00 00 	lea    0x1e99(%rip),%rsi        # 303e <_IO_stdin_used+0x3e>
    11a5:	48 89 df             	mov    %rbx,%rdi
    11a8:	e8 93 fe ff ff       	call   1040 <printf@plt>
    11ad:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    11b2:	48 8d 15 4f 1e 00 00 	lea    0x1e4f(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    11b9:	25 00 00 80 00       	and    $0x800000,%eax
    11be:	89 44 24 3c          	mov    %eax,0x3c(%rsp)
    11c2:	74 07                	je     11cb <main+0x14b>
    11c4:	48 8d 15 39 1e 00 00 	lea    0x1e39(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    11cb:	31 c0                	xor    %eax,%eax
    11cd:	48 8d 35 73 1e 00 00 	lea    0x1e73(%rip),%rsi        # 3047 <_IO_stdin_used+0x47>
    11d4:	48 89 df             	mov    %rbx,%rdi
    11d7:	e8 64 fe ff ff       	call   1040 <printf@plt>
    11dc:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    11e1:	48 8d 15 20 1e 00 00 	lea    0x1e20(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    11e8:	25 00 00 00 04       	and    $0x4000000,%eax
    11ed:	89 44 24 38          	mov    %eax,0x38(%rsp)
    11f1:	74 07                	je     11fa <main+0x17a>
    11f3:	48 8d 15 0a 1e 00 00 	lea    0x1e0a(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    11fa:	48 8d 35 4f 1e 00 00 	lea    0x1e4f(%rip),%rsi        # 3050 <_IO_stdin_used+0x50>
    1201:	48 89 df             	mov    %rbx,%rdi
    1204:	31 c0                	xor    %eax,%eax
    1206:	e8 35 fe ff ff       	call   1040 <printf@plt>
    120b:	45 8b 74 24 0c       	mov    0xc(%r12),%r14d
    1210:	48 8d 15 f1 1d 00 00 	lea    0x1df1(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    1217:	45 85 f6             	test   %r14d,%r14d
    121a:	79 07                	jns    1223 <main+0x1a3>
    121c:	48 8d 15 e1 1d 00 00 	lea    0x1de1(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    1223:	31 c0                	xor    %eax,%eax
    1225:	48 8d 35 2f 1e 00 00 	lea    0x1e2f(%rip),%rsi        # 305b <_IO_stdin_used+0x5b>
    122c:	48 89 df             	mov    %rbx,%rdi
    122f:	e8 0c fe ff ff       	call   1040 <printf@plt>
    1234:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    1239:	48 8d 15 c8 1d 00 00 	lea    0x1dc8(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    1240:	25 00 00 00 40       	and    $0x40000000,%eax
    1245:	89 44 24 34          	mov    %eax,0x34(%rsp)
    1249:	74 07                	je     1252 <main+0x1d2>
    124b:	48 8d 15 b2 1d 00 00 	lea    0x1db2(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    1252:	31 c0                	xor    %eax,%eax
    1254:	48 8d 35 0c 1e 00 00 	lea    0x1e0c(%rip),%rsi        # 3067 <_IO_stdin_used+0x67>
    125b:	48 89 df             	mov    %rbx,%rdi
    125e:	e8 dd fd ff ff       	call   1040 <printf@plt>
    1263:	41 8b 45 00          	mov    0x0(%r13),%eax
    1267:	48 8d 15 9a 1d 00 00 	lea    0x1d9a(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    126e:	83 e0 08             	and    $0x8,%eax
    1271:	89 44 24 30          	mov    %eax,0x30(%rsp)
    1275:	74 07                	je     127e <main+0x1fe>
    1277:	48 8d 15 86 1d 00 00 	lea    0x1d86(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    127e:	31 c0                	xor    %eax,%eax
    1280:	48 8d 35 f0 1d 00 00 	lea    0x1df0(%rip),%rsi        # 3077 <_IO_stdin_used+0x77>
    1287:	48 89 df             	mov    %rbx,%rdi
    128a:	e8 b1 fd ff ff       	call   1040 <printf@plt>
    128f:	41 8b 45 00          	mov    0x0(%r13),%eax
    1293:	48 8d 15 6e 1d 00 00 	lea    0x1d6e(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    129a:	83 e0 04             	and    $0x4,%eax
    129d:	89 44 24 2c          	mov    %eax,0x2c(%rsp)
    12a1:	74 07                	je     12aa <main+0x22a>
    12a3:	48 8d 15 5a 1d 00 00 	lea    0x1d5a(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    12aa:	31 c0                	xor    %eax,%eax
    12ac:	48 8d 35 d1 1d 00 00 	lea    0x1dd1(%rip),%rsi        # 3084 <_IO_stdin_used+0x84>
    12b3:	48 89 df             	mov    %rbx,%rdi
    12b6:	e8 85 fd ff ff       	call   1040 <printf@plt>
    12bb:	41 8b 45 00          	mov    0x0(%r13),%eax
    12bf:	48 8d 15 42 1d 00 00 	lea    0x1d42(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    12c6:	83 e0 01             	and    $0x1,%eax
    12c9:	89 44 24 28          	mov    %eax,0x28(%rsp)
    12cd:	74 07                	je     12d6 <main+0x256>
    12cf:	48 8d 15 2e 1d 00 00 	lea    0x1d2e(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    12d6:	31 c0                	xor    %eax,%eax
    12d8:	48 8d 35 b0 1d 00 00 	lea    0x1db0(%rip),%rsi        # 308f <_IO_stdin_used+0x8f>
    12df:	48 89 df             	mov    %rbx,%rdi
    12e2:	e8 59 fd ff ff       	call   1040 <printf@plt>
    12e7:	41 8b 45 04          	mov    0x4(%r13),%eax
    12eb:	48 8d 15 16 1d 00 00 	lea    0x1d16(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    12f2:	25 00 40 00 00       	and    $0x4000,%eax
    12f7:	89 44 24 24          	mov    %eax,0x24(%rsp)
    12fb:	74 07                	je     1304 <main+0x284>
    12fd:	48 8d 15 00 1d 00 00 	lea    0x1d00(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    1304:	31 c0                	xor    %eax,%eax
    1306:	48 8d 35 87 1d 00 00 	lea    0x1d87(%rip),%rsi        # 3094 <_IO_stdin_used+0x94>
    130d:	48 89 df             	mov    %rbx,%rdi
    1310:	e8 2b fd ff ff       	call   1040 <printf@plt>
    1315:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    131a:	48 8d 15 e7 1c 00 00 	lea    0x1ce7(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    1321:	25 00 00 04 00       	and    $0x40000,%eax
    1326:	89 44 24 20          	mov    %eax,0x20(%rsp)
    132a:	74 07                	je     1333 <main+0x2b3>
    132c:	48 8d 15 d1 1c 00 00 	lea    0x1cd1(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    1333:	31 c0                	xor    %eax,%eax
    1335:	48 8d 35 59 1d 00 00 	lea    0x1d59(%rip),%rsi        # 3095 <_IO_stdin_used+0x95>
    133c:	48 89 df             	mov    %rbx,%rdi
    133f:	e8 fc fc ff ff       	call   1040 <printf@plt>
    1344:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    1349:	48 8d 15 b8 1c 00 00 	lea    0x1cb8(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    1350:	25 00 00 01 00       	and    $0x10000,%eax
    1355:	89 44 24 1c          	mov    %eax,0x1c(%rsp)
    1359:	74 07                	je     1362 <main+0x2e2>
    135b:	48 8d 15 a2 1c 00 00 	lea    0x1ca2(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    1362:	31 c0                	xor    %eax,%eax
    1364:	48 8d 35 ec 1c 00 00 	lea    0x1cec(%rip),%rsi        # 3057 <_IO_stdin_used+0x57>
    136b:	48 89 df             	mov    %rbx,%rdi
    136e:	e8 cd fc ff ff       	call   1040 <printf@plt>
    1373:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    1378:	48 8d 15 89 1c 00 00 	lea    0x1c89(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    137f:	25 00 00 02 00       	and    $0x20000,%eax
    1384:	89 44 24 18          	mov    %eax,0x18(%rsp)
    1388:	74 07                	je     1391 <main+0x311>
    138a:	48 8d 15 73 1c 00 00 	lea    0x1c73(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    1391:	31 c0                	xor    %eax,%eax
    1393:	48 8d 35 c8 1c 00 00 	lea    0x1cc8(%rip),%rsi        # 3062 <_IO_stdin_used+0x62>
    139a:	48 89 df             	mov    %rbx,%rdi
    139d:	e8 9e fc ff ff       	call   1040 <printf@plt>
    13a2:	41 8b 45 00          	mov    0x0(%r13),%eax
    13a6:	48 8d 15 5b 1c 00 00 	lea    0x1c5b(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    13ad:	25 00 00 00 02       	and    $0x2000000,%eax
    13b2:	89 44 24 14          	mov    %eax,0x14(%rsp)
    13b6:	74 07                	je     13bf <main+0x33f>
    13b8:	48 8d 15 45 1c 00 00 	lea    0x1c45(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    13bf:	31 c0                	xor    %eax,%eax
    13c1:	48 8d 35 d1 1c 00 00 	lea    0x1cd1(%rip),%rsi        # 3099 <_IO_stdin_used+0x99>
    13c8:	48 89 df             	mov    %rbx,%rdi
    13cb:	e8 70 fc ff ff       	call   1040 <printf@plt>
    13d0:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    13d5:	48 8d 15 2c 1c 00 00 	lea    0x1c2c(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    13dc:	83 e0 04             	and    $0x4,%eax
    13df:	89 44 24 10          	mov    %eax,0x10(%rsp)
    13e3:	74 07                	je     13ec <main+0x36c>
    13e5:	48 8d 15 18 1c 00 00 	lea    0x1c18(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    13ec:	31 c0                	xor    %eax,%eax
    13ee:	48 8d 35 aa 1c 00 00 	lea    0x1caa(%rip),%rsi        # 309f <_IO_stdin_used+0x9f>
    13f5:	48 89 df             	mov    %rbx,%rdi
    13f8:	e8 43 fc ff ff       	call   1040 <printf@plt>
    13fd:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    1402:	48 8d 15 ff 1b 00 00 	lea    0x1bff(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    1409:	25 00 04 00 00       	and    $0x400,%eax
    140e:	89 44 24 0c          	mov    %eax,0xc(%rsp)
    1412:	74 07                	je     141b <main+0x39b>
    1414:	48 8d 15 e9 1b 00 00 	lea    0x1be9(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    141b:	31 c0                	xor    %eax,%eax
    141d:	48 8d 35 82 1c 00 00 	lea    0x1c82(%rip),%rsi        # 30a6 <_IO_stdin_used+0xa6>
    1424:	48 89 df             	mov    %rbx,%rdi
    1427:	e8 14 fc ff ff       	call   1040 <printf@plt>
    142c:	41 8b 44 24 0c       	mov    0xc(%r12),%eax
    1431:	48 8d 15 d0 1b 00 00 	lea    0x1bd0(%rip),%rdx        # 3008 <_IO_stdin_used+0x8>
    1438:	83 e0 40             	and    $0x40,%eax
    143b:	89 44 24 08          	mov    %eax,0x8(%rsp)
    143f:	74 07                	je     1448 <main+0x3c8>
    1441:	48 8d 15 bc 1b 00 00 	lea    0x1bbc(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    1448:	31 c0                	xor    %eax,%eax
    144a:	48 8d 35 5a 1c 00 00 	lea    0x1c5a(%rip),%rsi        # 30ab <_IO_stdin_used+0xab>
    1451:	48 89 df             	mov    %rbx,%rdi
    1454:	e8 e7 fb ff ff       	call   1040 <printf@plt>
    1459:	41 f6 44 24 0c 80    	testb  $0x80,0xc(%r12)
    145f:	0f 84 26 02 00 00    	je     168b <main+0x60b>
    1465:	48 8d 15 98 1b 00 00 	lea    0x1b98(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    146c:	31 c0                	xor    %eax,%eax
    146e:	48 8d 35 3c 1c 00 00 	lea    0x1c3c(%rip),%rsi        # 30b1 <_IO_stdin_used+0xb1>
    1475:	48 89 df             	mov    %rbx,%rdi
    1478:	e8 c3 fb ff ff       	call   1040 <printf@plt>
    147d:	41 f6 45 06 02       	testb  $0x2,0x6(%r13)
    1482:	48 8d 15 7b 1b 00 00 	lea    0x1b7b(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    1489:	0f 84 b9 02 00 00    	je     1748 <main+0x6c8>
    148f:	8b 4c 24 30          	mov    0x30(%rsp),%ecx
    1493:	8b 44 24 2c          	mov    0x2c(%rsp),%eax
    1497:	41 c1 ee 1f          	shr    $0x1f,%r14d
    149b:	8b 7c 24 34          	mov    0x34(%rsp),%edi
    149f:	8b 74 24 0c          	mov    0xc(%rsp),%esi
    14a3:	c1 e9 03             	shr    $0x3,%ecx
    14a6:	c1 e8 02             	shr    $0x2,%eax
    14a9:	c1 ef 1e             	shr    $0x1e,%edi
    14ac:	21 c8                	and    %ecx,%eax
    14ae:	8b 4c 24 38          	mov    0x38(%rsp),%ecx
    14b2:	c1 ee 0a             	shr    $0xa,%esi
    14b5:	21 f8                	and    %edi,%eax
    14b7:	8b 7c 24 28          	mov    0x28(%rsp),%edi
    14bb:	c1 e9 1a             	shr    $0x1a,%ecx
    14be:	44 21 f0             	and    %r14d,%eax
    14c1:	21 c8                	and    %ecx,%eax
    14c3:	8b 4c 24 3c          	mov    0x3c(%rsp),%ecx
    14c7:	c1 e9 17             	shr    $0x17,%ecx
    14ca:	21 c8                	and    %ecx,%eax
    14cc:	8b 4c 24 40          	mov    0x40(%rsp),%ecx
    14d0:	c1 e9 16             	shr    $0x16,%ecx
    14d3:	21 c8                	and    %ecx,%eax
    14d5:	8b 4c 24 44          	mov    0x44(%rsp),%ecx
    14d9:	c1 e9 14             	shr    $0x14,%ecx
    14dc:	21 c8                	and    %ecx,%eax
    14de:	8b 4c 24 48          	mov    0x48(%rsp),%ecx
    14e2:	c1 e9 15             	shr    $0x15,%ecx
    14e5:	21 c8                	and    %ecx,%eax
    14e7:	8b 4c 24 50          	mov    0x50(%rsp),%ecx
    14eb:	c1 e9 0f             	shr    $0xf,%ecx
    14ee:	21 c8                	and    %ecx,%eax
    14f0:	8b 4c 24 58          	mov    0x58(%rsp),%ecx
    14f4:	c1 e9 02             	shr    $0x2,%ecx
    14f7:	21 c1                	and    %eax,%ecx
    14f9:	8b 44 24 08          	mov    0x8(%rsp),%eax
    14fd:	c1 e8 06             	shr    $0x6,%eax
    1500:	21 f0                	and    %esi,%eax
    1502:	8b 74 24 10          	mov    0x10(%rsp),%esi
    1506:	21 f8                	and    %edi,%eax
    1508:	8b 7c 24 24          	mov    0x24(%rsp),%edi
    150c:	c1 ee 02             	shr    $0x2,%esi
    150f:	21 f0                	and    %esi,%eax
    1511:	8b 74 24 14          	mov    0x14(%rsp),%esi
    1515:	c1 ee 19             	shr    $0x19,%esi
    1518:	21 f0                	and    %esi,%eax
    151a:	8b 74 24 18          	mov    0x18(%rsp),%esi
    151e:	c1 ee 11             	shr    $0x11,%esi
    1521:	21 f0                	and    %esi,%eax
    1523:	8b 74 24 1c          	mov    0x1c(%rsp),%esi
    1527:	c1 ee 10             	shr    $0x10,%esi
    152a:	21 f0                	and    %esi,%eax
    152c:	8b 74 24 20          	mov    0x20(%rsp),%esi
    1530:	c1 ef 0e             	shr    $0xe,%edi
    1533:	c1 ee 12             	shr    $0x12,%esi
    1536:	21 fe                	and    %edi,%esi
    1538:	48 89 df             	mov    %rbx,%rdi
    153b:	21 f0                	and    %esi,%eax
    153d:	48 8d 35 74 1b 00 00 	lea    0x1b74(%rip),%rsi        # 30b8 <_IO_stdin_used+0xb8>
    1544:	21 c8                	and    %ecx,%eax
    1546:	41 89 c4             	mov    %eax,%r12d
    1549:	31 c0                	xor    %eax,%eax
    154b:	e8 f0 fa ff ff       	call   1040 <printf@plt>
    1550:	44 89 e0             	mov    %r12d,%eax
    1553:	83 f0 01             	xor    $0x1,%eax
    1556:	45 85 e7             	test   %r12d,%r15d
    1559:	0f 84 1a 01 00 00    	je     1679 <main+0x5f9>
    155f:	31 d2                	xor    %edx,%edx
    1561:	c5 f9 ef c0          	vpxor  %xmm0,%xmm0,%xmm0
    1565:	48 8d 7c 24 60       	lea    0x60(%rsp),%rdi
    156a:	48 89 54 24 60       	mov    %rdx,0x60(%rsp)
    156f:	62 f1 7f 28 7f 84 24 	vmovdqu8 %ymm0,0x70(%rsp)
    1576:	70 00 00 00 
    157a:	c5 f8 77             	vzeroupper
    157d:	e8 de 16 00 00       	call   2c60 <probe_clock_ns.constprop.0>
    1582:	84 c0                	test   %al,%al
    1584:	0f 84 95 00 00 00    	je     161f <main+0x59f>
    158a:	48 8b 44 24 60       	mov    0x60(%rsp),%rax
    158f:	48 8d 5c 24 68       	lea    0x68(%rsp),%rbx
    1594:	49 bc 87 ca eb 85 b1 	movabs $0x9e3779b185ebca87,%r12
    159b:	79 37 9e 
    159e:	48 89 44 24 48       	mov    %rax,0x48(%rsp)
    15a3:	48 89 44 24 58       	mov    %rax,0x58(%rsp)
    15a8:	31 c0                	xor    %eax,%eax
    15aa:	48 89 44 24 50       	mov    %rax,0x50(%rsp)
    15af:	c7 44 24 44 10 00 00 	movl   $0x10,0x44(%rsp)
    15b6:	00 
    15b7:	4c 8b 6c 24 58       	mov    0x58(%rsp),%r13
    15bc:	49 be d3 08 a3 85 88 	movabs $0x243f6a8885a308d3,%r14
    15c3:	6a 3f 24 
    15c6:	4c 89 f2             	mov    %r14,%rdx
    15c9:	b9 00 00 10 00       	mov    $0x100000,%ecx
    15ce:	49 89 d6             	mov    %rdx,%r14
    15d1:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    15d8:	00 00 00 00 
    15dc:	0f 1f 40 00          	nopl   0x0(%rax)
    15e0:	4c 89 f0             	mov    %r14,%rax
    15e3:	48 c1 e8 17          	shr    $0x17,%rax
    15e7:	4c 31 f0             	xor    %r14,%rax
    15ea:	49 0f af c4          	imul   %r12,%rax
    15ee:	48 89 c2             	mov    %rax,%rdx
    15f1:	48 c1 e2 11          	shl    $0x11,%rdx
    15f5:	48 31 d0             	xor    %rdx,%rax
    15f8:	49 89 c6             	mov    %rax,%r14
    15fb:	83 e9 01             	sub    $0x1,%ecx
    15fe:	75 e0                	jne    15e0 <main+0x560>
    1600:	49 89 c7             	mov    %rax,%r15
    1603:	48 c7 44 24 68 00 00 	movq   $0x0,0x68(%rsp)
    160a:	00 00 
    160c:	48 89 df             	mov    %rbx,%rdi
    160f:	4d 89 fe             	mov    %r15,%r14
    1612:	e8 49 16 00 00       	call   2c60 <probe_clock_ns.constprop.0>
    1617:	84 c0                	test   %al,%al
    1619:	0f 85 c1 00 00 00    	jne    16e0 <main+0x660>
    161f:	48 8b 0d 1a 3a 00 00 	mov    0x3a1a(%rip),%rcx        # 5040 <stderr@GLIBC_2.2.5>
    1626:	ba 6a 00 00 00       	mov    $0x6a,%edx
    162b:	be 01 00 00 00       	mov    $0x1,%esi
    1630:	48 8d 3d d9 1a 00 00 	lea    0x1ad9(%rip),%rdi        # 3110 <_IO_stdin_used+0x110>
    1637:	e8 24 fa ff ff       	call   1060 <fwrite@plt>
    163c:	b8 02 00 00 00       	mov    $0x2,%eax
    1641:	eb 36                	jmp    1679 <main+0x5f9>
    1643:	48 8b 7e 08          	mov    0x8(%rsi),%rdi
    1647:	48 8d 35 bd 19 00 00 	lea    0x19bd(%rip),%rsi        # 300b <_IO_stdin_used+0xb>
    164e:	e8 fd f9 ff ff       	call   1050 <strcmp@plt>
    1653:	85 c0                	test   %eax,%eax
    1655:	74 75                	je     16cc <main+0x64c>
    1657:	48 8b 0d e2 39 00 00 	mov    0x39e2(%rip),%rcx        # 5040 <stderr@GLIBC_2.2.5>
    165e:	ba 1e 00 00 00       	mov    $0x1e,%edx
    1663:	be 01 00 00 00       	mov    $0x1,%esi
    1668:	48 8d 3d 11 1b 00 00 	lea    0x1b11(%rip),%rdi        # 3180 <_IO_stdin_used+0x180>
    166f:	e8 ec f9 ff ff       	call   1060 <fwrite@plt>
    1674:	b8 02 00 00 00       	mov    $0x2,%eax
    1679:	48 81 c4 98 00 00 00 	add    $0x98,%rsp
    1680:	5b                   	pop    %rbx
    1681:	41 5c                	pop    %r12
    1683:	41 5d                	pop    %r13
    1685:	41 5e                	pop    %r14
    1687:	41 5f                	pop    %r15
    1689:	5d                   	pop    %rbp
    168a:	c3                   	ret
    168b:	4c 8d 25 76 19 00 00 	lea    0x1976(%rip),%r12        # 3008 <_IO_stdin_used+0x8>
    1692:	31 c0                	xor    %eax,%eax
    1694:	48 8d 35 16 1a 00 00 	lea    0x1a16(%rip),%rsi        # 30b1 <_IO_stdin_used+0xb1>
    169b:	48 89 df             	mov    %rbx,%rdi
    169e:	4c 89 e2             	mov    %r12,%rdx
    16a1:	e8 9a f9 ff ff       	call   1040 <printf@plt>
    16a6:	41 f6 45 06 02       	testb  $0x2,0x6(%r13)
    16ab:	0f 85 a3 00 00 00    	jne    1754 <main+0x6d4>
    16b1:	4c 89 e2             	mov    %r12,%rdx
    16b4:	48 8d 35 fd 19 00 00 	lea    0x19fd(%rip),%rsi        # 30b8 <_IO_stdin_used+0xb8>
    16bb:	48 89 df             	mov    %rbx,%rdi
    16be:	31 c0                	xor    %eax,%eax
    16c0:	e8 7b f9 ff ff       	call   1040 <printf@plt>
    16c5:	b8 01 00 00 00       	mov    $0x1,%eax
    16ca:	eb ad                	jmp    1679 <main+0x5f9>
    16cc:	41 bf 01 00 00 00    	mov    $0x1,%r15d
    16d2:	e9 d4 f9 ff ff       	jmp    10ab <main+0x2b>
    16d7:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
    16de:	00 00 
    16e0:	48 8b 44 24 68       	mov    0x68(%rsp),%rax
    16e5:	49 39 c5             	cmp    %rax,%r13
    16e8:	0f 83 31 ff ff ff    	jae    161f <main+0x59f>
    16ee:	48 8b 4c 24 48       	mov    0x48(%rsp),%rcx
    16f3:	48 89 c6             	mov    %rax,%rsi
    16f6:	48 29 ce             	sub    %rcx,%rsi
    16f9:	48 81 fe 00 94 35 77 	cmp    $0x77359400,%rsi
    1700:	0f 87 19 ff ff ff    	ja     161f <main+0x59f>
    1706:	83 6c 24 44 01       	subl   $0x1,0x44(%rsp)
    170b:	74 08                	je     1715 <main+0x695>
    170d:	49 89 c5             	mov    %rax,%r13
    1710:	e9 b1 fe ff ff       	jmp    15c6 <main+0x546>
    1715:	48 8b 7c 24 58       	mov    0x58(%rsp),%rdi
    171a:	48 8b 4c 24 50       	mov    0x50(%rsp),%rcx
    171f:	48 89 c2             	mov    %rax,%rdx
    1722:	4c 8d 6c 24 70       	lea    0x70(%rsp),%r13
    1727:	48 29 fa             	sub    %rdi,%rdx
    172a:	49 89 54 cd 00       	mov    %rdx,0x0(%r13,%rcx,8)
    172f:	48 83 c1 01          	add    $0x1,%rcx
    1733:	48 89 4c 24 50       	mov    %rcx,0x50(%rsp)
    1738:	48 83 f9 03          	cmp    $0x3,%rcx
    173c:	74 33                	je     1771 <main+0x6f1>
    173e:	48 89 44 24 58       	mov    %rax,0x58(%rsp)
    1743:	e9 67 fe ff ff       	jmp    15af <main+0x52f>
    1748:	4c 8d 25 b9 18 00 00 	lea    0x18b9(%rip),%r12        # 3008 <_IO_stdin_used+0x8>
    174f:	e9 5d ff ff ff       	jmp    16b1 <main+0x631>
    1754:	48 8d 15 a9 18 00 00 	lea    0x18a9(%rip),%rdx        # 3004 <_IO_stdin_used+0x4>
    175b:	48 8d 35 56 19 00 00 	lea    0x1956(%rip),%rsi        # 30b8 <_IO_stdin_used+0xb8>
    1762:	48 89 df             	mov    %rbx,%rdi
    1765:	31 c0                	xor    %eax,%eax
    1767:	e8 d4 f8 ff ff       	call   1040 <printf@plt>
    176c:	e9 54 ff ff ff       	jmp    16c5 <main+0x645>
    1771:	bb 01 00 00 00       	mov    $0x1,%ebx
    1776:	4c 8d 25 41 19 00 00 	lea    0x1941(%rip),%r12        # 30be <_IO_stdin_used+0xbe>
    177d:	49 8b 54 dd f8       	mov    -0x8(%r13,%rbx,8),%rdx
    1782:	89 de                	mov    %ebx,%esi
    1784:	4c 89 e7             	mov    %r12,%rdi
    1787:	31 c0                	xor    %eax,%eax
    1789:	48 83 c3 01          	add    $0x1,%rbx
    178d:	e8 ae f8 ff ff       	call   1040 <printf@plt>
    1792:	48 83 fb 04          	cmp    $0x4,%rbx
    1796:	75 e5                	jne    177d <main+0x6fd>
    1798:	be 00 00 00 01       	mov    $0x1000000,%esi
    179d:	48 8d 3d 32 19 00 00 	lea    0x1932(%rip),%rdi        # 30d6 <_IO_stdin_used+0xd6>
    17a4:	31 c0                	xor    %eax,%eax
    17a6:	e8 95 f8 ff ff       	call   1040 <printf@plt>
    17ab:	4c 89 f6             	mov    %r14,%rsi
    17ae:	48 8d 3d 32 19 00 00 	lea    0x1932(%rip),%rdi        # 30e7 <_IO_stdin_used+0xe7>
    17b5:	31 c0                	xor    %eax,%eax
    17b7:	e8 84 f8 ff ff       	call   1040 <printf@plt>
    17bc:	48 8b 4c 24 70       	mov    0x70(%rsp),%rcx
    17c1:	48 8b 54 24 78       	mov    0x78(%rsp),%rdx
    17c6:	48 8b 84 24 80 00 00 	mov    0x80(%rsp),%rax
    17cd:	00 
    17ce:	48 39 ca             	cmp    %rcx,%rdx
    17d1:	72 03                	jb     17d6 <main+0x756>
    17d3:	48 87 ca             	xchg   %rcx,%rdx
    17d6:	48 39 c8             	cmp    %rcx,%rax
    17d9:	48 89 d6             	mov    %rdx,%rsi
    17dc:	48 8d 3d 18 19 00 00 	lea    0x1918(%rip),%rdi        # 30fb <_IO_stdin_used+0xfb>
    17e3:	48 0f 47 c1          	cmova  %rcx,%rax
    17e7:	48 39 d0             	cmp    %rdx,%rax
    17ea:	48 0f 43 f0          	cmovae %rax,%rsi
    17ee:	31 c0                	xor    %eax,%eax
    17f0:	e8 4b f8 ff ff       	call   1040 <printf@plt>
    17f5:	31 c0                	xor    %eax,%eax
    17f7:	e9 7d fe ff ff       	jmp    1679 <main+0x5f9>
    17fc:	0f 1f 40 00          	nopl   0x0(%rax)

0000000000001800 <__cpu_indicator_init>:
    1800:	f3 0f 1e fa          	endbr64
    1804:	8b 05 56 38 00 00    	mov    0x3856(%rip),%eax        # 5060 <__cpu_model>
    180a:	85 c0                	test   %eax,%eax
    180c:	0f 85 37 07 00 00    	jne    1f49 <__cpu_indicator_init+0x749>
    1812:	41 57                	push   %r15
    1814:	31 c0                	xor    %eax,%eax
    1816:	41 56                	push   %r14
    1818:	41 55                	push   %r13
    181a:	41 54                	push   %r12
    181c:	55                   	push   %rbp
    181d:	53                   	push   %rbx
    181e:	0f a2                	cpuid
    1820:	85 c0                	test   %eax,%eax
    1822:	0f 84 09 07 00 00    	je     1f31 <__cpu_indicator_init+0x731>
    1828:	31 c0                	xor    %eax,%eax
    182a:	0f a2                	cpuid
    182c:	41 89 db             	mov    %ebx,%r11d
    182f:	89 c7                	mov    %eax,%edi
    1831:	85 c0                	test   %eax,%eax
    1833:	0f 8e f8 06 00 00    	jle    1f31 <__cpu_indicator_init+0x731>
    1839:	31 c0                	xor    %eax,%eax
    183b:	0f a2                	cpuid
    183d:	85 c0                	test   %eax,%eax
    183f:	0f 84 ec 06 00 00    	je     1f31 <__cpu_indicator_init+0x731>
    1845:	b8 01 00 00 00       	mov    $0x1,%eax
    184a:	0f a2                	cpuid
    184c:	41 89 c1             	mov    %eax,%r9d
    184f:	c1 e8 04             	shr    $0x4,%eax
    1852:	89 cb                	mov    %ecx,%ebx
    1854:	41 89 d7             	mov    %edx,%r15d
    1857:	83 e0 0f             	and    $0xf,%eax
    185a:	45 89 ca             	mov    %r9d,%r10d
    185d:	41 89 c8             	mov    %ecx,%r8d
    1860:	89 44 24 f8          	mov    %eax,-0x8(%rsp)
    1864:	44 89 c8             	mov    %r9d,%eax
    1867:	41 c1 ea 08          	shr    $0x8,%r10d
    186b:	c1 e8 0c             	shr    $0xc,%eax
    186e:	41 83 e2 0f          	and    $0xf,%r10d
    1872:	25 f0 00 00 00       	and    $0xf0,%eax
    1877:	89 44 24 fc          	mov    %eax,-0x4(%rsp)
    187b:	81 e3 00 00 00 08    	and    $0x8000000,%ebx
    1881:	0f 85 c5 06 00 00    	jne    1f4c <__cpu_indicator_init+0x74c>
    1887:	45 31 f6             	xor    %r14d,%r14d
    188a:	45 31 ed             	xor    %r13d,%r13d
    188d:	45 31 e4             	xor    %r12d,%r12d
    1890:	31 ed                	xor    %ebp,%ebp
    1892:	41 f7 c7 00 80 00 00 	test   $0x8000,%r15d
    1899:	74 07                	je     18a2 <__cpu_indicator_init+0xa2>
    189b:	83 0d ca 37 00 00 01 	orl    $0x1,0x37ca(%rip)        # 506c <__cpu_model+0xc>
    18a2:	41 f7 c7 00 00 80 00 	test   $0x800000,%r15d
    18a9:	74 07                	je     18b2 <__cpu_indicator_init+0xb2>
    18ab:	83 0d ba 37 00 00 02 	orl    $0x2,0x37ba(%rip)        # 506c <__cpu_model+0xc>
    18b2:	41 f7 c7 00 00 00 02 	test   $0x2000000,%r15d
    18b9:	74 07                	je     18c2 <__cpu_indicator_init+0xc2>
    18bb:	83 0d aa 37 00 00 08 	orl    $0x8,0x37aa(%rip)        # 506c <__cpu_model+0xc>
    18c2:	41 f7 c7 00 00 00 04 	test   $0x4000000,%r15d
    18c9:	74 07                	je     18d2 <__cpu_indicator_init+0xd2>
    18cb:	83 0d 9a 37 00 00 10 	orl    $0x10,0x379a(%rip)        # 506c <__cpu_model+0xc>
    18d2:	8b 35 78 37 00 00    	mov    0x3778(%rip),%esi        # 5050 <__cpu_features2>
    18d8:	41 f7 c7 00 01 00 00 	test   $0x100,%r15d
    18df:	0f 85 41 07 00 00    	jne    2026 <__cpu_indicator_init+0x826>
    18e5:	41 81 e7 00 00 00 01 	and    $0x1000000,%r15d
    18ec:	0f 85 56 07 00 00    	jne    2048 <__cpu_indicator_init+0x848>
    18f2:	41 f7 c0 00 00 80 00 	test   $0x800000,%r8d
    18f9:	74 07                	je     1902 <__cpu_indicator_init+0x102>
    18fb:	83 0d 6a 37 00 00 04 	orl    $0x4,0x376a(%rip)        # 506c <__cpu_model+0xc>
    1902:	44 89 c0             	mov    %r8d,%eax
    1905:	25 00 00 00 02       	and    $0x2000000,%eax
    190a:	74 0a                	je     1916 <__cpu_indicator_init+0x116>
    190c:	81 0d 56 37 00 00 00 	orl    $0x40000,0x3756(%rip)        # 506c <__cpu_model+0xc>
    1913:	00 04 00 
    1916:	41 f6 c0 02          	test   $0x2,%r8b
    191a:	74 0a                	je     1926 <__cpu_indicator_init+0x126>
    191c:	81 0d 46 37 00 00 00 	orl    $0x80000,0x3746(%rip)        # 506c <__cpu_model+0xc>
    1923:	00 08 00 
    1926:	41 f6 c0 01          	test   $0x1,%r8b
    192a:	74 07                	je     1933 <__cpu_indicator_init+0x133>
    192c:	83 0d 39 37 00 00 20 	orl    $0x20,0x3739(%rip)        # 506c <__cpu_model+0xc>
    1933:	41 f7 c0 00 02 00 00 	test   $0x200,%r8d
    193a:	74 07                	je     1943 <__cpu_indicator_init+0x143>
    193c:	83 0d 29 37 00 00 40 	orl    $0x40,0x3729(%rip)        # 506c <__cpu_model+0xc>
    1943:	41 f7 c0 00 00 08 00 	test   $0x80000,%r8d
    194a:	74 0a                	je     1956 <__cpu_indicator_init+0x156>
    194c:	81 0d 16 37 00 00 80 	orl    $0x80,0x3716(%rip)        # 506c <__cpu_model+0xc>
    1953:	00 00 00 
    1956:	41 f7 c0 00 00 10 00 	test   $0x100000,%r8d
    195d:	74 0a                	je     1969 <__cpu_indicator_init+0x169>
    195f:	81 0d 03 37 00 00 00 	orl    $0x100,0x3703(%rip)        # 506c <__cpu_model+0xc>
    1966:	01 00 00 
    1969:	85 db                	test   %ebx,%ebx
    196b:	0f 85 c6 06 00 00    	jne    2037 <__cpu_indicator_init+0x837>
    1971:	41 f7 c0 00 20 00 00 	test   $0x2000,%r8d
    1978:	0f 85 07 07 00 00    	jne    2085 <__cpu_indicator_init+0x885>
    197e:	41 f7 c0 00 00 40 00 	test   $0x400000,%r8d
    1985:	0f 85 e9 06 00 00    	jne    2074 <__cpu_indicator_init+0x874>
    198b:	85 c0                	test   %eax,%eax
    198d:	74 0a                	je     1999 <__cpu_indicator_init+0x199>
    198f:	81 0d d3 36 00 00 00 	orl    $0x40000,0x36d3(%rip)        # 506c <__cpu_model+0xc>
    1996:	00 04 00 
    1999:	41 f7 c0 00 00 00 40 	test   $0x40000000,%r8d
    19a0:	0f 85 c2 06 00 00    	jne    2068 <__cpu_indicator_init+0x868>
    19a6:	41 f7 c0 00 00 00 04 	test   $0x4000000,%r8d
    19ad:	0f 85 a6 06 00 00    	jne    2059 <__cpu_indicator_init+0x859>
    19b3:	85 ed                	test   %ebp,%ebp
    19b5:	74 33                	je     19ea <__cpu_indicator_init+0x1ea>
    19b7:	41 f7 c0 00 00 00 10 	test   $0x10000000,%r8d
    19be:	74 0a                	je     19ca <__cpu_indicator_init+0x1ca>
    19c0:	81 0d a2 36 00 00 00 	orl    $0x200,0x36a2(%rip)        # 506c <__cpu_model+0xc>
    19c7:	02 00 00 
    19ca:	41 f7 c0 00 10 00 00 	test   $0x1000,%r8d
    19d1:	74 0a                	je     19dd <__cpu_indicator_init+0x1dd>
    19d3:	81 0d 8f 36 00 00 00 	orl    $0x4000,0x368f(%rip)        # 506c <__cpu_model+0xc>
    19da:	40 00 00 
    19dd:	41 81 e0 00 00 00 20 	and    $0x20000000,%r8d
    19e4:	0f 85 fb 0d 00 00    	jne    27e5 <__cpu_indicator_init+0xfe5>
    19ea:	83 ff 06             	cmp    $0x6,%edi
    19ed:	0f 86 13 04 00 00    	jbe    1e06 <__cpu_indicator_init+0x606>
    19f3:	b8 07 00 00 00       	mov    $0x7,%eax
    19f8:	31 c9                	xor    %ecx,%ecx
    19fa:	0f a2                	cpuid
    19fc:	41 89 c8             	mov    %ecx,%r8d
    19ff:	f6 c3 08             	test   $0x8,%bl
    1a02:	74 0a                	je     1a0e <__cpu_indicator_init+0x20e>
    1a04:	81 0d 5e 36 00 00 00 	orl    $0x10000,0x365e(%rip)        # 506c <__cpu_model+0xc>
    1a0b:	00 01 00 
    1a0e:	f6 c3 04             	test   $0x4,%bl
    1a11:	0f 85 bf 0d 00 00    	jne    27d6 <__cpu_indicator_init+0xfd6>
    1a17:	f6 c3 10             	test   $0x10,%bl
    1a1a:	0f 85 c7 0c 00 00    	jne    26e7 <__cpu_indicator_init+0xee7>
    1a20:	f6 c7 08             	test   $0x8,%bh
    1a23:	0f 85 af 0c 00 00    	jne    26d8 <__cpu_indicator_init+0xed8>
    1a29:	85 ed                	test   %ebp,%ebp
    1a2b:	74 29                	je     1a56 <__cpu_indicator_init+0x256>
    1a2d:	f6 c3 20             	test   $0x20,%bl
    1a30:	74 0a                	je     1a3c <__cpu_indicator_init+0x23c>
    1a32:	81 0d 30 36 00 00 00 	orl    $0x400,0x3630(%rip)        # 506c <__cpu_model+0xc>
    1a39:	04 00 00 
    1a3c:	41 f7 c0 00 04 00 00 	test   $0x400,%r8d
    1a43:	0f 85 84 08 00 00    	jne    22cd <__cpu_indicator_init+0xacd>
    1a49:	41 f7 c0 00 02 00 00 	test   $0x200,%r8d
    1a50:	0f 85 68 08 00 00    	jne    22be <__cpu_indicator_init+0xabe>
    1a56:	f6 c7 01             	test   $0x1,%bh
    1a59:	74 0a                	je     1a65 <__cpu_indicator_init+0x265>
    1a5b:	81 0d 07 36 00 00 00 	orl    $0x20000,0x3607(%rip)        # 506c <__cpu_model+0xc>
    1a62:	00 02 00 
    1a65:	f6 c3 01             	test   $0x1,%bl
    1a68:	0f 85 a5 0c 00 00    	jne    2713 <__cpu_indicator_init+0xf13>
    1a6e:	f7 c3 00 00 04 00    	test   $0x40000,%ebx
    1a74:	0f 85 8d 0c 00 00    	jne    2707 <__cpu_indicator_init+0xf07>
    1a7a:	f7 c3 00 00 08 00    	test   $0x80000,%ebx
    1a80:	0f 85 53 0e 00 00    	jne    28d9 <__cpu_indicator_init+0x10d9>
    1a86:	f7 c3 00 00 00 20    	test   $0x20000000,%ebx
    1a8c:	0f 85 38 0e 00 00    	jne    28ca <__cpu_indicator_init+0x10ca>
    1a92:	f7 c3 00 00 80 00    	test   $0x800000,%ebx
    1a98:	0f 85 1b 0e 00 00    	jne    28b9 <__cpu_indicator_init+0x10b9>
    1a9e:	f7 c3 00 00 00 01    	test   $0x1000000,%ebx
    1aa4:	0f 85 fe 0d 00 00    	jne    28a8 <__cpu_indicator_init+0x10a8>
    1aaa:	41 f6 c0 01          	test   $0x1,%r8b
    1aae:	0f 85 e8 0d 00 00    	jne    289c <__cpu_indicator_init+0x109c>
    1ab4:	41 f6 c0 10          	test   $0x10,%r8b
    1ab8:	0f 85 d2 0d 00 00    	jne    2890 <__cpu_indicator_init+0x1090>
    1abe:	41 f7 c0 00 00 40 00 	test   $0x400000,%r8d
    1ac5:	0f 85 b9 0d 00 00    	jne    2884 <__cpu_indicator_init+0x1084>
    1acb:	41 f7 c0 00 01 00 00 	test   $0x100,%r8d
    1ad2:	0f 85 9e 0d 00 00    	jne    2876 <__cpu_indicator_init+0x1076>
    1ad8:	41 f7 c0 00 00 00 08 	test   $0x8000000,%r8d
    1adf:	0f 85 80 0d 00 00    	jne    2865 <__cpu_indicator_init+0x1065>
    1ae5:	41 f7 c0 00 00 00 10 	test   $0x10000000,%r8d
    1aec:	0f 85 62 0d 00 00    	jne    2854 <__cpu_indicator_init+0x1054>
    1af2:	41 f7 c0 00 00 00 20 	test   $0x20000000,%r8d
    1af9:	0f 85 44 0d 00 00    	jne    2843 <__cpu_indicator_init+0x1043>
    1aff:	41 f7 c0 00 00 00 02 	test   $0x2000000,%r8d
    1b06:	0f 85 26 0d 00 00    	jne    2832 <__cpu_indicator_init+0x1032>
    1b0c:	41 f6 c0 20          	test   $0x20,%r8b
    1b10:	0f 85 0d 0d 00 00    	jne    2823 <__cpu_indicator_init+0x1023>
    1b16:	41 f6 c0 80          	test   $0x80,%r8b
    1b1a:	0f 85 f4 0c 00 00    	jne    2814 <__cpu_indicator_init+0x1014>
    1b20:	f6 c6 40             	test   $0x40,%dh
    1b23:	0f 85 dc 0c 00 00    	jne    2805 <__cpu_indicator_init+0x1005>
    1b29:	f7 c2 00 00 01 00    	test   $0x10000,%edx
    1b2f:	0f 85 c1 0c 00 00    	jne    27f6 <__cpu_indicator_init+0xff6>
    1b35:	f7 c2 00 00 04 00    	test   $0x40000,%edx
    1b3b:	0f 85 73 0c 00 00    	jne    27b4 <__cpu_indicator_init+0xfb4>
    1b41:	f7 c2 00 00 10 00    	test   $0x100000,%edx
    1b47:	0f 85 56 0c 00 00    	jne    27a3 <__cpu_indicator_init+0xfa3>
    1b4d:	f6 c2 20             	test   $0x20,%dl
    1b50:	0f 85 a2 0b 00 00    	jne    26f8 <__cpu_indicator_init+0xef8>
    1b56:	45 85 ed             	test   %r13d,%r13d
    1b59:	74 24                	je     1b7f <__cpu_indicator_init+0x37f>
    1b5b:	f7 c2 00 00 00 01    	test   $0x1000000,%edx
    1b61:	0f 85 fe 06 00 00    	jne    2265 <__cpu_indicator_init+0xa65>
    1b67:	f7 c2 00 00 00 02    	test   $0x2000000,%edx
    1b6d:	0f 85 c7 06 00 00    	jne    223a <__cpu_indicator_init+0xa3a>
    1b73:	f7 c2 00 00 40 00    	test   $0x400000,%edx
    1b79:	0f 85 ac 06 00 00    	jne    222b <__cpu_indicator_init+0xa2b>
    1b7f:	45 85 e4             	test   %r12d,%r12d
    1b82:	0f 84 06 01 00 00    	je     1c8e <__cpu_indicator_init+0x48e>
    1b88:	f7 c3 00 00 01 00    	test   $0x10000,%ebx
    1b8e:	74 0a                	je     1b9a <__cpu_indicator_init+0x39a>
    1b90:	81 0d d2 34 00 00 00 	orl    $0x8000,0x34d2(%rip)        # 506c <__cpu_model+0xc>
    1b97:	80 00 00 
    1b9a:	85 db                	test   %ebx,%ebx
    1b9c:	0f 88 12 06 00 00    	js     21b4 <__cpu_indicator_init+0x9b4>
    1ba2:	f7 c3 00 00 00 40    	test   $0x40000000,%ebx
    1ba8:	74 0a                	je     1bb4 <__cpu_indicator_init+0x3b4>
    1baa:	81 0d b8 34 00 00 00 	orl    $0x200000,0x34b8(%rip)        # 506c <__cpu_model+0xc>
    1bb1:	00 20 00 
    1bb4:	f7 c3 00 00 02 00    	test   $0x20000,%ebx
    1bba:	74 0a                	je     1bc6 <__cpu_indicator_init+0x3c6>
    1bbc:	81 0d a6 34 00 00 00 	orl    $0x400000,0x34a6(%rip)        # 506c <__cpu_model+0xc>
    1bc3:	00 40 00 
    1bc6:	f7 c3 00 00 00 10    	test   $0x10000000,%ebx
    1bcc:	74 0a                	je     1bd8 <__cpu_indicator_init+0x3d8>
    1bce:	81 0d 94 34 00 00 00 	orl    $0x800000,0x3494(%rip)        # 506c <__cpu_model+0xc>
    1bd5:	00 80 00 
    1bd8:	f7 c3 00 00 00 04    	test   $0x4000000,%ebx
    1bde:	74 0a                	je     1bea <__cpu_indicator_init+0x3ea>
    1be0:	81 0d 82 34 00 00 00 	orl    $0x2000000,0x3482(%rip)        # 506c <__cpu_model+0xc>
    1be7:	00 00 02 
    1bea:	f7 c3 00 00 00 08    	test   $0x8000000,%ebx
    1bf0:	74 0a                	je     1bfc <__cpu_indicator_init+0x3fc>
    1bf2:	81 0d 70 34 00 00 00 	orl    $0x1000000,0x3470(%rip)        # 506c <__cpu_model+0xc>
    1bf9:	00 00 01 
    1bfc:	81 e3 00 00 20 00    	and    $0x200000,%ebx
    1c02:	74 0a                	je     1c0e <__cpu_indicator_init+0x40e>
    1c04:	81 0d 5e 34 00 00 00 	orl    $0x8000000,0x345e(%rip)        # 506c <__cpu_model+0xc>
    1c0b:	00 00 08 
    1c0e:	41 f6 c0 02          	test   $0x2,%r8b
    1c12:	74 0a                	je     1c1e <__cpu_indicator_init+0x41e>
    1c14:	81 0d 4e 34 00 00 00 	orl    $0x4000000,0x344e(%rip)        # 506c <__cpu_model+0xc>
    1c1b:	00 00 04 
    1c1e:	41 f6 c0 40          	test   $0x40,%r8b
    1c22:	74 0a                	je     1c2e <__cpu_indicator_init+0x42e>
    1c24:	81 0d 3e 34 00 00 00 	orl    $0x80000000,0x343e(%rip)        # 506c <__cpu_model+0xc>
    1c2b:	00 00 80 
    1c2e:	41 f7 c0 00 08 00 00 	test   $0x800,%r8d
    1c35:	0f 85 1c 06 00 00    	jne    2257 <__cpu_indicator_init+0xa57>
    1c3b:	41 f7 c0 00 10 00 00 	test   $0x1000,%r8d
    1c42:	0f 85 01 06 00 00    	jne    2249 <__cpu_indicator_init+0xa49>
    1c48:	41 f7 c0 00 40 00 00 	test   $0x4000,%r8d
    1c4f:	74 0a                	je     1c5b <__cpu_indicator_init+0x45b>
    1c51:	81 0d 11 34 00 00 00 	orl    $0x40000000,0x3411(%rip)        # 506c <__cpu_model+0xc>
    1c58:	00 00 40 
    1c5b:	f6 c2 04             	test   $0x4,%dl
    1c5e:	74 0a                	je     1c6a <__cpu_indicator_init+0x46a>
    1c60:	81 0d 02 34 00 00 00 	orl    $0x10000000,0x3402(%rip)        # 506c <__cpu_model+0xc>
    1c67:	00 00 10 
    1c6a:	f6 c2 08             	test   $0x8,%dl
    1c6d:	74 0a                	je     1c79 <__cpu_indicator_init+0x479>
    1c6f:	81 0d f3 33 00 00 00 	orl    $0x20000000,0x33f3(%rip)        # 506c <__cpu_model+0xc>
    1c76:	00 00 20 
    1c79:	f6 c6 01             	test   $0x1,%dh
    1c7c:	0f 85 f2 05 00 00    	jne    2274 <__cpu_indicator_init+0xa74>
    1c82:	81 e2 00 00 80 00    	and    $0x800000,%edx
    1c88:	0f 85 8e 05 00 00    	jne    221c <__cpu_indicator_init+0xa1c>
    1c8e:	85 c0                	test   %eax,%eax
    1c90:	0f 84 00 04 00 00    	je     2096 <__cpu_indicator_init+0x896>
    1c96:	b8 07 00 00 00       	mov    $0x7,%eax
    1c9b:	b9 01 00 00 00       	mov    $0x1,%ecx
    1ca0:	0f a2                	cpuid
    1ca2:	a9 00 00 40 00       	test   $0x400000,%eax
    1ca7:	0f 85 60 05 00 00    	jne    220d <__cpu_indicator_init+0xa0d>
    1cad:	a8 80                	test   $0x80,%al
    1caf:	0f 85 3b 05 00 00    	jne    21f0 <__cpu_indicator_init+0x9f0>
    1cb5:	f6 c6 40             	test   $0x40,%dh
    1cb8:	0f 85 23 05 00 00    	jne    21e1 <__cpu_indicator_init+0x9e1>
    1cbe:	a8 08                	test   $0x8,%al
    1cc0:	0f 85 0c 05 00 00    	jne    21d2 <__cpu_indicator_init+0x9d2>
    1cc6:	f6 c6 80             	test   $0x80,%dh
    1cc9:	0f 85 f4 04 00 00    	jne    21c3 <__cpu_indicator_init+0x9c3>
    1ccf:	85 ed                	test   %ebp,%ebp
    1cd1:	74 4c                	je     1d1f <__cpu_indicator_init+0x51f>
    1cd3:	a8 10                	test   $0x10,%al
    1cd5:	0f 85 cc 0c 00 00    	jne    29a7 <__cpu_indicator_init+0x11a7>
    1cdb:	a9 00 00 80 00       	test   $0x800000,%eax
    1ce0:	0f 85 b5 0c 00 00    	jne    299b <__cpu_indicator_init+0x119b>
    1ce6:	f6 c2 10             	test   $0x10,%dl
    1ce9:	0f 85 a0 0c 00 00    	jne    298f <__cpu_indicator_init+0x118f>
    1cef:	f6 c2 20             	test   $0x20,%dl
    1cf2:	0f 85 8b 0c 00 00    	jne    2983 <__cpu_indicator_init+0x1183>
    1cf8:	f6 c6 04             	test   $0x4,%dh
    1cfb:	0f 85 73 0c 00 00    	jne    2974 <__cpu_indicator_init+0x1174>
    1d01:	a8 02                	test   $0x2,%al
    1d03:	0f 85 5c 0c 00 00    	jne    2965 <__cpu_indicator_init+0x1165>
    1d09:	a8 01                	test   $0x1,%al
    1d0b:	0f 85 45 0c 00 00    	jne    2956 <__cpu_indicator_init+0x1156>
    1d11:	a8 04                	test   $0x4,%al
    1d13:	74 0a                	je     1d1f <__cpu_indicator_init+0x51f>
    1d15:	81 0d 39 33 00 00 00 	orl    $0x4000,0x3339(%rip)        # 5058 <__cpu_features2+0x8>
    1d1c:	40 00 00 
    1d1f:	45 85 e4             	test   %r12d,%r12d
    1d22:	74 13                	je     1d37 <__cpu_indicator_init+0x537>
    1d24:	a8 20                	test   $0x20,%al
    1d26:	0f 85 1c 0c 00 00    	jne    2948 <__cpu_indicator_init+0x1148>
    1d2c:	41 89 d4             	mov    %edx,%r12d
    1d2f:	41 c1 ec 13          	shr    $0x13,%r12d
    1d33:	41 83 e4 01          	and    $0x1,%r12d
    1d37:	45 85 ed             	test   %r13d,%r13d
    1d3a:	74 1a                	je     1d56 <__cpu_indicator_init+0x556>
    1d3c:	a9 00 00 20 00       	test   $0x200000,%eax
    1d41:	0f 85 f2 0b 00 00    	jne    2939 <__cpu_indicator_init+0x1139>
    1d47:	f6 c6 01             	test   $0x1,%dh
    1d4a:	74 0a                	je     1d56 <__cpu_indicator_init+0x556>
    1d4c:	81 0d 02 33 00 00 00 	orl    $0x400,0x3302(%rip)        # 5058 <__cpu_features2+0x8>
    1d53:	04 00 00 
    1d56:	45 85 f6             	test   %r14d,%r14d
    1d59:	74 12                	je     1d6d <__cpu_indicator_init+0x56d>
    1d5b:	81 e2 00 00 20 00    	and    $0x200000,%edx
    1d61:	74 0a                	je     1d6d <__cpu_indicator_init+0x56d>
    1d63:	81 0d eb 32 00 00 00 	orl    $0x8000,0x32eb(%rip)        # 5058 <__cpu_features2+0x8>
    1d6a:	80 00 00 
    1d6d:	83 ff 0c             	cmp    $0xc,%edi
    1d70:	0f 86 90 00 00 00    	jbe    1e06 <__cpu_indicator_init+0x606>
    1d76:	b8 0d 00 00 00       	mov    $0xd,%eax
    1d7b:	b9 01 00 00 00       	mov    $0x1,%ecx
    1d80:	0f a2                	cpuid
    1d82:	a8 01                	test   $0x1,%al
    1d84:	0f 85 16 05 00 00    	jne    22a0 <__cpu_indicator_init+0xaa0>
    1d8a:	a8 02                	test   $0x2,%al
    1d8c:	0f 85 ff 04 00 00    	jne    2291 <__cpu_indicator_init+0xa91>
    1d92:	a8 08                	test   $0x8,%al
    1d94:	0f 85 e8 04 00 00    	jne    2282 <__cpu_indicator_init+0xa82>
    1d9a:	83 ff 13             	cmp    $0x13,%edi
    1d9d:	76 67                	jbe    1e06 <__cpu_indicator_init+0x606>
    1d9f:	b8 14 00 00 00       	mov    $0x14,%eax
    1da4:	31 c9                	xor    %ecx,%ecx
    1da6:	0f a2                	cpuid
    1da8:	80 e3 10             	and    $0x10,%bl
    1dab:	0f 85 47 0b 00 00    	jne    28f8 <__cpu_indicator_init+0x10f8>
    1db1:	83 ff 18             	cmp    $0x18,%edi
    1db4:	76 50                	jbe    1e06 <__cpu_indicator_init+0x606>
    1db6:	b8 19 00 00 00       	mov    $0x19,%eax
    1dbb:	0f a2                	cpuid
    1dbd:	f6 c3 01             	test   $0x1,%bl
    1dc0:	0f 85 44 05 00 00    	jne    230a <__cpu_indicator_init+0xb0a>
    1dc6:	83 ff 23             	cmp    $0x23,%edi
    1dc9:	76 3b                	jbe    1e06 <__cpu_indicator_init+0x606>
    1dcb:	45 85 e4             	test   %r12d,%r12d
    1dce:	74 36                	je     1e06 <__cpu_indicator_init+0x606>
    1dd0:	b8 24 00 00 00       	mov    $0x24,%eax
    1dd5:	31 c9                	xor    %ecx,%ecx
    1dd7:	0f a2                	cpuid
    1dd9:	89 d8                	mov    %ebx,%eax
    1ddb:	25 00 00 04 00       	and    $0x40000,%eax
    1de0:	81 e3 00 00 02 00    	and    $0x20000,%ebx
    1de6:	0f 84 96 01 00 00    	je     1f82 <__cpu_indicator_init+0x782>
    1dec:	8b 15 66 32 00 00    	mov    0x3266(%rip),%edx        # 5058 <__cpu_features2+0x8>
    1df2:	81 ca 00 00 02 00    	or     $0x20000,%edx
    1df8:	89 15 5a 32 00 00    	mov    %edx,0x325a(%rip)        # 5058 <__cpu_features2+0x8>
    1dfe:	85 c0                	test   %eax,%eax
    1e00:	0f 85 84 01 00 00    	jne    1f8a <__cpu_indicator_init+0x78a>
    1e06:	b8 00 00 00 80       	mov    $0x80000000,%eax
    1e0b:	0f a2                	cpuid
    1e0d:	89 c7                	mov    %eax,%edi
    1e0f:	3d 00 00 00 80       	cmp    $0x80000000,%eax
    1e14:	0f 86 bc 00 00 00    	jbe    1ed6 <__cpu_indicator_init+0x6d6>
    1e1a:	b8 01 00 00 80       	mov    $0x80000001,%eax
    1e1f:	0f a2                	cpuid
    1e21:	f6 c1 40             	test   $0x40,%cl
    1e24:	74 0a                	je     1e30 <__cpu_indicator_init+0x630>
    1e26:	81 0d 3c 32 00 00 00 	orl    $0x800,0x323c(%rip)        # 506c <__cpu_model+0xc>
    1e2d:	08 00 00 
    1e30:	f6 c1 01             	test   $0x1,%cl
    1e33:	0f 85 8c 09 00 00    	jne    27c5 <__cpu_indicator_init+0xfc5>
    1e39:	89 c8                	mov    %ecx,%eax
    1e3b:	83 e0 20             	and    $0x20,%eax
    1e3e:	0f 85 4e 09 00 00    	jne    2792 <__cpu_indicator_init+0xf92>
    1e44:	f6 c5 80             	test   $0x80,%ch
    1e47:	0f 85 34 09 00 00    	jne    2781 <__cpu_indicator_init+0xf81>
    1e4d:	f7 c1 00 00 20 00    	test   $0x200000,%ecx
    1e53:	0f 85 19 09 00 00    	jne    2772 <__cpu_indicator_init+0xf72>
    1e59:	85 c0                	test   %eax,%eax
    1e5b:	0f 85 00 09 00 00    	jne    2761 <__cpu_indicator_init+0xf61>
    1e61:	f6 c5 01             	test   $0x1,%ch
    1e64:	0f 85 eb 08 00 00    	jne    2755 <__cpu_indicator_init+0xf55>
    1e6a:	f7 c1 00 00 00 20    	test   $0x20000000,%ecx
    1e70:	0f 85 ce 08 00 00    	jne    2744 <__cpu_indicator_init+0xf44>
    1e76:	f7 c2 00 00 00 20    	test   $0x20000000,%edx
    1e7c:	0f 85 b1 08 00 00    	jne    2733 <__cpu_indicator_init+0xf33>
    1e82:	f7 c2 00 00 00 40    	test   $0x40000000,%edx
    1e88:	0f 85 96 08 00 00    	jne    2724 <__cpu_indicator_init+0xf24>
    1e8e:	85 d2                	test   %edx,%edx
    1e90:	0f 88 54 0a 00 00    	js     28ea <__cpu_indicator_init+0x10ea>
    1e96:	85 ed                	test   %ebp,%ebp
    1e98:	74 1b                	je     1eb5 <__cpu_indicator_init+0x6b5>
    1e9a:	f7 c1 00 00 01 00    	test   $0x10000,%ecx
    1ea0:	74 0a                	je     1eac <__cpu_indicator_init+0x6ac>
    1ea2:	81 0d c0 31 00 00 00 	orl    $0x1000,0x31c0(%rip)        # 506c <__cpu_model+0xc>
    1ea9:	10 00 00 
    1eac:	80 e5 08             	and    $0x8,%ch
    1eaf:	0f 85 f0 02 00 00    	jne    21a5 <__cpu_indicator_init+0x9a5>
    1eb5:	81 ff 07 00 00 80    	cmp    $0x80000007,%edi
    1ebb:	76 19                	jbe    1ed6 <__cpu_indicator_init+0x6d6>
    1ebd:	b8 08 00 00 80       	mov    $0x80000008,%eax
    1ec2:	0f a2                	cpuid
    1ec4:	f6 c3 01             	test   $0x1,%bl
    1ec7:	0f 85 2f 03 00 00    	jne    21fc <__cpu_indicator_init+0x9fc>
    1ecd:	80 e7 02             	and    $0x2,%bh
    1ed0:	0f 85 d9 03 00 00    	jne    22af <__cpu_indicator_init+0xaaf>
    1ed6:	41 81 fb 47 65 6e 75 	cmp    $0x756e6547,%r11d
    1edd:	0f 84 b6 00 00 00    	je     1f99 <__cpu_indicator_init+0x799>
    1ee3:	41 81 fb 41 75 74 68 	cmp    $0x68747541,%r11d
    1eea:	0f 84 ae 01 00 00    	je     209e <__cpu_indicator_init+0x89e>
    1ef0:	41 81 fb 43 65 6e 74 	cmp    $0x746e6543,%r11d
    1ef7:	0f 94 c2             	sete   %dl
    1efa:	41 83 fa 06          	cmp    $0x6,%r10d
    1efe:	0f 87 ae 01 00 00    	ja     20b2 <__cpu_indicator_init+0x8b2>
    1f04:	b8 05 00 00 00       	mov    $0x5,%eax
    1f09:	84 d2                	test   %dl,%dl
    1f0b:	0f 84 a1 01 00 00    	je     20b2 <__cpu_indicator_init+0x8b2>
    1f11:	89 05 49 31 00 00    	mov    %eax,0x3149(%rip)        # 5060 <__cpu_model>
    1f17:	f7 c6 00 00 80 00    	test   $0x800000,%esi
    1f1d:	74 0e                	je     1f2d <__cpu_indicator_init+0x72d>
    1f1f:	8b 05 47 31 00 00    	mov    0x3147(%rip),%eax        # 506c <__cpu_model+0xc>
    1f25:	a8 10                	test   $0x10,%al
    1f27:	0f 85 be 01 00 00    	jne    20eb <__cpu_indicator_init+0x8eb>
    1f2d:	31 c0                	xor    %eax,%eax
    1f2f:	eb 0d                	jmp    1f3e <__cpu_indicator_init+0x73e>
    1f31:	c7 05 25 31 00 00 04 	movl   $0x4,0x3125(%rip)        # 5060 <__cpu_model>
    1f38:	00 00 00 
    1f3b:	83 c8 ff             	or     $0xffffffff,%eax
    1f3e:	5b                   	pop    %rbx
    1f3f:	5d                   	pop    %rbp
    1f40:	41 5c                	pop    %r12
    1f42:	41 5d                	pop    %r13
    1f44:	41 5e                	pop    %r14
    1f46:	41 5f                	pop    %r15
    1f48:	c3                   	ret
    1f49:	31 c0                	xor    %eax,%eax
    1f4b:	c3                   	ret
    1f4c:	31 c9                	xor    %ecx,%ecx
    1f4e:	0f 01 d0             	xgetbv
    1f51:	89 c2                	mov    %eax,%edx
    1f53:	f7 d2                	not    %edx
    1f55:	80 e2 06             	and    $0x6,%dl
    1f58:	0f 84 62 07 00 00    	je     26c0 <__cpu_indicator_init+0xec0>
    1f5e:	45 31 e4             	xor    %r12d,%r12d
    1f61:	31 ed                	xor    %ebp,%ebp
    1f63:	89 c2                	mov    %eax,%edx
    1f65:	45 31 ed             	xor    %r13d,%r13d
    1f68:	f7 d2                	not    %edx
    1f6a:	81 e2 00 00 06 00    	and    $0x60000,%edx
    1f70:	41 0f 94 c5          	sete   %r13b
    1f74:	c1 e8 13             	shr    $0x13,%eax
    1f77:	83 e0 01             	and    $0x1,%eax
    1f7a:	41 89 c6             	mov    %eax,%r14d
    1f7d:	e9 10 f9 ff ff       	jmp    1892 <__cpu_indicator_init+0x92>
    1f82:	85 c0                	test   %eax,%eax
    1f84:	0f 84 7c fe ff ff    	je     1e06 <__cpu_indicator_init+0x606>
    1f8a:	81 0d c4 30 00 00 00 	orl    $0x40000,0x30c4(%rip)        # 5058 <__cpu_features2+0x8>
    1f91:	00 04 00 
    1f94:	e9 6d fe ff ff       	jmp    1e06 <__cpu_indicator_init+0x606>
    1f99:	41 83 fa 06          	cmp    $0x6,%r10d
    1f9d:	75 7d                	jne    201c <__cpu_indicator_init+0x81c>
    1f9f:	8b 4c 24 f8          	mov    -0x8(%rsp),%ecx
    1fa3:	8b 44 24 fc          	mov    -0x4(%rsp),%eax
    1fa7:	09 c1                	or     %eax,%ecx
    1fa9:	81 f9 b6 00 00 00    	cmp    $0xb6,%ecx
    1faf:	77 22                	ja     1fd3 <__cpu_indicator_init+0x7d3>
    1fb1:	83 f9 46             	cmp    $0x46,%ecx
    1fb4:	0f 86 87 03 00 00    	jbe    2341 <__cpu_indicator_init+0xb41>
    1fba:	83 e9 47             	sub    $0x47,%ecx
    1fbd:	83 f9 6f             	cmp    $0x6f,%ecx
    1fc0:	77 5a                	ja     201c <__cpu_indicator_init+0x81c>
    1fc2:	48 8d 15 d7 11 00 00 	lea    0x11d7(%rip),%rdx        # 31a0 <_IO_stdin_used+0x1a0>
    1fc9:	48 63 04 8a          	movslq (%rdx,%rcx,4),%rax
    1fcd:	48 01 d0             	add    %rdx,%rax
    1fd0:	3e ff e0             	notrack jmp *%rax
    1fd3:	81 f9 cc 00 00 00    	cmp    $0xcc,%ecx
    1fd9:	0f 84 16 0b 00 00    	je     2af5 <__cpu_indicator_init+0x12f5>
    1fdf:	0f 87 38 0a 00 00    	ja     2a1d <__cpu_indicator_init+0x121d>
    1fe5:	81 e9 b7 00 00 00    	sub    $0xb7,%ecx
    1feb:	83 f9 0f             	cmp    $0xf,%ecx
    1fee:	77 2c                	ja     201c <__cpu_indicator_init+0x81c>
    1ff0:	b8 01 00 00 00       	mov    $0x1,%eax
    1ff5:	48 d3 e0             	shl    %cl,%rax
    1ff8:	a9 89 01 00 00       	test   $0x189,%eax
    1ffd:	0f 85 d7 04 00 00    	jne    24da <__cpu_indicator_init+0xcda>
    2003:	a9 40 80 00 00       	test   $0x8040,%eax
    2008:	0f 84 10 06 00 00    	je     261e <__cpu_indicator_init+0xe1e>
    200e:	48 8b 05 4b 14 00 00 	mov    0x144b(%rip),%rax        # 3460 <_IO_stdin_used+0x460>
    2015:	48 89 05 48 30 00 00 	mov    %rax,0x3048(%rip)        # 5064 <__cpu_model+0x4>
    201c:	b8 01 00 00 00       	mov    $0x1,%eax
    2021:	e9 eb fe ff ff       	jmp    1f11 <__cpu_indicator_init+0x711>
    2026:	81 ce 00 80 00 00    	or     $0x8000,%esi
    202c:	89 35 1e 30 00 00    	mov    %esi,0x301e(%rip)        # 5050 <__cpu_features2>
    2032:	e9 ae f8 ff ff       	jmp    18e5 <__cpu_indicator_init+0xe5>
    2037:	81 ce 00 00 00 40    	or     $0x40000000,%esi
    203d:	89 35 0d 30 00 00    	mov    %esi,0x300d(%rip)        # 5050 <__cpu_features2>
    2043:	e9 29 f9 ff ff       	jmp    1971 <__cpu_indicator_init+0x171>
    2048:	81 ce 00 00 08 00    	or     $0x80000,%esi
    204e:	89 35 fc 2f 00 00    	mov    %esi,0x2ffc(%rip)        # 5050 <__cpu_features2>
    2054:	e9 99 f8 ff ff       	jmp    18f2 <__cpu_indicator_init+0xf2>
    2059:	81 0d f1 2f 00 00 00 	orl    $0x20000,0x2ff1(%rip)        # 5054 <__cpu_features2+0x4>
    2060:	00 02 00 
    2063:	e9 4b f9 ff ff       	jmp    19b3 <__cpu_indicator_init+0x1b3>
    2068:	83 0d e5 2f 00 00 20 	orl    $0x20,0x2fe5(%rip)        # 5054 <__cpu_features2+0x4>
    206f:	e9 32 f9 ff ff       	jmp    19a6 <__cpu_indicator_init+0x1a6>
    2074:	81 ce 00 00 00 04    	or     $0x4000000,%esi
    207a:	89 35 d0 2f 00 00    	mov    %esi,0x2fd0(%rip)        # 5050 <__cpu_features2>
    2080:	e9 06 f9 ff ff       	jmp    198b <__cpu_indicator_init+0x18b>
    2085:	81 ce 00 40 00 00    	or     $0x4000,%esi
    208b:	89 35 bf 2f 00 00    	mov    %esi,0x2fbf(%rip)        # 5050 <__cpu_features2>
    2091:	e9 e8 f8 ff ff       	jmp    197e <__cpu_indicator_init+0x17e>
    2096:	45 31 e4             	xor    %r12d,%r12d
    2099:	e9 cf fc ff ff       	jmp    1d6d <__cpu_indicator_init+0x56d>
    209e:	41 83 fa 0f          	cmp    $0xf,%r10d
    20a2:	0f 84 33 02 00 00    	je     22db <__cpu_indicator_init+0xadb>
    20a8:	b8 02 00 00 00       	mov    $0x2,%eax
    20ad:	e9 5f fe ff ff       	jmp    1f11 <__cpu_indicator_init+0x711>
    20b2:	41 81 fb 20 20 53 68 	cmp    $0x68532020,%r11d
    20b9:	0f 84 b1 02 00 00    	je     2370 <__cpu_indicator_init+0xb70>
    20bf:	84 d2                	test   %dl,%dl
    20c1:	0f 85 a9 02 00 00    	jne    2370 <__cpu_indicator_init+0xb70>
    20c7:	41 81 fb 43 79 72 69 	cmp    $0x69727943,%r11d
    20ce:	0f 84 e2 08 00 00    	je     29b6 <__cpu_indicator_init+0x11b6>
    20d4:	41 81 fb 47 65 6f 64 	cmp    $0x646f6547,%r11d
    20db:	0f 84 df 08 00 00    	je     29c0 <__cpu_indicator_init+0x11c0>
    20e1:	b8 04 00 00 00       	mov    $0x4,%eax
    20e6:	e9 26 fe ff ff       	jmp    1f11 <__cpu_indicator_init+0x711>
    20eb:	81 0d 5f 2f 00 00 00 	orl    $0x80000000,0x2f5f(%rip)        # 5054 <__cpu_features2+0x4>
    20f2:	00 00 80 
    20f5:	f7 c6 00 40 00 00    	test   $0x4000,%esi
    20fb:	0f 84 2c fe ff ff    	je     1f2d <__cpu_indicator_init+0x72d>
    2101:	a8 04                	test   $0x4,%al
    2103:	0f 84 24 fe ff ff    	je     1f2d <__cpu_indicator_init+0x72d>
    2109:	f7 c6 00 00 40 00    	test   $0x400000,%esi
    210f:	0f 84 18 fe ff ff    	je     1f2d <__cpu_indicator_init+0x72d>
    2115:	f6 c4 01             	test   $0x1,%ah
    2118:	0f 84 0f fe ff ff    	je     1f2d <__cpu_indicator_init+0x72d>
    211e:	8b 15 34 2f 00 00    	mov    0x2f34(%rip),%edx        # 5058 <__cpu_features2+0x8>
    2124:	89 d1                	mov    %edx,%ecx
    2126:	83 c9 01             	or     $0x1,%ecx
    2129:	89 0d 29 2f 00 00    	mov    %ecx,0x2f29(%rip)        # 5058 <__cpu_features2+0x8>
    212f:	89 c1                	mov    %eax,%ecx
    2131:	f7 d1                	not    %ecx
    2133:	81 e1 00 04 01 00    	and    $0x10400,%ecx
    2139:	0f 85 ee fd ff ff    	jne    1f2d <__cpu_indicator_init+0x72d>
    213f:	a9 00 00 02 00       	test   $0x20000,%eax
    2144:	0f 84 e3 fd ff ff    	je     1f2d <__cpu_indicator_init+0x72d>
    214a:	f7 c6 00 00 02 00    	test   $0x20000,%esi
    2150:	0f 84 d7 fd ff ff    	je     1f2d <__cpu_indicator_init+0x72d>
    2156:	f6 c4 40             	test   $0x40,%ah
    2159:	0f 84 ce fd ff ff    	je     1f2d <__cpu_indicator_init+0x72d>
    215f:	f7 d6                	not    %esi
    2161:	81 e6 00 00 00 06    	and    $0x6000000,%esi
    2167:	0f 85 c0 fd ff ff    	jne    1f2d <__cpu_indicator_init+0x72d>
    216d:	89 d1                	mov    %edx,%ecx
    216f:	83 c9 03             	or     $0x3,%ecx
    2172:	89 0d e0 2e 00 00    	mov    %ecx,0x2ee0(%rip)        # 5058 <__cpu_features2+0x8>
    2178:	89 c1                	mov    %eax,%ecx
    217a:	f7 d1                	not    %ecx
    217c:	f7 c1 00 00 a0 00    	test   $0xa00000,%ecx
    2182:	0f 85 a5 fd ff ff    	jne    1f2d <__cpu_indicator_init+0x72d>
    2188:	89 c8                	mov    %ecx,%eax
    218a:	a9 00 00 50 00       	test   $0x500000,%eax
    218f:	0f 85 98 fd ff ff    	jne    1f2d <__cpu_indicator_init+0x72d>
    2195:	83 ca 07             	or     $0x7,%edx
    2198:	31 c0                	xor    %eax,%eax
    219a:	89 15 b8 2e 00 00    	mov    %edx,0x2eb8(%rip)        # 5058 <__cpu_features2+0x8>
    21a0:	e9 99 fd ff ff       	jmp    1f3e <__cpu_indicator_init+0x73e>
    21a5:	81 0d bd 2e 00 00 00 	orl    $0x2000,0x2ebd(%rip)        # 506c <__cpu_model+0xc>
    21ac:	20 00 00 
    21af:	e9 01 fd ff ff       	jmp    1eb5 <__cpu_indicator_init+0x6b5>
    21b4:	81 0d ae 2e 00 00 00 	orl    $0x100000,0x2eae(%rip)        # 506c <__cpu_model+0xc>
    21bb:	00 10 00 
    21be:	e9 df f9 ff ff       	jmp    1ba2 <__cpu_indicator_init+0x3a2>
    21c3:	81 0d 8b 2e 00 00 00 	orl    $0x10000,0x2e8b(%rip)        # 5058 <__cpu_features2+0x8>
    21ca:	00 01 00 
    21cd:	e9 fd fa ff ff       	jmp    1ccf <__cpu_indicator_init+0x4cf>
    21d2:	81 0d 7c 2e 00 00 00 	orl    $0x200,0x2e7c(%rip)        # 5058 <__cpu_features2+0x8>
    21d9:	02 00 00 
    21dc:	e9 e5 fa ff ff       	jmp    1cc6 <__cpu_indicator_init+0x4c6>
    21e1:	81 0d 6d 2e 00 00 00 	orl    $0x100,0x2e6d(%rip)        # 5058 <__cpu_features2+0x8>
    21e8:	01 00 00 
    21eb:	e9 ce fa ff ff       	jmp    1cbe <__cpu_indicator_init+0x4be>
    21f0:	83 0d 61 2e 00 00 40 	orl    $0x40,0x2e61(%rip)        # 5058 <__cpu_features2+0x8>
    21f7:	e9 b9 fa ff ff       	jmp    1cb5 <__cpu_indicator_init+0x4b5>
    21fc:	81 ce 00 20 00 00    	or     $0x2000,%esi
    2202:	89 35 48 2e 00 00    	mov    %esi,0x2e48(%rip)        # 5050 <__cpu_features2>
    2208:	e9 c0 fc ff ff       	jmp    1ecd <__cpu_indicator_init+0x6cd>
    220d:	81 0d 3d 2e 00 00 00 	orl    $0x2000000,0x2e3d(%rip)        # 5054 <__cpu_features2+0x4>
    2214:	00 00 02 
    2217:	e9 91 fa ff ff       	jmp    1cad <__cpu_indicator_init+0x4ad>
    221c:	81 0d 2e 2e 00 00 00 	orl    $0x40000000,0x2e2e(%rip)        # 5054 <__cpu_features2+0x4>
    2223:	00 00 40 
    2226:	e9 63 fa ff ff       	jmp    1c8e <__cpu_indicator_init+0x48e>
    222b:	81 0d 1f 2e 00 00 00 	orl    $0x800000,0x2e1f(%rip)        # 5054 <__cpu_features2+0x4>
    2232:	00 80 00 
    2235:	e9 45 f9 ff ff       	jmp    1b7f <__cpu_indicator_init+0x37f>
    223a:	81 0d 10 2e 00 00 00 	orl    $0x400000,0x2e10(%rip)        # 5054 <__cpu_features2+0x4>
    2241:	00 40 00 
    2244:	e9 2a f9 ff ff       	jmp    1b73 <__cpu_indicator_init+0x373>
    2249:	83 ce 08             	or     $0x8,%esi
    224c:	89 35 fe 2d 00 00    	mov    %esi,0x2dfe(%rip)        # 5050 <__cpu_features2>
    2252:	e9 f1 f9 ff ff       	jmp    1c48 <__cpu_indicator_init+0x448>
    2257:	83 ce 04             	or     $0x4,%esi
    225a:	89 35 f0 2d 00 00    	mov    %esi,0x2df0(%rip)        # 5050 <__cpu_features2>
    2260:	e9 d6 f9 ff ff       	jmp    1c3b <__cpu_indicator_init+0x43b>
    2265:	81 0d e5 2d 00 00 00 	orl    $0x200000,0x2de5(%rip)        # 5054 <__cpu_features2+0x4>
    226c:	00 20 00 
    226f:	e9 f3 f8 ff ff       	jmp    1b67 <__cpu_indicator_init+0x367>
    2274:	83 ce 20             	or     $0x20,%esi
    2277:	89 35 d3 2d 00 00    	mov    %esi,0x2dd3(%rip)        # 5050 <__cpu_features2>
    227d:	e9 00 fa ff ff       	jmp    1c82 <__cpu_indicator_init+0x482>
    2282:	81 0d c8 2d 00 00 00 	orl    $0x100000,0x2dc8(%rip)        # 5054 <__cpu_features2+0x4>
    2289:	00 10 00 
    228c:	e9 09 fb ff ff       	jmp    1d9a <__cpu_indicator_init+0x59a>
    2291:	81 0d b9 2d 00 00 00 	orl    $0x40000,0x2db9(%rip)        # 5054 <__cpu_features2+0x4>
    2298:	00 04 00 
    229b:	e9 f2 fa ff ff       	jmp    1d92 <__cpu_indicator_init+0x592>
    22a0:	81 0d aa 2d 00 00 00 	orl    $0x80000,0x2daa(%rip)        # 5054 <__cpu_features2+0x4>
    22a7:	00 08 00 
    22aa:	e9 db fa ff ff       	jmp    1d8a <__cpu_indicator_init+0x58a>
    22af:	81 0d 9b 2d 00 00 00 	orl    $0x10000,0x2d9b(%rip)        # 5054 <__cpu_features2+0x4>
    22b6:	00 01 00 
    22b9:	e9 18 fc ff ff       	jmp    1ed6 <__cpu_indicator_init+0x6d6>
    22be:	81 0d 8c 2d 00 00 00 	orl    $0x4000,0x2d8c(%rip)        # 5054 <__cpu_features2+0x4>
    22c5:	40 00 00 
    22c8:	e9 89 f7 ff ff       	jmp    1a56 <__cpu_indicator_init+0x256>
    22cd:	83 ce 02             	or     $0x2,%esi
    22d0:	89 35 7a 2d 00 00    	mov    %esi,0x2d7a(%rip)        # 5050 <__cpu_features2>
    22d6:	e9 6e f7 ff ff       	jmp    1a49 <__cpu_indicator_init+0x249>
    22db:	8b 44 24 fc          	mov    -0x4(%rsp),%eax
    22df:	8b 54 24 f8          	mov    -0x8(%rsp),%edx
    22e3:	41 c1 e9 14          	shr    $0x14,%r9d
    22e7:	09 c2                	or     %eax,%edx
    22e9:	41 0f b6 c1          	movzbl %r9b,%eax
    22ed:	83 e8 01             	sub    $0x1,%eax
    22f0:	83 f8 0a             	cmp    $0xa,%eax
    22f3:	0f 87 af fd ff ff    	ja     20a8 <__cpu_indicator_init+0x8a8>
    22f9:	48 8d 0d 60 10 00 00 	lea    0x1060(%rip),%rcx        # 3360 <_IO_stdin_used+0x360>
    2300:	48 63 04 81          	movslq (%rcx,%rax,4),%rax
    2304:	48 01 c8             	add    %rcx,%rax
    2307:	3e ff e0             	notrack jmp *%rax
    230a:	80 e3 04             	and    $0x4,%bl
    230d:	8b 05 41 2d 00 00    	mov    0x2d41(%rip),%eax        # 5054 <__cpu_features2+0x4>
    2313:	0f 85 b1 06 00 00    	jne    29ca <__cpu_indicator_init+0x11ca>
    2319:	0d 00 00 00 08       	or     $0x8000000,%eax
    231e:	41 81 e0 00 00 80 00 	and    $0x800000,%r8d
    2325:	89 05 29 2d 00 00    	mov    %eax,0x2d29(%rip)        # 5054 <__cpu_features2+0x4>
    232b:	0f 84 95 fa ff ff    	je     1dc6 <__cpu_indicator_init+0x5c6>
    2331:	0d 00 00 00 04       	or     $0x4000000,%eax
    2336:	89 05 18 2d 00 00    	mov    %eax,0x2d18(%rip)        # 5054 <__cpu_features2+0x4>
    233c:	e9 85 fa ff ff       	jmp    1dc6 <__cpu_indicator_init+0x5c6>
    2341:	83 f9 37             	cmp    $0x37,%ecx
    2344:	0f 87 8a 06 00 00    	ja     29d4 <__cpu_indicator_init+0x11d4>
    234a:	83 f9 24             	cmp    $0x24,%ecx
    234d:	0f 86 2f 03 00 00    	jbe    2682 <__cpu_indicator_init+0xe82>
    2353:	83 e9 25             	sub    $0x25,%ecx
    2356:	83 f9 12             	cmp    $0x12,%ecx
    2359:	0f 87 bd fc ff ff    	ja     201c <__cpu_indicator_init+0x81c>
    235f:	48 8d 15 26 10 00 00 	lea    0x1026(%rip),%rdx        # 338c <_IO_stdin_used+0x38c>
    2366:	48 63 04 8a          	movslq (%rdx,%rcx,4),%rax
    236a:	48 01 d0             	add    %rdx,%rax
    236d:	3e ff e0             	notrack jmp *%rax
    2370:	41 83 fa 07          	cmp    $0x7,%r10d
    2374:	0f 84 8a 05 00 00    	je     2904 <__cpu_indicator_init+0x1104>
    237a:	b8 03 00 00 00       	mov    $0x3,%eax
    237f:	e9 8d fb ff ff       	jmp    1f11 <__cpu_indicator_init+0x711>
    2384:	48 8b 05 7d 10 00 00 	mov    0x107d(%rip),%rax        # 3408 <_IO_stdin_used+0x408>
    238b:	48 89 05 d2 2c 00 00 	mov    %rax,0x2cd2(%rip)        # 5064 <__cpu_model+0x4>
    2392:	e9 85 fc ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2397:	c7 05 c3 2c 00 00 06 	movl   $0x6,0x2cc3(%rip)        # 5064 <__cpu_model+0x4>
    239e:	00 00 00 
    23a1:	e9 76 fc ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    23a6:	c7 05 b4 2c 00 00 14 	movl   $0x14,0x2cb4(%rip)        # 5064 <__cpu_model+0x4>
    23ad:	00 00 00 
    23b0:	83 fa 77             	cmp    $0x77,%edx
    23b3:	76 0a                	jbe    23bf <__cpu_indicator_init+0xbbf>
    23b5:	40 f6 c6 20          	test   $0x20,%sil
    23b9:	0f 84 e9 fc ff ff    	je     20a8 <__cpu_indicator_init+0x8a8>
    23bf:	c7 05 9f 2c 00 00 24 	movl   $0x24,0x2c9f(%rip)        # 5068 <__cpu_model+0x8>
    23c6:	00 00 00 
    23c9:	e9 da fc ff ff       	jmp    20a8 <__cpu_indicator_init+0x8a8>
    23ce:	c7 05 8c 2c 00 00 0f 	movl   $0xf,0x2c8c(%rip)        # 5064 <__cpu_model+0x4>
    23d5:	00 00 00 
    23d8:	83 fa 0f             	cmp    $0xf,%edx
    23db:	76 32                	jbe    240f <__cpu_indicator_init+0xc0f>
    23dd:	8d 42 f0             	lea    -0x10(%rdx),%eax
    23e0:	83 f8 0f             	cmp    $0xf,%eax
    23e3:	0f 86 80 06 00 00    	jbe    2a69 <__cpu_indicator_init+0x1269>
    23e9:	83 ea 60             	sub    $0x60,%edx
    23ec:	83 fa 4f             	cmp    $0x4f,%edx
    23ef:	0f 86 74 06 00 00    	jbe    2a69 <__cpu_indicator_init+0x1269>
    23f5:	f6 05 71 2c 00 00 80 	testb  $0x80,0x2c71(%rip)        # 506d <__cpu_model+0xd>
    23fc:	0f 85 67 06 00 00    	jne    2a69 <__cpu_indicator_init+0x1269>
    2402:	f6 05 4c 2c 00 00 40 	testb  $0x40,0x2c4c(%rip)        # 5055 <__cpu_features2+0x5>
    2409:	0f 84 99 fc ff ff    	je     20a8 <__cpu_indicator_init+0x8a8>
    240f:	c7 05 4f 2c 00 00 1a 	movl   $0x1a,0x2c4f(%rip)        # 5068 <__cpu_model+0x8>
    2416:	00 00 00 
    2419:	e9 8a fc ff ff       	jmp    20a8 <__cpu_indicator_init+0x8a8>
    241e:	c7 05 3c 2c 00 00 0a 	movl   $0xa,0x2c3c(%rip)        # 5064 <__cpu_model+0x4>
    2425:	00 00 00 
    2428:	83 fa 1f             	cmp    $0x1f,%edx
    242b:	76 21                	jbe    244e <__cpu_indicator_init+0xc4e>
    242d:	83 fa 2f             	cmp    $0x2f,%edx
    2430:	0f 87 42 06 00 00    	ja     2a78 <__cpu_indicator_init+0x1278>
    2436:	f7 c6 00 10 00 00    	test   $0x1000,%esi
    243c:	0f 85 36 06 00 00    	jne    2a78 <__cpu_indicator_init+0x1278>
    2442:	f7 c6 00 20 00 00    	test   $0x2000,%esi
    2448:	0f 84 5a fc ff ff    	je     20a8 <__cpu_indicator_init+0x8a8>
    244e:	c7 05 10 2c 00 00 0b 	movl   $0xb,0x2c10(%rip)        # 5068 <__cpu_model+0x8>
    2455:	00 00 00 
    2458:	e9 4b fc ff ff       	jmp    20a8 <__cpu_indicator_init+0x8a8>
    245d:	c7 05 fd 2b 00 00 09 	movl   $0x9,0x2bfd(%rip)        # 5064 <__cpu_model+0x4>
    2464:	00 00 00 
    2467:	e9 3c fc ff ff       	jmp    20a8 <__cpu_indicator_init+0x8a8>
    246c:	c7 05 ee 2b 00 00 05 	movl   $0x5,0x2bee(%rip)        # 5064 <__cpu_model+0x4>
    2473:	00 00 00 
    2476:	83 fa 02             	cmp    $0x2,%edx
    2479:	0f 84 8f 05 00 00    	je     2a0e <__cpu_indicator_init+0x120e>
    247f:	83 fa 0f             	cmp    $0xf,%edx
    2482:	0f 87 ff 05 00 00    	ja     2a87 <__cpu_indicator_init+0x1287>
    2488:	c7 05 d6 2b 00 00 07 	movl   $0x7,0x2bd6(%rip)        # 5068 <__cpu_model+0x8>
    248f:	00 00 00 
    2492:	e9 11 fc ff ff       	jmp    20a8 <__cpu_indicator_init+0x8a8>
    2497:	c7 05 c3 2b 00 00 08 	movl   $0x8,0x2bc3(%rip)        # 5064 <__cpu_model+0x4>
    249e:	00 00 00 
    24a1:	e9 02 fc ff ff       	jmp    20a8 <__cpu_indicator_init+0x8a8>
    24a6:	c7 05 b4 2b 00 00 04 	movl   $0x4,0x2bb4(%rip)        # 5064 <__cpu_model+0x4>
    24ad:	00 00 00 
    24b0:	83 fa 04             	cmp    $0x4,%edx
    24b3:	0f 84 5e 06 00 00    	je     2b17 <__cpu_indicator_init+0x1317>
    24b9:	83 fa 08             	cmp    $0x8,%edx
    24bc:	0f 84 46 06 00 00    	je     2b08 <__cpu_indicator_init+0x1308>
    24c2:	83 fa 02             	cmp    $0x2,%edx
    24c5:	0f 85 dd fb ff ff    	jne    20a8 <__cpu_indicator_init+0x8a8>
    24cb:	c7 05 93 2b 00 00 04 	movl   $0x4,0x2b93(%rip)        # 5068 <__cpu_model+0x8>
    24d2:	00 00 00 
    24d5:	e9 ce fb ff ff       	jmp    20a8 <__cpu_indicator_init+0x8a8>
    24da:	48 8b 05 57 0f 00 00 	mov    0xf57(%rip),%rax        # 3438 <_IO_stdin_used+0x438>
    24e1:	48 89 05 7c 2b 00 00 	mov    %rax,0x2b7c(%rip)        # 5064 <__cpu_model+0x4>
    24e8:	e9 2f fb ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    24ed:	83 f9 03             	cmp    $0x3,%ecx
    24f0:	0f 85 26 fb ff ff    	jne    201c <__cpu_indicator_init+0x81c>
    24f6:	48 8b 05 03 0f 00 00 	mov    0xf03(%rip),%rax        # 3400 <_IO_stdin_used+0x400>
    24fd:	48 89 05 60 2b 00 00 	mov    %rax,0x2b60(%rip)        # 5064 <__cpu_model+0x4>
    2504:	e9 13 fb ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2509:	c7 05 51 2b 00 00 0e 	movl   $0xe,0x2b51(%rip)        # 5064 <__cpu_model+0x4>
    2510:	00 00 00 
    2513:	e9 04 fb ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2518:	48 8b 05 09 0f 00 00 	mov    0xf09(%rip),%rax        # 3428 <_IO_stdin_used+0x428>
    251f:	48 89 05 3e 2b 00 00 	mov    %rax,0x2b3e(%rip)        # 5064 <__cpu_model+0x4>
    2526:	e9 f1 fa ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    252b:	48 8b 05 ae 0e 00 00 	mov    0xeae(%rip),%rax        # 33e0 <_IO_stdin_used+0x3e0>
    2532:	48 89 05 2b 2b 00 00 	mov    %rax,0x2b2b(%rip)        # 5064 <__cpu_model+0x4>
    2539:	e9 de fa ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    253e:	48 8b 05 eb 0e 00 00 	mov    0xeeb(%rip),%rax        # 3430 <_IO_stdin_used+0x430>
    2545:	48 89 05 18 2b 00 00 	mov    %rax,0x2b18(%rip)        # 5064 <__cpu_model+0x4>
    254c:	e9 cb fa ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2551:	48 8b 05 c8 0e 00 00 	mov    0xec8(%rip),%rax        # 3420 <_IO_stdin_used+0x420>
    2558:	48 89 05 05 2b 00 00 	mov    %rax,0x2b05(%rip)        # 5064 <__cpu_model+0x4>
    255f:	e9 b8 fa ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2564:	c7 05 f6 2a 00 00 0c 	movl   $0xc,0x2af6(%rip)        # 5064 <__cpu_model+0x4>
    256b:	00 00 00 
    256e:	e9 a9 fa ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2573:	48 8b 05 6e 0e 00 00 	mov    0xe6e(%rip),%rax        # 33e8 <_IO_stdin_used+0x3e8>
    257a:	48 89 05 e3 2a 00 00 	mov    %rax,0x2ae3(%rip)        # 5064 <__cpu_model+0x4>
    2581:	e9 96 fa ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2586:	48 8b 05 b3 0e 00 00 	mov    0xeb3(%rip),%rax        # 3440 <_IO_stdin_used+0x440>
    258d:	48 89 05 d0 2a 00 00 	mov    %rax,0x2ad0(%rip)        # 5064 <__cpu_model+0x4>
    2594:	e9 83 fa ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2599:	48 8b 05 78 0e 00 00 	mov    0xe78(%rip),%rax        # 3418 <_IO_stdin_used+0x418>
    25a0:	48 89 05 bd 2a 00 00 	mov    %rax,0x2abd(%rip)        # 5064 <__cpu_model+0x4>
    25a7:	e9 70 fa ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    25ac:	c7 05 ae 2a 00 00 07 	movl   $0x7,0x2aae(%rip)        # 5064 <__cpu_model+0x4>
    25b3:	00 00 00 
    25b6:	e9 61 fa ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    25bb:	c7 05 9f 2a 00 00 0b 	movl   $0xb,0x2a9f(%rip)        # 5064 <__cpu_model+0x4>
    25c2:	00 00 00 
    25c5:	e9 52 fa ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    25ca:	c7 05 90 2a 00 00 0d 	movl   $0xd,0x2a90(%rip)        # 5064 <__cpu_model+0x4>
    25d1:	00 00 00 
    25d4:	e9 43 fa ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    25d9:	48 8b 05 30 0e 00 00 	mov    0xe30(%rip),%rax        # 3410 <_IO_stdin_used+0x410>
    25e0:	48 89 05 7d 2a 00 00 	mov    %rax,0x2a7d(%rip)        # 5064 <__cpu_model+0x4>
    25e7:	e9 30 fa ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    25ec:	c7 05 6e 2a 00 00 03 	movl   $0x3,0x2a6e(%rip)        # 5064 <__cpu_model+0x4>
    25f3:	00 00 00 
    25f6:	40 f6 c6 10          	test   $0x10,%sil
    25fa:	0f 84 26 05 00 00    	je     2b26 <__cpu_indicator_init+0x1326>
    2600:	c7 05 5e 2a 00 00 17 	movl   $0x17,0x2a5e(%rip)        # 5068 <__cpu_model+0x8>
    2607:	00 00 00 
    260a:	e9 0d fa ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    260f:	c7 05 4b 2a 00 00 12 	movl   $0x12,0x2a4b(%rip)        # 5064 <__cpu_model+0x4>
    2616:	00 00 00 
    2619:	e9 fe f9 ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    261e:	83 f9 0e             	cmp    $0xe,%ecx
    2621:	0f 85 f5 f9 ff ff    	jne    201c <__cpu_indicator_init+0x81c>
    2627:	48 8b 05 2a 0e 00 00 	mov    0xe2a(%rip),%rax        # 3458 <_IO_stdin_used+0x458>
    262e:	48 89 05 2f 2a 00 00 	mov    %rax,0x2a2f(%rip)        # 5064 <__cpu_model+0x4>
    2635:	e9 e2 f9 ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    263a:	c7 05 20 2a 00 00 11 	movl   $0x11,0x2a20(%rip)        # 5064 <__cpu_model+0x4>
    2641:	00 00 00 
    2644:	e9 d3 f9 ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2649:	48 8b 05 00 0e 00 00 	mov    0xe00(%rip),%rax        # 3450 <_IO_stdin_used+0x450>
    2650:	48 89 05 0d 2a 00 00 	mov    %rax,0x2a0d(%rip)        # 5064 <__cpu_model+0x4>
    2657:	e9 c0 f9 ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    265c:	48 8b 05 e5 0d 00 00 	mov    0xde5(%rip),%rax        # 3448 <_IO_stdin_used+0x448>
    2663:	48 89 05 fa 29 00 00 	mov    %rax,0x29fa(%rip)        # 5064 <__cpu_model+0x4>
    266a:	e9 ad f9 ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    266f:	48 8b 05 62 0d 00 00 	mov    0xd62(%rip),%rax        # 33d8 <_IO_stdin_used+0x3d8>
    2676:	48 89 05 e7 29 00 00 	mov    %rax,0x29e7(%rip)        # 5064 <__cpu_model+0x4>
    267d:	e9 9a f9 ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2682:	8d 41 f1             	lea    -0xf(%rcx),%eax
    2685:	83 f8 10             	cmp    $0x10,%eax
    2688:	0f 87 8e f9 ff ff    	ja     201c <__cpu_indicator_init+0x81c>
    268e:	b8 01 00 00 00       	mov    $0x1,%eax
    2693:	48 d3 e0             	shl    %cl,%rax
    2696:	a9 00 80 80 20       	test   $0x20808000,%eax
    269b:	0f 85 32 04 00 00    	jne    2ad3 <__cpu_indicator_init+0x12d3>
    26a1:	a9 00 00 00 c4       	test   $0xc4000000,%eax
    26a6:	75 c7                	jne    266f <__cpu_indicator_init+0xe6f>
    26a8:	83 f9 1c             	cmp    $0x1c,%ecx
    26ab:	0f 85 6b f9 ff ff    	jne    201c <__cpu_indicator_init+0x81c>
    26b1:	c7 05 a9 29 00 00 01 	movl   $0x1,0x29a9(%rip)        # 5064 <__cpu_model+0x4>
    26b8:	00 00 00 
    26bb:	e9 5c f9 ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    26c0:	89 c2                	mov    %eax,%edx
    26c2:	45 31 e4             	xor    %r12d,%r12d
    26c5:	bd 01 00 00 00       	mov    $0x1,%ebp
    26ca:	f7 d2                	not    %edx
    26cc:	80 e2 e6             	and    $0xe6,%dl
    26cf:	41 0f 94 c4          	sete   %r12b
    26d3:	e9 8b f8 ff ff       	jmp    1f63 <__cpu_indicator_init+0x763>
    26d8:	81 0d 72 29 00 00 80 	orl    $0x80,0x2972(%rip)        # 5054 <__cpu_features2+0x4>
    26df:	00 00 00 
    26e2:	e9 42 f3 ff ff       	jmp    1a29 <__cpu_indicator_init+0x229>
    26e7:	81 ce 00 00 10 00    	or     $0x100000,%esi
    26ed:	89 35 5d 29 00 00    	mov    %esi,0x295d(%rip)        # 5050 <__cpu_features2>
    26f3:	e9 28 f3 ff ff       	jmp    1a20 <__cpu_indicator_init+0x220>
    26f8:	81 0d 52 29 00 00 00 	orl    $0x1000000,0x2952(%rip)        # 5054 <__cpu_features2+0x4>
    26ff:	00 00 01 
    2702:	e9 4f f4 ff ff       	jmp    1b56 <__cpu_indicator_init+0x356>
    2707:	83 0d 46 29 00 00 40 	orl    $0x40,0x2946(%rip)        # 5054 <__cpu_features2+0x4>
    270e:	e9 67 f3 ff ff       	jmp    1a7a <__cpu_indicator_init+0x27a>
    2713:	81 ce 00 00 04 00    	or     $0x40000,%esi
    2719:	89 35 31 29 00 00    	mov    %esi,0x2931(%rip)        # 5050 <__cpu_features2>
    271f:	e9 4a f3 ff ff       	jmp    1a6e <__cpu_indicator_init+0x26e>
    2724:	40 80 ce 80          	or     $0x80,%sil
    2728:	89 35 22 29 00 00    	mov    %esi,0x2922(%rip)        # 5050 <__cpu_features2>
    272e:	e9 5b f7 ff ff       	jmp    1e8e <__cpu_indicator_init+0x68e>
    2733:	81 ce 00 00 80 00    	or     $0x800000,%esi
    2739:	89 35 11 29 00 00    	mov    %esi,0x2911(%rip)        # 5050 <__cpu_features2>
    273f:	e9 3e f7 ff ff       	jmp    1e82 <__cpu_indicator_init+0x682>
    2744:	81 ce 00 00 00 20    	or     $0x20000000,%esi
    274a:	89 35 00 29 00 00    	mov    %esi,0x2900(%rip)        # 5050 <__cpu_features2>
    2750:	e9 21 f7 ff ff       	jmp    1e76 <__cpu_indicator_init+0x676>
    2755:	83 0d f8 28 00 00 04 	orl    $0x4,0x28f8(%rip)        # 5054 <__cpu_features2+0x4>
    275c:	e9 09 f7 ff ff       	jmp    1e6a <__cpu_indicator_init+0x66a>
    2761:	81 ce 00 00 00 02    	or     $0x2000000,%esi
    2767:	89 35 e3 28 00 00    	mov    %esi,0x28e3(%rip)        # 5050 <__cpu_features2>
    276d:	e9 ef f6 ff ff       	jmp    1e61 <__cpu_indicator_init+0x661>
    2772:	81 0d d8 28 00 00 00 	orl    $0x1000,0x28d8(%rip)        # 5054 <__cpu_features2+0x4>
    2779:	10 00 00 
    277c:	e9 d8 f6 ff ff       	jmp    1e59 <__cpu_indicator_init+0x659>
    2781:	81 ce 00 00 00 01    	or     $0x1000000,%esi
    2787:	89 35 c3 28 00 00    	mov    %esi,0x28c3(%rip)        # 5050 <__cpu_features2>
    278d:	e9 bb f6 ff ff       	jmp    1e4d <__cpu_indicator_init+0x64d>
    2792:	81 ce 00 02 00 00    	or     $0x200,%esi
    2798:	89 35 b2 28 00 00    	mov    %esi,0x28b2(%rip)        # 5050 <__cpu_features2>
    279e:	e9 a1 f6 ff ff       	jmp    1e44 <__cpu_indicator_init+0x644>
    27a3:	81 ce 00 00 20 00    	or     $0x200000,%esi
    27a9:	89 35 a1 28 00 00    	mov    %esi,0x28a1(%rip)        # 5050 <__cpu_features2>
    27af:	e9 99 f3 ff ff       	jmp    1b4d <__cpu_indicator_init+0x34d>
    27b4:	81 ce 00 00 00 80    	or     $0x80000000,%esi
    27ba:	89 35 90 28 00 00    	mov    %esi,0x2890(%rip)        # 5050 <__cpu_features2>
    27c0:	e9 7c f3 ff ff       	jmp    1b41 <__cpu_indicator_init+0x341>
    27c5:	81 ce 00 00 40 00    	or     $0x400000,%esi
    27cb:	89 35 7f 28 00 00    	mov    %esi,0x287f(%rip)        # 5050 <__cpu_features2>
    27d1:	e9 63 f6 ff ff       	jmp    1e39 <__cpu_indicator_init+0x639>
    27d6:	81 0d 74 28 00 00 00 	orl    $0x200,0x2874(%rip)        # 5054 <__cpu_features2+0x4>
    27dd:	02 00 00 
    27e0:	e9 32 f2 ff ff       	jmp    1a17 <__cpu_indicator_init+0x217>
    27e5:	81 ce 00 00 02 00    	or     $0x20000,%esi
    27eb:	89 35 5f 28 00 00    	mov    %esi,0x285f(%rip)        # 5050 <__cpu_features2>
    27f1:	e9 f4 f1 ff ff       	jmp    19ea <__cpu_indicator_init+0x1ea>
    27f6:	81 0d 54 28 00 00 00 	orl    $0x2000,0x2854(%rip)        # 5054 <__cpu_features2+0x4>
    27fd:	20 00 00 
    2800:	e9 30 f3 ff ff       	jmp    1b35 <__cpu_indicator_init+0x335>
    2805:	81 0d 45 28 00 00 00 	orl    $0x100,0x2845(%rip)        # 5054 <__cpu_features2+0x4>
    280c:	01 00 00 
    280f:	e9 15 f3 ff ff       	jmp    1b29 <__cpu_indicator_init+0x329>
    2814:	81 0d 36 28 00 00 00 	orl    $0x800,0x2836(%rip)        # 5054 <__cpu_features2+0x4>
    281b:	08 00 00 
    281e:	e9 fd f2 ff ff       	jmp    1b20 <__cpu_indicator_init+0x320>
    2823:	81 0d 27 28 00 00 00 	orl    $0x8000,0x2827(%rip)        # 5054 <__cpu_features2+0x4>
    282a:	80 00 00 
    282d:	e9 e4 f2 ff ff       	jmp    1b16 <__cpu_indicator_init+0x316>
    2832:	81 ce 00 04 00 00    	or     $0x400,%esi
    2838:	89 35 12 28 00 00    	mov    %esi,0x2812(%rip)        # 5050 <__cpu_features2>
    283e:	e9 c9 f2 ff ff       	jmp    1b0c <__cpu_indicator_init+0x30c>
    2843:	81 ce 00 00 01 00    	or     $0x10000,%esi
    2849:	89 35 01 28 00 00    	mov    %esi,0x2801(%rip)        # 5050 <__cpu_features2>
    284f:	e9 ab f2 ff ff       	jmp    1aff <__cpu_indicator_init+0x2ff>
    2854:	81 ce 00 00 00 08    	or     $0x8000000,%esi
    285a:	89 35 f0 27 00 00    	mov    %esi,0x27f0(%rip)        # 5050 <__cpu_features2>
    2860:	e9 8d f2 ff ff       	jmp    1af2 <__cpu_indicator_init+0x2f2>
    2865:	81 ce 00 00 00 10    	or     $0x10000000,%esi
    286b:	89 35 df 27 00 00    	mov    %esi,0x27df(%rip)        # 5050 <__cpu_features2>
    2871:	e9 6f f2 ff ff       	jmp    1ae5 <__cpu_indicator_init+0x2e5>
    2876:	83 ce 01             	or     $0x1,%esi
    2879:	89 35 d1 27 00 00    	mov    %esi,0x27d1(%rip)        # 5050 <__cpu_features2>
    287f:	e9 54 f2 ff ff       	jmp    1ad8 <__cpu_indicator_init+0x2d8>
    2884:	83 0d c9 27 00 00 10 	orl    $0x10,0x27c9(%rip)        # 5054 <__cpu_features2+0x4>
    288b:	e9 3b f2 ff ff       	jmp    1acb <__cpu_indicator_init+0x2cb>
    2890:	83 0d bd 27 00 00 01 	orl    $0x1,0x27bd(%rip)        # 5054 <__cpu_features2+0x4>
    2897:	e9 22 f2 ff ff       	jmp    1abe <__cpu_indicator_init+0x2be>
    289c:	83 0d b1 27 00 00 02 	orl    $0x2,0x27b1(%rip)        # 5054 <__cpu_features2+0x4>
    28a3:	e9 0c f2 ff ff       	jmp    1ab4 <__cpu_indicator_init+0x2b4>
    28a8:	81 ce 00 10 00 00    	or     $0x1000,%esi
    28ae:	89 35 9c 27 00 00    	mov    %esi,0x279c(%rip)        # 5050 <__cpu_features2>
    28b4:	e9 f1 f1 ff ff       	jmp    1aaa <__cpu_indicator_init+0x2aa>
    28b9:	81 ce 00 08 00 00    	or     $0x800,%esi
    28bf:	89 35 8b 27 00 00    	mov    %esi,0x278b(%rip)        # 5050 <__cpu_features2>
    28c5:	e9 d4 f1 ff ff       	jmp    1a9e <__cpu_indicator_init+0x29e>
    28ca:	81 0d 80 27 00 00 00 	orl    $0x400,0x2780(%rip)        # 5054 <__cpu_features2+0x4>
    28d1:	04 00 00 
    28d4:	e9 b9 f1 ff ff       	jmp    1a92 <__cpu_indicator_init+0x292>
    28d9:	81 ce 00 01 00 00    	or     $0x100,%esi
    28df:	89 35 6b 27 00 00    	mov    %esi,0x276b(%rip)        # 5050 <__cpu_features2>
    28e5:	e9 9c f1 ff ff       	jmp    1a86 <__cpu_indicator_init+0x286>
    28ea:	83 ce 40             	or     $0x40,%esi
    28ed:	89 35 5d 27 00 00    	mov    %esi,0x275d(%rip)        # 5050 <__cpu_features2>
    28f3:	e9 9e f5 ff ff       	jmp    1e96 <__cpu_indicator_init+0x696>
    28f8:	83 0d 55 27 00 00 08 	orl    $0x8,0x2755(%rip)        # 5054 <__cpu_features2+0x4>
    28ff:	e9 ad f4 ff ff       	jmp    1db1 <__cpu_indicator_init+0x5b1>
    2904:	8b 44 24 f8          	mov    -0x8(%rsp),%eax
    2908:	8b 7c 24 fc          	mov    -0x4(%rsp),%edi
    290c:	c7 05 4e 27 00 00 10 	movl   $0x10,0x274e(%rip)        # 5064 <__cpu_model+0x4>
    2913:	00 00 00 
    2916:	09 f8                	or     %edi,%eax
    2918:	83 f8 3b             	cmp    $0x3b,%eax
    291b:	0f 84 23 01 00 00    	je     2a44 <__cpu_indicator_init+0x1244>
    2921:	83 f8 5a             	cmp    $0x5a,%eax
    2924:	0f 86 50 fa ff ff    	jbe    237a <__cpu_indicator_init+0xb7a>
    292a:	c7 05 34 27 00 00 23 	movl   $0x23,0x2734(%rip)        # 5068 <__cpu_model+0x8>
    2931:	00 00 00 
    2934:	e9 41 fa ff ff       	jmp    237a <__cpu_indicator_init+0xb7a>
    2939:	81 0d 15 27 00 00 80 	orl    $0x80,0x2715(%rip)        # 5058 <__cpu_features2+0x8>
    2940:	00 00 00 
    2943:	e9 ff f3 ff ff       	jmp    1d47 <__cpu_indicator_init+0x547>
    2948:	83 ce 10             	or     $0x10,%esi
    294b:	89 35 ff 26 00 00    	mov    %esi,0x26ff(%rip)        # 5050 <__cpu_features2>
    2951:	e9 d6 f3 ff ff       	jmp    1d2c <__cpu_indicator_init+0x52c>
    2956:	81 0d f8 26 00 00 00 	orl    $0x2000,0x26f8(%rip)        # 5058 <__cpu_features2+0x8>
    295d:	20 00 00 
    2960:	e9 ac f3 ff ff       	jmp    1d11 <__cpu_indicator_init+0x511>
    2965:	81 0d e9 26 00 00 00 	orl    $0x1000,0x26e9(%rip)        # 5058 <__cpu_features2+0x8>
    296c:	10 00 00 
    296f:	e9 95 f3 ff ff       	jmp    1d09 <__cpu_indicator_init+0x509>
    2974:	81 0d da 26 00 00 00 	orl    $0x800,0x26da(%rip)        # 5058 <__cpu_features2+0x8>
    297b:	08 00 00 
    297e:	e9 7e f3 ff ff       	jmp    1d01 <__cpu_indicator_init+0x501>
    2983:	83 0d ce 26 00 00 20 	orl    $0x20,0x26ce(%rip)        # 5058 <__cpu_features2+0x8>
    298a:	e9 69 f3 ff ff       	jmp    1cf8 <__cpu_indicator_init+0x4f8>
    298f:	83 0d c2 26 00 00 10 	orl    $0x10,0x26c2(%rip)        # 5058 <__cpu_features2+0x8>
    2996:	e9 54 f3 ff ff       	jmp    1cef <__cpu_indicator_init+0x4ef>
    299b:	83 0d b6 26 00 00 08 	orl    $0x8,0x26b6(%rip)        # 5058 <__cpu_features2+0x8>
    29a2:	e9 3f f3 ff ff       	jmp    1ce6 <__cpu_indicator_init+0x4e6>
    29a7:	81 0d a3 26 00 00 00 	orl    $0x20000000,0x26a3(%rip)        # 5054 <__cpu_features2+0x4>
    29ae:	00 00 20 
    29b1:	e9 25 f3 ff ff       	jmp    1cdb <__cpu_indicator_init+0x4db>
    29b6:	b8 06 00 00 00       	mov    $0x6,%eax
    29bb:	e9 51 f5 ff ff       	jmp    1f11 <__cpu_indicator_init+0x711>
    29c0:	b8 07 00 00 00       	mov    $0x7,%eax
    29c5:	e9 47 f5 ff ff       	jmp    1f11 <__cpu_indicator_init+0x711>
    29ca:	0d 00 00 00 18       	or     $0x18000000,%eax
    29cf:	e9 4a f9 ff ff       	jmp    231e <__cpu_indicator_init+0xb1e>
    29d4:	83 e9 3a             	sub    $0x3a,%ecx
    29d7:	83 f9 0c             	cmp    $0xc,%ecx
    29da:	0f 87 3c f6 ff ff    	ja     201c <__cpu_indicator_init+0x81c>
    29e0:	b8 01 00 00 00       	mov    $0x1,%eax
    29e5:	48 d3 e0             	shl    %cl,%rax
    29e8:	a9 24 18 00 00       	test   $0x1824,%eax
    29ed:	0f 85 ef 00 00 00    	jne    2ae2 <__cpu_indicator_init+0x12e2>
    29f3:	a8 11                	test   $0x11,%al
    29f5:	0f 84 f2 fa ff ff    	je     24ed <__cpu_indicator_init+0xced>
    29fb:	48 8b 05 ee 09 00 00 	mov    0x9ee(%rip),%rax        # 33f0 <_IO_stdin_used+0x3f0>
    2a02:	48 89 05 5b 26 00 00 	mov    %rax,0x265b(%rip)        # 5064 <__cpu_model+0x4>
    2a09:	e9 0e f6 ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2a0e:	c7 05 50 26 00 00 08 	movl   $0x8,0x2650(%rip)        # 5068 <__cpu_model+0x8>
    2a15:	00 00 00 
    2a18:	e9 8b f6 ff ff       	jmp    20a8 <__cpu_indicator_init+0x8a8>
    2a1d:	81 f9 cf 00 00 00    	cmp    $0xcf,%ecx
    2a23:	0f 84 5d fb ff ff    	je     2586 <__cpu_indicator_init+0xd86>
    2a29:	81 f9 dd 00 00 00    	cmp    $0xdd,%ecx
    2a2f:	0f 85 e7 f5 ff ff    	jne    201c <__cpu_indicator_init+0x81c>
    2a35:	c7 05 25 26 00 00 13 	movl   $0x13,0x2625(%rip)        # 5064 <__cpu_model+0x4>
    2a3c:	00 00 00 
    2a3f:	e9 d8 f5 ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2a44:	81 25 1e 26 00 00 ff 	andl   $0xfffffdff,0x261e(%rip)        # 506c <__cpu_model+0xc>
    2a4b:	fd ff ff 
    2a4e:	81 e6 ff ff fd ff    	and    $0xfffdffff,%esi
    2a54:	89 35 f6 25 00 00    	mov    %esi,0x25f6(%rip)        # 5050 <__cpu_features2>
    2a5a:	c7 05 04 26 00 00 1c 	movl   $0x1c,0x2604(%rip)        # 5068 <__cpu_model+0x8>
    2a61:	00 00 00 
    2a64:	e9 11 f9 ff ff       	jmp    237a <__cpu_indicator_init+0xb7a>
    2a69:	c7 05 f5 25 00 00 1d 	movl   $0x1d,0x25f5(%rip)        # 5068 <__cpu_model+0x8>
    2a70:	00 00 00 
    2a73:	e9 30 f6 ff ff       	jmp    20a8 <__cpu_indicator_init+0x8a8>
    2a78:	c7 05 e6 25 00 00 14 	movl   $0x14,0x25e6(%rip)        # 5068 <__cpu_model+0x8>
    2a7f:	00 00 00 
    2a82:	e9 21 f6 ff ff       	jmp    20a8 <__cpu_indicator_init+0x8a8>
    2a87:	83 fa 2f             	cmp    $0x2f,%edx
    2a8a:	76 82                	jbe    2a0e <__cpu_indicator_init+0x120e>
    2a8c:	83 fa 4f             	cmp    $0x4f,%edx
    2a8f:	0f 86 a6 00 00 00    	jbe    2b3b <__cpu_indicator_init+0x133b>
    2a95:	83 fa 7f             	cmp    $0x7f,%edx
    2a98:	0f 86 bb 00 00 00    	jbe    2b59 <__cpu_indicator_init+0x1359>
    2a9e:	8b 05 c8 25 00 00    	mov    0x25c8(%rip),%eax        # 506c <__cpu_model+0xc>
    2aa4:	f6 c4 04             	test   $0x4,%ah
    2aa7:	0f 85 ac 00 00 00    	jne    2b59 <__cpu_indicator_init+0x1359>
    2aad:	f6 05 a2 25 00 00 08 	testb  $0x8,0x25a2(%rip)        # 5056 <__cpu_features2+0x6>
    2ab4:	0f 85 81 00 00 00    	jne    2b3b <__cpu_indicator_init+0x133b>
    2aba:	a9 00 00 01 00       	test   $0x10000,%eax
    2abf:	0f 85 49 ff ff ff    	jne    2a0e <__cpu_indicator_init+0x120e>
    2ac5:	f6 c4 20             	test   $0x20,%ah
    2ac8:	0f 85 ba f9 ff ff    	jne    2488 <__cpu_indicator_init+0xc88>
    2ace:	e9 d5 f5 ff ff       	jmp    20a8 <__cpu_indicator_init+0x8a8>
    2ad3:	c7 05 87 25 00 00 02 	movl   $0x2,0x2587(%rip)        # 5064 <__cpu_model+0x4>
    2ada:	00 00 00 
    2add:	e9 3a f5 ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2ae2:	48 8b 05 0f 09 00 00 	mov    0x90f(%rip),%rax        # 33f8 <_IO_stdin_used+0x3f8>
    2ae9:	48 89 05 74 25 00 00 	mov    %rax,0x2574(%rip)        # 5064 <__cpu_model+0x4>
    2af0:	e9 27 f5 ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2af5:	48 8b 05 6c 09 00 00 	mov    0x96c(%rip),%rax        # 3468 <_IO_stdin_used+0x468>
    2afc:	48 89 05 61 25 00 00 	mov    %rax,0x2561(%rip)        # 5064 <__cpu_model+0x4>
    2b03:	e9 14 f5 ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2b08:	c7 05 56 25 00 00 06 	movl   $0x6,0x2556(%rip)        # 5068 <__cpu_model+0x8>
    2b0f:	00 00 00 
    2b12:	e9 91 f5 ff ff       	jmp    20a8 <__cpu_indicator_init+0x8a8>
    2b17:	c7 05 47 25 00 00 05 	movl   $0x5,0x2547(%rip)        # 5068 <__cpu_model+0x8>
    2b1e:	00 00 00 
    2b21:	e9 82 f5 ff ff       	jmp    20a8 <__cpu_indicator_init+0x8a8>
    2b26:	40 f6 c6 04          	test   $0x4,%sil
    2b2a:	74 1e                	je     2b4a <__cpu_indicator_init+0x134a>
    2b2c:	c7 05 32 25 00 00 15 	movl   $0x15,0x2532(%rip)        # 5068 <__cpu_model+0x8>
    2b33:	00 00 00 
    2b36:	e9 e1 f4 ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2b3b:	c7 05 23 25 00 00 09 	movl   $0x9,0x2523(%rip)        # 5068 <__cpu_model+0x8>
    2b42:	00 00 00 
    2b45:	e9 5e f5 ff ff       	jmp    20a8 <__cpu_indicator_init+0x8a8>
    2b4a:	c7 05 14 25 00 00 10 	movl   $0x10,0x2514(%rip)        # 5068 <__cpu_model+0x8>
    2b51:	00 00 00 
    2b54:	e9 c3 f4 ff ff       	jmp    201c <__cpu_indicator_init+0x81c>
    2b59:	c7 05 05 25 00 00 0a 	movl   $0xa,0x2505(%rip)        # 5068 <__cpu_model+0x8>
    2b60:	00 00 00 
    2b63:	e9 40 f5 ff ff       	jmp    20a8 <__cpu_indicator_init+0x8a8>
    2b68:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
    2b6f:	00 

0000000000002b70 <_start>:
    2b70:	31 ed                	xor    %ebp,%ebp
    2b72:	49 89 d1             	mov    %rdx,%r9
    2b75:	5e                   	pop    %rsi
    2b76:	48 89 e2             	mov    %rsp,%rdx
    2b79:	48 83 e4 f0          	and    $0xfffffffffffffff0,%rsp
    2b7d:	50                   	push   %rax
    2b7e:	54                   	push   %rsp
    2b7f:	45 31 c0             	xor    %r8d,%r8d
    2b82:	31 c9                	xor    %ecx,%ecx
    2b84:	48 8d 3d f5 e4 ff ff 	lea    -0x1b0b(%rip),%rdi        # 1080 <main>
    2b8b:	ff 15 2f 24 00 00    	call   *0x242f(%rip)        # 4fc0 <__libc_start_main@GLIBC_2.34>
    2b91:	f4                   	hlt
    2b92:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
    2b99:	00 00 00 
    2b9c:	0f 1f 40 00          	nopl   0x0(%rax)

0000000000002ba0 <deregister_tm_clones>:
    2ba0:	48 8d 3d 89 24 00 00 	lea    0x2489(%rip),%rdi        # 5030 <__TMC_END__>
    2ba7:	48 8d 05 82 24 00 00 	lea    0x2482(%rip),%rax        # 5030 <__TMC_END__>
    2bae:	48 39 f8             	cmp    %rdi,%rax
    2bb1:	74 15                	je     2bc8 <deregister_tm_clones+0x28>
    2bb3:	48 8b 05 0e 24 00 00 	mov    0x240e(%rip),%rax        # 4fc8 <_ITM_deregisterTMCloneTable@Base>
    2bba:	48 85 c0             	test   %rax,%rax
    2bbd:	74 09                	je     2bc8 <deregister_tm_clones+0x28>
    2bbf:	ff e0                	jmp    *%rax
    2bc1:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
    2bc8:	c3                   	ret
    2bc9:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)

0000000000002bd0 <register_tm_clones>:
    2bd0:	48 8d 3d 59 24 00 00 	lea    0x2459(%rip),%rdi        # 5030 <__TMC_END__>
    2bd7:	48 8d 35 52 24 00 00 	lea    0x2452(%rip),%rsi        # 5030 <__TMC_END__>
    2bde:	48 29 fe             	sub    %rdi,%rsi
    2be1:	48 89 f0             	mov    %rsi,%rax
    2be4:	48 c1 ee 3f          	shr    $0x3f,%rsi
    2be8:	48 c1 f8 03          	sar    $0x3,%rax
    2bec:	48 01 c6             	add    %rax,%rsi
    2bef:	48 d1 fe             	sar    $1,%rsi
    2bf2:	74 14                	je     2c08 <register_tm_clones+0x38>
    2bf4:	48 8b 05 dd 23 00 00 	mov    0x23dd(%rip),%rax        # 4fd8 <_ITM_registerTMCloneTable@Base>
    2bfb:	48 85 c0             	test   %rax,%rax
    2bfe:	74 08                	je     2c08 <register_tm_clones+0x38>
    2c00:	ff e0                	jmp    *%rax
    2c02:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
    2c08:	c3                   	ret
    2c09:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)

0000000000002c10 <__do_global_dtors_aux>:
    2c10:	f3 0f 1e fa          	endbr64
    2c14:	80 3d 2d 24 00 00 00 	cmpb   $0x0,0x242d(%rip)        # 5048 <completed.0>
    2c1b:	75 2b                	jne    2c48 <__do_global_dtors_aux+0x38>
    2c1d:	55                   	push   %rbp
    2c1e:	48 83 3d ba 23 00 00 	cmpq   $0x0,0x23ba(%rip)        # 4fe0 <__cxa_finalize@GLIBC_2.2.5>
    2c25:	00 
    2c26:	48 89 e5             	mov    %rsp,%rbp
    2c29:	74 0c                	je     2c37 <__do_global_dtors_aux+0x27>
    2c2b:	48 8b 3d f6 23 00 00 	mov    0x23f6(%rip),%rdi        # 5028 <__dso_handle>
    2c32:	e8 39 e4 ff ff       	call   1070 <__cxa_finalize@plt>
    2c37:	e8 64 ff ff ff       	call   2ba0 <deregister_tm_clones>
    2c3c:	c6 05 05 24 00 00 01 	movb   $0x1,0x2405(%rip)        # 5048 <completed.0>
    2c43:	5d                   	pop    %rbp
    2c44:	c3                   	ret
    2c45:	0f 1f 00             	nopl   (%rax)
    2c48:	c3                   	ret
    2c49:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)

0000000000002c50 <frame_dummy>:
    2c50:	f3 0f 1e fa          	endbr64
    2c54:	e9 77 ff ff ff       	jmp    2bd0 <register_tm_clones>
    2c59:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)

0000000000002c60 <probe_clock_ns.constprop.0>:
    2c60:	53                   	push   %rbx
    2c61:	48 89 fb             	mov    %rdi,%rbx
    2c64:	bf 01 00 00 00       	mov    $0x1,%edi
    2c69:	48 83 ec 10          	sub    $0x10,%rsp
    2c6d:	48 89 e6             	mov    %rsp,%rsi
    2c70:	e8 bb e3 ff ff       	call   1030 <clock_gettime@plt>
    2c75:	31 c9                	xor    %ecx,%ecx
    2c77:	85 c0                	test   %eax,%eax
    2c79:	75 4e                	jne    2cc9 <probe_clock_ns.constprop.0+0x69>
    2c7b:	48 8b 34 24          	mov    (%rsp),%rsi
    2c7f:	48 85 f6             	test   %rsi,%rsi
    2c82:	78 45                	js     2cc9 <probe_clock_ns.constprop.0+0x69>
    2c84:	48 8b 7c 24 08       	mov    0x8(%rsp),%rdi
    2c89:	48 85 ff             	test   %rdi,%rdi
    2c8c:	78 3b                	js     2cc9 <probe_clock_ns.constprop.0+0x69>
    2c8e:	48 81 ff ff c9 9a 3b 	cmp    $0x3b9ac9ff,%rdi
    2c95:	77 32                	ja     2cc9 <probe_clock_ns.constprop.0+0x69>
    2c97:	48 b8 53 5a 9b a0 2f 	movabs $0x44b82fa09b5a53,%rax
    2c9e:	b8 44 00 
    2ca1:	48 89 fa             	mov    %rdi,%rdx
    2ca4:	48 f7 d2             	not    %rdx
    2ca7:	48 c1 ea 09          	shr    $0x9,%rdx
    2cab:	48 f7 e2             	mul    %rdx
    2cae:	48 c1 ea 0b          	shr    $0xb,%rdx
    2cb2:	48 39 f2             	cmp    %rsi,%rdx
    2cb5:	72 12                	jb     2cc9 <probe_clock_ns.constprop.0+0x69>
    2cb7:	48 69 f6 00 ca 9a 3b 	imul   $0x3b9aca00,%rsi,%rsi
    2cbe:	b9 01 00 00 00       	mov    $0x1,%ecx
    2cc3:	48 01 fe             	add    %rdi,%rsi
    2cc6:	48 89 33             	mov    %rsi,(%rbx)
    2cc9:	48 83 c4 10          	add    $0x10,%rsp
    2ccd:	89 c8                	mov    %ecx,%eax
    2ccf:	5b                   	pop    %rbx
    2cd0:	c3                   	ret

Disassembly of section .fini:

0000000000002cd4 <_fini>:
    2cd4:	48 83 ec 08          	sub    $0x8,%rsp
    2cd8:	48 83 c4 08          	add    $0x8,%rsp
    2cdc:	c3                   	ret
