/* Stub for DOS <conio.h> console I/O */
#pragma once
#ifdef _WIN32
#include_next <conio.h>   /* MinGW provides _kbhit, _getch, _putch natively */
#else
inline int getch(void) { return 0; }
inline int kbhit(void) { return 0; }
#endif
