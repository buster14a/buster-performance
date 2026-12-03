set pagination off
set confirm off
break check_shapes
run
print (unsigned long)&aligned_area % 4096
print (unsigned long)&middle_zero % 1024
print link_at_zero == &sentinel
print (unsigned long)&g0_alias == (unsigned long)&g0
print g0[256]
print high[7]
print preserved_after[6]
print negative.u
print flags_nonzero.c
