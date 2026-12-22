// The plain loops, as a programmer writes them. serial.c compiles them one element at a time; plain.c with clang -O3.
S0_KERNEL void FN(axpy)(float* restrict y, const float* restrict x, float a, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        y[i] += a * x[i];
    }
}

S0_KERNEL float FN(dot)(float s, const float* restrict x, const float* restrict y, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        s += x[i] * y[i];
    }
    return s;
}

// The same without fusing the product and the sum.
S0_KERNEL float FN(dot2)(float s, const float* restrict x, const float* restrict y, size_t n)
{
#pragma STDC FP_CONTRACT OFF
    for (size_t i = 0; i < n; i += 1)
    {
        s += x[i] * y[i];
    }
    return s;
}

S0_KERNEL uint32_t FN(sum)(uint32_t s, const uint8_t* restrict a, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        s += a[i];
    }
    return s;
}

// w is 0 to 256.
S0_KERNEL void FN(blend)(uint8_t* restrict out, const uint8_t* restrict a, const uint8_t* restrict b, uint32_t w, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        out[i] = (uint8_t)((a[i] * w + b[i] * (256u - w)) >> 8);
    }
}

S0_KERNEL void FN(classify)(uint8_t* restrict out, const uint8_t* restrict in, const uint8_t* restrict table, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        out[i] = table[in[i]];
    }
}

S0_KERNEL void FN(escape)(const float* restrict cx, const float* restrict cy, uint32_t* restrict out, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        float zr = cx[i];
        float zi = cy[i];
        uint32_t t = 0;
        for (; t < S0_LIMIT; t += 1)
        {
            if (zr * zr + zi * zi > 4.0f)
            {
                break;
            }
            const float nr = zr * zr - zi * zi;
            const float ni = 2.0f * zr * zi;
            zr = cx[i] + nr;
            zi = cy[i] + ni;
        }
        out[i] = t;
    }
}

S0_KERNEL void FN(gcd)(const uint32_t* restrict pa, const uint32_t* restrict pb, uint32_t* restrict out, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        uint32_t a = pa[i];
        uint32_t b = pb[i];
        while (b != 0)
        {
            const uint32_t r = a % b;
            a = b;
            b = r;
        }
        out[i] = a;
    }
}

S0_KERNEL void FN(lookup)(const Chains* restrict t, const uint32_t* restrict keys, uint32_t* restrict out, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        uint32_t e = t->head[s0_hash(keys[i], t->shift)];
        while (e != S0_NONE && t->key[e] != keys[i])
        {
            e = t->next[e];
        }
        out[i] = e;
    }
}

// One row of a matrix product: c[j] is the sum over k of a[k] * b[k][j].
S0_KERNEL void FN(row)(float* restrict c, const float* restrict a, const float* restrict b, size_t stride, size_t inner, size_t n)
{
    for (size_t j = 0; j < n; j += 1)
    {
        float s = 0.0f;
        for (size_t k = 0; k < inner; k += 1)
        {
            s += a[k] * b[k * stride + j];
        }
        c[j] = s;
    }
}

S0_KERNEL void FN(row_ikj)(float* restrict c, const float* restrict a, const float* restrict b, size_t stride, size_t inner, size_t n)
{
    for (size_t j = 0; j < n; j += 1)
    {
        c[j] = 0.0f;
    }
    for (size_t k = 0; k < inner; k += 1)
    {
        for (size_t j = 0; j < n; j += 1)
        {
            c[j] += a[k] * b[k * stride + j];
        }
    }
}

S0_KERNEL size_t FN(filter)(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t)
{
    size_t k = 0;
    for (size_t i = 0; i < n; i += 1)
    {
        if (in[i] < t)
        {
            out[k++] = in[i];
        }
    }
    return k;
}

// Without a branch: it writes one element past the kept ones, so `out` needs room for all of `in`.
S0_KERNEL size_t FN(filter_free)(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t)
{
    size_t k = 0;
    for (size_t i = 0; i < n; i += 1)
    {
        out[k] = in[i];
        k += in[i] < t;
    }
    return k;
}

// Held out: no rule is fitted on these three.
S0_KERNEL void FN(clamp)(int32_t* restrict out, const int32_t* restrict a, int32_t lo, int32_t hi, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        const int32_t x = a[i] < lo ? lo : a[i];
        out[i] = x > hi ? hi : x;
    }
}

S0_KERNEL void FN(poly)(double* restrict out, const double* restrict x, const double* restrict c, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        double y = c[3];
        y = y * x[i] + c[2];
        y = y * x[i] + c[1];
        out[i] = y * x[i] + c[0];
    }
}

S0_KERNEL void FN(keep)(uint8_t* restrict out, const uint8_t* restrict a, const uint8_t* restrict b, uint8_t t, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        out[i] = a[i] > t ? b[i] : 0u;
    }
}
