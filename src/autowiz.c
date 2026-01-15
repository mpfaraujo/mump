/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: autowiz.c
 *  Usage: Immlist/wizlist update routines.
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "interpreter.h"
#include "db.h"

/* Command definitions ______________________________________________________ */
game_command_func do_immlist;

Command cmd_immlist = { 0, POS_DEAD, do_immlist };
Command cmd_wizlist = { 0, POS_DEAD, do_immlist };


/* Defines __________________________________________________________________ */
#define LINE_LEN   78


/* Local structures _________________________________________________________ */
typedef
struct {
  level_t level;
  char sublevel;
  char name[MAX_NAME_LENGTH+1];
}
aw_entry;

typedef
struct {
  level_t level;
  const char *name;
}
aw_level;


/* Local variables __________________________________________________________ */
aw_entry *entries = NULL;
aw_level level_info[] = {
  { LVL_IMPL	, "Deuses Supremos"	},
  { LVL_CREATOR	, "Deuses Criadores"	},
  { LVL_GRGOD	, "Deuses Legisladores"	},
  { LVL_GOD	, "Deuses Guardiães"	},
  { LVL_DEMIGOD	, "Deuses"		},
  { LVL_GRIMM	, "Semi-Deuses"		},
  { LVL_ANCIENT	, "Imortais Sábios"	},
  { LVL_IMM3	, "Imortais (Nível 3)"	},
  { LVL_IMM2	, "Imortais (Nível 2)"	},
  { LVL_IMMORT	, "Imortais (Nível 1)"	},
  { 0, NULL }
};


/* Functions ________________________________________________________________ */
/*
 * Boot function
 */
vmReturn awBoot(void)
{
  slog("Booting autowiz.");

  build_immlists();

  return (vmOK);
}


/*
 * Used to sort the namelist
 */
int aw_sort(const void *v1, const void *v2)
{
  const aw_entry *e1, *e2;

  e1 = (const aw_entry *) v1;
  e2 = (const aw_entry *) v2;

  if (e1->level != e2->level)
    return (e2->level - e1->level);	/* Reverse order */
  if (e1->sublevel != e2->sublevel)
    return (e1->sublevel - e2->sublevel);
  return (strcasecmp(e1->name, e2->name));
}


/*
 * Function to build immlists
 */
void build_immlists(void)
{
  PlayerStore vbuf;
  int i, player_i;
  int thisentry, nent = 0;

  if (entries)
    free(entries);

  CREATE(entries, aw_entry, 1);

  for (i = 0; i <= top_of_p_table; i++) {
    if ((player_i = load_char_raw(i, &vbuf)) < 0)
      continue;
    if (vbuf.level < LVL_IMMORT)
      continue;
    if (IS_SET(vbuf.flags, PLR_FROZEN | PLR_DELETED | PLR_NOWIZLIST))
      continue;

    thisentry = nent++;
    RECREATE(entries, aw_entry, nent + 1);

    entries[thisentry].level = vbuf.level;
    entries[thisentry].sublevel = vbuf.sublevel;
    strcpy(entries[thisentry].name, vbuf.name);
  }

  entries[nent].level = 0;
  entries[nent].sublevel = 0;
  entries[nent].name[0] = '\0';

  qsort(entries, nent, sizeof(aw_entry), aw_sort);
}


/*
 * Show the immlists
 */
