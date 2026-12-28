// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Sensitivity of validation to the read projection. These epochs are never
// available to a scheduler. They are applied only at publication in simulate().
enum ProjectionKind {
    NONE, LEXICAL, NAME_ROWS, INITIAL, APPENDED, STATE, CACHES, NON_SYMBOL, SYMBOLS, ALL, PROJECTIONS
};

static uint32_t newer(uint32_t a, uint32_t b) { return a > b ? a : b; }

static void revision_runs(FILE* f, const char* directory, const char* label)
{
    static const char* names[PROJECTIONS] = {
        "none","lexical","names","initial","appended","state","caches","non_symbol","symbol","all"
    };
    static uint32_t version[IDS][PROJECTIONS];
    FILE* reads = table(directory,label,"reads");
    char line[512];
    const unsigned slots[] = {1,16,64,256,16384};
    for (unsigned j = 1; j <= length; ++j)
    {
        unsigned v[26];
        assert(fgets(line,sizeof(line),reads));
        char* p = line;
        for (unsigned k = 0; k < 26; ++k)
        {
            char* next;
            unsigned long a = strtoul(p,&next,10);
            assert(a <= UINT32_MAX && next != p && *next == (k == 25 ? '\n':'\t'));
            v[k] = (unsigned)a;
            p = next+1;
        }
        unsigned id = expected[j];
        assert(v[0] == j && v[1] == id && v[2] == input[id].revised);
        assert(v[3] <= v[4] && v[4] == newer(v[22],v[23]));
        assert(v[4] ? (v[24] && v[24] <= 13 && v[8+v[24]] >= v[4]) : (!v[24] && !v[25]));
        unsigned latest = 0;
        for (unsigned k = 9; k < 22; k++) latest = newer(latest,v[k]);
        assert(v[8] == latest && latest < j && v[7] == v[13]);
        uint32_t* row = version[id];
        row[NONE] = 0;
        row[LEXICAL] = v[2];
        row[NAME_ROWS] = v[3];
        row[INITIAL] = v[22];
        row[APPENDED] = v[23];
        row[STATE] = v[4];
        row[CACHES] = newer(v[5],v[6]);
        row[NON_SYMBOL] = newer(row[STATE],row[CACHES]);
        row[SYMBOLS] = v[7];
        row[ALL] = v[8];
        assert(row[ALL] == newer(row[NON_SYMBOL],row[SYMBOLS]));
    }
    assert(!fgets(line,sizeof(line),reads) && feof(reads) && !fclose(reads));

    for (unsigned k = 0; k < PROJECTIONS; k++)
    {
        unsigned affected = 0;
        for (unsigned j = 1; j <= length; ++j)
        {
            unsigned id = expected[j];
            input[id].revised = version[id][k];
            affected += input[id].revised != 0;
        }
        for (unsigned cost = TOKENS; cost <= MOPS; cost++)
        for (unsigned r = WAIT; r <= HINT; r++)
        for (unsigned b = 0; b < sizeof(slots)/sizeof(*slots); ++b)
        for (unsigned limited = 0; limited <= 1; ++limited)
        {
            Policy p = {.lanes=7,.slots=slots[b],.budget=limited*MiB,.multiplier=6,
                        .release=(Release)r,.unit=(Unit)cost,.priority=NEAR,.validate=true,.grow=true};
            const Machine* m = simulate(p);
            assert(m->retries <= affected);
            if (p.slots == 1) assert(m->now == m->total && !m->spills && !m->retries);
            uint32_t id = m->worst_id, writer = input[id].revised;
            if (id) assert(m->worst_epoch < writer && writer < m->worst_position);
            fprintf(f,"%s\t%s\t%s\t%u\t%u\t%s\t%u\t%u\t%u\t%"PRIu64"\t%"PRIu64"\t%"PRIu64
                      "\t%"PRIu64"\t%.4f\t%u\t%u\t%"PRIu64"\t%u\t%u\t%u\n",
                    label,cost == TOKENS ? "token":"mop",r == HINT ? "hint":"committed",p.slots,p.budget/1024,
                    names[k],affected,m->spills,m->retries,m->total,m->replay,m->retry_work,m->now,
                    (double)m->total/m->now,m->worst_position,id,work(id,p.unit),m->worst_epoch,
                    writer,writer ? expected[writer] : 0);
        }
    }
}
