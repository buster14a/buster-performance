// The same work for ispc, written as its users would. WIDTH is the target's gang.
#define CAT_(a, b) a##_##b
#define CAT(a, b) CAT_(a, b)
#define NAME(kernel) CAT(kernel, WIDTH)

// y += a * x
export void NAME(ispc_axpy)(uniform float y[], const uniform float x[], uniform float a, uniform int n)
{
    foreach (i = 0 ... n)
    {
        y[i] += a * x[i];
    }
}

// The matrix product by rows: every column of a gang sums over k.
export void NAME(ispc_matmul_ijk)(uniform int n, const uniform float a[], const uniform float b[], uniform float c[])
{
    for (uniform int i = 0; i < n; i++)
    {
        foreach (j = 0 ... n)
        {
            float s = 0;
            for (uniform int k = 0; k < n; k++)
            {
                s += a[i * n + k] * b[k * n + j];
            }
            c[i * n + j] = s;
        }
    }
}

export void NAME(ispc_matmul_ikj)(uniform int n, const uniform float a[], const uniform float b[], uniform float c[])
{
    for (uniform int i = 0; i < n; i++)
    {
        foreach (j = 0 ... n)
        {
            c[i * n + j] = 0;
        }
        for (uniform int k = 0; k < n; k++)
        {
            const uniform float x = a[i * n + k];
            foreach (j = 0 ... n)
            {
                c[i * n + j] += x * b[k * n + j];
            }
        }
    }
}

// Tiled by hand: six rows and TILE gangs of columns at a time, in blocks of 128 rows of b, as buster's hand_matmul_f32 is.
#define TILE_ROWS 6
export void NAME(ispc_matmul_tile)(uniform int n, const uniform float a[], const uniform float b[], uniform float c[])
{
    const uniform int gangs = programCount >= 32 ? 1 : 2;
    const uniform int wide = gangs * programCount;
    for (uniform int j0 = 0; j0 < n; j0 += wide)
    {
        for (uniform int k0 = 0; k0 < n; k0 += 128)
        {
            const uniform int k1 = min(k0 + 128, n);
            for (uniform int i = 0; i < n; i += TILE_ROWS)
            {
                const uniform int rows = min((uniform int)TILE_ROWS, n - i);
                varying float s[TILE_ROWS][2];
                const varying int j = j0 + programIndex;
                for (uniform int r = 0; r < rows; r++)
                {
                    for (uniform int g = 0; g < gangs; g++)
                    {
                        const varying int at = j + g * programCount;
                        s[r][g] = 0;
                        if (at < n && k0 != 0)
                        {
                            s[r][g] = c[(i + r) * n + at];
                        }
                    }
                }
                if (rows == TILE_ROWS && j0 + wide <= n)
                {
                    for (uniform int k = k0; k < k1; k++)
                    {
                        for (uniform int g = 0; g < gangs; g++)
                        {
                            const varying float v = b[k * n + j + g * programCount];
                            for (uniform int r = 0; r < TILE_ROWS; r++)
                            {
                                s[r][g] += a[(i + r) * n + k] * v;
                            }
                        }
                    }
                }
                else
                {
                    for (uniform int k = k0; k < k1; k++)
                    {
                        for (uniform int g = 0; g < gangs; g++)
                        {
                            const varying int at = j + g * programCount;
                            varying float v = 0;
                            if (at < n)
                            {
                                v = b[k * n + at];
                            }
                            for (uniform int r = 0; r < rows; r++)
                            {
                                s[r][g] += a[(i + r) * n + k] * v;
                            }
                        }
                    }
                }
                for (uniform int r = 0; r < rows; r++)
                {
                    for (uniform int g = 0; g < gangs; g++)
                    {
                        const varying int at = j + g * programCount;
                        if (at < n)
                        {
                            c[(i + r) * n + at] = s[r][g];
                        }
                    }
                }
            }
        }
    }
}

export uniform int NAME(ispc_filter_packed)(uniform unsigned int out[], const uniform unsigned int src[], uniform int n, uniform unsigned int t)
{
    uniform int k = 0;
    foreach (i = 0 ... n)
    {
        const unsigned int x = src[i];
        if (x < t)
        {
            k += packed_store_active(&out[k], x);
        }
    }
    return k;
}

export uniform int NAME(ispc_filter_scan)(uniform unsigned int out[], const uniform unsigned int src[], uniform int n, uniform unsigned int t)
{
    uniform int k = 0;
    foreach (i = 0 ... n)
    {
        const unsigned int x = src[i];
        const int keep = x < t ? 1 : 0;
        const int at = k + exclusive_scan_add(keep);
        if (keep)
        {
            out[at] = x;
        }
        k += reduce_add(keep);
    }
    return k;
}

export void NAME(ispc_classify_table)(uniform unsigned int8 out[], const uniform unsigned int8 src[], const uniform unsigned int8 table[], uniform int n)
{
    foreach (i = 0 ... n)
    {
        out[i] = table[src[i]];
    }
}

#if WIDTH == 64
// The table in four gangs' worth of bytes, looked up by two shuffles of two.
export void NAME(ispc_classify_shuffle)(uniform unsigned int8 out[], const uniform unsigned int8 src[], const uniform unsigned int8 table[], uniform int n)
{
    const varying int8 t0 = (varying int8)table[programIndex];
    const varying int8 t1 = (varying int8)table[64 + programIndex];
    const varying int8 t2 = (varying int8)table[128 + programIndex];
    const varying int8 t3 = (varying int8)table[192 + programIndex];
    foreach (i = 0 ... n)
    {
        const unsigned int8 x = src[i];
        const int at = x & 127;
        const int8 low = shuffle(t0, t1, at);
        const int8 high = shuffle(t2, t3, at);
        out[i] = (unsigned int8)(x < 128 ? low : high);
    }
}
#endif

static inline int escape_one(float cr, float ci)
{
    float zr = cr;
    float zi = ci;
    int t;
    for (t = 0; t < 256; t++)
    {
        if (zr * zr + zi * zi > 4.0f)
        {
            break;
        }
        const float nr = zr * zr - zi * zi;
        const float ni = 2.0f * zr * zi;
        unmasked
        {
            zr = cr + nr;
            zi = ci + ni;
        }
    }
    return t;
}

export void NAME(ispc_escape)(const uniform float cx[], const uniform float cy[], uniform unsigned int out[], uniform int n)
{
    foreach (i = 0 ... n)
    {
        out[i] = escape_one(cx[i], cy[i]);
    }
}
