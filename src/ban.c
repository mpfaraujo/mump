/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: ban.c
 *  Usage: Handling of banned sites
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define BAN_C
#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "ban.h"

#include "zone.h"
#include "mobile.h"
#include "interpreter.h"
#include "handler.h"
#include "db.h"
#include "editor.h"


/* Command definitions ______________________________________________________ */
game_command_func do_ban;
game_command_func do_unban;
show_command_func show_ban;

Command cmd_ban		= { LVL_GRGOD, POS_DEAD, do_ban };
Command cmd_unban	= { LVL_GRGOD, POS_DEAD, do_unban };


/* Local variables __________________________________________________________ */
LIST_HEADER(Ban) ban_list;	/* The ban list				 */
lh_Txt_t invalid_names = LIST_CONSTR;


/* Local constants __________________________________________________________ */
const char *ban_bits[] = {
  "DISABLED",
  "FAKE",
  "SELECT",
  "WARN",
  NULL
};


/* Local function prototypes ________________________________________________ */
static editor_callback_func ban_editor_cb;
static void expire_bans(TSCHEDPRT);
void free_ban(Ban *);


/* Functions ________________________________________________________________ */
/*
 * Utilitary functions
 */
static int getmask(in_addr_t mask) {
  int r = 0;

  while (mask & 0x80000000ul) {
    r++;
    mask <<= 1;
  }

  if (mask)	/* Invalid mask */
    return (-1);
  else
    return (r);
}


/*
 * Loads the banlist stored on disk.
 */
static vmReturn load_banned(void) {
  FILE *fl;
  Ban *ban;
  time_t date;
  int r, i, level, flags;
  char line[MAX_LINE_LENGTH], name[MAX_LINE_LENGTH];

  if (!(fl = fopen(FILE_BAN, "r"))) {
    if (errno != ENOENT) {
      log(logError, 0, "Unable to open banfile '%s': %s.", FILE_BAN, strerror(errno));
      return (vmError);
    } else
      slog("   Ban file '%s' doesn't exist.", FILE_BAN);

    return (vmSkip);
  }

  while (getline(fl, line, MAX_LINE_LENGTH, ig_hashed | ig_empty | strip_nl)) {
    if (line[0] != '=')
      continue;

    CREATE(ban, Ban, 1);
    INIT_SLIST_LINK(ban);

    if ((r = sscanf(line, "= %ld %s", &date, name)) != 2)
      goto ban_error_parse;

    ban->created = date;
    ban->author = strdup(name);

    if (!getline(fl, line, MAX_LINE_LENGTH, ig_hashed | ig_empty | strip_nl))
      goto ban_error_eof;

    if ((r = sscanf(line, "%d %d %ld", &level, &flags, &date)) != 3)
      goto ban_error_parse;

    if (level < 0 || level > LVL_IMPL)
      goto ban_error_parse;

    ban->level = level;
    ban->flags = flags;
    ban->expire = date;

    if (!getline(fl, line, MAX_LINE_LENGTH, ig_hashed | ig_empty | strip_nl))
      goto ban_error_eof;

    if (line[0] == ':') {
      if ((r = sscanf(line + 1, "%lx/%u", (unsigned long *) &ban->addr, &i))
	  != 2)
	goto ban_error_parse;

      ban->shmask = i;
      if (i == 0)
	ban->mask = 0x0ul;
      else if (i <= 32)
	ban->mask = 0xFFFFFFFFul << (32 - i);
      else {
	ban->mask = 0xFFFFFFFFul;
	ban->shmask = 32;
      }
    } else {
      for (i = 0; line[i]; i++)
	if (line[i] == ' ') {
	  line[i] = '\0';
	  break;
	}

      ban->site = strdup(line);
    }

    if (!getstring(fl, &ban->note))
      goto ban_error_eof;

    SLIST_APPEND(ban_list, ban);
    continue;

ban_error_parse:
    free_ban(ban);
    log(logError, 0, "Parsing ban element from banfile '%s'.", FILE_BAN);
    continue;

ban_error_eof:
    free_ban(ban);
    log(logError, 0, "Unexpected EOF while reading banfile '%s'.", FILE_BAN);
    break;
  }

  fclose(fl);
  return (vmOK);
}


