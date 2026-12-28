Disassembly of section .text:

0000000000000000 <flash_ind_a>:
   0:	rex push %rbp
   2:	mov    %rsp,%rbp
   5:	rex push %rbx
   7:	sub    $0x48,%rsp
   b:	test   %rsi,%rsi
   e:	jne    73 <flash_ind_a+0x73>
  10:	movabs $0x9e3779b97f4a7c15,%rax
  1a:	mov    %rdx,%r10
  1d:	imul   %rax,%r10
  21:	movabs $0xbf58476d1ce4e5b9,%rax
  2b:	mov    %rcx,%r11
  2e:	imul   %rax,%r11
  32:	add    %r11,%r10
  35:	movabs $0x94d049bb133111eb,%rax
  3f:	mov    %r8,%r11
  42:	imul   %rax,%r11
  46:	add    %r11,%r10
  49:	movabs $0xd6e8feb86659fd93,%rax
  53:	mov    %r9,%r11
  56:	imul   %rax,%r11
  5a:	add    %r11,%r10
  5d:	movabs $0x1111111111111111,%rax
  67:	xor    %rax,%r10
  6a:	mov    %r10,%rax
  6d:	mov    -0x8(%rbp),%rbx
  71:	leave
  72:	ret
  73:	lea    0x0(%rip),%rax        # 7a <flash_ind_a+0x7a>
			76: R_X86_64_PC32	flash_ind_c-0x4
  7a:	mov    %rsi,%r10
  7d:	sub    $0x1,%r10
  81:	mov    %rcx,%r11
  84:	xor    $0x11,%r11
  88:	lea    0x101(%r9),%rbx
  8f:	mov    %r8,%rcx
  92:	mov    %r10,%rsi
  95:	mov    %rbx,%r8
  98:	mov    %rdx,%r9
  9b:	mov    %r11,%rdx
  9e:	mov    %rdi,%r11
  a1:	mov    %rax,%rdi
  a4:	mov    -0x8(%rbp),%rbx
  a8:	leave
  a9:	jmp    *%r11
  ac:	int3
  ad:	int3
  ae:	int3
  af:	int3

00000000000000b0 <flash_ind_b>:
  b0:	rex push %rbp
  b2:	mov    %rsp,%rbp
  b5:	rex push %rbx
  b7:	sub    $0x48,%rsp
  bb:	test   %rsi,%rsi
  be:	jne    123 <flash_ind_b+0x73>
  c0:	movabs $0x9e3779b97f4a7c15,%rax
  ca:	mov    %rdx,%r10
  cd:	imul   %rax,%r10
  d1:	movabs $0xbf58476d1ce4e5b9,%rax
  db:	mov    %rcx,%r11
  de:	imul   %rax,%r11
  e2:	add    %r11,%r10
  e5:	movabs $0x94d049bb133111eb,%rax
  ef:	mov    %r8,%r11
  f2:	imul   %rax,%r11
  f6:	add    %r11,%r10
  f9:	movabs $0xd6e8feb86659fd93,%rax
 103:	mov    %r9,%r11
 106:	imul   %rax,%r11
 10a:	add    %r11,%r10
 10d:	movabs $0x2222222222222222,%rax
 117:	xor    %rax,%r10
 11a:	mov    %r10,%rax
 11d:	mov    -0x8(%rbp),%rbx
 121:	leave
 122:	ret
 123:	lea    0x0(%rip),%rax        # 12a <flash_ind_b+0x7a>
			126: R_X86_64_PC32	flash_ind_a-0x4
 12a:	mov    %rsi,%r10
 12d:	sub    $0x1,%r10
 131:	mov    %rcx,%r11
 134:	xor    $0x22,%r11
 138:	lea    0x202(%r9),%rbx
 13f:	mov    %r8,%rcx
 142:	mov    %r10,%rsi
 145:	mov    %rbx,%r8
 148:	mov    %rdx,%r9
 14b:	mov    %r11,%rdx
 14e:	mov    %rdi,%r11
 151:	mov    %rax,%rdi
 154:	mov    -0x8(%rbp),%rbx
 158:	leave
 159:	jmp    *%r11
 15c:	int3
 15d:	int3
 15e:	int3
 15f:	int3

