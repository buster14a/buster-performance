# Recomputes the arithmetic of buster#4964's rewritten body from its inputs. Exits 1 on a mismatch.
#   python3 check_body.py
import sys

failed = []


def check(name, got, want, tolerance=0.006):
    if abs(got - want) > tolerance * max(1.0, abs(want)):
        failed.append(f'{name}: {got} against {want}')


# tier1-sweeps-m1a-4410-2026-12-09/summary.txt, parts in M instructions: legacy -> sweeps.
legacy = dict(unit=1.5, summaries=1099.1, lower=71.4, expand=100.9, passes=748.2, select=792.8, emit=2563.9, publish=2.1)
sweeps = dict(unit=1.5, summaries=1099.1, lower=71.3, expand=100.9, passes=748.3, select=792.8, emit=953.5, publish=2.1)
for name, parts, built, emission, pipeline, whole in (('legacy', legacy, 2021.1, 2566.0, 5379.9, 6733.7), ('sweeps', sweeps, 2021.1, 955.6, 3769.5, 5123.4)):
    check(name + ' rows built', sum(parts[k] for k in ('unit', 'summaries', 'lower', 'expand', 'passes')), built)
    check(name + ' emission and publishing', parts['emit'] + parts['publish'], emission)
    check(name + ' pipeline', sum(parts.values()), pipeline)
    check(name + ' before the tiers', whole - sum(parts.values()), 1354.0)
# #4336, section 4: prescan, unit, sweep 1, loop engine, sweep 2, sweep 3 and finish.
plan = [(4, 6), (3, 6), (35, 75), (3, 8), (25, 50), (50, 100)]
check('plan low', sum(low for low, _ in plan), 120)
check('plan high', sum(high for _, high in plan), 245)
check('plan rows built low', 4 + 3 + 35, 42)
check('plan rows built high', 6 + 6 + 75, 87)
# tape-stream-handover-4191-2026-12-05, the tier1-1 column's stages before the tiers' code, ms.
check('before the tiers, ms', 9.10 + 4.58 + 44.16 + 10.99 + 2.12 + 0.41 + 36.82 + 0.91 + 12.67, 121.8)
# The three functions' typed entries (tier1-instruments-4400-2026-12-07).
check('entries', 18143 + 8471 + 12260, 38874)
# tier1-sweeps-m1a-4410-2026-12-09/programs.txt: the sweeps' cycles over clang -O2's.
check('speedtest1', 693.4 / 635.8, 1.09)
check('Lua', 936.8 / 896.4, 1.045)
# ceilings/summary.txt here: flops a cycle of the best block at each n, over the peak of 64.
best = {96: 62.24, 100: 46.73, 480: 55.65, 500: 50.77, 960: 63.03, 1000: 60.27}
check('lowest share of peak', min(best.values()) / 64, 0.73)
check('highest share of peak', max(best.values()) / 64, 0.98)
# K4's rule against #4336's plan: 1 M cycles is 1.2% to 2.5% of 120 to 245 M instructions at 3 an instruction a cycle.
check('1 M of the plan, low', 1.0 / (245 / 3.0), 0.0122)
check('1 M of the plan, high', 1.0 / (120 / 3.0), 0.025)
# wavefront-m1-2026-12-12: C1 with one function (C1-Q) over four at once (C1-T4), cycles a token, five corpora.
pairs = [(44.16, 31.52), (43.82, 29.07), (42.78, 32.65), (36.60, 27.50), (40.67, 31.01)]
check('four streams, least gain', min(q / t for q, t in pairs), 1.31)
check('four streams, most gain', max(q / t for q, t in pairs), 1.51)
# Mispredicts a body token on sqlite3.c: M0's FUNC_BODY stage, and M1's B3 + B3b + C1-T4 + (C2+C3 a record).
check('mispredicts a token, today', 477.4e3 / 549647, 0.87)
check('mispredicts a token, M1', 0.1742 + 0.0002 + 0.0739 + 0.0377 * 299705 / 541408, 0.27)
if failed:
    print('\n'.join(failed))
    sys.exit(1)
print('every figure recomputes')
