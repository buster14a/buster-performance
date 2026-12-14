# diag.py FILE: a diagnostic edit of executable_benchmark.c, for perf runs of one row of the unwind shapes: with
# BUSTER_BENCHMARK_FRAMES=SHAPE,FDES,REPEATS in the environment, --only unwind runs that row alone, each pass's runs
# REPEATS times over.
import sys, re
p = sys.argv[1]; s = open(p).read()
a = s.index('static bool executable_benchmark_frames(ExecutableBenchmarkFrameShape shape, uint32_t fdes)')
b = s.index('\n}\n', a)
body = s[a:b]
n1 = body.count('run < BUSTER_EXECUTABLE_BENCHMARK_RUNS; run += 1'); n2 = body.count('times[run] = ')
assert n1 == 1 and n2 == 1, (n1, n2)
body = body.replace('run < BUSTER_EXECUTABLE_BENCHMARK_RUNS; run += 1', 'run < BUSTER_EXECUTABLE_BENCHMARK_RUNS * executable_benchmark_frame_repeats; run += 1')
body = body.replace('times[run] = ', 'times[run % BUSTER_EXECUTABLE_BENCHMARK_RUNS] = ')
s = s[:a] + 'static uint32_t executable_benchmark_frame_repeats = 1;\n\n' + body + s[b:]
old = '''            for (uint32_t shape = 0; shape < EXECUTABLE_BENCHMARK_FRAMES_SHAPES; shape += 1)
            {
                for (uint32_t size = 0; size < BUSTER_ARRAY_LENGTH(sizes); size += 1)
                {
                    passed = executable_benchmark_frames((ExecutableBenchmarkFrameShape)shape, sizes[size]) && passed;
                }
            }
'''
assert s.count(old) == 1
new = '''            const char* row = getenv("BUSTER_BENCHMARK_FRAMES");
            unsigned row_shape = 0;
            unsigned row_fdes = 0;
            unsigned row_repeats = 0;
            if (row != 0 && sscanf(row, "%u,%u,%u", &row_shape, &row_fdes, &row_repeats) == 3)
            {
                executable_benchmark_frame_repeats = row_repeats;
                passed = executable_benchmark_frames((ExecutableBenchmarkFrameShape)row_shape, row_fdes) && passed;
            }
            else
            {
''' + old + '''            }
'''
s = s.replace(old, new)
open(p, 'w').write(s)
