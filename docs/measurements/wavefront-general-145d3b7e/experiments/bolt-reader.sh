#!/bin/bash
case "$*" in
  *pid,brstack*) cat stack ;;
  *pid,event,addr,ip*) cat addrs ;;
  *--show-mmap-events*) cat maps ;;
  *--show-task-events*) cat tasks ;;
  *) exit 1 ;;
esac
