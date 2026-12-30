#!/usr/bin/env python3
# dirstat.py: which directive lines the units' active text has, and what stands between them. Follows #if by clang -E -dD line markers: active lines only.
import subprocess,os,re,collections,sys
W=os.environ['WF_SCRATCH']
rd=lambda c,e:open(f'{W}/args/{c}.{e}','rb').read()
