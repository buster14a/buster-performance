
#define ONE 1
#define ZERO 0
#define TWO 2
#define BIG 4294967296
#define NEGONE (-1)
#define CHAIN1 CHAIN2
#define CHAIN2 CHAIN3
#define CHAIN3 42
#define ENDIAN_L 1234
#define ENDIAN_B 4321
#define BYTE_ORDER ENDIAN_L
#define EXPR (ONE * 1000000 + TWO * 1000 + 3)
#define PREREQ(maj, min) ((ONE << 16) + TWO >= ((maj) << 16) + (min))
#define USE(F) USE_ ## F
#define USE_A 1
#define USE_B 0
#define CAT(a, b) a ## b
#define ID(x) x
#define NOARG() 7
#define EMPTYM
#define LSUF 199901L
#define HEXV 0x10
#define OCTV 010
#define FN_NOT_CALLED(x) x
#define SELF SELF
#define TERN(c) ((c) ? 10 : 20)
#define DEF_A
#if ONE
int v0 = 1;
#else
int v0 = 0;
#endif
#if ZERO
int v1 = 1;
#else
int v1 = 0;
#endif
#if TWO == 2
int v2 = 1;
#else
int v2 = 0;
#endif
#if BIG > 4294967295
int v3 = 1;
#else
int v3 = 0;
#endif
#if NEGONE < 0
int v4 = 1;
#else
int v4 = 0;
#endif
#if CHAIN1 == 42
int v5 = 1;
#else
int v5 = 0;
#endif
#if BYTE_ORDER == ENDIAN_L
int v6 = 1;
#else
int v6 = 0;
#endif
#if BYTE_ORDER == ENDIAN_B
int v7 = 1;
#else
int v7 = 0;
#endif
#if EXPR == 1002003
int v8 = 1;
#else
int v8 = 0;
#endif
#if EXPR >= 1002004
int v9 = 1;
#else
int v9 = 0;
#endif
#if PREREQ(1, 2)
int v10 = 1;
#else
int v10 = 0;
#endif
#if PREREQ(1, 3)
int v11 = 1;
#else
int v11 = 0;
#endif
#if PREREQ (0, 9)
int v12 = 1;
#else
int v12 = 0;
#endif
#if USE(A)
int v13 = 1;
#else
int v13 = 0;
#endif
#if USE(B)
int v14 = 1;
#else
int v14 = 0;
#endif
#if USE (A) && !USE(B)
int v15 = 1;
#else
int v15 = 0;
#endif
#if CAT(ON, E)
int v16 = 1;
#else
int v16 = 0;
#endif
#if CAT(US, E_A)
int v17 = 1;
#else
int v17 = 0;
#endif
#if ID(TWO) + ID(ONE) == 3
int v18 = 1;
#else
int v18 = 0;
#endif
#if NOARG() == 7
int v19 = 1;
#else
int v19 = 0;
#endif
#if LSUF >= 199901L
int v20 = 1;
#else
int v20 = 0;
#endif
#if HEXV == 16
int v21 = 1;
#else
int v21 = 0;
#endif
#if OCTV == 8
int v22 = 1;
#else
int v22 = 0;
#endif
#if defined(ONE)
int v23 = 1;
#else
int v23 = 0;
#endif
#if defined ONE
int v24 = 1;
#else
int v24 = 0;
#endif
#if !defined(NOPE)
int v25 = 1;
#else
int v25 = 0;
#endif
#if defined(DEF_A) && defined DEF_A
int v26 = 1;
#else
int v26 = 0;
#endif
#if defined(NOPE) || ONE
int v27 = 1;
#else
int v27 = 0;
#endif
#if NOPE
int v28 = 1;
#else
int v28 = 0;
#endif
#if NOPE == 0
int v29 = 1;
#else
int v29 = 0;
#endif
#if (ONE ? TWO : ZERO) == 2
int v30 = 1;
#else
int v30 = 0;
#endif
#if ZERO ? 1 : ONE ? 2 : 3
int v31 = 1;
#else
int v31 = 0;
#endif
#if TERN(ONE) == 10
int v32 = 1;
#else
int v32 = 0;
#endif
#if TERN(ZERO) == 20
int v33 = 1;
#else
int v33 = 0;
#endif
#if -1 < 0
int v34 = 1;
#else
int v34 = 0;
#endif
#if ~0 == -1
int v35 = 1;
#else
int v35 = 0;
#endif
#if !0
int v36 = 1;
#else
int v36 = 0;
#endif
#if !!TWO
int v37 = 1;
#else
int v37 = 0;
#endif
#if 1 << 3 == 8
int v38 = 1;
#else
int v38 = 0;
#endif
#if 16 >> 2 == 4
int v39 = 1;
#else
int v39 = 0;
#endif
#if 7 % 3 == 1
int v40 = 1;
#else
int v40 = 0;
#endif
#if 7 / 2 == 3
int v41 = 1;
#else
int v41 = 0;
#endif
#if (1 | 2) == 3
int v42 = 1;
#else
int v42 = 0;
#endif
#if (3 & 1) == 1
int v43 = 1;
#else
int v43 = 0;
#endif
#if (3 ^ 1) == 2
int v44 = 1;
#else
int v44 = 0;
#endif
#if 1 + 2 * 3 == 7
int v45 = 1;
#else
int v45 = 0;
#endif
#if (1 + 2) * 3 == 9
int v46 = 1;
#else
int v46 = 0;
#endif
#if 10 - 2 - 3 == 5
int v47 = 1;
#else
int v47 = 0;
#endif
#if 1 < 2 && 2 < 3
int v48 = 1;
#else
int v48 = 0;
#endif
#if 1 > 2 || 2 > 3
int v49 = 1;
#else
int v49 = 0;
#endif
#if 1 <= 1 && 1 >= 1 && 1 != 2
int v50 = 1;
#else
int v50 = 0;
#endif
#if FN_NOT_CALLED + 0 == 0
int v51 = 1;
#else
int v51 = 0;
#endif
#if SELF == 0
int v52 = 1;
#else
int v52 = 0;
#endif
#if ONE /* comment */ == 1
int v53 = 1;
#else
int v53 = 0;
#endif
#if ONE \
  == 1
