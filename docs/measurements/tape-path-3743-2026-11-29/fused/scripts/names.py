# names.py: the names of sqlite3.c's token stream in order, one a line, for lookbench.c: the identifiers and keywords
# of ../../dispatch/tokstats.py's toks.pkl (clang's -E -P output of the unit, tokenized).
import pickle, sys
toks = pickle.load(open(sys.argv[1] if len(sys.argv) > 1 else 'toks.pkl', 'rb'))
sys.stdout.write('\n'.join(t for k, t in toks if k in ('id', 'kw')) + '\n')
