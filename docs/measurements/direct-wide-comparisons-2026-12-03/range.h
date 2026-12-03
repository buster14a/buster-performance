#ifndef BUSTER_WIDE_MEASUREMENT_RANGE_H
#define BUSTER_WIDE_MEASUREMENT_RANGE_H
typedef unsigned __int128 Wide;
typedef unsigned long Word;
struct Range { Wide first, last; };
struct Query { Wide value; unsigned expected, reserved[3]; };
unsigned find_range(const struct Range *ranges, unsigned count, Wide value);
unsigned count_active(const struct Range *ranges, unsigned count);
#endif