/*
 * banBoot()
 * Boot the ban system.
 */
vmReturn banBoot(void) {
  INIT_LIST_HEADER(ban_list);

  if (!SUCCESS(load_banned()))
    return (vmError);

  expire_bans();

  return (vmOK);
}


/*
 * Checks if MUD can accept new connection from addr/hostname. This also send
 * messages to warning channel for each warn-ban.
 * Returns TRUE or FALSE.
 */
int allow_connect(in_addr_t addr, const char *hostname) {
  int allow = TRUE;
  Ban *ban;

  if (mud.sys.unrestrict)
    return (TRUE);

  SLIST_FOR(ban_list, ban) {
    if (BAN_FLAGGED(ban, ban_disabled))	// Disabled ban
      continue;
    if (ban->site) {			// Site ban
      if (!hostname)			// No hostname, continue
	continue;
      if (strmatch(ban->site, hostname))	// No match, continue
	continue;
    } else {				// Address ban, check addr
      if ((ban->addr & ban->mask) != (addr & ban->mask))	// No match
	continue;
    }

    if (ban->level >= LVL_IMPL && !BAN_FLAGGED(ban, ban_select)) {
      if (BAN_FLAGGED(ban, ban_warn)) {
	if (!first_line(ban->note, buf)) {
	  if (ban->site)
	    sprintf(buf, "warning ban on %s", ban->site);
	  else
	    sprintf(buf, "warning ban on %08lx/%02u",
		    (unsigned long) ban->addr, ban->shmask);
	}

	log(logBrf | logWarn, LVL_GOD, "Connection from %08lx [%s]: %s",
	    (unsigned long) addr, hostname, buf);
      }
      if (!BAN_FLAGGED(ban, ban_fake))
	allow = FALSE;
    }
  }

  if (!allow)
    log(logFile | logNrm, LVL_GOD,
	"Connection attempt denied from %08lx [%s] (siteban).",
	(unsigned long) addr, hostname);

  return (allow);
}


/*
 * Checks if MUD can accept new char from descriptor d. Generate syslog and
 * tell player if not. Returns TRUE or FALSE.
 */
int allow_new(Descriptor *d) {
  int allow = TRUE;
  Ban *ban;

  if (mud.sys.unrestrict)
    return (TRUE);

  SLIST_FOR(ban_list, ban) {
    if (BAN_FLAGGED(ban, ban_disabled))	// Disabled ban
      continue;
    if (ban->site) {			// Site ban
      if (strmatch(ban->site, d->host))	// No match, continue
	continue;
    } else {				// Address ban, check addr
      if ((ban->addr & ban->mask) != (d->addr & ban->mask))	// No match
	continue;
    }

    if (BAN_FLAGGED(ban, ban_warn)) {
      if (!first_line(ban->note, buf)) {
	if (ban->site)
	  sprintf(buf, "warning ban on %s", ban->site);
	else
	  sprintf(buf, "warning ban on %08lx/%02u",
		  (unsigned long) ban->addr, ban->shmask);
      }

      log(logWarn | logBrf, LVL_GOD, "New player from %08lx [%s]: %s",
	   (unsigned long) d->addr, d->host, buf);
    }
    if (!BAN_FLAGGED(ban, ban_fake))
      allow = FALSE;
  }

  if (allow && mud.level.login) {
    SEND_TO_Q("Desculpe-me, novos personagens nao podem ser criados no momento.\r\n", d);
    log(logFile | logNrm, LVL_GOD,
	 "Request for new char denied from %08lx [%s] (wizlock).",
	 (unsigned long) d->addr, d->host);
    return (FALSE);
  }

  if (!allow) {
    SEND_TO_Q("Desculpe-me, novos personagens nao sao permitidos de seu provedor!\r\n", d);
    log(logFile | logNrm, LVL_GOD,
	 "Request for new char denied from %08lx [%s] (siteban).",
	 (unsigned long) d->addr, d->host);
  }

  return (allow);
}


/*
 * Checks if MUD can accept login for character 'ch' on descriptor 'd'.
 * Generate syslog and tell player if not.
 * Returns TRUE or FALSE.
 */
