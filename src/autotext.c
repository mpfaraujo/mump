/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: autotext.c
 *  Usage: Functions for text file handling (policy, handbook, etc)
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "interpreter.h"
#include "character.h"
#include "handler.h"
#include "editor.h"
#include "filepath.h"

#define READ_SIZE 256

static const time_t unload_time = 15 * SECS_PER_REAL_MIN;

/* Enums ____________________________________________________________________ */
typedef enum {
  atPart = 0x01
} atflag_t;

typedef enum {
  atpNormal,
  atpIndex,
  atpHeader,
  atpFooter
} atpart_t;

/* Structures _______________________________________________________________ */
struct autotext_data {
  const char *id;
  const char *filename;
  atflag_t flags;
  void *buffer;
  time_t changed;
  time_t loaded;
  time_t viewed;
};

struct at_part_data {
  level_t level;
  atpart_t type;
  char *name;
  char *buffer;
};

/* Local text list __________________________________________________________ */
static struct autotext_data atxt[] = {
  { "CREDITS",		FILE_CREDITS,	  0,	    NULL, 0, 0, 0 },
  { "NEWS",		FILE_NEWS,	  atPart,   NULL, 0, 0, 0 },
  { "MOTD",		FILE_MOTD,	  0,	    NULL, 0, 0, 0 },
  { "IMOTD",		FILE_IMOTD,	  0,	    NULL, 0, 0, 0 },
  { "MENU",		FILE_MENU,	  0,	    NULL, 0, 0, 0 },
  { "GREETINGS",	FILE_GREETINGS,	  0,	    NULL, 0, 0, 0 },
  { "HELP",		FILE_HELP_MAIN,	  0,	    NULL, 0, 0, 0 },
  { "INFO",		FILE_INFO,	  atPart,   NULL, 0, 0, 0 },
  { "BACKGROUND",	FILE_BACKGROUND,  0,	    NULL, 0, 0, 0 },
  { "HANDBOOK",		FILE_HANDBOOK,	  atPart,   NULL, 0, 0, 0 },
  { "POLICY",		FILE_POLICIES,	  atPart,   NULL, 0, 0, 0 },
  { "CLAN-POLICY",	FILE_CLANPOL,	  atPart,   NULL, 0, 0, 0 },
  { "INTR-GET-NAME",	FILE_INTRO_1,	  0,	    NULL, 0, 0, 0 },
  { "INTR-GET-CLASS",	FILE_INTRO_2,	  0,	    NULL, 0, 0, 0 },
  { "INTR-GET-EMAIL",	FILE_INTRO_3,	  0,	    NULL, 0, 0, 0 },
  { "INTR-GET-PASSWD",	FILE_INTRO_4,	  0,	    NULL, 0, 0, 0 },
  { "INTR-WAIT-EMAIL",	FILE_INTRO_5,	  0,	    NULL, 0, 0, 0 },
  { "INTR-FIRST-CONN",	FILE_INTRO_6,	  0,	    NULL, 0, 0, 0 },
  { "REBEGIN",		FILE_REBEGIN,	  0,	    NULL, 0, 0, 0 },
  { "EMAIL-APPROVE",	FILE_EMAIL_APPROVE, 0,	    NULL, 0, 0, 0 },
  { "EMAIL-REJECT",	FILE_EMAIL_REJECT, 0,	    NULL, 0, 0, 0 },
  { "EMAIL-CHPASS",	FILE_EMAIL_CHPASS, 0,	    NULL, 0, 0, 0 },
  { "EMAIL-FILE1",	FILE_EMAIL_FILE1, 0,	    NULL, 0, 0, 0 },
  { NULL, NULL, 0, NULL, 0, 0, 0 }
};


/* Local function prototypes ________________________________________________ */
static vmReturn txtLoad(int);
static vmReturn txtUnLoad(int);


/* Local variables __________________________________________________________ */
static char not_available[] = "Texto não disponível no momento.\r\n";
static char not_found[] = "BUG! Por favor, reporte: texto inexistente.\r\n";
static char key_not_found[] = "Palavra-chave não encontrada.\r\n";


/* Functions ________________________________________________________________ */
/*
 * Used to load all files to memory at once.
 */
vmReturn txtBoot(void)
{
  int i;
  int ok = true;

  slog("Reading texts (news, credits, etc).");
  for (i = 0; atxt[i].id; i++)
    if (!SUCCESS(txtLoad(i)))
      ok = false;

  return (ok ? vmOK : vmError);
}


/*
 * Unload all files from memory.
 */
vmReturn txtUnLoadAll(void)
{
  int i;
  int ok = true;

  for (i = 0; atxt[i].id; i++)
    if (atxt[i].buffer)
      if (!SUCCESS(txtUnLoad(i)))
	ok = false;

  return (ok ? vmOK : vmError);
}


/*
 * Load one file to memory.
 */
