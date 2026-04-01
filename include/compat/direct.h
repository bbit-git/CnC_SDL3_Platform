/* Stub for MSVC <direct.h> — directory functions */
#pragma once
#ifdef _WIN32
#include_next <direct.h>   /* MinGW provides _mkdir, _getcwd natively */
#else
#include <sys/stat.h>
#include <unistd.h>
inline int _mkdir(const char* path) { return mkdir(path, 0755); }
inline char* _getcwd(char* buf, int size) { return getcwd(buf, (size_t)size); }
#endif
