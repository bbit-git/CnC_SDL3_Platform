/* Stub for MSVC/Watcom <process.h> */
#pragma once
#ifdef _WIN32
#include_next <process.h>  /* MinGW provides _getpid, _exit etc. natively */
#else
#include <stdlib.h>
#include <unistd.h>
#ifndef _getpid
#define _getpid getpid
#endif
#endif
