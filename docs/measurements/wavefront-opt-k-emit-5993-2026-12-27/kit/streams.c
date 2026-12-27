// Inputs directory, instrumented driver, output directory, then optional flags. Use absolute paths.
#define _GNU_SOURCE
#include "buster/tools/dev/corpora.h"

// One object and a sequence of K-Emit results per unit. Boundaries in the latter are offsets in a text file.
static bool compile(const WfCorpus* c, uint32_t i, const char* dir, int fd, char** flags)
{
    char* av[128];
    uint32_t k = 0u;
    av[k++] = flags[0];
    for (uint32_t j = 0; j < c->flags.count; ++j)
    {
        av[k++] = c->flags.items[j];
    }
    av[k++] = "-D__TIME__=\"12:34:56\"";
    av[k++] = "-D__DATE__=\"Dec 24 2026\"";
    av[k++] = "-O2";
    for (uint32_t j = 1u; flags[j] != NULL; ++j)
    {
        av[k++] = flags[j];
    }
    av[k++] = c->units.items[i];
    av[k++] = "-o";
    av[k++] = wf_corpora_text("%s/%s-%u.o", dir, c->kind->label, i);
    av[k] = NULL;
    const pid_t pid = fork();
    if (pid == 0)
    {
        if (dup2(fd, 3) < 0 || (c->directory != NULL && chdir(c->directory) != 0))
        {
            _exit(70);
        }
        execv(av[0], av);
        _exit(71);
    }
    int status = -1;
    const bool ok = pid > 0 && waitpid(pid, &status, 0) == pid && status == 0;
    if (!ok)
    {
        fprintf(stderr, "failed %s, status %d\n", c->units.items[i], status);
    }
    return ok;
}

static bool results(int fd, uint64_t end, uint64_t* fns, uint64_t* ops, uint64_t* refused)
{
    uint64_t off = 0u;
    bool ok = true;
    while (ok && off < end)
    {
        uint32_t h[12];
        ok = pread(fd, h, sizeof(h), (off_t)off) == sizeof(h);
        if (ok)
        {
            *fns += 1u;
            off += sizeof(h) + sizeof(size_t);
            if (h[11] != 0u)
            {
                *refused += 1u;
                off += h[11];
            }
            else
            {
                *ops += h[1];
                off += 4ull * h[0] + 16ull * h[1] + 4ull * h[2] + 16ull * h[3] + 12ull * h[4] + 4ull * h[5];
            }
        }
    }
    return ok && off == end;
}

int main(int argc, char** argv)
{
    if (argc < 4 || argc > 32)
    {
        abort();
    }
    char* const dir = argv[3];
    argv[3] = argv[2];
    char* headers[] = {
        "-I/usr/include/freetype2", "-I/usr/include/libpng16", "-isystem", "/usr/lib/clang/23/include",
        "-isystem", "/usr/include/x86_64-linux-gnu", "-isystem", "/usr/include"
    };
    const WfCorporaRoots roots = {
        .corpus = wf_corpora_text("%s/corpus", argv[1]), .lua = wf_corpora_text("%s/lua/src", argv[1]),
        .ctest = wf_corpora_text("%s/c-testsuite/tests/single-exec", argv[1]), .rad = wf_corpora_text("%s/raddebugger", argv[1]),
        .headers = headers, .header_count = sizeof(headers) / sizeof(headers[0]),
    };
    bool ok = mkdir(dir, 0700) == 0;
    for (uint32_t j = 0; j < WF_CORPORA && ok; ++j)
    {
        const WfCorpus c = wf_corpora_load(&roots, (WfCorpusId)j);
        char hash[17];
        const char* const wrong = wf_corpora_check(&c, hash);
        if (wrong != NULL)
        {
            fprintf(stderr, "%s\n", wrong);
            ok = false;
        }
        const char* const label = c.kind->label;
        const char* const path = wf_corpora_text("%s/%s.stream", dir, label);
        const int fd = open(path, O_CREAT | O_EXCL | O_RDWR, 0600);
        FILE* const offsets = fopen(wf_corpora_text("%s/%s.offsets", dir, label), "wx");
        ok = ok && fd >= 0 && offsets != NULL;
        for (uint32_t i = 0; i < c.units.count && ok; ++i)
        {
            ok = compile(&c, i, dir, fd, argv + 3);
            fprintf(offsets, "%u %ld\n", i, (long)lseek(fd, 0, SEEK_CUR));
        }
        uint64_t fns = 0, ops = 0, refused = 0;
        const uint64_t end = (uint64_t)lseek(fd, 0, SEEK_CUR);
        ok = ok && results(fd, end, &fns, &ops, &refused) && fns > 0u && ops > 0u;
        if (offsets != NULL)
        {
            fclose(offsets);
        }
        close(fd);
        if (ok)
        {
            printf("%s %s %u units %lu functions %lu refusals %lu ops %lu bytes\n", label, hash, c.units.count, fns, refused, ops, end);
            fflush(stdout);
        }
    }
    return ok ? 0 : 1;
}
