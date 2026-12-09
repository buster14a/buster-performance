#define HSTR_(x) #x
#define HSTR(x) HSTR_(x)
static const char version[] = "v" HSTR(VERSION_MAJOR) "." HSTR(VERSION_MINOR);

#define HPICK(a, b, ...) b
#define HCOMMA_1 ,
#define HCAT_(a, b) a##b
#define HCAT(a, b) HCAT_(a, b)
#define HIS__(...) HPICK(__VA_ARGS__, 0)
#define HIS_(c) HIS__(c 1, 0)
#define HIS(x) HIS_(HCAT(HCOMMA_, x))   /* the kernel's IS_ENABLED idiom */
static const int feature_enabled = HIS(FEATURE);
