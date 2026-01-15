/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: mrtg.c
 *  Usage: (PLUGIN) MRTG output support
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include <dlfcn.h>

PLUGIN_HANDLE("mrtg");
PLUGIN_NAME("Suporte MRTG");
PLUGIN_DEP("stats");


/* Constants ________________________________________________________________ */
#define FILE_MRTG	"../log/mrtgdata"


/* Local variables __________________________________________________________ */
struct byte_count_data {
  unsigned long long sent, received;
};

struct byte_count_data byte_count;


/* Local function prototypes ________________________________________________ */
static void mrtg_output(TSCHEDPRT);
static void schedule_next_mrtg(void);


/* External _________________________________________________________________ */
static void (*get_byte_count)(struct byte_count_data *) = NULL;
static int *num_plrs = NULL;


/* Functions ________________________________________________________________ */
int plugin_load(void) {
  Plugin *plg;

  SLIST_FOR(loaded_plugins, plg)
    if (!strcmp(plg->handle, "stats")) {
      if ((get_byte_count = dlsym(plg->address, "get_byte_count")) == NULL ||
	  (num_plrs = dlsym(plg->address, "num_plrs")) == NULL) {
	pl_log(logError, 0, "%s: Couldn't resolve required symbols from stats plugin.", plugin_handle);
	return (1);
      }
      break;
    }

  mrtg_output();
  return (0);
}

int plugin_unload(void) {
  unschedule_task(mrtg_output);
  return (0);
}

static void mrtg_output(TSCHEDPRT) {
  FILE *fp;

  if ((fp = fopen(FILE_MRTG, "w")) == NULL) {
    log(logWarn, 0, "Couldn't output mrtg data to '%s': %s",
	FILE_MRTG, strerror(errno));
    log(logWarn, 0, "MRTG statistics system disabled");
    return;
  }

  (*get_byte_count)(&byte_count);

  fprintf(fp, "%lu\n", time(NULL));
  fprintf(fp, "%s:%d %lu\n", mud.host, mud.dflt_port->port, (time(NULL) - boot_time) / 3600);
  fprintf(fp, "dat %llu %llu\n", byte_count.sent, byte_count.received);
  fprintf(fp, "plr %u\n", *num_plrs);
  fclose(fp);

  schedule_next_mrtg();
}

static void schedule_next_mrtg(void) {
  static const char *sch_name = "Atualização MRTG.";
  time_t tm;

  /* BANZAI! */
  tm = time(NULL) % (5 * SECS_PER_REAL_MIN);
  tm = (5 * SECS_PER_REAL_MIN) - tm + 1;
  if (tm < SECS_PER_REAL_MIN)
    tm += (5 * SECS_PER_REAL_MIN);

  schedule_task(tm, sch_name, mrtg_output);
}
