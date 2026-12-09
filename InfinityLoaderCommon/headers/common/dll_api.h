
#pragma once

#ifdef _WIN32
#define IMPORT __declspec(dllimport)
#define EXTERN_IMPORT extern __declspec(dllimport)
#define EXTERN_C_IMPORT extern "C" __declspec(dllimport)
#define EXPORT __declspec(dllexport)
#define EXTERN_EXPORT extern __declspec(dllexport)
#define EXTERN_C_EXPORT extern "C" __declspec(dllexport)
#else
#include "platform_linux.h"
// Imports too: a hidden declaration of a symbol defined in another .so doesn't link.
#define IMPORT __attribute__((visibility("default")))
#define EXTERN_IMPORT extern IMPORT
#define EXTERN_C_IMPORT extern "C" IMPORT
#define EXPORT IMPORT
#define EXTERN_EXPORT extern EXPORT
#define EXTERN_C_EXPORT extern "C" EXPORT
#endif

#ifdef _WIN64
#define EXTERN_C_SYMBOL(sym) #sym
#else
#define EXTERN_C_SYMBOL(sym) "_"#sym
#endif