ACMD(do_immlist)
{
  vmString str;
  level_t curlev, minlev = LVL_IMMORT, maxlev = LVL_IMPL;
  int i, j;

  if (!ch->desc)
    return;

  if (cmd != &cmd_immlist && cmd != &cmd_wizlist) {
    log(logError, 0, "Invalid cmd (%p) received by do_immlist.", cmd);
    return;
  }

  if (!entries) {
    ch_printf(ch, "As listagens de Imortais e Deuses ainda não foram geradas.\r\n");
    log(logError, 0, "No immortal listing when calling do_immlist!\r\n");
    return;
  }

  vmStrInit(&str);

  if (cmd == &cmd_wizlist) {
    sprintf(buf, "&+3&+W %-76.76s &+n\n\n", "OS DEUSES DO MUNDO DE VITÁLIA");
    vmStrCat(&str, buf);
    vmStrCat(&str, "   Estes são os Deuses do Mundo de Vitália.  Eles possuem grandes poderes e\r\n");
    vmStrCat(&str, "um vasto conhecimento sobre o jogo.  Devido à sua alta posição, devem ser\r\n");
    vmStrCat(&str, "tratados com muito respeito.\r\n");
    minlev = LVL_DEMIGOD;
    maxlev = LVL_IMPL;
  } else {
    sprintf(buf, "&+3&+W %-76.76s &+n\n\n", "OS IMORTAIS DO MUNDO DE VITÁLIA");
    vmStrCat(&str, buf);
    vmStrCat(&str, "   Estes jogadores se tornaram imortais do Mundo de Vitália.  Eles devem ser\r\n");
    vmStrCat(&str, "tratados com bastante respeito, pois possuem muita experiência no jogo.\r\n");
    minlev = LVL_IMMORT;
    maxlev = LVL_GRIMM;
  }

  for (curlev = maxlev; curlev >= minlev; curlev--) {
    for (i = 0; level_info[i].level && level_info[i].level != curlev; i++);
    strcpy(buf1, level_info[i].name);
    sprintf(buf, "\r\n        &5&l %60.60s &n\r\n", strcen(buf1, 60, ' '));
    vmStrCat(&str, buf);

    for (i = 0; entries[i].level && entries[i].level > curlev; i++);

    if (curlev == LVL_DEMIGOD) {
      int sl[3];

      sl[0] = sl[1] = sl[2] = i;

      vmStrCat(&str, "        &W   Dos Iniciantes        Dos Desafios        Dos Renascidos&n\r\n");

      for (;;) {
	while (entries[sl[0]].level == curlev && entries[sl[0]].sublevel != LVL_DEMI_NEWBIE)
	  sl[0]++;
	while (entries[sl[1]].level == curlev && entries[sl[1]].sublevel != LVL_DEMI_QUEST)
	  sl[1]++;
	while (entries[sl[2]].level == curlev && entries[sl[2]].sublevel != LVL_DEMI_REINC)
	  sl[2]++;

	if (entries[sl[0]].level != curlev && entries[sl[1]].level != curlev &&
	    entries[sl[2]].level != curlev)
	  break;

	vmStrCat(&str, "       ");

	for (j = 0; j < 3; j++) {
	  if (entries[sl[j]].level == curlev) {
	    strcpy(buf1, entries[sl[j]].name);
	    sprintf(buf, " %-20.20s", strcen(buf1, 20, ' '));
	    vmStrCat(&str, buf);
	    sl[j]++;
	  } else
	    vmStrCat(&str, "                     ");
	}

	vmStrCat(&str, "\r\n");
      }
    } else if (curlev <= LVL_GRIMM) {
      int c = 0;

      for (; entries[i].level && entries[i].level == curlev; i++) {
	vmStrCat(&str, (c % 5) ? " " : "   ");
	sprintf(buf, "%-14s", entries[i].name);
	vmStrCat(&str, buf);
	if (!(++c % 5))
	  vmStrCat(&str, "\r\n");
      }

      if (c % 5)
	vmStrCat(&str, "\r\n");
    } else {
      buf1[0] = '\0';

      for (; entries[i].level && entries[i].level == curlev; i++) {
	if (buf1[0] && strlen(buf1) + strlen(entries[i].name) + 3 >= LINE_LEN) {
	  sprintf(buf, "%s\r\n", strcen(buf1, LINE_LEN, ' '));
	  vmStrCat(&str, buf);
	  buf1[0] = '\0';
	}

	if (buf1[0])
	  strcat(buf1, "   ");

        strcat(buf1, entries[i].name);
      }

      if (buf1[0]) {
	sprintf(buf, "%s\r\n", strcen(buf1, LINE_LEN, ' '));
	vmStrCat(&str, buf);
      }
    }
  }

  page_string(ch->desc, vmStrGet(&str), ps_dynamic);
}
