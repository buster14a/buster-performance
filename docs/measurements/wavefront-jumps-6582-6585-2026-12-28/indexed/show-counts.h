static WfCensus jump_counts;
static void jump_report(void)
{
    const WfCensus* const c = &jump_counts;
    fprintf(stderr, "%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n",
            (unsigned long long)c->jump_windows,
            (unsigned long long)c->jump_origins,
            (unsigned long long)c->jump_names,
            (unsigned long long)c->jump_grammar,
            (unsigned long long)c->jump_scope_tokens,
            (unsigned long long)c->jump_steps,
            (unsigned long long)c->jump_lists,
            (unsigned long long)c->jump_copies);
    wf_census_release_cold(&jump_counts);
}
