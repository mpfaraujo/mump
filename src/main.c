/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: main.c
 *  Usage: Main program file
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define MAIN_C
#include "common.h"
#include "socket.h"
#include "descriptor.h"
#include "player.h"
#include "object.h"
#include "zone.h"
#include "room.h"
#include "house.h"
#include "boards.h"
#include "clan.h"
#include "ban.h"
#include "editor.h"

#include "signals.h"
#include "db.h"
#include "handler.h"
#include "alias.h"
#include "interpreter.h"
#include "mail.h"
#include "color.h"
#include "weather.h"
#include "spells.h"
#include "plugin.h"

/* Constants ________________________________________________________________ */
#define MAGIC_NUMBER	(0x06)	/* Arbitrary number that won't be in a string */

/* Macros ___________________________________________________________________ */
#define DFLT_PORT	4000
#define DFLT_DATADIR	"lib"

#define plant_magic(x)	(x)[sizeof(x) - 1] = MAGIC_NUMBER
#define test_magic(x)	((x)[sizeof(x) - 1])

/* Global constants _________________________________________________________ */
const char *proc_name;

/* Global variables _________________________________________________________ */
struct mud_info mud;		/* server info and config		 */
time_t boot_time = 0;		/* time of mud boot			 */
int scheck = 0;			/* for syntax checking mode		 */
int no_specials = 0;		/* suppress assgn of special routines	 */
int max_players = 0;		/* max descriptors available		 */
int circle_shutdown = 0;	/* clean shutdown			 */
int circle_reboot = 0;		/* reboot the game after a shutdown	 */
int tics = 0;			/* for extern checkpointing		 */
struct timeval null_time;	/* zero-valued time structure		 */
vmReturn vmerr = vmOK;		/* global error indicator		 */

/* Global buffering system __________________________________________________ */
char buf[MAX_STRING_LENGTH];
char buf1[MAX_STRING_LENGTH];
char buf2[MAX_STRING_LENGTH];
char arg[MAX_STRING_LENGTH];
#ifdef USE_GLOBAL_DEBUG
char debug[MAX_STRING_LENGTH];
#endif

/* Local variables __________________________________________________________ */
static const char *cmd_usage =
  "Usage: %s [-hcmqs] [-o <file>] [-d <dir>] <cfgfile> [<port-shift>]\n";
static const char *cmd_help =
  "  -h             display this help and exit\n"
  "  -c             do syntax check on world files only\n"
  "  -m             start in mini-mud mode\n"
  "  -s             suppress special procedure assignments\n"
  "  -o <file>      write log to <file> instead of stdout\n"
  "  -d <dir>       specify diferent library directory\n";
static LIST_HEADER(TaskSched) tasks;
static time_t next_task = 0;

/* Local function prototypes ________________________________________________ */
static vmReturn read_config(const char *fn);
static pid_t create_lockfile(const char *fpath);
#ifdef PLUGIN_SUPPORT
static void load_default_plugins(void);
#endif
static void init_game(void);
static void end_game(void);
static int get_max_players(void);
static void game_loop(void);
static void heartbeat(int pulse);
static void record_usage(void);
static void sanity_check(void);
static void circle_sleep(struct timeval *timeout);
static void compensate_time(int cmp);
static void run_schedules(void);

/* External variable prototypes _____________________________________________ */
extern int max_playing;
extern int auto_save;
extern int autosave_time;
extern int extractions_pending;
extern FILE *logfl;

/* External function prototypes _____________________________________________ */
void build_command_tables(void);
void build_ascii_tr_table(void);
vmReturn txtCheckAll(void);
vmReturn txtUnLoadAll(void);
void unseize(Character * ch);
void mobile_activity(void);
void show_string(Descriptor *d, char *input);
void perform_violence(void);
void mag_assign_spells(void);

/* Functions ________________________________________________________________ */
/*
 * Startup function
 */