0000000000000160 <flash_ind_c>:
 160:	rex push %rbp
 162:	mov    %rsp,%rbp
 165:	rex push %rbx
 167:	sub    $0x48,%rsp
 16b:	test   %rsi,%rsi
 16e:	jne    1d3 <flash_ind_c+0x73>
 170:	movabs $0x9e3779b97f4a7c15,%rax
 17a:	mov    %rdx,%r10
 17d:	imul   %rax,%r10
 181:	movabs $0xbf58476d1ce4e5b9,%rax
 18b:	mov    %rcx,%r11
 18e:	imul   %rax,%r11
 192:	add    %r11,%r10
 195:	movabs $0x94d049bb133111eb,%rax
 19f:	mov    %r8,%r11
 1a2:	imul   %rax,%r11
 1a6:	add    %r11,%r10
 1a9:	movabs $0xd6e8feb86659fd93,%rax
 1b3:	mov    %r9,%r11
 1b6:	imul   %rax,%r11
 1ba:	add    %r11,%r10
 1bd:	movabs $0x3333333333333333,%rax
 1c7:	xor    %rax,%r10
 1ca:	mov    %r10,%rax
 1cd:	mov    -0x8(%rbp),%rbx
 1d1:	leave
 1d2:	ret
 1d3:	lea    0x0(%rip),%rax        # 1da <flash_ind_c+0x7a>
			1d6: R_X86_64_PC32	flash_ind_b-0x4
 1da:	mov    %rsi,%r10
 1dd:	sub    $0x1,%r10
 1e1:	mov    %rcx,%r11
 1e4:	xor    $0x33,%r11
 1e8:	lea    0x303(%r9),%rbx
 1ef:	mov    %r8,%rcx
 1f2:	mov    %r10,%rsi
 1f5:	mov    %rbx,%r8
 1f8:	mov    %rdx,%r9
 1fb:	mov    %r11,%rdx
 1fe:	mov    %rdi,%r11
 201:	mov    %rax,%rdi
 204:	mov    -0x8(%rbp),%rbx
 208:	leave
 209:	jmp    *%r11
 20c:	int3
 20d:	int3
 20e:	int3
 20f:	int3

