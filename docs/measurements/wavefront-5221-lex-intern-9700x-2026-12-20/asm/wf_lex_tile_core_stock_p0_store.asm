128-   d26d0:	0f 85 6e 01 00 00    	jne    d2844 <wf_lex_tile_core+0x384>
129-   d26d6:	62 d1 fe 48 6f 9a 01 	vmovdqu64 0x1(%r10),%zmm3
130-   d26dd:	00 00 00 
131-   d26e0:	62 d1 fd 48 6f d1    	vmovdqa64 %zmm9,%zmm2
132-   d26e6:	62 d2 7d 48 7d d2    	vpermt2b %zmm10,%zmm0,%zmm2
133-   d26ec:	c4 e1 fb 92 ce       	kmovq  %rsi,%k1
134-   d26f1:	4d 09 d8             	or     %r11,%r8
135-   d26f4:	c4 42 b8 f2 c7       	andn   %r15,%r8,%r8
136-   d26f9:	4d 21 df             	and    %r11,%r15
137-   d26fc:	4b 8d 0c 3f          	lea    (%r15,%r15,1),%rcx
138-   d2700:	4c 89 ff             	mov    %r15,%rdi
139-   d2703:	48 d1 ef             	shr    $1,%rdi
140-   d2706:	c4 c2 f0 f2 cf       	andn   %r15,%rcx,%rcx
141-   d270b:	c4 c2 c0 f2 ff       	andn   %r15,%rdi,%rdi
142-   d2710:	4c 09 c1             	or     %r8,%rcx
143-   d2713:	4c 09 c7             	or     %r8,%rdi
144-   d2716:	62 d1 65 48 da e3    	vpminub %zmm11,%zmm3,%zmm4
145-   d271c:	62 d2 1d 48 75 e5    	vpermi2b %zmm13,%zmm12,%zmm4
146-   d2722:	62 f2 5d 49 26 ca    	vptestmb %zmm2,%zmm4,%k1{%k1}
147-   d2728:	62 d1 f5 48 db d6    	vpandq %zmm14,%zmm1,%zmm2
148-   d272e:	62 f1 65 48 fc c9    	vpaddb %zmm1,%zmm3,%zmm1
149-   d2734:	62 b2 05 48 75 c8    	vpermi2b %zmm16,%zmm15,%zmm1
150-   d273a:	c4 e1 fb 93 f1       	kmovq  %k1,%rsi
151-   d273f:	4c 8d 04 36          	lea    (%rsi,%rsi,1),%r8
152-   d2743:	49 85 f0             	test   %rsi,%r8
153-   d2746:	0f 85 48 02 00 00    	jne    d2994 <wf_lex_tile_core+0x4d4>
154-   d274c:	62 f1 7f 49 6f d1    	vmovdqu8 %zmm1,%zmm2{%k1}
155-   d2752:	c4 62 b8 f2 e1       	andn   %rcx,%r8,%r12
156-   d2757:	c4 e2 c8 f2 ff       	andn   %rdi,%rsi,%rdi
157-   d275c:	c4 c1 fb 92 cc       	kmovq  %r12,%k1
158-   d2761:	4c 8b 44 24 38       	mov    0x38(%rsp),%r8
159-   d2766:	4c 8b 54 24 28       	mov    0x28(%rsp),%r10
160-   d276b:	f3 49 0f b8 cc       	popcnt %r12,%rcx
161-   d2770:	4d 89 ef             	mov    %r13,%r15
162-   d2773:	c5 f9 ef c0          	vpxor  %xmm0,%xmm0,%xmm0
163:   d2777:	62 e2 7d c9 63 c8    	vpcompressb %zmm17,%zmm0{%k1}{z}
164-   d277d:	c4 e1 fb 92 cf       	kmovq  %rdi,%k1
165-   d2782:	89 c7                	mov    %eax,%edi
166-   d2784:	c5 f1 ef c9          	vpxor  %xmm1,%xmm1,%xmm1
167:   d2788:	62 e2 7d c9 63 d1    	vpcompressb %zmm18,%zmm1{%k1}{z}
168-   d278e:	62 f2 7d 48 8d d2    	vpermb %zmm2,%zmm0,%zmm2
169-   d2794:	62 f2 7d 48 31 e0    	vpmovzxbd %xmm0,%zmm4
170-   d279a:	62 f1 75 48 f8 d8    	vpsubb %zmm0,%zmm1,%zmm3
171-   d27a0:	62 f2 7d 48 7c cd    	vpbroadcastd %ebp,%zmm1
172-   d27a6:	62 d1 fe 48 7f 14 38 	vmovdqu64 %zmm2,(%r8,%rdi,1)
173-   d27ad:	62 d1 fe 48 7f 5c 3d 	vmovdqu64 %zmm3,0x0(%r13,%rdi,1)
174-   d27b4:	00 
175-   d27b5:	62 f1 75 48 fe d4    	vpaddd %zmm4,%zmm1,%zmm2
176-   d27bb:	c4 e3 7d 39 c3 01    	vextracti128 $0x1,%ymm0,%xmm3
177-   d27c1:	62 d1 fe 48 7f 14 ba 	vmovdqu64 %zmm2,(%r10,%rdi,4)
178-   d27c8:	62 f2 7d 48 31 d3    	vpmovzxbd %xmm3,%zmm2
179-   d27ce:	62 f1 75 48 fe d2    	vpaddd %zmm2,%zmm1,%zmm2
180-   d27d4:	62 d1 fe 48 7f 54 ba 	vmovdqu64 %zmm2,0x40(%r10,%rdi,4)
181-   d27db:	01 
182-   d27dc:	48 83 f9 21          	cmp    $0x21,%rcx
183-   d27e0:	0f 83 2c 02 00 00    	jae    d2a12 <wf_lex_tile_core+0x552>
184-   d27e6:	01 c8                	add    %ecx,%eax
185-   d27e8:	45 85 c9             	test   %r9d,%r9d
186-   d27eb:	0f 85 cb 04 00 00    	jne    d2cbc <wf_lex_tile_core+0x7fc>
187-   d27f1:	48 85 f6             	test   %rsi,%rsi
188-   d27f4:	0f 88 5c 02 00 00    	js     d2a56 <wf_lex_tile_core+0x596>
189-   d27fa:	49 f7 d3             	not    %r11
190-   d27fd:	48 83 c5 40          	add    $0x40,%rbp
191-   d2801:	f3 49 0f bd db       	lzcnt  %r11,%rbx
192-   d2806:	48 3b 6c 24 10       	cmp    0x10(%rsp),%rbp
193-   d280b:	0f 83 f6 08 00 00    	jae    d3107 <wf_lex_tile_core+0xc47>
194-   d2811:	39 d0                	cmp    %edx,%eax
195-   d2813:	0f 82 27 fe ff ff    	jb     d2640 <wf_lex_tile_core+0x180>
196-   d2819:	e9 e9 08 00 00       	jmp    d3107 <wf_lex_tile_core+0xc47>
197-   d281e:	85 db                	test   %ebx,%ebx
198-   d2820:	0f 84 b0 02 00 00    	je     d2ad6 <wf_lex_tile_core+0x616>
199-   d2826:	8d 4b 40             	lea    0x40(%rbx),%ecx
200-   d2829:	81 f9 c0 00 00 00    	cmp    $0xc0,%ecx
201-   d282f:	0f 83 cf 07 00 00    	jae    d3004 <wf_lex_tile_core+0xb44>
202-   d2835:	8d 70 ff             	lea    -0x1(%rax),%esi