static vmReturn txtLoad(int i)
{
  FILE *fl;
  char *s, tmp[READ_SIZE + 3];
  struct stat filest;
  time_t mtime;
  vmString str;
  vmReturn r;

  if ((fl = fopen(atxt[i].filename, "r")) == NULL) {
    log(logError, 0, "couldn't read '%s': %s", atxt[i].filename, strerror(errno));
    return (vmError);
  }

  if (fstat(fileno(fl), &filest) < 0) {
    log(logError, 0, "couldn't fstat '%s': %s", atxt[i].filename, strerror(errno));
    mtime = 0;
  } else
    mtime = filest.st_mtime;

  vmStrInit(&str);

  if (atxt[i].flags & atPart) {
    int j, numparts = 0;
    struct at_part_data *part_data;

    CREATE(part_data, struct at_part_data, numparts+1);
    part_data[numparts].level = 0;
    part_data[numparts].type = atpNormal;
    part_data[numparts].name = NULL;
    part_data[numparts].buffer = NULL;

    while (fgets(tmp, READ_SIZE, fl)) {
      prune_crlf(tmp);

      if (tmp[0] == '{' && tmp[strlen(tmp)-1] == '}') {
	tmp[strlen(tmp)-1] = '\0';

	if (numparts) {
	  part_data[numparts-1].buffer = vmStrGet(&str);
	  vmStrInit(&str);
	}

	s = tmp+1;

	if (*s == '#')
	  for (s++; *s && isdigit(*s); s++) {
	    part_data[numparts].level *= 10;
	    part_data[numparts].level += *s - '0';
	  }

	skip_spaces(&s);
	transl_name(s);

	if (*s) {
	  if (isexactname("index", s))
	    part_data[numparts].type = atpIndex;
	  else if (isexactname("header", s))
	    part_data[numparts].type = atpHeader;
	  else if (isexactname("footer", s))
	    part_data[numparts].type = atpFooter;
	  part_data[numparts].name = strdup(s);
	} else {
	  part_data[numparts].name = strdup("index");
	  part_data[numparts].type = atpIndex;
	}

	RECREATE(part_data, struct at_part_data, (++numparts)+1);
	part_data[numparts].level = 0;
	part_data[numparts].type = atpNormal;
	part_data[numparts].name = NULL;
	part_data[numparts].buffer = NULL;
      } else if (numparts) {
	strcat(tmp, "\r\n");
	vmStrCat(&str, tmp);
      }
    }

    if (numparts)
      part_data[numparts-1].buffer = vmStrGet(&str);

    fclose(fl);

    if (atxt[i].buffer != NULL)
      if ((r = txtUnLoad(i)) != vmOK) {
	for (j = 0; j < numparts; j++) {
	  free(part_data[j].name);
	  free(part_data[j].buffer);
	}
	free(part_data);
	return (r);
      }

    atxt[i].buffer = part_data;
  } else {
    while (fgets(tmp, READ_SIZE, fl)) {
      prune_crlf(tmp);
      strcat(tmp, "\r\n");
      vmStrCat(&str, tmp);
    }

    fclose(fl);

    if (atxt[i].buffer != NULL)
      if ((r = txtUnLoad(i)) != vmOK) {
	vmStrFree(&str);
	return (r);
      }

    atxt[i].buffer = vmStrGet(&str);
  }

  atxt[i].changed = mtime;
  atxt[i].loaded = time(0);
  atxt[i].viewed = 0;

  return (vmOK);
}


/*
 * Unload one file from memory.
 */
static vmReturn txtUnLoad(int i)
{
  int j;
  Descriptor *d;

  if (atxt[i].buffer == NULL)
    return (vmError);

  if (atxt[i].flags & atPart) {
    struct at_part_data *part_data = (struct at_part_data *) atxt[i].buffer;

    for (j = 0; part_data[j].name; j++) {
      free(part_data[j].name);
      free(part_data[j].buffer);
    }
  } else {
    SLIST_FOR(descriptor_list, d) {
      if (d->showstr_vector && *d->showstr_vector == (char *) atxt[i].buffer)
	return (vmErrBusy);
      if (d->editor && *d->editor->str == (char *) atxt[i].buffer)
	return (vmErrBusy);
    }
  }
  free(atxt[i].buffer);
  atxt[i].buffer = NULL;
  atxt[i].changed = 0;
  atxt[i].loaded = 0;
  atxt[i].viewed = 0;

  return (vmOK);
}


/*
 * Checks all buffers and frees all those that are not viewed for a long time.
 */
vmReturn txtCheckAll(void)
{
  int i;
  time_t now = time(0);

  for (i = 0; atxt[i].id; i++) {
    if (atxt[i].buffer == NULL)
      continue;

    if (atxt[i].viewed == 0) {
      if (atxt[i].loaded + unload_time < now)
	txtUnLoad(i);
    } else if (atxt[i].viewed + unload_time < now)
      txtUnLoad(i);
  }

  return (vmOK);
}


/*
 * Used to retrieve a text.
 */