int allow_login(Descriptor *d, Character *ch) {
  int allow = TRUE;
  Ban *ban;

  if (mud.sys.unrestrict)
    return (TRUE);

  SLIST_FOR(ban_list, ban) {
    if (BAN_FLAGGED(ban, ban_disabled))	// Disabled ban
      continue;
    if (ban->site) {			// Site ban
      if (strmatch(ban->site, d->host))	// No match, continue
	continue;
    } else {				// Address ban, check addr
      if ((ban->addr & ban->mask) != (d->addr & ban->mask))	// No match
	continue;
    }

    if (ban->level >= GET_LEVEL(ch)) {
      if (BAN_FLAGGED(ban, ban_select) && PLR_FLAGGED(ch, PLR_SITEOK))
	continue;

      if (BAN_FLAGGED(ban, ban_warn)) {
        if (!first_line(ban->note, buf)) {
	  if (ban->site)
	    sprintf(buf, "warning ban on %s", ban->site);
	  else
	    sprintf(buf, "warning ban on %08lx/%02u",
		    (unsigned long) ban->addr, ban->shmask);
	}
	log(logWarn | logBrf, LVL_GOD, "Login for %s from %08lx [%s]: %s",
	    GET_PC_NAME(ch), (unsigned long) d->addr, d->host, buf);
      }

      if (!BAN_FLAGGED(ban, ban_fake))
	allow = FALSE;
    }
  }

  if (allow && GET_LEVEL(ch) && mud.level.login > GET_LEVEL(ch)) {
    SEND_TO_Q("Desculpe-me, o jogo foi temporariamente restrito.. tente novamente mais tarde.\r\n", d);
    log(logFile | logNrm, LVL_GOD,
	"Login request for %s denied from %08lx [%s] (wizlock).",
	GET_PC_NAME(ch), (unsigned long) d->addr, d->host);
    return (FALSE);
  }

  if (!allow) {
    SEND_TO_Q("Desculpe-me, este personagem nao tem permissao para se conectar de seu provedor!\r\n", d);
    log(logFile | logNrm, LVL_GOD,
	"Login request for %s denied from %08lx [%s] (siteban).",
	GET_PC_NAME(ch), (unsigned long) d->addr, d->host);
  }

  return (allow);
}


/*
 * Saves current banlist on disk.
 */
void write_ban_list(void) {
  FILE *fl;
  Ban *ban;
  time_t curtime;

  void write_node(Ban *ban) {
    fprintf(fl, "= %ld %s\n", ban->created, ban->author);
    fprintf(fl, "%d %d %ld\n", ban->level, BAN_FLAGS(ban), ban->expire);
    if (ban->site)
      fprintf(fl, "%s\n", ban->site);
    else
      fprintf(fl, ":%08lx/%02u\n", (unsigned long) ban->addr, ban->shmask);
    if (ban->note)
      fprintf(fl, "%s", ban->note);
    fprintf(fl, "~\n");
  }

  if (!(fl = fopen(FILE_BAN, "w"))) {
    log(logError, 0, "Unable to write banfile '%s': %s.",
	FILE_BAN, strerror(errno));
    return;
  }
  curtime = time(NULL);
  fprintf(fl, "# VitaliaMUD - Copyright (C) 2000 - Juliano Ravasi Ferraz\n");
  fprintf(fl, "# List of banned sites\n");
  fprintf(fl, "#\n");
  fprintf(fl, "# Last update: %s", ctime(&curtime));

  if (LIST_EMPTY(ban_list))
    fprintf(fl, "# - no bans -\n");
  else
    SLIST_FOR(ban_list, ban)
      write_node(ban);

  fclose(fl);
}


/*
 * Run through banlist, remove any expired ban element.
 */
static void expire_bans(TSCHEDPRT) {
  static const char *taskname = "Verificação da lista de banimentos.";

  Ban *ban, *next_ban;

  SLIST_FOR_SECURE(ban_list, ban, next_ban) {
    if (!ban->expire)
      continue;
    if (ban->expire > time(0))
      continue;

    if (ban->site)
      sprintf(buf, "%s", ban->site);
    else
      sprintf(buf, "%08lx/%02u", (unsigned long) ban->addr, ban->shmask);

    if (ban->note) {
      strcat(buf, " (");
      first_line(ban->note, END_OF(buf));
      strcat(buf, ")");
    }
    log(logNrm | logFile, LVL_GOD, "Ban on %s by %s has expired, removing.",
	buf, ban->author);
    SLIST_REMOVE(ban_list, ban);
    free_ban(ban);
  }
  write_ban_list();

  schedule_task(15 * SECS_PER_REAL_MIN, taskname, expire_bans);
}


