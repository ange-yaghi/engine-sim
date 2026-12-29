#ifndef ATG_ENGINE_SIM_MSVC_COMPAT_H
#define ATG_ENGINE_SIM_MSVC_COMPAT_H

// Force-included into every C++ translation unit on macOS. Provides the small
// set of MSVC extensions that the project and its submodules rely on.

#ifdef __cplusplus

#include <cassert>
#include <cerrno>
#include <cfloat>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#ifndef __forceinline
#define __forceinline inline __attribute__((always_inline))
#endif

#ifndef __int64
#define __int64 long long
#endif

inline int strcpy_s(char *dest, size_t size, const char *src) {
    return strlcpy(dest, src, size) >= size ? ERANGE : 0;
}

inline int strcat_s(char *dest, size_t size, const char *src) {
    return strlcat(dest, src, size) >= size ? ERANGE : 0;
}

__attribute__((format(printf, 3, 4)))
inline int sprintf_s(char *dest, size_t size, const char *format, ...) {
    va_list args;
    va_start(args, format);
    const int n = vsnprintf(dest, size, format, args);
    va_end(args);
    return n;
}

template <size_t N, typename... Args>
inline int sprintf_s(char (&dest)[N], const char *format, Args... args) {
    return snprintf(dest, N, format, args...);
}

inline int fopen_s(FILE **file, const char *path, const char *mode) {
    *file = fopen(path, mode);
    return *file == nullptr ? errno : 0;
}

inline int localtime_s(struct tm *result, const time_t *time) {
    return localtime_r(time, result) == nullptr ? errno : 0;
}

inline void *_aligned_malloc(size_t size, size_t alignment) {
    void *block = nullptr;
    if (alignment < sizeof(void *)) alignment = sizeof(void *);
    return posix_memalign(&block, alignment, size) == 0 ? block : nullptr;
}

inline void _aligned_free(void *block) { free(block); }

#endif /* __cplusplus */

#endif /* ATG_ENGINE_SIM_MSVC_COMPAT_H */
