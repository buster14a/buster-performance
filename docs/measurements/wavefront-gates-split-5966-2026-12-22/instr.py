import sys
t=open(sys.argv[1]).read()
a="    const pid_t pid = fork();\n    if (pid == 0)\n    {\n        if (timeout_sec > 0u)"
assert t.count(a)==1
t=t.replace(a,"    FILE* const spawned = fopen(getenv(\"SPAWNED\"), \"a\");\n    for (uint32_t i = 0u; argv[i] != NULL; i += 1u) { for (const char* c = argv[i]; *c != 0; c += 1) { fputc(*c == '\\n' ? '~' : *c, spawned); } fputc('\\t', spawned); }\n    for (uint32_t i = 0u; i < env_cnt; i += 1u) { fprintf(spawned, \"E:%s\\t\", env_kv[i]); }\n    fputc('\\n', spawned);\n    fclose(spawned);\n"+a)
open(sys.argv[2],'w').write(t)
