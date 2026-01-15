/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: stats.c
 *  Usage: (PLUGIN) Functions for recording statistics about game
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "character.h"
#include "player.h"
#include "socket.h"

PLUGIN_HANDLE("stats");
PLUGIN_NAME("Sistema de estatísticas");

/*
 * Supported environment:
 *	LOGSIZE:	How many entries to remember.
 *	INTERVAL:	Log rotation interval (in seconds).
 */


/* Constants ________________________________________________________________ */
#ifdef USE_THOUSANDS_SEP
#define TH "'"
#else
#define TH
#endif


/* Structures _______________________________________________________________ */
struct byte_count_data {
  unsigned long long sent, received;
};

typedef struct {
  time_t started;
  unsigned long long bsent;
  unsigned long long brcvd;
  unsigned int maxplr;
  unsigned int maxplrt;
  unsigned int numplr;
  unsigned int pcdeath;
  unsigned int npcdeath;
} ss_data;


/* Local function prototypes ________________________________________________ */
static show_command_func show_stats;
static void zero(ss_data *ss_log);
static void schedule_next_rotate(void);
static void ss_write_counter(long unsigned);
static void ss_read_counter(long unsigned);
static void ss_misc_counter(TSCHEDPRT);
static void ss_rotate_records(TSCHEDPRT);


/* Local variables __________________________________________________________ */
static void (*saved_socket_read_counter)(unsigned long) = NULL;
static void (*saved_socket_write_counter)(unsigned long) = NULL;

static int log_size = 48;
static int log_interval = SECS_PER_REAL_HOUR;

int num_plrs = 0, num_plrs_tot = 0;
ss_data *ss_log;
ss_data ss_total;


/* Functions ________________________________________________________________ */
static void zero(ss_data *item) {
  item->started = 0;
  item->bsent = 0;
  item->brcvd = 0;
  item->maxplr = 0;
  item->maxplrt = 0;
  item->numplr = 0;
  item->pcdeath = 0;
  item->npcdeath = 0;
}

static void schedule_next_rotate(void) {
  static const char *sch_name = "Estatísticas: rotação dos registros.";
  time_t tm;

  /* BANZAI! */
  tm = time(NULL) % log_interval;
  tm = log_interval - tm;
  if (tm < log_interval / 10)
    tm += log_interval;

  schedule_task(tm, sch_name, ss_rotate_records);
}

static void schedule_next_count(void) {
  static const char *sch_name = "Estatísticas: contagem.";
  time_t tm;

  /* BANZAI! */
  tm = time(NULL) % SECS_PER_REAL_MIN;
  tm = SECS_PER_REAL_MIN - tm;
  if (tm < 5)
    tm += SECS_PER_REAL_MIN;

  schedule_task(tm, sch_name, ss_misc_counter);
}

int plugin_load(void) {
  int i;
  char *s;

  if ((s = GET_ENV("LOGSIZE"))) {
    log_size = atoi(s);
    if (log_size < 2 || log_size > 100) {
      pl_log(logError, 0, "%s: Invalid LOGSIZE.", plugin_handle);
      return (1);
    }
  }

  if ((s = GET_ENV("INTERVAL"))) {
    log_interval = atoi(s);
    if (log_interval < SECS_PER_REAL_MIN || log_interval > 24 * SECS_PER_REAL_HOUR) {
      pl_log(logError, 0, "%s: Invalid INTERVAL.", plugin_handle);
      return (1);
    }
  }

  /* Alloc and reset record table */
  ss_log = malloc(log_size * sizeof(ss_data));

  for (i = 0; i < log_size; i++)
    zero(&ss_log[i]);

  ss_total.started = ss_log[0].started = time(NULL);

  /* Instal socket byte counters */
  saved_socket_read_counter = socket_read_counter;
  saved_socket_write_counter = socket_write_counter;
  socket_read_counter = ss_read_counter;
  socket_write_counter = ss_write_counter;

  /* Schedule tasks */
  schedule_next_rotate();
  schedule_next_count();

  /* Register commands */
  register_show_command("stats", LVL_GOD, show_stats);

  return (0);
}

int plugin_unload(void) {
  /* Uninstall socket byte counters */
  if (socket_read_counter != ss_read_counter ||
      socket_write_counter != ss_write_counter) {
    pl_log(logError, 0, "%s: Byte-counter pointers was stolen!", plugin_name);
    pl_log(logError, 0, "%s: Remove above modules first.", plugin_name);
    return (1);
  }

  socket_read_counter = saved_socket_read_counter;
  socket_write_counter = saved_socket_write_counter;

  /* Free record table */
  free(ss_log);

  /* Unschedule tasks */
  unschedule_task(ss_rotate_records);
  unschedule_task(ss_misc_counter);

  /* Unregister commands */
  unregister_show_command(show_stats);

  return (0);
}

void on_pc_death(Character *ch) {
  ss_total.pcdeath++;
  ss_log[0].pcdeath++;
}

void on_npc_death(Character *ch) {
  ss_total.npcdeath++;
  ss_log[0].npcdeath++;
}

int on_player_login(Character *ch) {
  if (GET_LEVEL(ch) > LVL_GRIMM)
    return (0);

  ss_total.numplr++;
  ss_log[0].numplr++;
  return (0);
}

void get_byte_count(struct byte_count_data *data) {
  data->sent = ss_total.bsent;
  data->received = ss_total.brcvd;
}