0000000000000210 <flash_stack_a>:
 210:	rex push %rbp
 212:	mov    %rsp,%rbp
 215:	rex push %rbx
 217:	push   %r13
 219:	push   %r14
 21b:	push   %r15
 21d:	sub    $0x60,%rsp
 221:	mov    0x10(%rbp),%rax
 225:	mov    0x18(%rbp),%r10
 229:	mov    0x20(%rbp),%r11
 22d:	test   %rsi,%rsi
 230:	jne    2e1 <flash_stack_a+0xd1>
 236:	movabs $0x9e3779b97f4a7c15,%rbx
 240:	mov    %rdx,%r13
 243:	imul   %rbx,%r13
 247:	movabs $0xbf58476d1ce4e5b9,%rbx
 251:	mov    %rcx,%r14
 254:	imul   %rbx,%r14
 258:	add    %r14,%r13
 25b:	movabs $0x94d049bb133111eb,%rbx
 265:	mov    %r8,%r14
 268:	imul   %rbx,%r14
 26c:	add    %r14,%r13
 26f:	movabs $0xd6e8feb86659fd93,%rbx
 279:	mov    %r9,%r14
 27c:	imul   %rbx,%r14
 280:	add    %r14,%r13
 283:	movabs $0xa5a3564e27f8862d,%rbx
 28d:	mov    %rax,%r14
 290:	imul   %rbx,%r14
 294:	add    %r14,%r13
 297:	movabs $0x27d4eb2f165667c5,%rbx
 2a1:	mov    %r10,%r14
 2a4:	imul   %rbx,%r14
 2a8:	add    %r14,%r13
 2ab:	movabs $0x165667b19e3779f9,%rbx
 2b5:	mov    %r11,%r14
 2b8:	imul   %rbx,%r14
 2bc:	add    %r14,%r13
 2bf:	movabs $0x4444444444444444,%rbx
 2c9:	xor    %rbx,%r13
 2cc:	mov    %r13,%rax
 2cf:	mov    -0x8(%rbp),%rbx
 2d3:	mov    -0x10(%rbp),%r13
 2d7:	mov    -0x18(%rbp),%r14
 2db:	mov    -0x20(%rbp),%r15
 2df:	leave
 2e0:	ret
 2e1:	lea    0x0(%rip),%rbx        # 2e8 <flash_stack_a+0xd8>
			2e4: R_X86_64_PC32	flash_stack_c-0x4
 2e8:	mov    %rsi,%r13
 2eb:	sub    $0x1,%r13
 2ef:	mov    %rcx,%r14
 2f2:	xor    $0x44,%r14
 2f6:	lea    0x404(%r11),%r15
 2fd:	mov    %r10,0x10(%rbp)
 301:	mov    %r15,0x18(%rbp)
 305:	mov    %rdx,0x20(%rbp)
 309:	mov    %r8,%rcx
 30c:	mov    %r14,%rdx
 30f:	mov    %r13,%rsi
 312:	mov    %r9,%r8
 315:	mov    %rax,%r9
 318:	mov    %rdi,%r11
 31b:	mov    %rbx,%rdi
 31e:	mov    -0x8(%rbp),%rbx
 322:	mov    -0x10(%rbp),%r13
 326:	mov    -0x18(%rbp),%r14
 32a:	mov    -0x20(%rbp),%r15
 32e:	leave
 32f:	jmp    *%r11
 332:	int3
 333:	int3
 334:	int3
 335:	int3
 336:	int3
 337:	int3
 338:	int3
 339:	int3
 33a:	int3
 33b:	int3
 33c:	int3
 33d:	int3
 33e:	int3
 33f:	int3

0000000000000340 <flash_stack_b>:
 340:	rex push %rbp
 342:	mov    %rsp,%rbp
 345:	rex push %rbx
 347:	push   %r13
 349:	push   %r14
 34b:	push   %r15
 34d:	sub    $0x60,%rsp
 351:	mov    0x10(%rbp),%rax
 355:	mov    0x18(%rbp),%r10
 359:	mov    0x20(%rbp),%r11
 35d:	test   %rsi,%rsi
 360:	jne    411 <flash_stack_b+0xd1>
 366:	movabs $0x9e3779b97f4a7c15,%rbx
 370:	mov    %rdx,%r13
 373:	imul   %rbx,%r13
 377:	movabs $0xbf58476d1ce4e5b9,%rbx
 381:	mov    %rcx,%r14
 384:	imul   %rbx,%r14
 388:	add    %r14,%r13
 38b:	movabs $0x94d049bb133111eb,%rbx
 395:	mov    %r8,%r14
 398:	imul   %rbx,%r14
 39c:	add    %r14,%r13
 39f:	movabs $0xd6e8feb86659fd93,%rbx
 3a9:	mov    %r9,%r14
 3ac:	imul   %rbx,%r14
 3b0:	add    %r14,%r13
 3b3:	movabs $0xa5a3564e27f8862d,%rbx
 3bd:	mov    %rax,%r14
 3c0:	imul   %rbx,%r14
 3c4:	add    %r14,%r13
 3c7:	movabs $0x27d4eb2f165667c5,%rbx
 3d1:	mov    %r10,%r14
 3d4:	imul   %rbx,%r14
 3d8:	add    %r14,%r13
 3db:	movabs $0x165667b19e3779f9,%rbx
 3e5:	mov    %r11,%r14
 3e8:	imul   %rbx,%r14
 3ec:	add    %r14,%r13
 3ef:	movabs $0x5555555555555555,%rbx
 3f9:	xor    %rbx,%r13
 3fc:	mov    %r13,%rax
 3ff:	mov    -0x8(%rbp),%rbx
 403:	mov    -0x10(%rbp),%r13
 407:	mov    -0x18(%rbp),%r14
 40b:	mov    -0x20(%rbp),%r15
 40f:	leave
 410:	ret
 411:	lea    0x0(%rip),%rbx        # 418 <flash_stack_b+0xd8>
			414: R_X86_64_PC32	flash_stack_a-0x4
 418:	mov    %rsi,%r13
 41b:	sub    $0x1,%r13
 41f:	mov    %rcx,%r14
 422:	xor    $0x55,%r14
 426:	lea    0x505(%r11),%r15
 42d:	mov    %r10,0x10(%rbp)
 431:	mov    %r15,0x18(%rbp)
 435:	mov    %rdx,0x20(%rbp)
 439:	mov    %r8,%rcx
 43c:	mov    %r14,%rdx
 43f:	mov    %r13,%rsi
 442:	mov    %r9,%r8
 445:	mov    %rax,%r9
 448:	mov    %rdi,%r11
 44b:	mov    %rbx,%rdi
 44e:	mov    -0x8(%rbp),%rbx
 452:	mov    -0x10(%rbp),%r13
 456:	mov    -0x18(%rbp),%r14
 45a:	mov    -0x20(%rbp),%r15
 45e:	leave
 45f:	jmp    *%r11
 462:	int3
 463:	int3
 464:	int3
 465:	int3
 466:	int3
 467:	int3
 468:	int3
 469:	int3
 46a:	int3
 46b:	int3
 46c:	int3
 46d:	int3
 46e:	int3
 46f:	int3

