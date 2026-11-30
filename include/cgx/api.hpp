#ifndef CGX_API_HPP
#define CGX_API_HPP

#ifdef CGX_STATIC
    #define CGX_API
#elif defined(_WIN32) || defined(__CYGWIN__)
    #ifdef CGX_BUILD_SHARED
        #define CGX_API __declspec(dllexport)
    #elifdef CGX_SHARED
        #define CGX_API __declspec(dllimport)
    #else
        #error "Define CGX_STATIC, CGX_BUILD_SHARED or CGX_SHARED."
    #endif
#elif defined(__GNUC__) || defined(__clang__)
    #define CGX_API __attribute__((visibility("default")))
#else
    #define CGX_API
#endif

#endif
