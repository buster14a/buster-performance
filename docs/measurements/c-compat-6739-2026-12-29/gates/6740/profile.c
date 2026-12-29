/* Record raw macro values and phase-one behavior without running target code. */
#ifndef __STDC_VERSION__
#define BUSTER_VERSION 0
#else
#define BUSTER_VERSION __STDC_VERSION__
#endif
#ifndef __STDC__
#define BUSTER_STD 0
#else
#define BUSTER_STD __STDC__
#endif
#ifndef __STDC_HOSTED__
#define BUSTER_HOSTED 2
#else
#define BUSTER_HOSTED __STDC_HOSTED__
#endif
#ifdef __STRICT_ANSI__
#define BUSTER_STRICT 1
#else
#define BUSTER_STRICT 0
#endif
#ifdef unix
#define BUSTER_UNIX 1
#else
#define BUSTER_UNIX 0
#endif
#ifdef linux
#define BUSTER_LINUX 1
#else
#define BUSTER_LINUX 0
#endif

unsigned int buster_profile[] = {
    97,
    BUSTER_STD,
    BUSTER_VERSION,
    BUSTER_HOSTED,
    BUSTER_STRICT,
    BUSTER_UNIX,
    BUSTER_LINUX,
    sizeof("??/n"),
    98
};
