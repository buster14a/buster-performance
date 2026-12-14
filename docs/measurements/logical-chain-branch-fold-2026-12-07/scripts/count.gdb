set pagination off
set breakpoint pending on
break check_cfg_branches
break check_cfg_leaf
break check_cfg_try
ignore 1 2000000000
ignore 2 2000000000
ignore 3 2000000000
run
info breakpoints
