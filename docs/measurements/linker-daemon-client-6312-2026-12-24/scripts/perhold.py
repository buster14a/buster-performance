# perhold.py RESULTS: stats.py's tables for each of the two holds alone.
import os, re, shutil, subprocess, sys, tempfile
stats = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'stats.py')
for h in 'cd':
    d = tempfile.mkdtemp()
    for n in os.listdir(sys.argv[1]):
        if re.fullmatch(r'(warm|whole)-%s(-\w+)?' % h, n):
            shutil.copytree(os.path.join(sys.argv[1], n), os.path.join(d, n))
    print('## Hold', h, '\n')
    print(subprocess.run([sys.executable, stats, d], capture_output=True, text=True, check=True).stdout)
    shutil.rmtree(d)
