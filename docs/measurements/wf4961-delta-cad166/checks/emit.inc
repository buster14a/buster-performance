static void generate_emit(FILE *f, unsigned i)
{
    const char* ty[]={"signed char","unsigned char","short","unsigned short","int","unsigned","long","unsigned long"};
    unsigned w=r(8),n=2+r(17);
    fprintf(f,"typedef %s T;\n",ty[w]);
    fputs("extern T a[], b[], c[], *p;\nextern unsigned int rep(unsigned int); extern int foo(int); extern int sink(const char*);\n", f);
    for(unsigned j=0;j<n;j++)
        fprintf(f,"extern int h%u(void); extern T g%u;\n",j,j);
    fputs("int f(unsigned x, int y, T *d) {\nunsigned u=0,v=0;\n",f);
    if(i%3==0)
    {
        for(unsigned j=0;j<n;j++)fprintf(f,"h%u();",j);
        fputc('\n',f);
    }
    const char* comp[]={"==","!=","<",">","<=",">="};
    for(unsigned j=0;j<n;j++)
    {
        const unsigned style=r(14),k=r(n);
        unsigned idx=r(4);
        const char* q=comp[r(6)];
        const char* s[]={"x","y","u","v"};
        const char* arr[]={"a","b","d","p"};
        switch(style){
        case 0: fprintf(f,"u += h%u() + h%u() + g%u;",j,k,j);break;
        case 1: fprintf(f,"v += sink(\"str.%u.%u\");",r(32),j);break;
        case 2: fprintf(f,"if (u %s v) goto L%u;",q,k);break;
        case 3: fprintf(f,"%s[%s] += %d;",arr[idx],s[r(4)],(int)r(16)-8);break;
        case 4: fprintf(f,"u ^= %s[%s] %s g%u;",arr[idx],s[r(4)],q,k);break;
        case 5: fprintf(f,"g%u = a[u] / (b[x] | 1);",j);break;
        case 6: fprintf(f,"v ^= rep(a[y] & g%u);",j);break;
        case 7: fprintf(f,"p += (%s %s g%u) * %d;",s[idx],q,k,(int)r(21)-10);break;
        case 8: fprintf(f,"c[%s] = %s[%s + %u];",s[idx],arr[r(4)],s[r(4)],r(514));break;
        case 9: fprintf(f,"v += ((%s %s g%u) && (g%u %s u));",s[idx],q,k,j,comp[r(6)]);break;
        case 10: fprintf(f,"u += %s %% ((unsigned)g%u | 1);",s[idx],k);break;
        case 11: fputs("if (v < 64) { v = foo(v); u++; } else if (u) --v;",f);break;
        case 12: fprintf(f,"d[%s] = *(b + (long)%s - 300);",s[idx],s[r(4)]);break;
        default: fputs("u += foo(2) + sink(\"a\") + sink(\"b\");",f);break;}
        fprintf(f,"\nL%u: ;\n",j);
    }
    fputs("return u + v + x - y; }\n",f);
}
