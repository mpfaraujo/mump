/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: debug.c
 *  Usage: (PLUGIN) Debugging utilities
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "character.h"
#include "player.h"
#include "socket.h"

PLUGIN_HANDLE("debug");
PLUGIN_NAME("Utilitários para depuração de erros");

/*
 * Supported environment:
 *	LOGFILE:	Path of the logfile.
 */


/* Constants ________________________________________________________________ */
#define DEFAULT_LOGFILE		"debug.log"


/* Local function prototypes ________________________________________________ */
static void debuglog(const char *format, ...)
  __attribute__((format(printf, 1, 2)));
static void run_stats(void);
static void schedule_next(void);


/* Local variables __________________________________________________________ */
static char logfpath[PATH_MAX] = { 0 };
static FILE *logfile = NULL;


/* Functions ________________________________________________________________ */
int plugin_load(void) {
  char *s;

  if ((s = GET_ENV("LOGFILE")))
    strcpy(logfpath, s);
  else
    strcpy(logfpath, DEFAULT_LOGFILE);

  if ((logfile = fopen(logfpath, "a")) == NULL) {
    pl_log(logError, 0, "Couldn't open debug log file '%s': %s",
	   logfpath, strerror(errno));
    return (1);
  }

  debuglog("DEBUG plugin loaded.");
  run_stats();

  return (0);
}

int plugin_unload(void) {
  debuglog("DEBUG plugin unloaded.");

  unschedule_task(run_stats);

  if (logfile)
    fclose(logfile);

  return (0);
}

int on_player_command(Character *ch, Command *cmd, const char *cmdname, char *line) {
  debuglog("[COMMAND] %s: \"%s%s\"", GET_NAME(ch), cmdname, line);
  return (0);
}

#if 1
void on_player_enter(Character *ch) {
  ch_printf(ch, "\r\n"
	    "&R================================ &WATENÇÃO&R ================================&W\r\n"
	    " O VitaliaMUD está sendo executado no modo 'debug', e todos os comandos\r\n"
	    " digitados estão sendo registrados.\r\n"
	    "&R=========================================================================&n\r\n\n");
}
#endif


static void debuglog(const char *format, ...) {
  time_t ct = time(0);
  char tmstr[64];
  va_list args;

  if (!logfile)
    return;

  va_start(args, format);
  strftime(tmstr, sizeof tmstr, "%b %e %H:%M:%S", localtime(&ct));
  fprintf(logfile, "%s :: ", tmstr);
  vfprintf(logfile, format, args);
  fputs("\n", logfile);
  fflush(logfile);
  va_end(args);
}

static void run_stats(void) {
  int n_ch = 0, n_pc = 0, n_npc = 0;
  Character *ch;

  LIST_FOR(character_list, ch, l_global) {
    n_ch++;
    if (IS_PC(ch))
      n_pc++;
    else
      n_npc++;
  }

  debuglog("[STATS] Chs: %d  PCs: %d  NPCs: %d", n_ch, n_pc, n_npc);
  schedule_next();
}

static void schedule_next(void) {
  static const char *sch_name = "debug: Estatísticas internas";
  static const int interval = 60;
  time_t tm;

  tm = time(NULL) % interval;
  tm = interval - tm;
  schedule_task(tm, sch_name, run_stats);
}
