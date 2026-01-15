/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: signals.c
 *  Usage: Signal handling
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "signals.h"

#include "descriptor.h"
#include "filepath.h"

/* External functions prototypes ____________________________________________ */

/* Functions ________________________________________________________________ */
RETSIGTYPE unrestrict_game(int sig)
{
  log(logBrf | logFile, LVL_GOD, "Received SIGUSR2 - completely unrestricting game (emergent)");
  mud.sys.unrestrict = 1;
}

RETSIGTYPE reap(int sig)
{
  while (waitpid(-1, NULL, WNOHANG) > 0);

  signal(SIGCHLD, reap);
}

RETSIGTYPE checkpointing(int sig)
{
  if (!tics) {
    log(logError, 0, "CHECKPOINT shutdown: tics not updated. (Infinite loop suspected)");
    abort();
  } else
    tics = 0;
}

__attribute__((noreturn))
RETSIGTYPE hupsig(int sig)
{
  if (sig == SIGHUP)
    log(logError, 0, "Received SIGHUP.  Shutting down...");
  else
    log(logError, 0, "Received unknown signal.  Shutting down...");

  remove(LOCK_SERVER);
  exit(EXIT_FAILURE);
}

RETSIGTYPE termsig(int sig)
{
  if (sig == SIGINT)
    log(logBrf | logFile, LVL_GOD, "Received interrupt signal (SIGINT).  Shutting down.");
  else if (sig == SIGTERM)
    log(logBrf | logFile, LVL_GOD, "Received termination signal (SIGTERM).  Shutting down.");
  else
    log(logBrf | logError | logFile, LVL_GRGOD,
	"Received unknown signal.  Shutting down...");

  if (circle_shutdown)
    abort();
  else {
    send_to_all("Encerrando o VitaliaMUD.\r\n");
    circle_shutdown = 1;
  }
}

RETSIGTYPE faultsig(int sig)
{
  if (sig == SIGSEGV)
    log(logError, 0, "Received SIGSEGV.  Shutting down...");
  else
    log(logError, 0, "Received unknown signal.  Shutting down...");

  /*
   * remove(LOCK_SERVER);
   *
   * We leave lockfile removal to the autorun script.
   */

  fflush(NULL);

  if (signal(sig, SIG_DFL) == SIG_ERR)
    abort();
}


void signal_setup(void)
{
  struct itimerval itime;
  struct timeval interval;

  /*
   * user signal 2: unrestrict game.  Used for emergencies if you lock
   * yourself out of the MUD somehow.  (Duh...)
   */
  signal(SIGUSR2, unrestrict_game);

  /*
   * set up the deadlock-protection so that the MUD aborts itself if it gets
   * caught in an infinite loop for more than 1 minute.
   */
  interval.tv_sec = 60;
  interval.tv_usec = 0;
  itime.it_interval = interval;
  itime.it_value = interval;
  setitimer(ITIMER_VIRTUAL, &itime, NULL);
  signal(SIGVTALRM, checkpointing);

  /* just to be on the safe side: */
  signal(SIGHUP, hupsig);
  signal(SIGINT, termsig);
  signal(SIGTERM, termsig);
  signal(SIGSEGV, faultsig);
  signal(SIGCHLD, reap);
  signal(SIGPIPE, SIG_IGN);
  signal(SIGALRM, SIG_IGN);
}
