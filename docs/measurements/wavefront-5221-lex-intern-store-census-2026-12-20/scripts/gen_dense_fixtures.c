// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Generates two valid C17 stress fixtures (~1 MB each) for the #5221 lexer-to-intern store census:
//   1. dense_punct.c   : densely punctuated C17 expressions (>16 and >32 tokens per 64B chunk)
//   2. mixed_density.c : alternating verbose identifier/struct code (<=16 tok/64B) and compact
//                        punctuated arithmetic (>16 tok/64B) to stress ntok>16 branch prediction.
#include <stdio.h>
#include <stdlib.h>

static int write_dense_punct(const char* path)
{
    FILE* const f = fopen(path, "wb");
    int rc = 0;
    if (f == NULL)
    {
        rc = 1;
    }
    else
    {
        fputs("/* Generated valid C17 densely-punctuated stress fixture for #5221 census. */\n", f);
        fputs("#include <stdint.h>\n", f);
        fputs("static const int T[16]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};\n", f);
        for (int fn = 0; fn < 480; fn += 1)
        {
            fprintf(f, "int dp_%d(const int*a,const int*b,const int*c,int i,int j,int k){\n", fn);
            fputs("int r=0,x=a[i&15],y=b[j&15],z=c[k&15];\n", f);
            for (int st = 0; st < 24; st += 1)
            {
                const int m = (fn + st) & 7;
                if (m == 0)
                {
                    fputs("r+=(a[i&15]^b[j&15])+(c[k&15]&(x|y))-((z+1)*(x-2))+(y?z:x);\n", f);
                }
                else if (m == 1)
                {
                    fputs("x=((x^y)+(y&z)-(z|x)+T[i&15])^(a[j&15]+b[k&15]-c[i&15]);\n", f);
                }
                else if (m == 2)
                {
                    fputs("y=(a[0]+b[1]-c[2]*x+y-z)^((i<j)?(k+1):(k-1))+(x&y&z);\n", f);
                }
                else if (m == 3)
                {
                    fputs("z=(x+y+z)-(a[k&15]^b[i&15]^c[j&15])+((x==y)?1:(y!=z)?2:3);\n", f);
                }
                else if (m == 4)
                {
                    fputs("r^=(x<<1)+(y>>1)-(z&7)+(a[3]*b[4]+c[5])-(T[j&15]^T[k&15]);\n", f);
                }
                else if (m == 5)
                {
                    fputs("x+=((a[1]^b[2])+(c[3]&z))?0:1;\n", f);
                }
                else if (m == 6)
                {
                    fputs("y^=((x+1)*(y-1)+(z+2)*(r-2))-(a[i&7]+b[j&7]+c[k&7]);\n", f);
                }
                else
                {
                    fputs("r=(r+x-y+z)^((a[2]+b[3]+c[4])-(a[5]+b[6]+c[7]))+(i+j+k);\n", f);
                }
            }
            fputs("return r+x+y+z;\n}\n", f);
        }
        if (fclose(f) != 0)
        {
            rc = 1;
        }
    }
    return rc;
}

static int write_mixed_density(const char* path)
{
    FILE* const f = fopen(path, "wb");
    int rc = 0;
    if (f == NULL)
    {
        rc = 1;
    }
    else
    {
        fputs("/* Generated valid C17 alternating-density stress fixture for #5221 census. */\n", f);
        fputs("#include <stdint.h>\n", f);
        fputs("typedef struct ContextStateRecord {\n", f);
        fputs("    int primary_accumulator_value;\n", f);
        fputs("    int secondary_accumulator_value;\n", f);
        fputs("    int configuration_threshold_limit;\n", f);
        fputs("    int diagnostic_counter_total;\n", f);
        fputs("} ContextStateRecord;\n", f);
        for (int fn = 0; fn < 420; fn += 1)
        {
            fprintf(f, "int md_%d(ContextStateRecord* state_record_pointer, const int* a, const int* b, int i, int j) {\n", fn);
            fputs("    int primary_running_total = state_record_pointer->primary_accumulator_value;\n", f);
            fputs("    int secondary_running_total = state_record_pointer->secondary_accumulator_value;\n", f);
            for (int st = 0; st < 16; st += 1)
            {
                const unsigned h = (unsigned)((fn * 31u + st * 17u) ^ (fn >> 2));
                if ((h & 1u) == 0u)
                {
                    fputs("    primary_running_total += state_record_pointer->configuration_threshold_limit;\n", f);
                    fputs("    secondary_running_total ^= state_record_pointer->diagnostic_counter_total;\n", f);
                }
                else
                {
                    fputs("    primary_running_total+=(a[i&7]^b[j&7])+(a[j&7]&b[i&7])-(a[0]+b[1]-a[2]+b[3]);\n", f);
                }
                if ((h & 2u) != 0u)
                {
                    fputs("    secondary_running_total=(a[1]+b[2]-a[3]+b[4])^(a[5]*b[6]+a[7]-b[0])+(i-j);\n", f);
                }
                else
                {
                    fputs("    state_record_pointer->diagnostic_counter_total = primary_running_total + secondary_running_total;\n", f);
                }
            }
            fputs("    return primary_running_total + secondary_running_total;\n}\n", f);
        }
        if (fclose(f) != 0)
        {
            rc = 1;
        }
    }
    return rc;
}

int main(int argc, char** argv)
{
    int rc = 1;
    if (argc == 3)
    {
        rc = write_dense_punct(argv[1]) | write_mixed_density(argv[2]);
    }
    return rc;
}