vmReturn show_ban(SHOWPRT) {
  static const char *my_header =
    "&WNum. Flags Nvl . Data   . Expira . Banido por   . Site&n\r\n";

  Ban *ban;
  int ban_num, i = 0;
  char *timestr;

  one_argument(argument, arg);

  if (!*arg) {
    if (LIST_EMPTY(ban_list)) {
      if (ch)
	ch_printf(ch, "Não há sites banidos.\r\n");
      return (vmError);
    }

    SLIST_FOR(ban_list, ban) {
      sprintf(buf, "%3d. %c%c%c%c  ", ++i,
	      BAN_FLAGGED(ban, ban_disabled) ? 'D' : '-',
	      BAN_FLAGGED(ban, ban_fake)     ? 'F' : '-',
	      BAN_FLAGGED(ban, ban_select)   ? 'S' : '-',
	      BAN_FLAGGED(ban, ban_warn)     ? 'W' : '-');

      if (ban->level >= LVL_IMPL)
	strcat(buf, "ALL");
      else if (ban->level == 0)
	strcat(buf, "NEW");
      else
	sprintf(END_OF(buf), "%3d", ban->level);

      strcat(buf, " : ");

      if (ban->created) {
	strftime(buf1, MAX_STRING_LENGTH, "%b %d", localtime(&ban->created));
	sprintf(END_OF(buf), "%s : ", buf1);
      } else
	strcat(buf, "  --   : ");

      if (ban->expire) {
	strftime(buf1, MAX_STRING_LENGTH, "%b %d", localtime(&ban->expire));
	sprintf(END_OF(buf), "%s : ", buf1);
      } else
	strcat(buf, "  --   : ");

      sprintf(END_OF(buf), "%-12s : ", ban->author);

      if (ban->site)
	sprintf(END_OF(buf), "%s", ban->site);
      else
	sprintf(END_OF(buf), "IP: %08lx/%02u",
		(unsigned long) ban->addr, ban->shmask);

      strcat(buf, "\r\n");
      vmStrCat(str, buf);
    }

    *header = my_header;
    return (vmOK);
  }

  ban_num = atoi(arg);
  SLIST_FOR(ban_list, ban)
    if (++i == ban_num)
      break;

  if (!ban) {
    if (ch)
      ch_printf(ch, "Banimento não encontrado.\r\n");
    return (vmError);
  }

  vmStrCpy(str, "&WInformações sobre site banido:&n\r\n");

  timestr = ctime(&ban->created);
  timestr[strlen(timestr) - 1] = '\0';

  sprintf(buf, "%12s: %s\r\n", "Criado em", timestr);
  vmStrCat(str, buf);
  sprintf(buf, "%12s: %s\r\n", "por", ban->author);
  vmStrCat(str, buf);

  if (ban->expire) {
    timestr = ctime(&ban->expire);
    timestr[strlen(timestr) - 1] = '\0';
  } else
    timestr = "(nunca)";

  sprintf(buf, "%12s: %s\r\n", "Expira em", timestr);
  vmStrCat(str, buf);

  if (ban->level == -1)
    strcpy(buf1, "-");
  else
    sprintf(buf1, "%3d%s", ban->level, ban->level == LVL_IMPL ? " (total)" :
	    ban->level == LVL_IMMORT - 1 ? " (mortais)" : ban->level == 0 ?
	    " (novos)" : "" );

  sprintf(buf, "%12s: %s\r\n", "Nível", buf1);
  vmStrCat(str, buf);

  sprintbit(ban->flags, ban_bits, buf1);
  sprintf(buf, "%12s: &g%s&n\r\n", "Flags", buf1);
  vmStrCat(str, buf);

  if (ban->site)
    sprintf(buf, "%12s: [&c%s&n]\r\n\n", "Site", ban->site);
  else
    sprintf(buf, "%12s: [&c%08lx&n/&c%02u&n]\r\n\n",
	    "IP", (unsigned long) ban->addr, ban->shmask);
  vmStrCat(str, buf);

  if (ban->note)
    vmStrCat(str, ban->note);
  else
    vmStrCat(str, "(nenhuma anotação)\r\n");

  return (vmOK);
}


