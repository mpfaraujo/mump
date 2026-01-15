/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: log.h
 *  Usage: prototypes for logging functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef LOG_H
#define LOG_H

#include "levels.h"


/* Defines __________________________________________________________________ */
#define slog(fmt...)	log(logFile, 0, fmt)
#define flog(f, lev, fmt...)	({ \
  log(f, lev, "In %s:%d: (function %s)", __FILE__, __LINE__, __FUNCTION__);  \
  log(f, lev, "  " fmt);						     \
})

/* Enums ____________________________________________________________________ */
typedef
enum logFlags {
  logBrf =	0x0001,		/* Send to online gods - brief level	 */
  logNrm =	0x0002,		/* Send to online gods - normal level	 */
  logCmp =	0x0003,		/* Send to online gods - complete level	 */
  log_LevelM =	0x000F,

  logWarn =	0x0010,		/* Warnings				 */
  logError =	0x0020,		/* System errors			 */
  logDebug =	0x0030,		/* Debug messages			 */
  log_TypeM =	0x00F0,

  logFile =	0x0100,		/* Store into file			 */
  logNoTS =	0x0200		/* No timestamp				 */
}
logFlags;

/* Function prototypes ______________________________________________________ */
void logprefix(const char *);
void logtimestamp(const char *);
void syslog(logFlags, level_t, const char *);
void logv(logFlags, level_t, const char *, va_list);
void log(logFlags, level_t, const char *, ...)
  __attribute__ ((format (printf, 3, 4)));
void error(const char *format, ...)
  __attribute__ ((format (printf, 1, 2)));
void bxlog(const char *);
void bxlog_f(const char *);
void hexdump(const char *, size_t);

#endif	/* LOG_H */
