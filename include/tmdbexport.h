#ifndef TMDB_EXPORT_H
#define TMDB_EXPORT_H
//---------------------------------------------------------------------------------------------------------------------

#if defined(TMDB_STATIC_DEFINE)
    #define TMDB_API
#elif defined(_WIN32) || defined(__CYGWIN__)
    #if defined(TMDB_BUILDING_SHARED)
        #define TMDB_API __declspec(dllexport)
    #else
        #define TMDB_API __declspec(dllimport)
    #endif
#elif defined(__GNUC__) && __GNUC__ >= 4
    #define TMDB_API __attribute__((visibility("default")))
#else
    #define TMDB_API
#endif

//---------------------------------------------------------------------------------------------------------------------
#endif
