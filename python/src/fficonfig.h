/* fficonfig.h: libffi for Windows on ARM, built by clang */
#define HAVE_ALLOCA 1
#define HAVE_MEMCPY 1
#define STDC_HEADERS 1
#define FFI_NO_RAW_API 1
#define HAVE_HIDDEN_VISIBILITY_ATTRIBUTE 0
#ifdef LIBFFI_ASM
#define FFI_HIDDEN(name)
#else
#define FFI_HIDDEN
#endif