/*
 * Removes a banned site from banlist.
 */
void free_ban(Ban *ban) {
  if (ban->author)
    free(ban->author);
  if (ban->site)
    free(ban->site);
  if (ban->note)
    free(ban->note);
  free(ban);
}


/*
 * BAN command
 * Syntax: ban [-f] [-s] [-w] [-l <level>] [-e[m|h|d] <duration>] [-i] <addr>
 * Switches:
 *  -f		Fake ban, useful if you want just the warning. This disables
 *		both level and select switches.
 *  -s		Turn select bit on.
 *  -w		Turn warn bit on.
 *  -l <level>	Only <level> and above will be allowed to enter. If ommited,
 *		no-one will be allowed to enter. 0 (zero) means no new players.
 *  -e <days>	Expire time for ban (default to days).
 *  -ed <d>	Expire time for ban, in days (1-365).
 *  -eh <h>	Expire time for ban, in hours (1-48).
 *  -em <m>	Expire time for ban, in minutes (1-1440).
 *		If no -e switch is used, a permanent ban is created.
 *  -i		Assumes that <addr> will be a IP address/mask in the form
 *		xxxxxxxx/xx, using hexadecimal numbers.
 */
ACMD(do_ban) {
  const char *usage =
    "Uso: ban [-f] [-s] [-w] [-l <nível>] [-e[d|h|m] <tempo>] [-i] <endereço>\r\n";

  Ban *ban;
  char host[MAX_INPUT_LENGTH];
  int fake = FALSE, select = FALSE, warn = FALSE, level = LVL_IMPL;
  int i, expire = 0, is_addr = FALSE;
  char mode, submode;
  Editor *ed;

  in_addr_t addr, mask;
  int shmask = 0;

  skip_spaces(&argument);

  if (!*argument) {
    vmString str;
    vmReturn r;
    const char *header = NULL;

    vmStrInit(&str);
    r = show_ban(&str, &header, ch, "");
    if (SUCCESS(r))
      new_page_string(ch->desc, vmStrGet(&str), ps_dynamic, header);
    else
      vmStrFree(&str);

    return;
  }

  strcpy(buf, argument);

  while (*buf) {
    half_chop(buf, arg, buf1);
    if (*arg == '-') {
      mode = *(arg + 1);
      switch (mode) {
	case 'f':
	  fake = TRUE;
	  strcpy(buf, buf1);
	  break;
	case 's':
	  select = TRUE;
	  strcpy(buf, buf1);
	  break;
	case 'w':
	  warn = TRUE;
	  strcpy(buf, buf1);
	  break;
	case 'l':
	  half_chop(buf1, arg, buf);
	  level = atoi(arg);
	  if (level < 0 || level > LVL_IMPL) {
	    ch_printf(ch, "O nível deve estar entre 0 e %d.\r\n", LVL_IMPL);
	    return;
	  }
	  break;
	case 'e':
	  submode = *(arg + 2);
	  half_chop(buf1, arg, buf);
	  expire = atoi(arg);
	  switch (submode) {
	    case 'm':
	      if (expire < 1 || expire > 1440) {
		ch_printf(ch, "O tempo de banimento deve estar entre 1 e 1440 minutos.\r\n");
		ch_printf(ch, "Para tempos maiores, deve-se usar medida em horas ou dias.\r\n");
		return;
	      }
	      expire *= SECS_PER_REAL_MIN;
	      break;
	    case 'h':
	      if (expire < 1 || expire > 48) {
		ch_printf(ch, "O tempo de banimento deve estar entre 1 e 48 horas.\r\n");
		ch_printf(ch, "Para tempos maiores, deve-se usar medida em dias.\r\n");
		return;
	      }
	      expire *= SECS_PER_REAL_HOUR;
	      break;
	    case '\0':
	    case 'd':
	      if (expire < 1 || expire > 365) {
		ch_printf(ch, "O tempo de banimento deve estar entre 1 e 365 dias.\r\n");
		return;
	      }
	      expire *= SECS_PER_REAL_DAY;
	      break;
	    default:
	      ch_print(ch, usage);
	      return;
	  }
	  break;
	case 'i':
	  is_addr = TRUE;
	  strcpy(buf, buf1);
	  break;
	default:
	  ch_print(ch, usage);
	  return;
      }
    } else
      break;
  }

  if (!*buf) {
    ch_print(ch, usage);
    return;
  }

  any_one_arg(buf, host);

  if (fake && !warn) {
    ch_printf(ch, "Banimento sem efeito...\r\n");
    return;
  }

  if (is_addr) {
    int r;

    r = ip_addr(host, &addr, &mask);

    if (r == 1) {
      if (IN_CLASSA(addr))
	mask = IN_CLASSA_NET;
      else if (IN_CLASSB(addr))
	mask = IN_CLASSB_NET;
      else
	mask = IN_CLASSC_NET;
    }

    if (r == 0 || (shmask = getmask(mask)) < 0) {
      ch_printf(ch, "Endereço IP inválido.\r\n");
      return;
    }

    addr &= mask;
  }

  i = 0;
  SLIST_FOR(ban_list, ban) {
    i++;
    if (is_addr && !ban->site) {
      if (addr == ban->addr && mask == ban->mask)
	break;
    } else if (!is_addr && ban->site) {
      if (!strcasecmp(host, ban->site))
	break;
    }
  }
  if (ban) {
    ch_printf(ch, "Este banimento conflita com o banimento número %d.\r\n", i);
    return;
  }

  if (is_addr)
    ch_printf(ch, "Banindo IP %08lx/%02u...\r\n",
	      (unsigned long) addr, (unsigned) shmask);
  else
    ch_printf(ch, "Banindo site '%s'...\r\n", host);

  CREATE(ban, Ban, 1);
  memset((void *) ban, 0, sizeof(Ban));
  ban->created = time(0);
  ban->expire = expire ? time(0) + expire : 0;
  ban->author = strdup(GET_NAME(ch));
  ban->level = level;
  ban->flags = ((fake   ? ban_fake   : 0) |
		(select ? ban_select : 0) |
		(warn   ? ban_warn   : 0));

  if (is_addr) {
    ban->addr = addr;
    ban->mask = mask;
    ban->shmask = shmask;
    ban->site = NULL;
  } else {
    ban->addr = 0;
    ban->mask = 0;
    ban->shmask = 0;
    ban->site = strdup(host);
  }

  ban->note = NULL;

  ch_printf(ch, "Descreva o motivo que leva este site a ser banido do jogo.\r\n");
  ed = create_editor(&ban->note, MAX_BAN_NOTE_LENGTH);
  set_editor_cb(ed, ban_editor_cb, ban);
  editor_start(DESC(ch), ed);
}