static void ss_read_counter(long unsigned bytes) {
  /* 20 bytes of IPv4 header plus 20 bytes of TCP header, per packet */
  bytes += 40;

  ss_total.brcvd += bytes;
  ss_log[0].brcvd += bytes;

  if (saved_socket_read_counter)
    (*saved_socket_read_counter)(bytes);
}

static void ss_write_counter(long unsigned bytes) {
  /* 20 bytes of IPv4 header plus 20 bytes of TCP header, per packet */
  bytes += 40;

  ss_total.bsent += bytes;
  ss_log[0].bsent += bytes;

  if (saved_socket_write_counter)
    (*saved_socket_write_counter)(bytes);
}

static void ss_misc_counter(TSCHEDPRT) {
  Descriptor *d;

  num_plrs = 0; num_plrs_tot = 0;

  SLIST_FOR(descriptor_list, d)
    if (d->character && STATE(d) == CON_PLAYING) {
      num_plrs_tot++;
      if (IS_PC(d->character) && GET_LEVEL(d->character) <= LVL_GRIMM)
	num_plrs++;
    }

  if (ss_total.maxplr < num_plrs)
    ss_total.maxplr = num_plrs;
  if (ss_log[0].maxplr < num_plrs)
    ss_log[0].maxplr = num_plrs;
  if (ss_total.maxplrt < num_plrs_tot)
    ss_total.maxplrt = num_plrs_tot;
  if (ss_log[0].maxplrt < num_plrs_tot)
    ss_log[0].maxplrt = num_plrs_tot;

  schedule_next_count();
}

static void ss_rotate_records(TSCHEDPRT) {
  int i;

  for (i = log_size - 1; i > 0; i--)
    ss_log[i] = ss_log[i - 1];

  zero(&ss_log[0]);
  ss_log[0].started = time(NULL);

  schedule_next_rotate();
}


/*
 * SHOW STATS command
 */
static vmReturn show_stats(SHOWPRT) {
  char *tmstr, bsent[64], brcvd[64];
  int i;

  void print_stats(char *buf, ss_data *data) {
    strcpy(bsent, abbr_num(data->bsent));
    strcpy(brcvd, abbr_num(data->brcvd));

    if (GET_LEVEL(ch) == LVL_IMPL)
      sprintf(buf, "%-5s  %-5s  %5d  %5d  %5d  %5d  %5d\r\n",
	      bsent, brcvd, data->maxplr, data->maxplrt, data->numplr,
	      data->pcdeath, data->npcdeath);
    else
      sprintf(buf, "%-5s  %-5s  %5d  %5d  %5d  %5d\r\n",
	      bsent, brcvd, data->maxplr, data->numplr, data->pcdeath,
	      data->npcdeath);
  }

  vmStrCpy(str, "&+WTotal:&+n\r\n");

  sprintf(buf, "  Bytes enviados:  %" TH "20llu\r\n", ss_total.bsent);
  vmStrCat(str, buf);

  sprintf(buf, "  Bytes recebidos: %" TH "20llu\r\n", ss_total.brcvd);
  vmStrCat(str, buf);

  if (GET_LEVEL(ch) == LVL_IMPL)
    sprintf(buf, "  Jogadores: %5d simultâneos, (%d normal), %5d logins\r\n",
	    ss_total.maxplrt, ss_total.maxplr, ss_total.numplr);
  else
    sprintf(buf, "  Jogadores: %5d simultâneos, %5d logins\r\n",
	    ss_total.maxplr, ss_total.numplr);

  vmStrCat(str, buf);

  sprintf(buf, "  Mortes:    %5d PCs, %5d NPCs\r\n",
	  ss_total.pcdeath, ss_total.npcdeath);
  vmStrCat(str, buf);

  vmStrCat(str, "\r\n");

  sprintf(buf, "&+W%-6s %-15s :: ", "Índice", "Hora de início");
  if (GET_LEVEL(ch) == LVL_IMPL)
    sprintf(END_OF(buf), "%-5s  %-5s  %-5s  %-5s  %-5s  %-5s  %-5s&+n\r\n",
	    "BSent", "BRcvd", "NrPlr", "MxPlr", "Login", "M.PC", "M.NPC");
  else
    sprintf(END_OF(buf), "%-5s  %-5s  %-5s  %-5s  %-5s  %-5s&+n\r\n",
	    "BSent", "BRcvd", "MxPlr", "Login", "M.PC", "M.NPC");
  vmStrCat(str, buf);

  for (i = log_size - 1; i > 0; i--) {
    if (ss_log[i].started == 0)
      continue;

    tmstr = asctime(localtime(&ss_log[i].started)) + 4;
    tmstr[strlen(tmstr) - 1] = '\0';

    sprintf(buf, "&g%5d&n: %-15.15s ::  ", i, tmstr);
    print_stats(END_OF(buf), &ss_log[i]);
    vmStrCat(str, buf);
  }

  vmStrCat(str, "\r\n");

  tmstr = asctime(localtime(&ss_log[0].started)) + 4;
  tmstr[strlen(tmstr) - 1] = '\0';

  sprintf(buf, "&g%5s&n: %-15.15s ::  ", "Atual", tmstr);
  print_stats(END_OF(buf), &ss_log[0]);
  vmStrCat(str, buf);

  return (vmOK);
}
