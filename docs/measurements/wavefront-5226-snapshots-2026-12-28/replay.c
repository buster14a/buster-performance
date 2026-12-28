// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "trace_reader.h"

// One slot per admitted, unpublished job. Reserve space for the next serial job.
// The trace supplies that index offline. A real coordinator must recompute it after each commit.
static Tick replay(Mode mode, unsigned workers, unsigned limit, unsigned* peak, Tick commit)
{
    unsigned char ready[CAP] = {0};
    unsigned running[16];
    unsigned busy = 0;
    unsigned held = 0;
    unsigned prefix = 0;
    Tick now = 0;
    Tick publish = UINT64_MAX;
    *peak = 0;
    for (unsigned j = 1; j <= count; j++)
    {
        jobs[j].end = 0;
        ready[j] = !jobs[j].parent || mode == ORACLE;
    }
    while (prefix < count)
    {
        for (unsigned i = 0; i < busy;)
        {
            Job* done = jobs + running[i];
            if (done->end == now)
            {
                if (mode == ANY || mode == CURSOR || mode == MIXED)
                {
                    for (unsigned k = done->edge; k; k = edges[k].next) ready[edges[k].to] = 1;
                }
                busy--;
                running[i] = running[busy];
            }
            else i++;
        }
        if (publish == now)
        {
            prefix++;
            held--;
            publish = UINT64_MAX;
        }
        while (publish == UINT64_MAX && prefix < count && jobs[prefix+1].end && jobs[prefix+1].end <= now)
        {
            if (commit)
            {
                publish = now + commit;
                break;
            }
            held--;
            prefix++;
        }
        while (busy < workers && held < limit && prefix < count)
        {
            unsigned best = 0;
            unsigned distance = CAP + 1;
            unsigned cursor = prefix ? jobs[prefix].id : CAP;
            int prioritize = mode == CURSOR || (mode == MIXED && held >= limit / 2);
            unsigned first = prefix + 1;
            unsigned last = (held + 1 == limit && !jobs[first].end) ? first : count;
            for (unsigned i = first; i <= last; i++)
            {
                const Job* j = jobs + i;
                Tick parent_end = jobs[j->parent].end;
                int eligible = ready[i] || j->parent <= prefix ||
                               (mode == PARENT && parent_end && parent_end <= now);
                unsigned delta = (cursor + CAP - j->id) % CAP;
                if (!j->end && eligible && (!best || (prioritize ? delta < distance : jobs[best].tokens < j->tokens)))
                {
                    best = i;
                    distance = delta;
                }
            }
            if (!best) break;
            jobs[best].end = now + jobs[best].cost;
            running[busy++] = best;
            held++;
            if (*peak < held) *peak = held;
        }
        if (prefix < count)
        {
            assert(busy || publish != UINT64_MAX);
            Tick next = publish;
            for (unsigned i = 0; i < busy; i++)
            {
                Tick end = jobs[running[i]].end;
                if (end < next) next = end;
            }
            assert(next > now);
            now = next;
        }
    }
    assert(!held && !busy && now <= sum + count * commit && now * workers >= sum && now >= count * commit);
    return now;
}

int main(int argc, char** argv)
{
    assert(argc == 5);
    FILE* runs = fopen(argv[4], "w");
    assert(runs);
    fprintf(runs, "input\tcolumn\tpolicy\tslots\tworkers\tcommit_ns\twork_ticks\tphase_ticks\tphase_x\tsaving_pct\tslack_us_both\n");
    FILE* costs = fopen(argv[3], "w");
    assert(costs);
    fprintf(costs, "input\tpolicy\tslots\tworkers\tcommit_ns\tphase_x\tmodel_ms\tsaving_pct\tslack_us_both\n");
    const char* const labels[] = {"raddbg","radbin","lnk"};
    const double cold_ms[] = {34.573,9.745,12.221};
    const unsigned limits[] = {16,64,256,CAP};
    puts("input\tpolicy\tslots\tlanes\tpeak_slots\tticks\tphase_x\tideal_ms\tideal_x\tbudget_us_15pct\tbudget_us_both");
    for (unsigned x = 0; x < 3; x++)
    {
        load(labels[x], argv[1], argv[2]);
        const unsigned service[] = {0, 100, 250, 500, 1000, 2000};
        for (Mode m = PREFIX; m <= ORACLE; m++)
        {
            for (unsigned k = 0; k < sizeof service / sizeof *service; k++)
            {
                unsigned peak;
                Tick ticks = replay(m, 7, 256, &peak, service[k] * 38 / 10);
                double ms = cold_ms[x] - ((double)sum - ticks) / 3800000.0;
                double slack = 1000 * (0.85 * cold_ms[x] - ms);
                double phase = (0.5 * sum - ticks) / 3800.0;
                fprintf(costs, "%s\t%s\t256\t7\t%u\t%.4f\t%.4f\t%.3f\t%.2f\n", labels[x], names[m],
                        service[k], (double)sum/ticks, ms, 100*(1-ms/cold_ms[x]), slack < phase ? slack : phase);
            }
        }
        for (Mode m = PREFIX; m <= ORACLE; m++)
        {
            for (unsigned k = 0; k < 4; k++)
            {
                for (unsigned w = 1; w <= 16; w *= 2)
                {
                    unsigned peak;
                    Tick ticks = replay(m, w, limits[k], &peak, 0);
                    double ms = cold_ms[x] - (sum - ticks) / 3800000.0;
                    double slack = 1000 * (0.85 * cold_ms[x] - ms);
                    double phase = (0.5 * sum - ticks) / 3800.0;
                    printf("%s\t%s\t%u\t%u\t%u\t%llu\t%.4f\t%.4f\t%.4f\t%.2f\t%.2f\n", labels[x], names[m],
                           limits[k], w, peak, (unsigned long long)ticks, (double)sum/ticks, ms,
                           cold_ms[x]/ms, slack, slack < phase ? slack : phase);
                }
            }
        }
        for (unsigned r = 0; r < 5; r++)
        {
            sum = 0;
            for (unsigned i = 1; i <= count; i++)
            {
                jobs[i].cost = jobs[i].sample[r];
                sum += jobs[i].cost;
            }
            for (Mode m = PREFIX; m <= ORACLE; m++)
            {
                unsigned peak;
                Tick ticks = replay(m, 7, 256, &peak, 1900);
                double saved = ((double)sum - ticks) / 3800.0;
                double slack = saved - 150 * cold_ms[x];
                double phase = (0.5 * sum - ticks) / 3800.0;
                fprintf(runs, "%s\tt%u\t%s\t256\t7\t500\t%llu\t%llu\t%.4f\t%.3f\t%.2f\n", labels[x], r+1, names[m],
                        (unsigned long long)sum, (unsigned long long)ticks, (double)sum/ticks,
                        saved / (10*cold_ms[x]), slack < phase ? slack : phase);
            }
        }
    }
    assert(!fclose(runs));
    assert(!fclose(costs));
    return 0;
}