int ban_editor_cb(Descriptor *d, int func, void *data) {
  Ban *ban = data;

  if (func == EDITOR_SAVE) {
    smash_tilde(ban->note);
    SLIST_APPEND(ban_list, ban);
    write_ban_list();

    if (ban->site)
      strcpy(buf, ban->site);
    else
      sprintf(buf, "IP %08lx/%02u",
	      (unsigned long) ban->addr, (unsigned) ban->shmask);

    log(logFile | logNrm, MAX(LVL_GOD, GET_INVIS_LEV(d->character)),
	"(GC) %s has banned %s: level %d%s%s%s.",
	ban->author, buf, ban->level,
	BAN_FLAGGED(ban, ban_fake)   ? ", fake"   : "",
	BAN_FLAGGED(ban, ban_select) ? ", select" : "",
	BAN_FLAGGED(ban, ban_warn)   ? ", warn"   : "");
    return (0);
  }

  free_ban(ban);
  return (0);
}


/*
 * UNBAN command
 * Syntax: unban <ban-number>
 */
ACMD(do_unban) {
  const char *usage =
    "Uso: unban [-|+]<número>\r\n";

  int num, i = 0;
  bool enable = false, disable = false;
  Ban *ban;

  skip_spaces(&argument);

  if (*argument == '+')
    enable = true;
  else if (*argument == '-')
    disable = true;

  for (; *argument && !isdigit(*argument) ; argument++);

  if (!*argument) {
    ch_print(ch, usage);
    return;
  }

  num = atoi(argument);

  SLIST_FOR(ban_list, ban)
    if (++i == num)
      break;

  if (!ban) {
    ch_printf(ch, "Banimento não encontrado.\r\n");
    return;
  }

  if (ban->site)
    strcpy(buf, ban->site);
  else
    sprintf(buf, "IP %08lx/%02u",
	    (unsigned long) ban->addr, (unsigned) ban->shmask);

  if (disable) {
    if (BAN_FLAGGED(ban, ban_disabled)) {
      ch_printf(ch, "Mas este banimento já está desabilitado.\r\n");
      return;
    }

    ch_printf(ch, "Banimento desabilitado.\r\n");
    SET_BIT(ban->flags, ban_disabled);
    log(logFile | logNrm, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	"(GC) %s disabled ban on %s.", GET_NAME(ch), buf);
  } else if (enable) {
    if (!BAN_FLAGGED(ban, ban_disabled)) {
      ch_printf(ch, "Mas este banimento já está habilitado.\r\n");
      return;
    }

    ch_printf(ch, "Banimento habilitado.\r\n");
    REMOVE_BIT(ban->flags, ban_disabled);
    log(logFile | logNrm, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	"(GC) %s enabled ban on %s.", GET_NAME(ch), buf);
  } else {
    ch_printf(ch, "Site desbanido.\r\n");
    log(logFile | logNrm, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	"(GC) %s removed ban on %s.", GET_NAME(ch), buf);
    SLIST_REMOVE(ban_list, ban);
    free_ban(ban);
  }

  write_ban_list();
}



