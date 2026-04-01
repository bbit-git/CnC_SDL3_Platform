/* Stub for MSVC/Watcom <io.h> — file I/O functions */
#pragma once
#ifdef _WIN32
/* On Windows/MinGW include the real io.h first (needed by dirent.h for _finddata_t),
 * then add the POSIX-style aliases that the engine uses. */
#include_next <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#ifndef _open
#define _open  _open
#define _close _close
#define _read  _read
#define _write _write
#define _lseek _lseek
#define _filelength(fd) _filelengthi64(fd)
#define _O_BINARY O_BINARY
#define SH_DENYNO 0
#define SH_DENYWR 0
#endif
#ifndef O_BINARY
#define O_BINARY _O_BINARY
#endif
inline long filelength(int fd) { return (long)_filelengthi64(fd); }
#else
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#ifndef _open
#define _open open
#define _close close
#define _read read
#define _write write
#define _lseek lseek
#define _filelength(fd) ({ struct stat _st; fstat(fd, &_st); _st.st_size; })
#define _O_RDONLY O_RDONLY
#define _O_WRONLY O_WRONLY
#define _O_RDWR O_RDWR
#define _O_CREAT O_CREAT
#define _O_TRUNC O_TRUNC
#define _O_BINARY 0
#define _S_IREAD S_IRUSR
#define _S_IWRITE S_IWUSR
#define O_BINARY 0
#define SH_DENYNO 0
#define SH_DENYWR 0
inline int sopen(const char* path, int flags, int shflag, ...) { (void)shflag; return open(path, flags, 0644); }
inline long filelength(int fd) { struct stat st; fstat(fd, &st); return st.st_size; }
#endif
#endif
