#ifndef DLL_H
#define DLL_H
#include <stdint.h>
typedef double ieee64_t;

// standard types used by interface
// - research if this was change from prior versions as in 64 bit platform integer_t should not be an int?
typedef int32_t integer_t;
typedef ieee64_t number_t;
typedef const char *string_t;
#define INAN (-0x7FFFFFFF - 1)

#ifdef _MSC_VER
#include <windows.h>
#define DLL_EXPORT __declspec(dllexport)
#define DLL_LOCAL
#ifdef PASCAL_CALLS
#define CALL_TYPE _stdcall
#elif C_CALLS
#define CALL_TYPE _cdecl
#elif DEFAULT_CALLS
#define CALL_TYPE 
#else
#define CALL_TYPE _stdcall
#endif
#else // linux
typedef void *HANDLE;
#ifdef PASCAL_CALLS
#define CALL_TYPE __attribute((_stdcall))
#elif C_CALLS
#define CALL_TYPE __attribute((_cdecl))
#else
#define CALL_TYPE 
#endif
#define DLL_EXPORT __attribute__((visibility("default")))
#define DLL_LOCAL  __attribute__((visibility("hidden")))
typedef bool BOOL;
#endif
#endif
