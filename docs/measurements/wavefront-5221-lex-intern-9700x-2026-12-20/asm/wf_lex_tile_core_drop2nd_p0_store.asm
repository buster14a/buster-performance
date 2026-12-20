131-   d26d4:	0f 85 5a 01 00 00    	jne    d2834 <wf_lex_tile_core+0x374>
132-   d26da:	4c 8b 7c 24 20       	mov    0x20(%rsp),%r15
133-   d26df:	62 f1 fe 48 6f 9a 01 	vmovdqu64 0x1(%rdx),%zmm3
134-   d26e6:	00 00 00 
135-   d26e9:	62 d1 fd 48 6f d1    	vmovdqa64 %zmm9,%zmm2
136-   d26ef:	62 d2 7d 48 7d d2    	vpermt2b %zmm10,%zmm0,%zmm2
137-   d26f5:	c4 e1 fb 92 ce       	kmovq  %rsi,%k1
138-   d26fa:	4d 09 d8             	or     %r11,%r8
139-   d26fd:	c4 42 b8 f2 c5       	andn   %r13,%r8,%r8
140-   d2702:	4d 21 dd             	and    %r11,%r13
141-   d2705:	4b 8d 4c 2d 00       	lea    0x0(%r13,%r13,1),%rcx
142-   d270a:	4c 89 ef             	mov    %r13,%rdi
143-   d270d:	48 d1 ef             	shr    $1,%rdi
144-   d2710:	c4 c2 f0 f2 cd       	andn   %r13,%rcx,%rcx
145-   d2715:	c4 c2 c0 f2 fd       	andn   %r13,%rdi,%rdi
146-   d271a:	4c 09 c1             	or     %r8,%rcx
147-   d271d:	4c 09 c7             	or     %r8,%rdi
148-   d2720:	62 d1 65 48 da e3    	vpminub %zmm11,%zmm3,%zmm4
149-   d2726:	62 d2 1d 48 75 e5    	vpermi2b %zmm13,%zmm12,%zmm4
150-   d272c:	62 f2 5d 49 26 ca    	vptestmb %zmm2,%zmm4,%k1{%k1}
151-   d2732:	62 d1 f5 48 db d6    	vpandq %zmm14,%zmm1,%zmm2
152-   d2738:	62 f1 65 48 fc c9    	vpaddb %zmm1,%zmm3,%zmm1
153-   d273e:	62 b2 05 48 75 c8    	vpermi2b %zmm16,%zmm15,%zmm1
154-   d2744:	c4 e1 fb 93 f1       	kmovq  %k1,%rsi
155-   d2749:	4c 8d 04 36          	lea    (%rsi,%rsi,1),%r8
156-   d274d:	49 85 f0             	test   %rsi,%r8
157-   d2750:	0f 85 2d 02 00 00    	jne    d2983 <wf_lex_tile_core+0x4c3>
158-   d2756:	62 f1 7f 49 6f d1    	vmovdqu8 %zmm1,%zmm2{%k1}
159-   d275c:	c4 62 b8 f2 e9       	andn   %rcx,%r8,%r13
160-   d2761:	c4 e2 c8 f2 ff       	andn   %rdi,%rsi,%rdi
161-   d2766:	c4 c1 fb 92 cd       	kmovq  %r13,%k1
162-   d276b:	4c 8b 44 24 48       	mov    0x48(%rsp),%r8
163-   d2770:	f3 49 0f b8 cd       	popcnt %r13,%rcx
164-   d2775:	4d 89 f5             	mov    %r14,%r13
165-   d2778:	c5 f9 ef c0          	vpxor  %xmm0,%xmm0,%xmm0
166:   d277c:	62 e2 7d c9 63 c8    	vpcompressb %zmm17,%zmm0{%k1}{z}
167-   d2782:	c4 e1 fb 92 cf       	kmovq  %rdi,%k1
168-   d2787:	89 c7                	mov    %eax,%edi
169-   d2789:	c5 f1 ef c9          	vpxor  %xmm1,%xmm1,%xmm1
170:   d278d:	62 e2 7d c9 63 d1    	vpcompressb %zmm18,%zmm1{%k1}{z}
171-   d2793:	62 f2 7d 48 8d d2    	vpermb %zmm2,%zmm0,%zmm2
172-   d2799:	62 f1 75 48 f8 d8    	vpsubb %zmm0,%zmm1,%zmm3
173-   d279f:	62 f2 7d 48 7c cd    	vpbroadcastd %ebp,%zmm1
174-   d27a5:	62 d1 fe 48 7f 14 38 	vmovdqu64 %zmm2,(%r8,%rdi,1)
175-   d27ac:	62 d1 fe 48 7f 1c 3e 	vmovdqu64 %zmm3,(%r14,%rdi,1)
176-   d27b3:	62 f2 7d 48 31 d8    	vpmovzxbd %xmm0,%zmm3
177-   d27b9:	62 f1 75 48 fe d3    	vpaddd %zmm3,%zmm1,%zmm2
178-   d27bf:	62 d1 fe 48 7f 14 bf 	vmovdqu64 %zmm2,(%r15,%rdi,4)
179-   d27c6:	48 83 f9 21          	cmp    $0x21,%rcx
180-   d27ca:	0f 83 3b 02 00 00    	jae    d2a0b <wf_lex_tile_core+0x54b>
181-   d27d0:	01 c8                	add    %ecx,%eax
182-   d27d2:	45 85 c9             	test   %r9d,%r9d
183-   d27d5:	0f 85 de 04 00 00    	jne    d2cb9 <wf_lex_tile_core+0x7f9>
184-   d27db:	48 85 f6             	test   %rsi,%rsi
185-   d27de:	0f 88 6b 02 00 00    	js     d2a4f <wf_lex_tile_core+0x58f>
186-   d27e4:	49 f7 d3             	not    %r11
187-   d27e7:	48 83 c5 40          	add    $0x40,%rbp
188-   d27eb:	f3 49 0f bd db       	lzcnt  %r11,%rbx
189-   d27f0:	4d 89 d6             	mov    %r10,%r14
190-   d27f3:	48 3b 6c 24 18       	cmp    0x18(%rsp),%rbp
191-   d27f8:	0f 83 6e 09 00 00    	jae    d316c <wf_lex_tile_core+0xcac>
192-   d27fe:	3b 44 24 70          	cmp    0x70(%rsp),%eax
193-   d2802:	0f 82 38 fe ff ff    	jb     d2640 <wf_lex_tile_core+0x180>
194-   d2808:	e9 5f 09 00 00       	jmp    d316c <wf_lex_tile_core+0xcac>
195-   d280d:	85 db                	test   %ebx,%ebx
196-   d280f:	0f 84 e7 02 00 00    	je     d2afc <wf_lex_tile_core+0x63c>
197-   d2815:	8d 4b 40             	lea    0x40(%rbx),%ecx
198-   d2818:	81 f9 c0 00 00 00    	cmp    $0xc0,%ecx
199-   d281e:	0f 83 49 08 00 00    	jae    d306d <wf_lex_tile_core+0xbad>
200-   d2824:	8d 70 ff             	lea    -0x1(%rax),%esi
201-   d2827:	48 83 c5 40          	add    $0x40,%rbp
202-   d282b:	89 cb                	mov    %ecx,%ebx
203-   d282d:	41 88 4c 35 00       	mov    %cl,0x0(%r13,%rsi,1)
204-   d2832:	eb bf                	jmp    d27f3 <wf_lex_tile_core+0x333>
205-   d2834:	62 91 7d 48 74 c1    	vpcmpeqb %zmm25,%zmm0,%k0
