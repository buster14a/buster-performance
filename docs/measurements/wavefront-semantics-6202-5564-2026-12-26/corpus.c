// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Print one verified corpus's identity, then execute a compiler on it from an empty output directory.
// Build against tools/wavefront/wf_corpora.h at the revision in the report.
#define _GNU_SOURCE
#include "wf_corpora.h"

static void check(bool ok, const char* message)
{
    if (!ok)
    {
        fprintf(stderr, "corpus: %s\n", message);
        exit(2);
    }
}

int main(int argc, char** argv)
{
    check(argc >= 7, "expected INPUT_ROOT RESOURCE_INCLUDE GUI_INCLUDE CORPUS DRIVER LEVEL [FLAGS ...]");
    char* gui = argv[3];
    char* headers[] = {
        wf_corpora_text("-I%s/freetype2", gui),
        wf_corpora_text("-I%s/libpng16", gui),
        "-isystem", argv[2],
        "-isystem", gui,
        "-isystem", "/usr/include/x86_64-linux-gnu",
        "-isystem", "/usr/include",
    };
    WfCorporaRoots roots = {
        .corpus = wf_corpora_text("%s/corpus", argv[1]),
        .lua = wf_corpora_text("%s/lua/src", argv[1]),
        .ctest = wf_corpora_text("%s/c-testsuite/tests/single-exec", argv[1]),
        .rad = wf_corpora_text("%s/raddebugger", argv[1]),
        .headers = headers,
        .header_count = sizeof(headers) / sizeof(*headers),
    };
    unsigned id = 0;
    while (id < WF_CORPORA && strcmp(argv[4], wf_corpus_kinds[id].label) != 0)
    {
        ++id;
    }
    check(id < WF_CORPORA, "unknown corpus");
    const WfCorpus c = wf_corpora_load(&roots, (WfCorpusId)id);
    char hash[17];
    char* problem = wf_corpora_check(&c, hash);
    check(problem == NULL, problem);
    fprintf(stderr, "INPUT\t%s\t%s\t%u\n", argv[4], hash, c.units.count);
    WfTexts args = { 0 };
    wf_texts_add(&args, argv[5]);
    for (unsigned i = 0; i < c.flags.count; ++i)
    {
        wf_texts_add(&args, c.flags.items[i]);
    }
    if (c.directory == NULL && id != WF_CORPUS_MUSL1336)
    {
        wf_texts_add(&args, "-isystem");
        wf_texts_add(&args, argv[2]);
    }
    wf_texts_add(&args, "-D__TIME__=\"12:34:56\"");
    wf_texts_add(&args, "-D__DATE__=\"Dec 24 2026\"");
    for (int i = 6; i < argc; ++i)
    {
        wf_texts_add(&args, argv[i]);
    }
    for (unsigned i = 0; i < c.units.count; ++i)
    {
        wf_texts_add(&args, c.units.items[i]);
    }
    if (c.directory != NULL)
    {
        char cwd[PATH_MAX];
        check(getcwd(cwd, sizeof(cwd)) != NULL && c.units.count == 1, "bad output directory or unit count");
        wf_texts_add(&args, "-o");
        wf_texts_add(&args, wf_corpora_text("%s/%s.o", cwd, c.kind->label));
        check(mkdir(c.directory, 0700) == 0 || errno == EEXIST, "RAD build directory");
        check(chdir(c.directory) == 0, "cannot enter RAD build directory");
    }
    execv(args.items[0], args.items);
    perror(args.items[0]);
    return 2;
}
