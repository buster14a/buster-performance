typedef struct { union { double d; long i; } v; unsigned char tt; } V;
#define isf(o) ((o)->tt == 19)
#define isi(o) ((o)->tt == 3)
#define ton(o, n) (isf(o) ? ((n) = (o)->v.d, 1) : (isi(o) ? ((n) = (double)(o)->v.i, 1) : 0))
void slow(void);
void run(V* a, V* b, V* r, int k)
{
    for (int i = 0; i < k; i++)
    {
        double n1;
        double n2;
        if (ton(a + i, n1) && ton(b + i, n2))
        {
            r[i].v.d = n1 + n2;
            r[i].tt = 19;
        }
        else
        {
            slow();
        }
    }
}