0000000000000470 <flash_stack_c>:
 470:	rex push %rbp
 472:	mov    %rsp,%rbp
 475:	rex push %rbx
 477:	push   %r13
 479:	push   %r14
 47b:	push   %r15
 47d:	sub    $0x60,%rsp
 481:	mov    0x10(%rbp),%rax
 485:	mov    0x18(%rbp),%r10
 489:	mov    0x20(%rbp),%r11
 48d:	test   %rsi,%rsi
 490:	jne    541 <flash_stack_c+0xd1>
 496:	movabs $0x9e3779b97f4a7c15,%rbx
 4a0:	mov    %rdx,%r13
 4a3:	imul   %rbx,%r13
 4a7:	movabs $0xbf58476d1ce4e5b9,%rbx
 4b1:	mov    %rcx,%r14
 4b4:	imul   %rbx,%r14
 4b8:	add    %r14,%r13
 4bb:	movabs $0x94d049bb133111eb,%rbx
 4c5:	mov    %r8,%r14
 4c8:	imul   %rbx,%r14
 4cc:	add    %r14,%r13
 4cf:	movabs $0xd6e8feb86659fd93,%rbx
 4d9:	mov    %r9,%r14
 4dc:	imul   %rbx,%r14
 4e0:	add    %r14,%r13
 4e3:	movabs $0xa5a3564e27f8862d,%rbx
 4ed:	mov    %rax,%r14
 4f0:	imul   %rbx,%r14
 4f4:	add    %r14,%r13
 4f7:	movabs $0x27d4eb2f165667c5,%rbx
 501:	mov    %r10,%r14
 504:	imul   %rbx,%r14
 508:	add    %r14,%r13
 50b:	movabs $0x165667b19e3779f9,%rbx
 515:	mov    %r11,%r14
 518:	imul   %rbx,%r14
 51c:	add    %r14,%r13
 51f:	movabs $0x6666666666666666,%rbx
 529:	xor    %rbx,%r13
 52c:	mov    %r13,%rax
 52f:	mov    -0x8(%rbp),%rbx
 533:	mov    -0x10(%rbp),%r13
 537:	mov    -0x18(%rbp),%r14
 53b:	mov    -0x20(%rbp),%r15
 53f:	leave
 540:	ret
 541:	lea    0x0(%rip),%rbx        # 548 <flash_stack_c+0xd8>
			544: R_X86_64_PC32	flash_stack_b-0x4
 548:	mov    %rsi,%r13
 54b:	sub    $0x1,%r13
 54f:	mov    %rcx,%r14
 552:	xor    $0x66,%r14
 556:	lea    0x606(%r11),%r15
 55d:	mov    %r10,0x10(%rbp)
 561:	mov    %r15,0x18(%rbp)
 565:	mov    %rdx,0x20(%rbp)
 569:	mov    %r8,%rcx
 56c:	mov    %r14,%rdx
 56f:	mov    %r13,%rsi
 572:	mov    %r9,%r8
 575:	mov    %rax,%r9
 578:	mov    %rdi,%r11
 57b:	mov    %rbx,%rdi
 57e:	mov    -0x8(%rbp),%rbx
 582:	mov    -0x10(%rbp),%r13
 586:	mov    -0x18(%rbp),%r14
 58a:	mov    -0x20(%rbp),%r15
 58e:	leave
 58f:	jmp    *%r11
 592:	int3
 593:	int3
 594:	int3
 595:	int3
 596:	int3
 597:	int3
 598:	int3
 599:	int3
 59a:	int3
 59b:	int3
 59c:	int3
 59d:	int3
 59e:	int3
 59f:	int3

