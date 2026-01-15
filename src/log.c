/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: log.c
 *  Usage: Logging functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"

#include "descriptor.h"
#include "player.h"

/* Local variables __________________________________________________________ */
static char *prefix = NULL;
static char *timestamp = NULL;

/* Global variables _________________________________________________________ */
FILE *logfl = NULL;		/* output stream to send log messages	 */

/* Functions ________________________________________________________________ */
void logprefix(const char *txt)
{
  if (prefix)
    free(prefix);

  if (txt)
    prefix = strdup(txt);
  else
    prefix = NULL;
}


void logtimestamp(const char *txt)
{
  if (timestamp)
    free(timestamp);

  if (txt)
    timestamp = strdup(txt);
  else
    timestamp = NULL;
}


void syslog(logFlags flags, level_t level, const char *txt)
{
  Descriptor *d;
  unsigned int tp;

  if (!(flags & log_LevelM) || level == 0)
    return;

  SLIST_FOR(descriptor_list, d) {
    if (STATE(d) != CON_PLAYING || d->character == NULL)
      continue;
    if (IS_NPC(d->character))
      continue;
    if (GET_LEVEL(d->character) < level)
      continue;

    tp = ((CHN_FLAGGED(d->character, CHN_LOG1) ? 1 : 0) +
	  (CHN_FLAGGED(d->character, CHN_LOG2) ? 2 : 0));

    if (tp < (flags & log_LevelM))
      continue;

    ch_printf(d->character, "&g[ %s ]&n\r\n", txt);
  }
}


/*
 * Global logging function.
 * Flags may contain:
 *  - logBrf, logNrm, logCmp:		Send msg to online gods
 *  - logWarn, logError, logDebug:	Type of log msg
 *  - logFile:				Write log to file too
 *  - logNoTS:				Do not timestamp msg on file
 *
 * If none of logBrf, logNrm and logCmp are specified, logFile is implicitly
 * used.  Use of logFile is only necessary if logBrf, logNrm or logCmp is
 * used.
 */
void logv(logFlags flags, level_t level, const char *format, va_list args)
{
  char logbuf[MAX_STRING_LENGTH];
  const char *this_prefix = prefix;

  if (logfl == NULL) {
    error("using log() before stream was initilized!");
    return;
  }
  if (format == NULL) {
    error("log() received a null format!");
    return;
  }

  logbuf[0] = '\0';

  /*
   * Implicit use of logFile if no log level is given.
   */
  if ((flags & log_LevelM) == 0)
    flags |= logFile;

  if (scheck != 2)
    switch (flags & log_TypeM) {
      case logWarn:
	this_prefix = "WARNING";
	break;
      case logError:
	this_prefix = "SYSERR";
	break;
      case logDebug:
	this_prefix = "DEBUG";
	break;
    }

  if (this_prefix)
    sprintf(logbuf, "%s: ", this_prefix);

  vsprintf(END_OF(logbuf), format, args);

  if (flags & logFile) {
    if (!(flags & logNoTS) && timestamp) {
      time_t ct;
      char tmstr[64];

      ct = time(0);
      strftime(tmstr, 64, timestamp, localtime(&ct));
      fprintf(logfl, "%s :: ", tmstr);
    }

    fprintf(logfl, "%s\n", logbuf);
    fflush(logfl);
  }

  syslog(flags, level, logbuf);
}


void log(logFlags flags, level_t level, const char *format, ...)
{
  va_list args;

  va_start(args, format);
  logv(flags, level, format, args);
  va_end(args);
}


void error(const char *format, ...)
{
  va_list args;
  char logbuf[MAX_STRING_LENGTH];

  va_start(args, format);
  vsprintf(logbuf, format, args);
  va_end(args);

  fprintf(stderr, "%s: %s\n", proc_name, logbuf);
  fflush(stderr);
}


/* Helper functions for bxfile logging */
void bxlog(const char *str)
{
  log(logError, 0, "[bx] %s", str);
}

void bxlog_f(const char *str)
{
  error("%s", str);
}


/* Hexdump function */
void hexdump(const char *txt, size_t len)
{
  const int step = 8;

  char dump1[MAX_LINE_LENGTH], dump2[MAX_LINE_LENGTH];
  int p = 0, c = 0;

  *dump1 = *dump2 = '\0';

  while (len) {
    sprintf(dump1 + (3 * p), "%02x ", (int) (unsigned char) *txt);
    if (isprint(*txt))
      dump2[p] = *txt;
    else
      dump2[p] = '.';

    p++; len--; txt++;
    dump1[3*p] = '\0';
    dump2[p] = '\0';

    if (p == step || len == 0) {
      log(logDebug, 0, "%04x: %-24.24s %-8.8s", c, dump1, dump2);
      p = 0; c += step;
    }
  }
}
