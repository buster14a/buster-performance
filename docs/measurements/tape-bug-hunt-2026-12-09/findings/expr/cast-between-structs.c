struct A { int a; };
struct B { int a; };
union U { int a; struct A s; };
struct A f(struct B v)
{
    return (struct A)v;
}
union U g(struct B v)
{
    return (union U)v;
}
void h(struct B v)
{
    (void)(struct C)v;
}
