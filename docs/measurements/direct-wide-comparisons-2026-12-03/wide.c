typedef unsigned __int128 U;
typedef __int128 S;
#define CMP(a,b) (((a)==(b)) | (((a)!=(b))<<1) | (((a)<(b))<<2) | (((a)<=(b))<<3) | (((a)>(b))<<4) | (((a)>=(b))<<5))
unsigned un(U a,U b) { return CMP(a,b); }
unsigned si(S a,S b) { return CMP(a,b); }
unsigned mixed(U a,long b) { return CMP(a,b); }
unsigned extended(long a,S b) { return CMP(a,b); }
unsigned constants(U a) { return CMP(a,0) | (CMP(a,((U)1<<64))<<6) | ((a!=((U)1<<127))<<12); }
unsigned truth(U a) { return (!a) | (((_Bool)a)<<1) | ((a?13:6)<<2) | ((a&&1)<<6) | ((a||0)<<7); }
struct __attribute__((packed)) Cell { unsigned char tag; U value; };
unsigned packed(const struct Cell *a,const struct Cell *b) { return CMP(a->value,b->value); }
unsigned global_pair(const U *table,unsigned a,unsigned b) {return CMP(table[a],table[b]);}
unsigned side(U *a,U *b,unsigned *calls) {
    U *x=a,*y=b;
    unsigned pass=(*x++ < *y++);
    *calls+=(unsigned)((x==a+1) && (y==b+1));
    return pass;
}
