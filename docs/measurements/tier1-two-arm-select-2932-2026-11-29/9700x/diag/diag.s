0000000000001400 <v_equal_before_00>:
    1400:	xor    %eax,%eax
    1402:	xor    %ecx,%ecx
    1404:	jmp    142f <v_equal_before_00+0x2f>
    1406:	mov    %rcx,%rdx
    1409:	movsd  (%rdi,%rdx,8),%xmm1
    140e:	xor    %edx,%edx
    1410:	ucomisd %xmm0,%xmm1
    1414:	sete   %dl
    1417:	setnp  %r11b
    141b:	and    %r11b,%dl
    141e:	lea    0x5(%rax),%r8
    1422:	add    $0x1,%rax
    1426:	test   %edx,%edx
    1428:	cmovne %r8,%rax
    142c:	add    $0x1,%ecx
    142f:	cmp    %esi,%ecx
    1431:	jl     1406 <v_equal_before_00+0x6>
    1433:	ret
0000000000001450 <v_equal_before_10>:
    1450:	xor    %eax,%eax
    1452:	xor    %ecx,%ecx
    1454:	jmp    147f <v_equal_before_10+0x2f>
    1456:	mov    %rcx,%rdx
    1459:	movsd  (%rdi,%rdx,8),%xmm1
    145e:	xor    %edx,%edx
    1460:	ucomisd %xmm0,%xmm1
    1464:	sete   %dl
    1467:	setnp  %r11b
    146b:	and    %r11b,%dl
    146e:	lea    0x5(%rax),%r8
    1472:	add    $0x1,%rax
    1476:	test   %edx,%edx
    1478:	cmovne %r8,%rax
    147c:	add    $0x1,%ecx
    147f:	cmp    %esi,%ecx
    1481:	jl     1456 <v_equal_before_10+0x6>
    1483:	ret
00000000000014e0 <v_equal_before_20>:
    14e0:	xor    %eax,%eax
    14e2:	xor    %ecx,%ecx
    14e4:	jmp    150f <v_equal_before_20+0x2f>
    14e6:	mov    %rcx,%rdx
    14e9:	movsd  (%rdi,%rdx,8),%xmm1
    14ee:	xor    %edx,%edx
    14f0:	ucomisd %xmm0,%xmm1
    14f4:	sete   %dl
    14f7:	setnp  %r11b
    14fb:	and    %r11b,%dl
    14fe:	lea    0x5(%rax),%r8
    1502:	add    $0x1,%rax
    1506:	test   %edx,%edx
    1508:	cmovne %r8,%rax
    150c:	add    $0x1,%ecx
    150f:	cmp    %esi,%ecx
    1511:	jl     14e6 <v_equal_before_20+0x6>
    1513:	ret
0000000000001570 <v_equal_before_30>:
    1570:	xor    %eax,%eax
    1572:	xor    %ecx,%ecx
    1574:	jmp    159f <v_equal_before_30+0x2f>
    1576:	mov    %rcx,%rdx
    1579:	movsd  (%rdi,%rdx,8),%xmm1
    157e:	xor    %edx,%edx
    1580:	ucomisd %xmm0,%xmm1
    1584:	sete   %dl
    1587:	setnp  %r11b
    158b:	and    %r11b,%dl
    158e:	lea    0x5(%rax),%r8
    1592:	add    $0x1,%rax
    1596:	test   %edx,%edx
    1598:	cmovne %r8,%rax
    159c:	add    $0x1,%ecx
    159f:	cmp    %esi,%ecx
    15a1:	jl     1576 <v_equal_before_30+0x6>
    15a3:	ret
00000000000015c0 <v_equal_after_00>:
    15c0:	xor    %eax,%eax
    15c2:	xor    %ecx,%ecx
    15c4:	jmp    15e8 <v_equal_after_00+0x28>
    15c6:	movsd  (%rdi,%rcx,8),%xmm1
    15cb:	mov    $0x5,%edx
    15d0:	mov    $0x1,%r8d
    15d6:	ucomisd %xmm0,%xmm1
    15da:	cmovne %r8,%rdx
    15de:	cmovp  %r8,%rdx
    15e2:	add    %rdx,%rax
    15e5:	add    $0x1,%ecx
    15e8:	cmp    %esi,%ecx
    15ea:	jl     15c6 <v_equal_after_00+0x6>
    15ec:	ret
0000000000001610 <v_equal_after_10>:
    1610:	xor    %eax,%eax
    1612:	xor    %ecx,%ecx
    1614:	jmp    1638 <v_equal_after_10+0x28>
    1616:	movsd  (%rdi,%rcx,8),%xmm1
    161b:	mov    $0x5,%edx
    1620:	mov    $0x1,%r8d
    1626:	ucomisd %xmm0,%xmm1
    162a:	cmovne %r8,%rdx
    162e:	cmovp  %r8,%rdx
    1632:	add    %rdx,%rax
    1635:	add    $0x1,%ecx
    1638:	cmp    %esi,%ecx
    163a:	jl     1616 <v_equal_after_10+0x6>
    163c:	ret
0000000000001660 <v_equal_after_20>:
    1660:	xor    %eax,%eax
    1662:	xor    %ecx,%ecx
    1664:	jmp    1688 <v_equal_after_20+0x28>
    1666:	movsd  (%rdi,%rcx,8),%xmm1
    166b:	mov    $0x5,%edx
    1670:	mov    $0x1,%r8d
    1676:	ucomisd %xmm0,%xmm1
    167a:	cmovne %r8,%rdx
    167e:	cmovp  %r8,%rdx
    1682:	add    %rdx,%rax
    1685:	add    $0x1,%ecx
    1688:	cmp    %esi,%ecx
    168a:	jl     1666 <v_equal_after_20+0x6>
    168c:	ret
00000000000016f0 <v_equal_after_30>:
    16f0:	xor    %eax,%eax
    16f2:	xor    %ecx,%ecx
    16f4:	jmp    1718 <v_equal_after_30+0x28>
    16f6:	movsd  (%rdi,%rcx,8),%xmm1
    16fb:	mov    $0x5,%edx
    1700:	mov    $0x1,%r8d
    1706:	ucomisd %xmm0,%xmm1
    170a:	cmovne %r8,%rdx
    170e:	cmovp  %r8,%rdx
    1712:	add    %rdx,%rax
    1715:	add    $0x1,%ecx
    1718:	cmp    %esi,%ecx
    171a:	jl     16f6 <v_equal_after_30+0x6>
    171c:	ret
