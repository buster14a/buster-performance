// buster#3776: functions whose unsigned dword loads Tier 1 folds into vcvtusi2ss/vcvtusi2sd at an AVX-512 target.
float to_float(const unsigned* p)
{
    return (float)*p;
}

double to_double_indexed(const unsigned* p, long i)
{
    return (double)p[i];
}

// The conversion among other work the scheduler orders: a dot product, a mixed sum and a polynomial.
double dot(const unsigned* p, const double* q, long n)
{
    double s = 0;
    for (long i = 0; i < n; i += 1)
    {
        s += (double)p[i] * q[i];
    }
    return s;
}

float mixed(const unsigned* a, const unsigned* b, const float* c, long i)
{
    const float x = (float)a[i];
    const float y = (float)b[i + 1];
    const float z = c[i] * c[i + 1];
    return x * z + y / (z + 1.0f) + (float)a[i + 2] * c[i + 3];
}

double polynomial(const unsigned* p, double x)
{
    return (((double)p[0] * x + (double)p[1]) * x + (double)p[2]) * x + (double)p[3] + (double)p[4] * (double)p[5];
}
