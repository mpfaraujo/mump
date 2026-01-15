/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: main.h
 *  Usage: Basic program structures header file
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef MAIN_H
#define MAIN_H

/* Constants ________________________________________________________________ */
/* Sun state for weather_data */
#define SUN_DARK	0
#define SUN_RISE	1
#define SUN_LIGHT	2
#define SUN_SET		3

/* Sky conditions for weather_data */
#define SKY_CLOUDLESS	0
#define SKY_CLOUDY	1
#define SKY_RAINING	2
#define SKY_LIGHTNING	3

/* Macros ___________________________________________________________________ */
#define VERSION_MAJOR		((MUD_VERSION >> 16) & 0xFF)
#define VERSION_MINOR		((MUD_VERSION >> 8) & 0xFF)
#define VERSION_REVISION	(MUD_VERSION & 0xFF)

/* Enums ____________________________________________________________________ */
typedef enum mudport_t {
  port_telnet,
  port_secure
} mudport_t;

/* Structures _______________________________________________________________ */
struct portinfo {
  SLIST_LINK(struct portinfo);	/* Linked list				 */
  unsigned short port;		/* Port to listen			 */
};

struct weather_data {
  int pressure;			/* How is the pressure ( Mb )		 */
  int change;			/* How fast and what way does it change. */
  int sky;			/* How is the sky.			 */
  int sunlight;			/* And how much sun.			 */
};

struct time_info_data {
  short hours, day, month, year;
};

struct mud_info {
  /* Basic MUD information */
  char *name;			/* MUD short name			 */
  char *title;			/* MUD long name			 */
  char *host;			/* Name of the host running this mud	 */
  char *mail;			/* E-mail address of this server	 */
  char *admin_mail;		/* Return path for messages sent	 */
  char *reply_mail;		/* Reply e-mail address of msgs sent	 */

  /* Network related information */
  char *eth_addr;		/* IP Address of the interface to bind	 */
  LIST_HEADER(struct portinfo) ports;	/* Port list			 */
  struct portinfo *dflt_port;	/* Default game port			 */
  int pshift;			/* Port shift				 */

  /* Boot information */
  char *libdir;			/* Lib directory			 */
  char *output;			/* Output log file			 */

  /* Game play options */
  struct {
    level_t login;		/* Level to login (wizlock)		 */
    level_t shout;		/* Level to use shout, gossip, etc	 */
    level_t color;		/* Level to use colors			 */
    level_t drop_gold;		/* Level to drop gold			 */
    level_t mail;		/* Level to send mudmails		 */
    level_t recall;		/* Max level to use recall command	 */
  } level;

  struct {
    unsigned use_abbrevs:1;	/* Allow abbrevs to be used		 */
    unsigned use_autoansi:1;	/* Check if clients are ANSI cappable	 */
    unsigned slow_ns:1;		/* Slow nameserver, no NS resolutions	 */
    unsigned load_inv:1;	/* Objects loaded with load goes to inv	 */
    unsigned dump_dts:1;	/* Items on DTs are junked		 */
    unsigned track_doors:1;	/* Track through doors			 */
    unsigned def_siteok:1;	/* Set SITEOK flag to everyone		 */
    unsigned need_approve:1;	/* Approval needed to create new plr	 */
    unsigned crypt_md5:1;	/* Use MD5 encryption when available	 */
  } opt;

  struct {
    unsigned wtmp:1;		/* Use WTMP system			 */
    unsigned unrestrict:1;	/* System is unrestricted		 */
  } sys;

  struct {
    room_vnum mortal;		/* Mortal start room (SHOULD EXIST)	 */
    room_vnum newbie;		/* Newbie start room			 */
    room_vnum immort;		/* Immortal start room			 */
    room_vnum frozen;		/* Frozen start room			 */
    room_vnum dead;		/* Dead start room			 */
    room_vnum jail_exit;	/* Jail exit room			 */
  } virt_room;

#if 0
  struct {
    Room *mortal;		/* Mortal start room (SHOULD EXIST)	 */
    Room *newbie;		/* Newbie start room			 */
    Room *immort;		/* Immortal start room			 */
    Room *frozen;		/* Frozen start room			 */
    Room *dead;			/* Dead start room			 */
    Room *jail_exit;		/* Jail exit room			 */
  } room;
#endif

  struct time_info_data time;	/* Game time				 */
  struct weather_data weather;	/* Game weather				 */

  lh_Txt_t plugins_to_load;
};

struct task_schedule {
  SLIST_LINK(struct task_schedule);
  time_t time;
  const char *name;
  void (*func)(TSCHEDPRT);
};

/* Global variables _________________________________________________________ */
#ifndef MAIN_C
extern const char *proc_name;
extern struct mud_info mud;
extern time_t boot_time;
extern int scheck;
extern int no_specials;
extern int max_players;
extern int circle_shutdown;
extern int circle_reboot;
extern int tics;
extern struct timeval null_time;
extern vmReturn vmerr;
extern char buf[MAX_STRING_LENGTH];
extern char buf1[MAX_STRING_LENGTH];
extern char buf2[MAX_STRING_LENGTH];
extern char arg[MAX_STRING_LENGTH];
# ifdef USE_GLOBAL_DEBUG
extern char debug[MAX_STRING_LENGTH];
# endif
#endif

/* Function prototypes ______________________________________________________ */
void schedule_task(time_t, const char *, void (*)(TSCHEDPRT));
void unschedule_task(void (*)(TSCHEDPRT));

#endif /* MAIN_H */