int main(int argc, char **argv)
{
  int c;
  char *dir = NULL, *cfgfile;

#ifdef USE_MCHECK
  /* start memory tracing */
  mtrace();
#endif

  memset(&mud, 0, sizeof(mud));

  /*
   * Define process name.
   */
  if ((proc_name = strrchr(argv[0], '/')))
    proc_name++;
  else
    proc_name = argv[0];

  /*
   * Parse command-line arguments
   */
  while ((c = getopt(argc, argv, "hc::mso:d:")) != -1)
    switch (c) {
      case 'h':
	printf(cmd_usage, argv[0]);
	printf(cmd_help);
	exit(EXIT_SUCCESS);
      case 'c':
	if (optarg) {
	  if (!strcmp(optarg, "std")) {
	    error("Std syntax check mode enabled.");
	    scheck = 2;
	  } else {
	    error("Unknown syntax check mode: '%s'", optarg);
	    exit(EXIT_FAILURE);
	  }
	} else {
	  scheck = 1;
	  error("Syntax check mode enabled.");
	}
	break;
      case 'm':
	mini_mud = 1;
	error("Running in minimized mode and with no rent check.");
	break;
      case 's':
	no_specials = 1;
	error("Suppressing assignment of special routines.");
	break;
      case 'o':
	if ((logfl = fopen(optarg, "w")) == NULL) {
	  error("%s: %s", optarg, strerror(errno));
	  exit(EXIT_FAILURE);
	}
	break;
      case 'd':
	dir = optarg;
	break;
      default:
	fprintf(stderr, cmd_usage, argv[0]);
	fprintf(stderr, "Try '%s -h' for more information.\n", argv[0]);
	exit(EXIT_FAILURE);
    }

  argc -= optind;
  argv += optind;

  if (argc >= 1)
    cfgfile = argv[0];
  else
    cfgfile = "vitalia.cfg";

  if (argc >= 2)
    mud.pshift = atoi(argv[1]);
  else
    mud.pshift = 0;

  /*
   * Reset system state.
   */
  mud.sys.wtmp = 1;
  mud.sys.unrestrict = 0;

  /*
   * Adjust environment (round 1)
   */
  getcwd(buf, PATH_MAX);
  setenv("VITALIA", buf, 1);
  sprintf(buf1, "%s/bin:%s", buf, getenv("PATH"));
  setenv("PATH", buf1, 1);

  /*
   * Read configuration file
   */
  if (read_config(cfgfile) != vmOK) {
    error("Error reading configuration file, aborting.");
    exit(EXIT_FAILURE);
  }

  /*
   * Log file
   */
  if (logfl == NULL) {
    if (mud.output == NULL)
      logfl = stdout;
    else if ((logfl = fopen(mud.output, "w")) == NULL) {
      error("%s: %s", mud.output, strerror(errno));
      exit(EXIT_FAILURE);
    }
  }

  /*
   * Data directory
   */
  if (dir == NULL) {
    if (mud.libdir == NULL)
      dir = DFLT_DATADIR;
    else
      dir = mud.libdir;
  }

  if (chdir(dir) < 0) {
    error("can't change to data directory '%s': %s", dir, strerror(errno));
    exit(EXIT_FAILURE);
  }

  /*
   * Adjust environment (round 2)
   */
  getcwd(buf, PATH_MAX);
  setenv("VITALIA_LIB", buf, 1);

  /*
   * Sintax check world files if -s option is used.
   */
  if (scheck) {
    logtimestamp(NULL);
    mag_assign_spells();
#ifdef PLUGIN_SUPPORT
    load_default_plugins();
#endif
    if (scheck == 1)
      logprefix("SCHECK");
    boot_world();
#ifdef USE_MCHECK
    destroy_world();
    muntrace();
    abort();		/* abort() to produce a core dump */
#endif
    slog("Done.");
    return (EXIT_SUCCESS);
  }

  /*
   * We need exclusive access to data directory.
   * Create and handle a lockfile for the MUD.
   */
  if (create_lockfile(LOCK_SERVER) != 0)
    exit(EXIT_FAILURE);

  /*
   * Variable inits
   */
  INIT_LIST_HEADER(lsock_list);
  plant_magic(buf);
  plant_magic(buf1);
  plant_magic(buf2);
  plant_magic(arg);

  /*
   * Log banner
   */
  log(logNoTS, 0, "------------------------------------------------------------------------------");
  log(logNoTS, 0, "    VitaliaMUD %d.%d.%d booting...", VERSION_MAJOR, VERSION_MINOR, VERSION_REVISION);
  log(logNoTS, 0, "    VitaliaMUD is Copyright (C) 2000-2002 - Juliano Ravasi Ferraz");
  log(logNoTS, 0, "------------------------------------------------------------------------------");
  log(logNoTS, 0, "    %s - %s", mud.name, mud.title);
  log(logNoTS, 0, "------------------------------------------------------------------------------");

  logtimestamp("%b %e %H:%M:%S");

  init_game();
  game_loop();
  end_game();

#ifdef USE_MCHECK
  /* end memory tracing */
  slog("Cleaning up...");
  destroy_db();
  muntrace();
  abort();		/* abort() to produce a core dump */
#endif

  if (circle_reboot) {
    slog("Rebooting.");
    exit(52);			/* what's so great about HHGTTG, anyhow? */
  }

  slog("Normal termination of game.");
  return (EXIT_SUCCESS);
}


/*
 * Read configuration from configuration file, and sets up the mud.
 */
