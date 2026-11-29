#include <a.h>
#include <a.h>
#include "inc2/a.h"
#include <b.h>
#include "inc1/b.h"
#include "inc2/b.h"
#include "inc2/b.h"
#include <c.h>
#include <c.h>
#define HDR <b.h>
#include HDR
#define QHDR "inc2/b.h"
#include QHDR
#define mk(x) <x.h>
#include mk(c)
#if __has_include(<a.h>) && __has_include("inc1/b.h") && !__has_include(<nope.h>)
has
#endif
#ifdef __has_include
defined_has
#endif
#if defined(__has_include) && defined __has_attribute && defined(__FILE__) && !defined(defined_nothing)
all
#endif
