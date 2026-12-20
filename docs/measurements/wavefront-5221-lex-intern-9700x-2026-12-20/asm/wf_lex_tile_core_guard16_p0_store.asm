126-   d26ca:	4d 85 ff             	test   %r15,%r15
127-   d26cd:	0f 85 51 01 00 00    	jne    d2824 <wf_lex_tile_core+0x364>
128-   d26d3:	62 d1 fe 48 6f 9a 01 	vmovdqu64 0x1(%r10),%zmm3
129-   d26da:	00 00 00 
130-   d26dd:	62 d1 fd 48 6f d1    	vmovdqa64 %zmm9,%zmm2
131-   d26e3:	62 d2 7d 48 7d d2    	vpermt2b %zmm10,%zmm0,%zmm2
132-   d26e9:	c4 e1 fb 92 ce       	kmovq  %rsi,%k1
133-   d26ee:	4d 09 d8             	or     %r11,%r8
134-   d26f1:	c4 42 b8 f2 c5       	andn   %r13,%r8,%r8
135-   d26f6:	4d 21 dd             	and    %r11,%r13
136-   d26f9:	4b 8d 4c 2d 00       	lea    0x0(%r13,%r13,1),%rcx
137-   d26fe:	4c 89 ef             	mov    %r13,%rdi
138-   d2701:	48 d1 ef             	shr    $1,%rdi
139-   d2704:	c4 c2 f0 f2 cd       	andn   %r13,%rcx,%rcx
140-   d2709:	c4 c2 c0 f2 fd       	andn   %r13,%rdi,%rdi
141-   d270e:	4c 09 c1             	or     %r8,%rcx
142-   d2711:	4c 09 c7             	or     %r8,%rdi
143-   d2714:	62 d1 65 48 da e3    	vpminub %zmm11,%zmm3,%zmm4
144-   d271a:	62 d2 1d 48 75 e5    	vpermi2b %zmm13,%zmm12,%zmm4
145-   d2720:	62 f2 5d 49 26 ca    	vptestmb %zmm2,%zmm4,%k1{%k1}
146-   d2726:	62 d1 f5 48 db d6    	vpandq %zmm14,%zmm1,%zmm2
147-   d272c:	62 f1 65 48 fc c9    	vpaddb %zmm1,%zmm3,%zmm1
148-   d2732:	62 b2 05 48 75 c8    	vpermi2b %zmm16,%zmm15,%zmm1
149-   d2738:	c4 e1 fb 93 f1       	kmovq  %k1,%rsi
150-   d273d:	4c 8d 04 36          	lea    (%rsi,%rsi,1),%r8
151-   d2741:	49 85 f0             	test   %rsi,%r8
152-   d2744:	0f 85 33 02 00 00    	jne    d297d <wf_lex_tile_core+0x4bd>
153-   d274a:	62 f1 7f 49 6f d1    	vmovdqu8 %zmm1,%zmm2{%k1}
154-   d2750:	c4 62 b8 f2 e9       	andn   %rcx,%r8,%r13
155-   d2755:	c4 e2 c8 f2 ff       	andn   %rdi,%rsi,%rdi
156-   d275a:	c4 c1 fb 92 cd       	kmovq  %r13,%k1
157-   d275f:	4c 8b 44 24 38       	mov    0x38(%rsp),%r8
158-   d2764:	4c 8b 54 24 28       	mov    0x28(%rsp),%r10
159-   d2769:	f3 49 0f b8 cd       	popcnt %r13,%rcx
160-   d276e:	c5 f9 ef c0          	vpxor  %xmm0,%xmm0,%xmm0
161:   d2772:	62 e2 7d c9 63 c8    	vpcompressb %zmm17,%zmm0{%k1}{z}
162-   d2778:	c4 e1 fb 92 cf       	kmovq  %rdi,%k1
163-   d277d:	89 c7                	mov    %eax,%edi
164-   d277f:	c5 f1 ef c9          	vpxor  %xmm1,%xmm1,%xmm1
165:   d2783:	62 e2 7d c9 63 d1    	vpcompressb %zmm18,%zmm1{%k1}{z}
166-   d2789:	62 f2 7d 48 8d d2    	vpermb %zmm2,%zmm0,%zmm2
167-   d278f:	62 f1 75 48 f8 d8    	vpsubb %zmm0,%zmm1,%zmm3
168-   d2795:	62 f2 7d 48 7c cd    	vpbroadcastd %ebp,%zmm1
169-   d279b:	62 d1 fe 48 7f 14 38 	vmovdqu64 %zmm2,(%r8,%rdi,1)
170-   d27a2:	62 d1 fe 48 7f 1c 3c 	vmovdqu64 %zmm3,(%r12,%rdi,1)
171-   d27a9:	62 f2 7d 48 31 d8    	vpmovzxbd %xmm0,%zmm3
172-   d27af:	62 f1 75 48 fe d3    	vpaddd %zmm3,%zmm1,%zmm2
173-   d27b5:	62 d1 fe 48 7f 14 ba 	vmovdqu64 %zmm2,(%r10,%rdi,4)
174-   d27bc:	48 83 f9 11          	cmp    $0x11,%rcx
175-   d27c0:	0f 83 3e 02 00 00    	jae    d2a04 <wf_lex_tile_core+0x544>
176-   d27c6:	01 c8                	add    %ecx,%eax
177-   d27c8:	45 85 c9             	test   %r9d,%r9d
178-   d27cb:	0f 85 30 05 00 00    	jne    d2d01 <wf_lex_tile_core+0x841>
179-   d27d1:	48 85 f6             	test   %rsi,%rsi
180-   d27d4:	0f 88 91 02 00 00    	js     d2a6b <wf_lex_tile_core+0x5ab>
181-   d27da:	49 f7 d3             	not    %r11
182-   d27dd:	48 83 c5 40          	add    $0x40,%rbp
183-   d27e1:	f3 49 0f bd db       	lzcnt  %r11,%rbx
184-   d27e6:	48 3b 6c 24 10       	cmp    0x10(%rsp),%rbp
185-   d27eb:	0f 83 55 09 00 00    	jae    d3146 <wf_lex_tile_core+0xc86>
186-   d27f1:	39 d0                	cmp    %edx,%eax
187-   d27f3:	0f 82 47 fe ff ff    	jb     d2640 <wf_lex_tile_core+0x180>
188-   d27f9:	e9 48 09 00 00       	jmp    d3146 <wf_lex_tile_core+0xc86>
189-   d27fe:	85 db                	test   %ebx,%ebx
190-   d2800:	0f 84 e5 02 00 00    	je     d2aeb <wf_lex_tile_core+0x62b>
191-   d2806:	8d 4b 40             	lea    0x40(%rbx),%ecx
192-   d2809:	81 f9 c0 00 00 00    	cmp    $0xc0,%ecx
193-   d280f:	0f 83 34 08 00 00    	jae    d3049 <wf_lex_tile_core+0xb89>
194-   d2815:	8d 70 ff             	lea    -0x1(%rax),%esi
195-   d2818:	48 83 c5 40          	add    $0x40,%rbp
196-   d281c:	89 cb                	mov    %ecx,%ebx
197-   d281e:	41 88 0c 34          	mov    %cl,(%r12,%rsi,1)
198-   d2822:	eb c2                	jmp    d27e6 <wf_lex_tile_core+0x326>
199-   d2824:	62 91 7d 48 74 c1    	vpcmpeqb %zmm25,%zmm0,%k0
200-   d282a:	89 54 24 24          	mov    %edx,0x24(%rsp)
