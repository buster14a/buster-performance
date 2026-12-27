// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Include the Mod 2 restructure.c with -Dmain=original_main.
// Compare paths only. Never edit a tree or apply the map to file contents.
#undef main

int main(int argc, char** argv)
{
    Text source = { 0 };
    if (argc != 2 || !file_read(argv[1], &source))
    {
        die("expected the path of restructure.map");
    }
    const Map rules = map_read((Slice){ source.bytes, source.length }, argv[1]);
    char line[1024];
    while (fgets(line, sizeof(line), stdin))
    {
        char* end = strchr(line, '\n');
        if (!end || end == line || strchr(line, '\t') || line[0] == '/')
        {
            die("expected one relative path per line");
        }
        *end = 0;
        char* place = map_place(&rules, slice_of(line));
        if (place && !strcmp(place, "?"))
        {
            die("manual decision required for %s", line);
        }
        printf("%s\t%s\n", line, place ? place : line);
        free(place);
    }
    free(rules.rules);
    free(source.bytes);
    return ferror(stdin) || ferror(stdout) || fflush(stdout) != 0;
}