char *txtRecall(const char *tx)
{
  int i;
  int need_reload = false;
  struct stat filest;

  for (i = 0; atxt[i].id; i++)
    if (!strcasecmp(tx, atxt[i].id))
      break;

  if (atxt[i].id == NULL) {
    log(logError, 0, "Text not registered in autotext system: '%s'", tx);
    return (not_found);
  }

  if (atxt[i].flags & atPart) {
    log(logError, 0, "Trying to retrieve part-indexed text with txtRecall: '%s'", tx);
    return (not_found);
  }

  if (stat(atxt[i].filename, &filest) < 0)
    log(logError, 0, "couldn't stat '%s': %s", atxt[i].filename, strerror(errno));
  else if (atxt[i].buffer == NULL || filest.st_mtime != atxt[i].changed)
    need_reload = true;

  if (need_reload)
    txtLoad(i);

  if (atxt[i].buffer == NULL)
    return (not_available);
  else {
    atxt[i].viewed = time(0);
    return ((char *) atxt[i].buffer);
  }
}


void txtRecallP(vmString *str, const char *tx, char *argument, level_t level)
{
  int i, j, r;
  int need_reload = false;
  int found = false;
  struct stat filest;

  for (i = 0; atxt[i].id; i++)
    if (!strcasecmp(tx, atxt[i].id))
      break;

  if (atxt[i].id == NULL) {
    log(logError, 0, "Text not registered in autotext system: '%s'", tx);
    vmStrCpy(str, not_found);
    return;
  }

  if (!(atxt[i].flags & atPart)) {
    log(logError, 0, "Trying to retrieve simple text with txtRecallP: '%s'", tx);
    vmStrCpy(str, not_found);
    return;
  }

  if (stat(atxt[i].filename, &filest) < 0)
    log(logError, 0, "couldn't stat '%s': %s", atxt[i].filename, strerror(errno));
  else if (atxt[i].buffer == NULL || filest.st_mtime != atxt[i].changed)
    need_reload = true;

  if (need_reload)
    txtLoad(i);

  if (atxt[i].buffer == NULL)
    vmStrCpy(str, not_available);
  else {
    char name[MAX_INPUT_LENGTH];
    struct at_part_data *part_data = (struct at_part_data *) atxt[i].buffer;

    one_argument(argument, name);
    transl_name(name);

    atxt[i].viewed = time(0);

    /* First of all, try to find an exact match */
    r = 0;
    if (*name)
      for (j = 0; part_data[j].name; j++)
	if (level >= part_data[j].level)
	  if ((r = isexactname(name, part_data[j].name)))
	    break;

    for (j = 0; part_data[j].name; j++) {
      if (level < part_data[j].level)
	continue;

      if (part_data[j].type == atpHeader || part_data[j].type == atpFooter) {
	vmStrCat(str, part_data[j].buffer);
	continue;
      }

      if (*name) {
	if (r) {
	  if (isexactname(name, part_data[j].name))
	    goto found_part;
	} else {
	  if ((r = comp_isname(name, part_data[j].name)))
	    goto found_part;
	}
      } else if (part_data[j].type == atpIndex)
	goto found_part;

      continue;

found_part:
      vmStrCat(str, part_data[j].buffer);
      found++;
    }

    if (!found)
      vmStrCpy(str, key_not_found);
  }
}


/*
 * SHOW AUTOTEXT
 */
vmReturn show_autotext(SHOWPRT)
{
  const char *fmt1 = "[%s] %-20s (%5d) : %-15s : %-8s\r\n";
  const char *fmt2 = "[%s] %-20s (%5d) : %-15s : %-8s   (p: %d)\r\n";

  char time_loaded[SMALL_BUF], time_viewed[SMALL_BUF];
  int i, part;
  size_t len;

  for (i = 0; atxt[i].id; i++) {
    part = 0;
    len = 0;

    if (atxt[i].buffer) {
      if (atxt[i].flags & atPart) {
	struct at_part_data *part_data = (struct at_part_data *) atxt[i].buffer;
	for (; part_data[part].name; part++)
	  len += strlen(part_data[part].buffer);
      } else
	len = strlen((char *) atxt[i].buffer);
    }

    if (atxt[i].loaded)
      strftime(time_loaded, SMALL_BUF, "%b %d %T", localtime(&atxt[i].loaded));
    else
      strcpy(time_loaded, "      ---      ");

    if (atxt[i].viewed)
      strftime(time_viewed, SMALL_BUF, "%T", localtime(&atxt[i].viewed));
    else
      strcpy(time_viewed, "   --   ");

    if (part)
      sprintf(buf, fmt2, YESNO_C(atxt[i].buffer), atxt[i].id,
	      len, time_loaded, time_viewed, part);
    else
      sprintf(buf, fmt1, YESNO_C(atxt[i].buffer), atxt[i].id,
	      len, time_loaded, time_viewed);

    vmStrCat(str, buf);
  }

  *header = "Carr  Nome                 Tamanho . Carregamento    . Visto\r\n";

  return (vmOK);
}
