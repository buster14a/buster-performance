// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Observe already successful cases in a disposable copy of wf_host_diff.
// Per pair the runner itself checked exit, stdout, stderr and any object.
// The three named refusals have only the AVX2 side.
#include <openssl/evp.h>

static void record_file(FILE* stream, const char* path)
{
    if (path)
    {
        size_t length;
        uint8_t* data = wf_hd_read_file(path, &length);
        unsigned char digest[EVP_MAX_MD_SIZE];
        unsigned count;
        if (!data || !EVP_Digest(data, length, digest, &count, EVP_sha256(), NULL) || count != 32)
        {
            fprintf(stderr, "cannot record %s\n", path);
            exit(1);
        }
        free(data);
        fprintf(stream, "\t%zu\t", length);
        for (unsigned i = 0; i < count; ++i)
        {
            fprintf(stream, "%02x", digest[i]);
        }
    }
    else
    {
        fputs("\t-\t-", stream);
    }
}

static void record_case(const char* label, char* const av[], const char* cwd, int status,
                        const char* out, const char* err, const char* obj)
{
    const char* source = NULL;
    char path[PATH_MAX];
    for (unsigned i = 1; av[i]; i += 1)
    {
        if (!strcmp(av[i], "-c") || !strcmp(av[i], "--tokens") || !strcmp(av[i], "--declarations"))
        {
            source = av[i + 1];
        }
    }
    if (source && *source != '/')
    {
        if (snprintf(path, sizeof(path), "%s/%s", cwd, source) >= (int)sizeof(path))
        {
            exit(1);
        }
        source = path;
    }
    FILE* stream = fopen("/results/cases.tsv", "a");
    if (!stream || (!source && strcmp(av[1], "--host-tier=zen5")))
    {
        exit(1);
    }
    fprintf(stream, "%s\t%d", label, status);
    record_file(stream, source);
    record_file(stream, out);
    record_file(stream, err);
    record_file(stream, obj);
    fputc('\n', stream);
    if (ferror(stream) || fclose(stream))
    {
        exit(1);
    }
}