static vmReturn read_config(const char *fn)
{
  bxParser *bx;
  bxBlock *root, *blk;
  bxEntry *ent = NULL;
  struct portinfo *port;
  int i;

  bx = bx_init_parser();
  bx_set_error_function(bx, bxlog_f);
  bx_define_name(bx, "VER_MAJOR", VERSION_MAJOR);
  bx_define_name(bx, "VER_MINOR", VERSION_MINOR);
  bx_define_name(bx, "MINI", mini_mud);
  bx_define_name(bx, "SCHECK", scheck);

  if (bx_parse_file(bx, fn) != BX_OK) {
    bx_destroy_parser(bx);
    return (vmError);
  }

  root = bx_get_root_block(bx);
  if (!(ent = bx_get_entry(root, "name", NULL)) ||
      bx_parse_entry(ent, "s", &mud.name) < 1) {
    error("%s: Invalid or unexistent 'name' entry.", fn);
    goto err;
  }

  if (!(ent = bx_get_entry(root, "title", NULL)) ||
      bx_parse_entry(ent, "s", &mud.title) < 1) {
    error("%s: Invalid or unexistent 'title' entry.", fn);
    goto err;
  }

  if (!(ent = bx_get_entry(root, "host", NULL)) ||
      bx_parse_entry(ent, "s", &mud.host) < 1) {
    error("%s: Invalid or unexistent 'host' entry.", fn);
    goto err;
  }

  if (!(ent = bx_get_entry(root, "mail", NULL)) ||
      bx_parse_entry(ent, "s", &mud.mail) < 1) {
    error("%s: Invalid or unexistent 'mail' entry.", fn);
    goto err;
  }

  if (!(ent = bx_get_entry(root, "admin-mail", NULL)))
    mud.admin_mail = NULL;
  else if (bx_parse_entry(ent, "s", &mud.admin_mail) < 1) {
    error("%s: Invalid 'admin-mail' entry.", fn);
    goto err;
  }

  if (!(ent = bx_get_entry(root, "reply-mail", NULL)))
    mud.reply_mail = NULL;
  else if (bx_parse_entry(ent, "s", &mud.reply_mail) < 1) {
    error("%s: Invalid 'reply-mail' entry.", fn);
    goto err;
  }

  if (!(ent = bx_get_entry(root, "lib", NULL)) ||
      bx_parse_entry(ent, "s", &mud.libdir) < 1) {
    error("%s: Invalid or unexistent 'lib' entry.", fn);
    goto err;
  }

  if ((ent = bx_get_entry(root, "log", NULL)) &&
      bx_parse_entry(ent, "s", &mud.output) < 1) {
    error("%s: Invalid 'log' entry.", fn);
    goto err;
  }

  if ((ent = bx_get_entry(root, "server", NULL))) {
    if (bx_parse_entry(ent, "b*", &blk) < 1) {
      error("%s: Invalid 'server' entry.", fn);
      goto err;
    }

    if ((ent = bx_get_entry(blk, "addr", NULL)) &&
	bx_parse_entry(ent, "s", &mud.eth_addr) < 1) {
      error("%s: Invalid 'server/addr' entry.", fn);
      goto err;
    }

    ent = NULL;

    while ((ent = bx_get_entry(blk, "port", ent))) {
      if (bx_parse_entry(ent, "i", &i) < 1) {
	error("%s: Invalid 'port' entry.", fn);
	goto err;
      }

      CREATE(port, struct portinfo, 1);
      INIT_SLIST_LINK(port);
      port->port = i;
      if (LIST_EMPTY(mud.ports))
	mud.dflt_port = port;
      SLIST_APPEND(mud.ports, port);
    }
  }

  if (LIST_EMPTY(mud.ports)) {
    CREATE(port, struct portinfo, 1);
    INIT_SLIST_LINK(port);
    port->port = DFLT_PORT;
    SLIST_APPEND(mud.ports, port);
    mud.dflt_port = port;
  }

  if ((ent = bx_get_entry(root, "game", NULL))) {
    if (bx_parse_entry(ent, "b*", &blk) < 1) {
      error("%s: Invalid 'game' entry.", fn);
      goto err;
    }

    if ((ent = bx_get_entry(blk, "level-login", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.level.login = i;
      else {
	error("%s: Invalid 'game/level-login' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "level-shout", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.level.shout = i;
      else {
	error("%s: Invalid 'game/level-shout' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "level-color", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.level.color = i;
      else {
	error("%s: Invalid 'game/level-color' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "level-drop-gold", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.level.drop_gold = i;
      else {
	error("%s: Invalid 'game/level-drop-gold' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "level-mail", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.level.mail = i;
      else {
	error("%s: Invalid 'game/level-mail' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "level-recall", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.level.recall = i;
      else {
	error("%s: Invalid 'game/level-recall' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "use-abbrevs", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.opt.use_abbrevs = (i != 0);
      else {
	error("%s: Invalid 'game/use-abbrevs' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "use-autoansi", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.opt.use_autoansi = (i != 0);
      else {
	error("%s: Invalid 'game/use-autoansi' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "slow-ns", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.opt.slow_ns = (i != 0);
      else {
	error("%s: Invalid 'game/slow-ns' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "load-inv", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.opt.load_inv = (i != 0);
      else {
	error("%s: Invalid 'game/load-inv' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "dump-dts", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.opt.dump_dts = (i != 0);
      else {
	error("%s: Invalid 'game/dump-dts' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "track-doors", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.opt.track_doors = (i != 0);
      else {
	error("%s: Invalid 'game/track-doors' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "def-siteok", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.opt.def_siteok = (i != 0);
      else {
	error("%s: Invalid 'game/def-siteok' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "need-approve", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.opt.need_approve = (i != 0);
      else {
	error("%s: Invalid 'game/need-approve' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "crypt-md5", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.opt.crypt_md5 = (i != 0);
      else {
	error("%s: Invalid 'game/crypt-md5' entry.", fn);
	goto err;
      }
    }
  }

  if ((ent = bx_get_entry(root, "rooms", NULL))) {
    if (bx_parse_entry(ent, "b*", &blk) < 1) {
      error("%s: Invalid 'rooms' entry.", fn);
      goto err;
    }

    if ((ent = bx_get_entry(blk, "mortal", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1) {
	mud.virt_room.mortal = i;
	mud.virt_room.newbie = i;
	mud.virt_room.immort = i;
	mud.virt_room.frozen = i;
	mud.virt_room.dead = i;
	mud.virt_room.jail_exit = i;
      } else {
	error("%s: Invalid 'rooms/mortal' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "newbie", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.virt_room.newbie = i;
      else {
	error("%s: Invalid 'rooms/newbie' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "immort", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.virt_room.immort = i;
      else {
	error("%s: Invalid 'rooms/immort' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "frozen", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.virt_room.frozen = i;
      else {
	error("%s: Invalid 'rooms/frozen' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "dead", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.virt_room.dead = i;
      else {
	error("%s: Invalid 'rooms/dead' entry.", fn);
	goto err;
      }
    }

    if ((ent = bx_get_entry(blk, "jail-exit", NULL))) {
      if (bx_parse_entry(ent, "i", &i) == 1)
	mud.virt_room.jail_exit = i;
      else {
	error("%s: Invalid 'rooms/jail-exit' entry.", fn);
	goto err;
      }
    }
  }

#ifdef PLUGIN_SUPPORT
  if ((ent = bx_get_entry(root, "plugins", NULL))) {
    bxEntry *ent1 = NULL;
    char *s;
    Txt *txt;

    if (bx_parse_entry(ent, "b*", &blk) < 1) {
      error("%s: Invalid 'plugins' entry.", fn);
      goto err;
    }

    while ((ent1 = bx_get_entry(blk, NULL, ent1))) {
      CREATE(txt, Txt, 1);
      SLIST_APPEND(mud.plugins_to_load, txt);
      if (bx_parse_entry(ent1, "s*", &s) == 1) {
	sprintf(buf, "%s %s", bx_entry_get_name(ent1), s);
	txt->data = strdup(buf);
      } else
	txt->data = strdup(bx_entry_get_name(ent1));
    }
  }
#endif

  bx_destroy_parser(bx);
  bx_destroy_block(root);
  return (vmOK);

err:
  bx_destroy_parser(bx);
  bx_destroy_block(root);
  return (vmError);
}


/*
 * Create the mud lockfile.
 */
static pid_t create_lockfile(const char *fpath)
{
  char buf[256];
  pid_t pid;
  size_t sz;
  int fd, st;

  while (true) {
    if ((fd = open(fpath, O_WRONLY | O_CREAT | O_EXCL, 0644)) >= 0) {
      pid = getpid();
      sprintf(buf, "%d", pid);
      write(fd, buf, strlen(buf));
      close(fd);
      return (0);
    } else {
      if (errno != EEXIST) {
	error("can't create lockfile: %s", strerror(errno));
	return (-1);
      }

      if ((fd = open(fpath, O_RDONLY)) < 0) {
	if (errno == ENOENT)
	  continue;
	error("can't open lockfile: %s", strerror(errno));
	return (-1);
      }

      if ((sz = read(fd, buf, sizeof(buf) - 1)) < 1) {
	close(fd);
	continue;
      }
      buf[sz] = '\0';

      if ((pid = atoi(buf)) != 0) {
	if (pid == getpid()) {
	  st = -1;
	  errno = 0;
	} else
	  st = kill(pid, 0);

	if (!st || (errno == EPERM)) {
	  close(fd);
	  getcwd(buf, sizeof(buf));
	  error("already running at pid %d", pid);
	  error("kill process or remove \"%s/%s\"", buf, fpath);
	  return (pid);
	}
      }
      close(fd);
      remove(fpath);
    }
  }
}


/*
 * Load default plugins listed in vitalia.cfg.
 */
#ifdef PLUGIN_SUPPORT
static void load_default_plugins(void)
{
  Txt *txt;
  char pl_handle[MAX_INPUT_LENGTH], pl_args[MAX_INPUT_LENGTH];

  while ((txt = LIST_HEAD(mud.plugins_to_load))) {
    half_chop(txt->data, pl_handle, pl_args);
    load_plugin(pl_handle, pl_args);
    SLIST_REMOVE(mud.plugins_to_load, txt);
    free(txt->data);
    free(txt);
  }
}
#endif

/*
 * Init sockets, run game, and cleanup sockets.
 */
static void init_game(void)
{
  struct portinfo *port;

  /* Any error in the boot process are fatal. */
  touch(FILE_KILLSCRIPT);
  logprefix("BOOT");

  /* Small initial tasks */
  INIT_LIST_HEADER(tasks);
  build_ascii_tr_table();

  slog("Loading random number generator.");
  srandom(time(0));

  slog("Finding player limit.");
  max_players = get_max_players();

#ifdef HAVE_LIBADNS
  slog("Loading ADNS service.");
  INIT_LIST_HEADER(nslookup_list);
  if ((errno = adns_init(&adns, 0, NULL))) {
    log(logError, 0, "error initializing ADNS service.");
    log(logError, 0, "adns_init: %s", strerror(errno));
    exit(EXIT_FAILURE);
  }
#endif

  slog("Building command tables.");
  build_command_tables();

#ifdef PLUGIN_SUPPORT
  slog("Loading default plugins.");
  load_default_plugins();
#endif

  slog("Listening to sockets.");
  SLIST_FOR(mud.ports, port) {
    if (sockListen(mud.eth_addr, port->port + mud.pshift, &mud_telnet) == NULL)
      exit(EXIT_FAILURE);
  }

  logprefix("DB");
  boot_db();
  logprefix("BOOT");

  /* Boot the WTMP system */
  wtmp_init();

  slog("Signal trapping.");
  signal_setup();

  slog("Locale settings.");
  if (setlocale(LC_NUMERIC, "en_DK") == NULL)
    log(logError, 0, "Error setting locale for NUMERIC.");
  if (setlocale(LC_CTYPE, "pt_BR") == NULL)
    log(logError, 0, "Error setting locale for CTYPE.");

  /* Now, we will be able to restart without problem. */
  remove(FILE_KILLSCRIPT);
  logprefix(NULL);
}


/*
 * Save all players, close all sockets, and prepare to end the game.
 */
static void end_game(void)
{
  Character *k;
  Listen *sock, *nsock;

  logprefix("TERM");

  slog("Saving all players.");
  LIST_FOR(character_list, k, l_global) {
    if (!IS_PC(k))
      continue;

    Crash_crashsave(k);
    write_aliases(k);

    if (!PLR_FLAGGED(k, PLR_LOADROOM) && IN_ROOM(k))
      GET_LOADROOM(k) = IN_ROOM(k)->vnum;

    save_char(k);
  }

  slog("Saving all houses, clans, boards and the banlist.");
  houseSaveAll();
  save_all_clans();
  save_boards();
  write_ban_list();

  /* WTMP system should be shutdown before closing all sockets */
  wtmp_finish(circle_reboot ? wtmpReboot : wtmpShutdown);

  slog("Closing all sockets.");
  while (LIST_HEAD(descriptor_list))
    close_socket(LIST_HEAD(descriptor_list));
  SLIST_FOR_SECURE(lsock_list, sock, nsock)
    sockListenDestroy(sock);

#ifdef HAVE_LIBADNS
  /* ADNS system should be shutdown after closing all sockets */
  slog("Finishing ADNS service.");
  adns_finish(adns);
#endif

  fclose(player_fl);

  remove(LOCK_SERVER);
  logprefix(NULL);
}


/*
 * XXX: Dumb code
 */
static int get_max_players(void)
{
  int max_descs = 0;
  char *method;

/*
 * First, we'll try using getrlimit/setrlimit.  This will probably work
 * on most systems.  HAS_RLIMIT is defined in sysdep.h.
 */
#ifdef HAS_RLIMIT
  {
    struct rlimit limit;

    /* find the limit of file descs */
    method = "rlimit";
    if (getrlimit(RLIMIT_NOFILE, &limit) < 0) {
      perror("SYSERR: calling getrlimit");
      exit(1);
    }
    /* set the current to the maximum */
    limit.rlim_cur = limit.rlim_max;
    if (setrlimit(RLIMIT_NOFILE, &limit) < 0) {
      perror("SYSERR: calling setrlimit");
      exit(1);
    }
# ifdef RLIM_INFINITY
    if (limit.rlim_max == RLIM_INFINITY)
      max_descs = max_playing + NUM_RESERVED_DESCS;
    else
      max_descs = MIN(max_playing + NUM_RESERVED_DESCS, limit.rlim_max);
# else
    max_descs = MIN(max_playing + NUM_RESERVED_DESCS, limit.rlim_max);
# endif
  }

#elif defined (OPEN_MAX) || defined(FOPEN_MAX)
# if !defined(OPEN_MAX)
#  define OPEN_MAX FOPEN_MAX
# endif
  method = "OPEN_MAX";
  max_descs = OPEN_MAX;		/* Uh oh.. rlimit didn't work, but we have
				 * OPEN_MAX */
#elif defined (_SC_OPEN_MAX)
  /*
   * Okay, you don't have getrlimit() and you don't have OPEN_MAX.  Time to
   * try the POSIX sysconf() function.  (See Stevens' _Advanced Programming
   * in the UNIX Environment_).
   */
  method = "POSIX sysconf";
  errno = 0;
  if ((max_descs = sysconf(_SC_OPEN_MAX)) < 0) {
    if (errno == 0)
      max_descs = max_playing + NUM_RESERVED_DESCS;
    else {
      perror("SYSERR: Error calling sysconf");
      exit(1);
    }
  }
#else
  /* if everything has failed, we'll just take a guess */
  method = "random guess";
  max_descs = max_playing + NUM_RESERVED_DESCS;
#endif

  /* now calculate max _players_ based on max descs */
  max_descs = MIN(max_playing, max_descs - NUM_RESERVED_DESCS);

  if (max_descs <= 0) {
    log(logError, 0, "Non-positive max player limit!  (Set at %d using %s).",
	max_descs, method);
    exit(EXIT_FAILURE);
  }
  slog("   Setting player limit to %d using %s.", max_descs, method);
  return (max_descs);
}


/*
 * game_loop contains the main loop which drives the entire MUD.  It
 * cycles once every 0.10 seconds and is responsible for accepting new
 * connections, polling existing connections for input, dequeueing
 * output and sending it out to players, and calling "heartbeat" functions
 * such as mobile_activity().
 */
static void game_loop(void)
{
  fd_set input_set, output_set, exc_set, null_set;
  struct timeval last_time, opt_time, process_time, temp_time;
  struct timeval before_sleep, now, timeout;
  time_t t_before, t_now;
  char comm[MAX_INPUT_LENGTH];
  int pulse = 0, missed_pulses, maxdesc, aliased;
  Descriptor *d, *next_d;
  Listen *sck;

#ifdef HAVE_LIBADNS
  int r;
  adns_answer *answer;
  NSLookup *dns, *nextdns;
#endif

  slog("Entering game loop.");

  /* initialize various time values */
  null_time.tv_sec = 0;
  null_time.tv_usec = 0;
  opt_time.tv_usec = OPT_USEC;
  opt_time.tv_sec = 0;
  FD_ZERO(&null_set);

  gettimeofday(&last_time, (struct timezone *) 0);

  /* The Main Loop.  The Big Cheese.  The Top Dog.  The Head Honcho.  The.. */
  while (!circle_shutdown) {

    /* Sleep if we don't have any connections */
#ifdef HAVE_LIBADNS
    if (LIST_EMPTY(descriptor_list) && LIST_EMPTY(nslookup_list))
#else
    if (LIST_EMPTY(descriptor_list))
#endif
    {
      slog("No connections.  Going to sleep.");

      txtUnLoadAll();

      FD_ZERO(&input_set);
      maxdesc = 0;
      SLIST_FOR(lsock_list, sck) {
	FD_SET(sck->desc, &input_set);
	if (sck->desc > maxdesc)
	  maxdesc = sck->desc;
      }

      t_before = time(0);

      if (select(maxdesc + 1, &input_set, (fd_set *) 0, (fd_set *) 0, NULL) < 0) {
	if (errno == EINTR)
	  slog("Waking up to process signal.");
	else
	  perror("SYSERR: Select coma");
      } else
	slog("New connection.  Waking up.");

      t_now = time(0);

      if (t_before > t_now) {
	log(logError, 0, "***BAD*** TIME GOING BACKWARDS!!! ***BAD***");
	log(logError, 0, "ABORTING MUD EXECUTION TO PREVENT BAD THINGS TO HAPPEN.");
	exit(EXIT_FAILURE);
      } else
	compensate_time(t_now - t_before);

      gettimeofday(&last_time, (struct timezone *) 0);
    }

    /* Set up the input, output, and exception sets for select(). */
    FD_ZERO(&input_set);
    FD_ZERO(&output_set);
    FD_ZERO(&exc_set);

    maxdesc = 0;

    SLIST_FOR(lsock_list, sck) {
      FD_SET(sck->desc, &input_set);
      if (sck->desc > maxdesc)
	maxdesc = sck->desc;
    }

    SLIST_FOR(descriptor_list, d) {
      FD_SET(d->descriptor, &input_set);
      FD_SET(d->descriptor, &output_set);
      FD_SET(d->descriptor, &exc_set);
      if (d->descriptor > maxdesc)
	maxdesc = d->descriptor;
    }

    /*
     * At this point, we have completed all input, output and heartbeat
     * activity from the previous iteration, so we have to put ourselves
     * to sleep until the next 0.1 second tick.  The first step is to
     * calculate how long we took processing the previous iteration.
     */

    gettimeofday(&before_sleep, (struct timezone *) 0); /* current time */
    timediff(&process_time, &before_sleep, &last_time);

    /*
     * If we were asleep for more than one pass, count missed pulses and sleep
     * until we're resynchronized with the next upcoming pulse.
     */
    if (process_time.tv_sec == 0 && process_time.tv_usec < OPT_USEC) {
      missed_pulses = 0;
    } else {
      missed_pulses = process_time.tv_sec * PASSES_PER_SEC;
      missed_pulses += process_time.tv_usec / OPT_USEC;
      process_time.tv_sec = 0;
      process_time.tv_usec = process_time.tv_usec % OPT_USEC;
    }

    /* Calculate the time we should wake up */
    timediff(&temp_time, &opt_time, &process_time);
    timeadd(&last_time, &before_sleep, &temp_time);

    /* Now keep sleeping until that time has come */
    gettimeofday(&now, (struct timezone *) 0);
    timediff(&timeout, &last_time, &now);

    /* Go to sleep */
    do {
      circle_sleep(&timeout);
      gettimeofday(&now, (struct timezone *) 0);
      timediff(&timeout, &last_time, &now);
    } while (timeout.tv_usec || timeout.tv_sec);

#ifdef HAVE_LIBADNS
    adns_beforeselect(adns, &maxdesc, &input_set, &output_set, &exc_set, NULL, NULL, &now);
#endif

    /* Poll (without blocking) for new input, output, and exceptions */
    if (select(maxdesc + 1, &input_set, &output_set, &exc_set, &null_time) < 0) {
      perror("SYSERR: Select poll");
      return;
    }

#ifdef HAVE_LIBADNS
    adns_afterselect(adns, maxdesc, &input_set, &output_set, &exc_set, &now);
#endif

    /* If there are new connections waiting, accept them. */
    SLIST_FOR(lsock_list, sck)
      if (FD_ISSET(sck->desc, &input_set))
	sck->handler->func(sck);

    /* Check for resolved names */
#ifdef HAVE_LIBADNS
    SLIST_FOR_SECURE(nslookup_list, dns, nextdns) {
      r = adns_check(adns, &dns->query, &answer, NULL);

      if (r == EAGAIN)
	continue;

      if (r) {
	log(logError, 0, "adns_check: %s", strerror(r));
	STATE(dns->desc) = CON_CLOSE;
	SLIST_REMOVE(nslookup_list, dns);
	free(dns);
	continue;
      }

      // Got response from adns
      dns->desc->has_prompt = 0;		// Don't add \r\n before this
      echo_on(dns->desc);			// Recover local echo
      switch (STATE(dns->desc)) {
	case CON_NSLOOKUP:
	  if (answer->status == adns_s_ok) {
	    d_printf(dns->desc, " %s\r\n", *answer->rrs.str);
	    parse_nslookup(dns->desc, *answer->rrs.str);
	  } else {
	    d_printf(dns->desc, " %s\r\n", dns->desc->host);
	    parse_nslookup(dns->desc, NULL);
	  }
	  break;
	case CON_EMAIL_NSLK:
	  if (answer->status == adns_s_ok) {
	    d_printf(dns->desc, " OK\r\n");
	    STATE(dns->desc) = CON_EMAIL_CNFRM;
	  } else {
	    d_printf(dns->desc, " ERRO\r\n");
	    SEND_TO_Q("O endereço fornecido não é reconhecido como um domínio MX válido.\r\n"
		      "Contate a administração do seu provedor, ou tente outro endereço.\r\n\n",
		      dns->desc);
	    STATE(dns->desc) = CON_EMAIL;
	  }
	  break;
	case CON_CHEMAIL_NSLK:
	  if (answer->status == adns_s_ok) {
	    d_printf(dns->desc, " OK\r\n");
	    save_char(dns->desc->character);
	    etext_save_char(dns->desc->character);
	    d_printf(dns->desc, "Seu e-mail foi alterado para %s.\r\n",
		     EMAIL(dns->desc->character));
	    STATE(dns->desc) = CON_PAUSE;
	  } else {
	    d_printf(dns->desc, " ERRO\r\n");
	    d_printf(dns->desc,
		     "O endereço fornecido não é reconhecido como um domínio MX válido.\r\n"
		     "Contate a administração do seu provedor. Você pode escolher outro endereço\r\n"
		     "ou pressionar ENTER para manter este mesmo.\r\n\n");
	    STATE(dns->desc) = CON_CHEMAIL;
	  }
	  break;

	default:
	  log(logError, 0, "NS Lookup on descriptor in invalid state %d.",
	      STATE(dns->desc));
	  STATE(dns->desc) = CON_CLOSE;
	  break;
      }

      SLIST_REMOVE(nslookup_list, dns);
      free(dns);
      free(answer);
    }
#endif

    /* Kick out the freaky folks in the exception set */
    SLIST_FOR_SECURE(descriptor_list, d, next_d) {
      if (FD_ISSET(d->descriptor, &exc_set)) {
	FD_CLR(d->descriptor, &input_set);
	FD_CLR(d->descriptor, &output_set);
	d->err = EIO;
	close_socket(d);
      }
    }

    /* Process descriptors with input pending */
    SLIST_FOR_SECURE(descriptor_list, d, next_d) {
      if (FD_ISSET(d->descriptor, &input_set))
	if (process_input(d) < 0)
	  close_socket(d);
    }

    /* Process commands we just read from process_input */
    SLIST_FOR_SECURE(descriptor_list, d, next_d) {
      /*
       * Not combined to retain --(d->wait) behavior. -gg 2/20/98
       * If no wait state, no subtraction.  If there is a wait
       * state then 1 is subtracted. Therefore we don't go less
       * than 0 ever and don't require an 'if' bracket. -gg 2/27/99
       */
      if (d->character) {
        GET_WAIT_STATE(d->character) -= (GET_WAIT_STATE(d->character) > 0);

        if (GET_WAIT_STATE(d->character)) {
	  if (IS_SEIZED(d->character) || !IS_BFLIPPING(d->character))
	    continue;
	} else {
	  if (IS_SEIZED(d->character))
	    chUnLink(SEIZED_BY(d->character));
	  if (IS_SEIZING(d->character))
	    chUnLink(d->character);
	  if (IS_BFLIPPING(d->character))
	    chUnLink(d->character);
	}
      }

      if (!get_from_q(&d->input, comm, &aliased))
        continue;

      /* Reset descriptor idle timer */
      d->act_time = time(0);

      if (d->character) {
	/* Strip system special color codes from user input. */
	ColorStripSys(comm);

	/* Restrict people that can use colors. */
	if (GET_LEVEL(d->character) < mud.level.color)
	  ColorProcess(comm, MAX_INPUT_LENGTH, clrOff, cpPreProc);

	/* Reset the idle timer */
	d->character->specials.timer = 0;

	/* Pull back from void if necessary */
	if (STATE(d) == CON_PLAYING && GET_WAS_IN(d->character)) {
	  if (IN_ROOM(d->character))
	    char_from_room(d->character);
	  char_to_room(d->character, GET_WAS_IN(d->character));
	  GET_WAS_IN(d->character) = NULL;
	  act("$n retornou.", TRUE, d->character, 0, 0, TO_ROOM);
	}
        GET_WAIT_STATE(d->character) = 1;
      }
      d->has_prompt = 0;

      if (d->showstr_count)		// Reading something w/ pager
	show_string(d, comm);
      else if (d->editor)		// Writing boards, mail, etc.
	editor_interface(d, comm);
      else if (d->mailer)		// Mailer module
	mailerInput(d, comm);
      else if (STATE(d) != CON_PLAYING)	// In menus, etc.
	nanny(d, comm);
      else {			/* else: we're playing normally */
	if (aliased)		/* To prevent recursive aliases */
	  d->has_prompt = 1;
	else if (perform_alias(d, comm)) /* Run it through aliasing system */
	  get_from_q(&d->input, comm, &aliased);

	command_interpreter(d->character, comm); /* Send it to interpreter */
      }
    }

    /* Send queued output out to the operating system (ultimately to user). */
    SLIST_FOR_SECURE(descriptor_list, d, next_d) {
      if (*(d->output)) {
	if (FD_ISSET(d->descriptor, &output_set)) {
	  /* Output for this player is ready */
	  REMOVE_BIT(DSC_FLAGS(d), DSC_BLOCKING);
	  if ((d->has_prompt = process_output(d)) < 0)
	    close_socket(d);
	} else
	  SET_BIT(DSC_FLAGS(d), DSC_BLOCKING);
      }
    }

    /* Print prompts for other descriptors who had no other output */
    SLIST_FOR_SECURE(descriptor_list, d, next_d) {
      if (!d->has_prompt) {
	if (FD_ISSET(d->descriptor, &output_set)) {
	  REMOVE_BIT(DSC_FLAGS(d), DSC_BLOCKING);
	  strncpy(buf, make_prompt(d), MAX_PROMPT_LENGTH);  // -- jr - Mar30/2000
	  ColorProcess(buf, MAX_STRING_LENGTH, COLOR_LEV_D(d), COLOR_MODE(d));
	  if (write_to_descriptor(d->descriptor, buf, &d->err) > 0)
	    d->has_prompt = 1;
	  else
	    close_socket(d);
	} else
	  SET_BIT(DSC_FLAGS(d), DSC_BLOCKING);
      }
    }

    /* Kick out folks in the CON_CLOSE or CON_DISCONNECT state */
    SLIST_FOR_SECURE(descriptor_list, d, next_d) {
      if (STATE(d) == CON_CLOSE || STATE(d) == CON_DISCONNECT ||
	  STATE(d) == CON_REJECT)
	close_socket(d);
    }

    /*
     * Now, we execute as many pulses as necessary--just one if we haven't
     * missed any pulses, or make up for lost time if we missed a few
     * pulses by sleeping for too long.
     */
    missed_pulses++;

    if (missed_pulses <= 0) {
      log(logError, 0, "missed_pulses = %d", missed_pulses);
      log(logError, 0, "***BAD*** TIME GOING BACKWARDS!!! ***BAD***");
      log(logError, 0, "ABORTING MUD EXECUTION TO PREVENT BAD THINGS TO HAPPEN.");
      exit(EXIT_FAILURE);
    }

    /* If we missed more than 30 seconds worth of pulses, forget it */
    if (missed_pulses > 30 RL_SEC) {
      log(logWarn, 0, "Missed %d seconds worth of pulses, compensating...", missed_pulses / PASSES_PER_SEC);
      compensate_time(missed_pulses / PASSES_PER_SEC);
      missed_pulses = 30 RL_SEC;
    }

    /* Now execute the heartbeat functions */
    while (missed_pulses--)
      heartbeat(++pulse);

    /* Roll pulse over after 10 hours */
    if (pulse >= (10 * 60 * 60 * PASSES_PER_SEC))
      pulse = 0;

    /* Update tics for deadlock protection (UNIX only) */
    tics++;
  }
}


static void heartbeat(int pulse)
{
  static int mins_since_crashsave = 0;

#ifdef USE_GLOBAL_DEBUG
  sprintf(debug, "heartbeat: pulse: %d", pulse);
#endif

  if (!(pulse % PULSE_SANITY))
    sanity_check();

  if (!(pulse % PULSE_SCHEDULE))
    if (next_task && time(0) >= next_task)
      run_schedules();

  if (!(pulse % PULSE_ZONE))
    zone_update();

  if (!(pulse % PULSE_CHKIDLE))
    check_idle_conn();

  if (!(pulse % PULSE_CHARS))
    check_characters();

  if (!(pulse % PULSE_MOBILE))
    mobile_activity();

  if (!(pulse % PULSE_OBJECT))
    object_activity();

  if (!(pulse % PULSE_VIOLENCE))
    perform_violence();

  if (!(pulse % (SECS_PER_MUD_HOUR * PASSES_PER_SEC))) {
    weather_and_time(1);
    affect_update();
    point_update();
    fflush(player_fl);
  }

  if (auto_save && !(pulse % PULSE_AUTOSAVE)) {		/* 1 minute */
    if (++mins_since_crashsave >= autosave_time) {
      mins_since_crashsave = 0;
      Crash_save_all();
      houseSaveAll();
      save_all_clans();		/* -- jr - Dec 18, 2000 */
    }
  }

  if (!(pulse % (1 * SECS_PER_REAL_MIN * PASSES_PER_SEC))) {	/* 1 minute */
    txtCheckAll();
  }

  if (!(pulse % PULSE_USAGE))
    record_usage();

  if (extractions_pending)
    extract_pending_chars();
}


static void record_usage(void)
{
  int sockets_connected = 0, sockets_playing = 0;
  Descriptor *d;

  SLIST_FOR(descriptor_list, d) {
    sockets_connected++;
    if (STATE(d) == CON_PLAYING)
      sockets_playing++;
  }

  slog("nusage: %3d sockets connected, %3d sockets playing",
       sockets_connected, sockets_playing);
}


/*
 * This function is called every 30 seconds from heartbeat().  It checks
 * the four global buffers in CircleMUD to ensure that no one has written
 * past their bounds.  If our check digit is not there (and the position
 * doesn't have a NUL which may result from snprintf) then we gripe that
 * someone has overwritten our buffer.  This could cause a false positive
 * if someone uses the buffer as a non-terminated character array but that
 * is not likely. -gg
 */
static void sanity_check(void)
{
  int ok = TRUE;

  /*
   * If any line is false, 'ok' will become false also.
   */
  ok &= (test_magic(buf)  == MAGIC_NUMBER || test_magic(buf)  == '\0');
  ok &= (test_magic(buf1) == MAGIC_NUMBER || test_magic(buf1) == '\0');
  ok &= (test_magic(buf2) == MAGIC_NUMBER || test_magic(buf2) == '\0');
  ok &= (test_magic(arg)  == MAGIC_NUMBER || test_magic(arg)  == '\0');

  /*
   * This isn't exactly the safest thing to do (referencing known bad memory)
   * but we're doomed to crash eventually, might as well try to get something
   * useful before we go down. -gg
   * However, lets fix the problem so we don't spam the logs. -gg 11/24/98
   */
  if (!ok) {
    log(logError, 0, "*** Buffer overflow! ***\n"
	"buf: %s\nbuf1: %s\nbuf2: %s\narg: %s", buf, buf1, buf2, arg);

    plant_magic(buf);
    plant_magic(buf1);
    plant_magic(buf2);
    plant_magic(arg);
  }

#if 0
  log(logDebug, 0, "Statistics: buf=%d buf1=%d buf2=%d arg=%d",
	strlen(buf), strlen(buf1), strlen(buf2), strlen(arg));
#endif
}

/*
 * This may not be pretty but it keeps game_loop() neater than if it was inline.
 */
static void circle_sleep(struct timeval *timeout)
{
  if (select(0, (fd_set *) 0, (fd_set *) 0, (fd_set *) 0, timeout) < 0) {
    if (errno != EINTR) {
      perror("SYSERR: Select sleep");
      exit(1);
    }
  }
}


static void compensate_time(int cmp)
{
  Descriptor *d;

  SLIST_FOR(descriptor_list, d)
    d->act_time += cmp;
}


/*
 * Functions for task scheduling.
 */
void schedule_task(time_t when, const char *name, void (*func)(TSCHEDPRT))
{
  TaskSched *task, *ntask;

  if (when <= 0) {
    core_dump();
    return;
  }

  CREATE(ntask, TaskSched, 1);
  INIT_SLIST_LINK(ntask);
  ntask->time = time(0) + when;
  ntask->name = name;
  ntask->func = func;

  SLIST_FOR(tasks, task)
    if (ntask->time <= task->time) {
      SLIST_INS_BEFORE(tasks, ntask, task);
      break;
    }

  if (task == NULL)
    SLIST_APPEND(tasks, ntask);

  next_task = tasks.head->time;
}

void unschedule_task(void (*func)(TSCHEDPRT))
{
  TaskSched *task, *next;

  SLIST_FOR_SECURE(tasks, task, next)
    if (task->func == func) {
      SLIST_REMOVE(tasks, task);
      free(task);
    }

  if (LIST_EMPTY(tasks))
    next_task = 0;
  else
    next_task = tasks.head->time;
}

static void run_schedules(void)
{
  TaskSched *task, *next;

  SLIST_FOR_SECURE(tasks, task, next) {
    if (task->time <= time(0)) {
      SLIST_REMOVE(tasks, task);
      task->func();
      free(task);
    } else
      break;
  }

  if (LIST_EMPTY(tasks))
    next_task = 0;
  else
    next_task = tasks.head->time;
}

vmReturn show_schedules(SHOWPRT)
{
  time_t curtime = time(0);
  TaskSched *task;

  strftime(buf1, 64, "%b %d %H:%M:%S %Y", localtime(&curtime));
  sprintf(buf, "    Hora atual: %s\r\n", buf1);
  vmStrCat(str, buf);
  strftime(buf1, 64, "%b %d %H:%M:%S %Y", localtime(&next_task));
  sprintf(buf, "Próxima tarefa: %s\r\n\n", buf1);
  vmStrCat(str, buf);
  vmStrCat(str, "&WHorário                 . Tarefa&n\r\n");

  SLIST_FOR(tasks, task) {
    strftime(buf1, 64, "%b %d %H:%M:%S", localtime(&task->time));
    sprintf(buf, "%s (%4lds) : %s\r\n", buf1,
	    task->time > curtime ? task->time - curtime : 0, task->name);
    vmStrCat(str, buf);
  }

  return (vmOK);
}