/**************************************************************************
 *  Code to check for invalid names (i.e., profanity, etc.)		  *
 *  Written by Sharon P. Goza						  *
 **************************************************************************/

int Valid_Name(char *newname) {
  int i;
  Descriptor *dt;
  char tempname[MAX_INPUT_LENGTH];
  Txt *item;

  Zone *zone;
  MobProto *mob;

  /*
   * Make sure someone isn't trying to create this same name.  We want to
   * do a 'str_cmp' so people can't do 'Bob' and 'BoB'.  The creating login
   * will not have a character name yet and other people sitting at the
   * prompt won't have characters yet.
   */
  SLIST_FOR(descriptor_list, dt)
    if (dt->character && GET_NAME(dt->character) && !str_cmp(GET_NAME(dt->character), newname))
      return (STATE(dt) == CON_PLAYING);

  /* change to lowercase */
  strcpy(tempname, newname);
  for (i = 0; tempname[i]; i++)
    tempname[i] = LOWER(tempname[i]);

  /* Does the desired name contain a string in the invalid list? */
  SLIST_FOR(invalid_names, item)
    if (strstr(tempname, item->data))
      return (0);

  /* Forbid the use of names already used by mobs */
  LIST_FOR(zones, zone, zone_list)
    LIST_FOR(zone->mobs, mob, in_zone)
      if (isexactname(tempname, mob->keyword))
	return (0);

  return (1);
}

void Read_Invalid_List(void) {
  FILE *fp;
  char temp[MAX_LINE_LENGTH];
  Txt *item, *next;

  if ((fp = fopen(FILE_XNAME, "r")) != NULL) {
    SLIST_FOR_SECURE(invalid_names, item, next) {
      SLIST_REMOVE(invalid_names, item);
      free(item->data);
      free(item);
    }
    while (getline(fp, temp, MAX_LINE_LENGTH, ig_empty | strip_nl)) {
      CREATE(item, Txt, 1);
      item->data = strdup(temp);
      SLIST_APPEND(invalid_names, item);
    }
    fclose(fp);
  } else
    log(logError, 0, "couldn't open '%s' for reading", FILE_XNAME);
}

void Write_Invalid_List(void) {
  FILE *fp;
  Txt *item;

  if ((fp = fopen(FILE_XNAME, "w")) != NULL) {
    SLIST_FOR(invalid_names, item)
      fprintf(fp, "%s\n", item->data);
    fclose(fp);
  } else
    log(logError, 0, "couldn't open '%s' for writing", FILE_XNAME);
}
