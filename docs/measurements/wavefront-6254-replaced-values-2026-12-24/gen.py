import sys
kind,n=sys.argv[1],int(sys.argv[2])
P="int x,y; struct U { int k; union { struct { int a, b; }; struct { struct { int c; } q; int d; }; }; };\nstruct P{int*a;int*b;};\n"
r=range(n)
def out(ty,body,local):
    print(P+(f"void g(void*);void f(void){{ {ty} v[] = {{ {body} }}; g(v);}}" if local else f"{ty} v[] = {{ {body} }};"))
B={
'near':('struct U',",".join(f"[{i}].d=1,[{i}]={{.a=2}}" for i in r)),
'far':('struct U',",".join(f"[{i}].d=1" for i in r)+","+",".join(f"[{i}]={{.a=2}}" for i in r)),
'back':('struct U',",".join(f"[{i}].d=1" for i in r)+","+",".join(f"[{i}]={{.a=2}}" for i in reversed(r))),
'same':('struct U',",".join(f"[0].d=1,[0]={{.a=2}}" for i in r)),
'range':('struct U',",".join(f"[{2*i} ... {2*i+1}].d=1,[{2*i} ... {2*i+1}]={{.a=2}}" for i in r)),
'pnear':('struct P',",".join(f"[{i}].a=&x,[{i}]={{.b=&y}}" for i in r)),
'pfar':('struct P',",".join(f"[{i}].a=&x" for i in r)+","+",".join(f"[{i}]={{.b=&y}}" for i in r)),
'pdesc':('int*',",".join(f"[{i}]=&x" for i in reversed(r))),
'pagain':('int*',",".join(f"[{i}]=&x" for i in r)+","+",".join(f"[{i}]=&y" for i in r)),
'pzero':('int*',",".join(f"[{i}]=&x" for i in r)+","+",".join(f"[{i}]=0" for i in r)),
'prange':('struct P',",".join(f"[{2*i} ... {2*i+1}].a=&x,[{2*i} ... {2*i+1}]={{.b=&y}}" for i in r)),
}
ty,b=B[kind]; out(ty,b,len(sys.argv)>3)
