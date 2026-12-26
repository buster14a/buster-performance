typedef __int128 I;
typedef unsigned __int128 U;
typedef long L;
typedef unsigned long UL;
typedef signed char SC;
typedef unsigned char UC;
typedef int D;
typedef unsigned int UD;
#define DEST(X,A,B) X(A,B,I) X(A,B,U) X(A,B,L) X(A,B,UL) X(A,B,SC) X(A,B,UC) X(A,B,D) X(A,B,UD)
#define PAIRS(X) DEST(X,I,I) DEST(X,I,U) DEST(X,U,I) DEST(X,U,U) DEST(X,I,L) DEST(X,L,I) DEST(X,U,UL) DEST(X,UL,U) DEST(X,I,UL) DEST(X,UL,I) DEST(X,U,L) DEST(X,L,U) X(L,L,I) X(L,L,U) X(L,UL,I) X(L,UL,U) X(UL,UL,I) X(UL,UL,U)
#define FN(OP,A,B,T) f_##OP##_##A##_##B##_##T
