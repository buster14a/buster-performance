#!/usr/bin/env python3
# fmap.py BUILD ROW:N...: the page faults of one process a file by part of the image, from perf's page-fault tracepoint when it can, else by strace-less ptrace of the maps
import os,sys
