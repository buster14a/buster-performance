#!/usr/bin/env python3
# Joins the per-corpus analyze.py outputs into the record's summary tables.
#   summarize.py OUT_DIR SUMMARY_DIR
import csv, sys, os
out, summ = sys.argv[1], sys.argv[2]
os.makedirs(summ, exist_ok=True)
corpora = ['sqlite3', 'raddbg', 'lua33', 'musl1336']
def rows(path):
    with open(path) as f:
        return list(csv.DictReader(f, delimiter='\t'))
with open(f'{summ}/stages.tsv', 'w') as f:
    f.write('corpus\tstage\tsamples\tuops\tloads\tstores\tld_dcmiss\tld_l2miss\tld_misslat_cyc_clip400\tbranches\tmispredicts\n')
    for c in corpora:
        for r in rows(f'{out}/{c}.stages.tsv'):
            f.write('\t'.join([c, r['stage'], r['samples'], r['uops'], r['loads'], r['stores'], r['ld_dcmiss'], r['ld_l2miss'], r['ld_misslat_cyc_clip400'], r['branches'], r['mispredicts']]) + '\n')
with open(f'{summ}/lower_categories.tsv', 'w') as f:
    f.write('corpus\tcategory\tload_samples\tloads\tloads_per_tok\tshare_of_lower_loads\tstores\tld_dcmiss\tld_l2miss\tld_misslat_cyc_clip400\tld_faultlike\n')
    for c in corpora:
        rs = [r for r in rows(f'{out}/{c}.categories.tsv') if r['stage'] == 'LOWER']
        tot = sum(int(r['loads']) for r in rs)
        for r in sorted(rs, key=lambda r: -int(r['loads'])):
            f.write('\t'.join([c, r['category'], r['load_samples'], r['loads'], r['loads_per_tok'], '%.1f%%' % (100.0 * int(r['loads']) / tot), r['stores'], r['ld_dcmiss'], r['ld_l2miss'], r['ld_misslat_cyc_clip400'], r['ld_faultlike']]) + '\n')
with open(f'{summ}/lower_semantic_tables.tsv', 'w') as f:
    f.write('corpus\ttable\tload_samples\tloads\tloads_per_tok\tld_dcmiss\tmiss_rate\tld_l2miss\tld_misslat_cyc_clip400\tld_faultlike\tbase_pointer_loads\n')
    for c in corpora:
        rs = [r for r in rows(f'{out}/{c}.regions.tsv') if r['stage'] == 'LOWER']
        base = {r['region'][2:]: int(r['loads']) for r in rs if r['region'].startswith('E:')}
        ps = [r for r in rs if r['region'].startswith('P:')]
        for r in sorted(ps, key=lambda r: -int(r['loads'])):
            n = int(r['loads'])
            if n == 0:
                continue
            name = r['region'][2:]
            f.write('\t'.join([c, name, r['load_samples'], r['loads'], r['loads_per_tok'], r['ld_dcmiss'], '%.1f%%' % (100.0 * int(r['ld_dcmiss']) / n), r['ld_l2miss'], r['ld_misslat_cyc_clip400'], r['ld_faultlike'], str(base.get(name, 0))]) + '\n')
