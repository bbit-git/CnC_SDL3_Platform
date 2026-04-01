#pragma once
#define _SH_DENYRW 0x10
#define _SH_DENYWR 0x20
#define _SH_DENYRD 0x30
#define _SH_DENYNO 0x40
#ifndef SH_DENYNO
#define SH_DENYNO _SH_DENYNO
#endif
#ifndef SH_DENYWR
#define SH_DENYWR _SH_DENYWR
#endif