00000000000005a0 <main>:
 5a0:	rex push %rbp
 5a2:	mov    %rsp,%rbp
 5a5:	rex push %rbx
 5a7:	push   %r13
 5a9:	push   %r14
 5ab:	push   %r15
 5ad:	push   %r12
 5af:	sub    $0x98,%rsp
 5b6:	mov    0x0(%rip),%eax        # 5bc <main+0x1c>
			5b8: R_X86_64_PC32	flash_ind_pick-0x4
 5bc:	mov    $0x3,%ecx
 5c1:	xor    %edx,%edx
 5c3:	div    %ecx
 5c5:	lea    0x0(%rip),%rax        # 5cc <main+0x2c>
			5c8: R_X86_64_PC32	flash_ind_cycle-0x4
 5cc:	mov    %edx,%ecx
 5ce:	mov    (%rax,%rcx,8),%rbx
 5d2:	mov    0x0(%rip),%eax        # 5d8 <main+0x38>
			5d4: R_X86_64_PC32	flash_ind_pick-0x4
 5d8:	mov    $0x3,%ecx
 5dd:	xor    %edx,%edx
 5df:	div    %ecx
 5e1:	lea    0x0(%rip),%rax        # 5e8 <main+0x48>
			5e4: R_X86_64_PC32	flash_stack_cycle-0x4
 5e8:	mov    %edx,%ecx
 5ea:	mov    (%rax,%rcx,8),%r13
 5ee:	mov    $0x0,%esi
 5f3:	mov    $0xb,%edx
 5f8:	mov    $0xd,%ecx
 5fd:	mov    $0x11,%r8d
 603:	mov    $0x13,%r9d
 609:	mov    %rbx,%rdi
 60c:	call   611 <main+0x71>
			60d: R_X86_64_PLT32	flash_ind_a-0x4
 611:	mov    %rax,%r14
 614:	mov    $0x1,%esi
 619:	mov    $0xb,%edx
 61e:	mov    $0xd,%ecx
 623:	mov    $0x11,%r8d
 629:	mov    $0x13,%r9d
 62f:	mov    %rbx,%rdi
 632:	call   637 <main+0x97>
			633: R_X86_64_PLT32	flash_ind_a-0x4
 637:	mov    %rax,%r15
 63a:	mov    $0x7,%esi
 63f:	mov    $0xb,%edx
 644:	mov    $0xd,%ecx
 649:	mov    $0x11,%r8d
 64f:	mov    $0x13,%r9d
 655:	mov    %rbx,%rdi
 658:	call   65d <main+0xbd>
			659: R_X86_64_PLT32	flash_ind_a-0x4
 65d:	mov    %rax,-0x40(%rbp)
 661:	mov    $0xf4240,%esi
 666:	mov    $0xb,%edx
 66b:	mov    $0xd,%ecx
 670:	mov    $0x11,%r8d
 676:	mov    $0x13,%r9d
 67c:	mov    %rbx,%rdi
 67f:	call   684 <main+0xe4>
			680: R_X86_64_PLT32	flash_ind_a-0x4
 684:	mov    %rax,-0x50(%rbp)
 688:	mov    $0x0,%esi
 68d:	mov    $0xb,%edx
 692:	mov    $0xd,%ecx
 697:	mov    $0x11,%r8d
 69d:	mov    $0x13,%r9d
 6a3:	mov    $0x17,%eax
 6a8:	mov    $0x1d,%edi
 6ad:	mov    $0x1f,%r10d
 6b3:	mov    %rax,(%rsp)
 6b7:	mov    %rdi,0x8(%rsp)
 6bc:	mov    %r10,0x10(%rsp)
 6c1:	mov    %r13,%rdi
 6c4:	call   6c9 <main+0x129>
			6c5: R_X86_64_PLT32	flash_stack_a-0x4
 6c9:	mov    %rax,-0x60(%rbp)
 6cd:	mov    $0x1,%esi
 6d2:	mov    $0xb,%edx
 6d7:	mov    $0xd,%ecx
 6dc:	mov    $0x11,%r8d
 6e2:	mov    $0x13,%r9d
 6e8:	mov    $0x17,%eax
 6ed:	mov    $0x1d,%edi
 6f2:	mov    $0x1f,%r10d
 6f8:	mov    %rax,(%rsp)
 6fc:	mov    %rdi,0x8(%rsp)
 701:	mov    %r10,0x10(%rsp)
 706:	mov    %r13,%rdi
 709:	call   70e <main+0x16e>
			70a: R_X86_64_PLT32	flash_stack_a-0x4
 70e:	mov    %rax,%rbx
 711:	mov    $0x7,%esi
 716:	mov    $0xb,%edx
 71b:	mov    $0xd,%ecx
 720:	mov    $0x11,%r8d
 726:	mov    $0x13,%r9d
 72c:	mov    $0x17,%eax
 731:	mov    $0x1d,%edi
 736:	mov    $0x1f,%r10d
 73c:	mov    %rax,(%rsp)
 740:	mov    %rdi,0x8(%rsp)
 745:	mov    %r10,0x10(%rsp)
 74a:	mov    %r13,%rdi
 74d:	call   752 <main+0x1b2>
			74e: R_X86_64_PLT32	flash_stack_a-0x4
 752:	mov    %rax,%r12
 755:	mov    $0x101,%esi
 75a:	mov    $0xb,%edx
 75f:	mov    $0xd,%ecx
 764:	mov    $0x11,%r8d
 76a:	mov    $0x13,%r9d
 770:	mov    $0x17,%eax
 775:	mov    $0x1d,%edi
 77a:	mov    $0x1f,%r10d
 780:	mov    %rax,(%rsp)
 784:	mov    %rdi,0x8(%rsp)
 789:	mov    %r10,0x10(%rsp)
 78e:	mov    %r13,%rdi
 791:	call   796 <main+0x1f6>
			792: R_X86_64_PLT32	flash_stack_a-0x4
 796:	lea    0x0(%rip),%rdi        # 79d <main+0x1fd>
			799: R_X86_64_PC32	.rodata-0x4
 79d:	mov    %rbx,(%rsp)
 7a1:	mov    %r12,0x8(%rsp)
 7a6:	mov    %rax,0x10(%rsp)
 7ab:	mov    %r15,%rdx
 7ae:	mov    %r14,%rsi
 7b1:	mov    -0x40(%rbp),%rcx
 7b5:	mov    -0x50(%rbp),%r8
 7b9:	mov    -0x60(%rbp),%r9
 7bd:	mov    $0x0,%eax
 7c2:	call   7c7 <main+0x227>
			7c3: R_X86_64_PLT32	printf-0x4
 7c7:	mov    $0x0,%eax
 7cc:	mov    -0x8(%rbp),%rbx
 7d0:	mov    -0x10(%rbp),%r13
 7d4:	mov    -0x18(%rbp),%r14
 7d8:	mov    -0x20(%rbp),%r15
 7dc:	mov    -0x28(%rbp),%r12
 7e0:	leave
 7e1:	ret