int v54 = 1;
#else
int v54 = 0;
#endif
#if defined(ONE) && \
 defined(TWO)
int v55 = 1;
#else
int v55 = 0;
#endif
#if 1 / 1 == 1
int v56 = 1;
#else
int v56 = 0;
#endif
#if +1 == 1
int v57 = 1;
#else
int v57 = 0;
#endif
#if 0x7fffffffffffffff > 0
int v58 = 1;
#else
int v58 = 0;
#endif
#if -0x7fffffffffffffff - 1 < 0
int v59 = 1;
#else
int v59 = 0;
#endif
#if EMPTYM 1
int v60 = 1;
#else
int v60 = 0;
#endif
#if ONE == ONE ? (TWO == 2) : 0
int v61 = 1;
#else
int v61 = 0;
#endif
#if __STDC_VERSION__ >= 199901L
int v62 = 1;
#else
int v62 = 0;
#endif
#if __x86_64__
int v63 = 1;
#else
int v63 = 0;
#endif
#if defined(__GNUC__)
int v64 = 1;
#else
int v64 = 0;
#endif
#if __GNUC__ >= 4
int v65 = 1;
#else
int v65 = 0;
#endif
int nv = 66;
int* all[] = {&v0, &v1, &v2, &v3, &v4, &v5, &v6, &v7, &v8, &v9, &v10, &v11, &v12, &v13, &v14, &v15, &v16, &v17, &v18, &v19, &v20, &v21, &v22, &v23, &v24, &v25, &v26, &v27, &v28, &v29, &v30, &v31, &v32, &v33, &v34, &v35, &v36, &v37, &v38, &v39, &v40, &v41, &v42, &v43, &v44, &v45, &v46, &v47, &v48, &v49, &v50, &v51, &v52, &v53, &v54, &v55, &v56, &v57, &v58, &v59, &v60, &v61, &v62, &v63, &v64, &v65};
