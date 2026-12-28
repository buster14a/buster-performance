static void generate_eddy(FILE *f, unsigned index)
{
    static const char *const terms[] = {
        "((p))->x","(&((v)))->y","((v)).x","(v).y","((fp))(i,j)",
        "(a)[i&1]","(i)++","(j)--","(((*p))).x","((struct S){i,j}).x",
        "((i, j))","((i ? i : j))","((g))(i,j)","i++","*(&j)",
        "(((p)->x ? &v : p))->y","(a+i)[j]","(*fp)((i,j),2)",
        "(i ? : j)", "((fp))(i ? j : i, j)", "!(int)j","i && j",
        "p--->x","--(i)","**(((&p))) . x","(i) .","(p) ->", "(i) ++ ++",
        "(p) [ ]","1 : 2", "i , ", "i && ", "((i: j))", "i ? j", "((i,))"
    };
    static const char *const ops[] = {
        "+", "*", "-", "/", "%", "&", "|", "^", "==", "<", ">>", ">=",
        "&&", "||", "=", "*=", "^=", "+=", ">>=", ",", ":"
    };
    static const char *const wrap[] = {
        "return %s;", "if(%s) return i;return j;", "i=(%s);return i;",
        "return g(%s, i);","return i ? %s : j;", "return g(j, (%s));",
        "while(%s) break;return j;", "int z = %s;return z;", "return i && (%s);"
    };
    char expr[1024];
    const unsigned n=(index%4u)?24u:sizeof(terms)/sizeof(terms[0]);
    const unsigned op=r(sizeof(ops)/sizeof(ops[0]));
    fputs("extern int g(int,int);\nstruct S{int x,y;};\n"
          "int f(int i,int j,int *a,struct S *p,int (*fp)(int,int)){\n"
          "struct S v={i,j};\n",f);
    const char *const x=terms[r(n)], *const y=terms[r(n)];
    if (index%7u==0u) snprintf(expr,sizeof(expr),"((%s) ? %s : i ? j : i)",x,y);
    else if (index%7u==1u) snprintf(expr,sizeof(expr),"(%s %s i ? : j)",x,ops[op]);
    else snprintf(expr,sizeof(expr),"%s %s %s",x,ops[op],y);
    fprintf(f,wrap[r(sizeof(wrap)/sizeof(wrap[0]))],expr);
    fputs("}\n",f);
}
