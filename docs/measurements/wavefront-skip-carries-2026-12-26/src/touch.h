// An optimistic traffic budget for 0C. Counts distinct regular source files and complete output objects.
// The pinned corpora do not have escaped spaces in path names.
#include <dirent.h>
#include <sys/stat.h>

typedef struct
{
    dev_t dev;
    ino_t ino;
} FootprintKey;

static void measure_bytes(const char* label, const char* dir, uint32_t units)
{
    size_t files = 0u;
    size_t bytes = 0u;
    size_t objects = 0u;
    size_t outputs = 0u;
    size_t deps = 0u;
    static FootprintKey keys[65536];
    DIR* d = opendir(dir);
    if (!d)
    {
        wfb_corpora_die("open %s", dir);
    }
    struct dirent* ent;
    while ((ent = readdir(d)) != NULL)
    {
        const size_t n = strlen(ent->d_name);
        if (n <= 2u || ent->d_name[n - 2u] != '.')
        {
            continue;
        }
        const char* path = wfb_text("%s/%s", dir, ent->d_name);
        if (ent->d_name[n - 1u] == 'o')
        {
            struct stat st;
            if (stat(path, &st) != 0)
            {
                wfb_corpora_die("stat %s", path);
            }
            outputs += (size_t)st.st_size;
            ++objects;
        }
        if (ent->d_name[n - 1u] != 'd')
        {
            continue;
        }
        FILE* file = fopen(path, "r");
        char word[8192];
        if (!file || fscanf(file, "%8191s", word) != 1 || word[strlen(word) - 1u] != ':')
        {
            wfb_corpora_die("dependency %s", path);
        }
        ++deps;
        while (fscanf(file, "%8191s", word) == 1)
        {
            if (strcmp(word, "\\") == 0)
            {
                continue;
            }
            struct stat st;
            if (stat(word, &st) != 0 || !S_ISREG(st.st_mode))
            {
                wfb_corpora_die("stat %s in %s", word, path);
            }
            size_t k = 0u;
            while (k < files && (keys[k].dev != st.st_dev || keys[k].ino != st.st_ino))
            {
                ++k;
            }
            if (k == files)
            {
                if (k == sizeof(keys) / sizeof(*keys))
                {
                    wfb_corpora_die("too many source files");
                }
                keys[k].dev = st.st_dev;
                keys[k].ino = st.st_ino;
                bytes += (size_t)st.st_size;
                ++files;
            }
        }
        if (ferror(file) || fclose(file) != 0)
        {
            wfb_corpora_die("read %s", path);
        }
    }
    closedir(d);
    if (objects != units || deps != units)
    {
        wfb_corpora_die("counts %zu %zu vs %u for %s", objects, deps, units, label);
    }
    printf("%s files=%zu input=%zu objects=%zu output=%zu\n", label, files, bytes, objects, outputs);
}
