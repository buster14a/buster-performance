# buster#6343: -include failures and token lines (#6303, #6190)

Head bfa05b675 over base 717997137 on the 9700X, `wf_bench --sweep`, corpora sqlite3, shell, lua33, musl1336 and ctest220.

- `cc/`: buster-wf-cc, over the 1% gate at one placement (lua33 p0, 1.0110).
- `opt/`: buster-wf-opt -O2, within the gate (slowest 1.0064).
