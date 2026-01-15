/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: gen-list.c
 *  Usage: Complex queries of room, mobile and object databases.
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "character.h"
#include "zone.h"
#include "room.h"
#include "mobile.h"
#include "object.h"
#include "gen-query.h"
#include "special.h"

#include "constants.h"
#include "interpreter.h"
#include "handler.h"
#include "db.h"
#include "color.h"


#if SERVER
# define output(string)		ch_print(list_ch, string)
# define outputf(fmt, args...)	ch_printf(list_ch, fmt , ## args)
#endif


/* Command definitions ______________________________________________________ */
game_command_func do_rlist;
game_command_func do_mlist;
game_command_func do_olist;

Command cmd_mlist	= { LVL_DEMIGOD, POS_DEAD, do_mlist };
Command cmd_olist	= { LVL_DEMIGOD, POS_DEAD, do_olist };
Command cmd_rlist	= { LVL_DEMIGOD, POS_DEAD, do_rlist };


/* Local constants __________________________________________________________ */
#define LINE_FIELD_LENGTH	65
#define MAX_SHOW_FIELDS		16


/* Local structures _________________________________________________________ */
struct field_data {
  int len;
  int type;
  const char *tit;
};


/* Local variables __________________________________________________________ */
static bool strvector_listed = false;
static Character *list_ch = NULL;


/* ************************************************************************** *
 *    SUPPORT FUNCTIONS                                                       *
 * ************************************************************************** */

static void list_strvector(const char *head, const char **list,
	const query_shortcut *sh_cuts) {
  int i, count;

  *buf = '\0';

  if (strvector_listed)
    output("\n");

  outputf("&WPossíveis valores para '&g%s&W':&n\r\n", head);
  for (i = 0, count = 0; list[i]; i++) {
    if (!isalpha(*list[i]) && !isdigit(*list[i]))	/* reserved values */
      continue;

    sprintf(END_OF(buf), " %-14s", list[i]);
    if (!(++count % 5))
      strcat(buf, "\r\n");
  }
  if (count % 5)
    strcat(buf, "\r\n");

  if (sh_cuts)
    for (i = 0, count = 0; sh_cuts[i].id; i++)
      sprintf(END_OF(buf), " %-14s -> %s\r\n",
	      sh_cuts[i].id, sh_cuts[i].value);

  output(buf);
  strvector_listed = true;
}

static int build_bitlist(char *dst, bitvector_t value, const char **list) {
  int i, count = 0;

  for (i = 0; list[i]; i++) {
    if (!isalpha(*list[i]) && !isdigit(*list[i]))	/* reserved values */
      continue;

    count++;

    if (!dst)
      continue;

    if (value & (1 << i))
      *dst = *list[i];
    else
      *dst = '·';
    dst++;
  }

  if (dst)
    *dst = '\0';

  return (count);
}

static int build_bitlistx(char *dst, unsigned char *value, const char **list) {
  int i, count = 0;

  for (i = 0; list[i]; i++) {
    if (!isalpha(*list[i]) && !isdigit(*list[i]))	/* reserved values */
      continue;

    count++;

    if (!dst)
      continue;

    if (CHK(value, i))
      *dst = *list[i];
    else
      *dst = '·';
    dst++;
  }

  if (dst)
    *dst = '\0';

  return (count);
}


/* ************************************************************************** *
 *    ROOM LISTING                                                            *
 * ************************************************************************** */

ACMD(do_rlist) {
  struct query_data {
    int min, max;
    qry_t_range zon;
    qry_t_range lvl;
    qry_t_type sect;
    qry_t_bitv flg;
    Room *link;
    SpecProc *spec;
    qry_t_show show;
  };

  enum field_types {
    fldZon,
    fldLvl,
    fldSect,
    fldFlg,
    fldSpec
  };

  const char *show_fields[] = {
    "ZON",
    "LVL",
    "SECT",
    "FLG",
    "SPEC",
    NULL
  };

  const char *field_title[] = {
    "Área",
    "Nível",
    "Setor",
    "Flags",
    "SpecProc",
    NULL
  };

  const query_shortcut show_shortcuts[] = {
    { "ALL", "ZON,LVL,SECT,FLG" },
    { NULL, NULL },
  };

  const char *usage =
    "rlist [<intervalo>] [zon:<áreas>] [lvl:<níveis>] [sect:<setores>]\r\n"
    "      [flg:<flags>] [link:<sala>] [spec:<specproc>] [show:<campos>]\r\n";

  char *s;
  struct query_data query;
  struct field_data fields[MAX_SHOW_FIELDS];
  int r, num_fields = 0, show_title = true;
  int ln_tail_sz = LINE_FIELD_LENGTH;
  int i, count = 0;
  Zone *zone;
  Room *room;
  vmString str;

  /*
   * Private functions.
   */
  void clear_query(void) {
    query.min = NOWHERE;
    query.max = NOWHERE;
    query.link = NULL;
    query.spec = NULL;
    clear_qry_t_range(&query.zon);
    clear_qry_t_range(&query.lvl);
    clear_qry_t_type(&query.sect);
    clear_qry_t_bitv(&query.flg);
    clear_qry_t_show(&query.show);
  }

  /*
   * Var inits.
   */
  list_ch = ch;
  strvector_listed = false;
  memset(&query, 0, sizeof(query));
  clear_query();

  /*
   * Help message.
   */
  argument = one_argument(argument, arg);

  if (!*arg)
    goto show_usage;

  /*
   * Parse command-line parameters.
   */
  for (; *arg; argument = one_argument(argument, arg)) {
    if ((s = strchr(arg, ':')) != NULL) {
      *(s++) = '\0';

      if (!strcasecmp(arg, "zon")) {
	if ((r = query_range(s, &query.zon)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "lvl")) {
	if ((r = query_range(s, &query.lvl)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "sect")) {
	if (*s == '?')
	  list_strvector(arg, sector_types, NULL);
	else if ((r = query_type(s, &query.sect, sector_types, NULL)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "flg")) {
	if (*s == '?')
	  list_strvector(arg, room_bits, NULL);
	else if ((r = query_bitv(s, &query.flg, room_bits, NULL)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "link")) {
	if (*s == '\0' || !is_number(s))
	  goto room_error;
	r = atoi(s);
	if ((query.link = get_room_by_vnum(r)) == NULL)
	  goto room_not_found;
      } else if (!strcasecmp(arg, "spec")) {
	if ((query.spec = find_special(s, 0)) == NULL)
	  goto spec_not_found;
      } else if (!strcasecmp(arg, "show")) {
	if (*s == '?')
	  list_strvector(arg, show_fields, show_shortcuts);
	else if ((r = query_show(s, &query.show, show_fields, show_shortcuts)) != vmOK)
	  goto query_error;
      } else
	goto arg_error;

    } else if (strchr(arg, '-') != NULL) {
      if (query.min != NOWHERE || query.max != NOWHERE) {
	output("Erro: Intervalo de salas definido múltiplas vezes.\r\n");
	goto end;
      } else if (sscanf(arg, "%d-%d", &query.min, &query.max) != 2) {
	output("Erro no intervalo de salas: falha na interpretação.\r\n");
	goto end;
      } else if (query.min < 0 || query.max < 0) {
	output("Erro no intervalo de salas: valores inválidos.\r\n");
	goto end;
      }

      if (query.min > query.max) {
	int tmp = query.min;
	query.min = query.max;
	query.max = tmp;
      }
    } else {
      outputf("Parâmetro não reconhecido: %s\r\n", arg);
      goto end;
    }
  }

  if (strvector_listed)
    goto end;

  /*
   * Calculate fields.
   */
  for (i = 0; show_fields[i]; i++) {
    int len;

    if (num_fields >= MAX_SHOW_FIELDS)
      break;

    if (!check_show(i, &query.show))
      continue;

    switch (i) {
      case fldZon:
	len = 3;
	break;
      case fldLvl:
	len = 3;
	break;
      case fldSect:
	len = 10;
	break;
      case fldFlg:
	len = build_bitlist(NULL, 0, room_bits);
	break;
      case fldSpec:
	len = 15;
	break;
      default:
	continue;
    }

    ln_tail_sz -= (fields[num_fields].len = len) + 1;
    fields[num_fields].tit = field_title[i];
    fields[num_fields].type = i;
    num_fields++;
  }

  if (ln_tail_sz < 20)
    show_title = false;

  vmStrInit(&str);

  LIST_FOR(zones, zone, zone_list) LIST_FOR(zone->rooms, room, in_zone) {
    if (query.min != NOWHERE && room->vnum < query.min)
      continue;
    if (query.max != NOWHERE && room->vnum > query.max)
      continue;
    if (!check_range(room->zone->vnum, &query.zon))
      continue;
    if (!check_range(room->level, &query.lvl))
      continue;
    if (!check_type(SECT(room), &query.sect))
      continue;
    if (!check_bitv(ROOM_FLAGS(room), &query.flg))
      continue;
    if (query.link) {
      for (i = 0; i < NUM_OF_DIRS; i++)
	if (room->exit[i] &&
	    room->exit[i]->room == query.link)
	  break;
      if (i >= NUM_OF_DIRS)
	continue;
    }
    if (query.spec)
      if (room->special != query.spec)
	continue;

    sprintf(buf, "%3d. [&g%5d&n]", ++count, room->vnum);

    if (num_fields == 0)
      sprintf(END_OF(buf), " %s\r\n", room->name);
    else {
      if (show_title)
	sprintf(END_OF(buf), " %-*.*s", ln_tail_sz, ln_tail_sz, room->name);
      for (i = 0; i < num_fields; i++) {
	switch (fields[i].type) {
	  case fldZon:
	    sprintf(END_OF(buf), " %*d", fields[i].len, room->zone->vnum);
	    break;
	  case fldLvl:
	    sprintf(END_OF(buf), " %*d", fields[i].len, room->level);
	    break;
	  case fldSect:
	    sprinttype(SECT(room), sector_types, buf1);
	    sprintf(END_OF(buf), " %-*.*s", fields[i].len, fields[i].len, buf1);
	    break;
	  case fldFlg:
	    build_bitlist(buf1, ROOM_FLAGS(room), room_bits);
	    sprintf(END_OF(buf), " %-*.*s", fields[i].len, fields[i].len, buf1);
	    break;
	  case fldSpec:
	    sprintf(END_OF(buf), " %-*.*s", fields[i].len, fields[i].len,
		    room->special ? room->special->id : " - ");
	    break;
	  default:
	    continue;
	}
      }
      strcat(buf, "\r\n");
    }

    vmStrCat(&str, buf);
  }

  if (count) {
    sprintf(buf, "\n  Total: &c%3d&n %s.\r\n",
	    count, PLURAL(count, "sala", "salas"));
    vmStrCat(&str, buf);

    sprintf(buf, "&W%-3.3s  %-7.7s", "Número", "VNum");
    if (num_fields == 0)
      sprintf(END_OF(buf), " %s&n\r\n", "Título");
    else {
      if (show_title)
	sprintf(END_OF(buf), " %-*.*s", ln_tail_sz, ln_tail_sz, "Título");
      for (i = 0; i < num_fields; i++)
	sprintf(END_OF(buf), " %-*.*s", fields[i].len, fields[i].len,
		fields[i].tit);
      strcat(buf, "&n\r\n");
    }

    new_page_string(DESC(ch), vmStrGet(&str), ps_dynamic, buf);
  } else {
    vmStrFree(&str);
    output("Nenhuma sala.\r\n");
  }

  goto end;

query_error:
  outputf("Erro no parâmetro '%s': %s.\r\n", arg,
	  r == vmErrInternal    ? "erro interno" :
	  r == vmErrParse       ? "falha na interpretação" :
	  r == vmErrAlreadySet  ? "valor ou parâmetro já definido" :
	  r == vmErrUnknownName ? "valor desconhecido" :
	  "erro desconhecido");
  goto show_usage;

room_error:
  outputf("Erro no parâmetro '%s': número de sala inválido.\r\n", arg);
  goto show_usage;

room_not_found:
  outputf("Erro no parâmetro '%s': sala inexistente.\r\n", arg);
  goto end;

spec_not_found:
  outputf("Erro no parâmetro '%s': SpecProc inexistente.\r\n", arg);
  goto end;

arg_error:
  outputf("Erro: parâmetro '%s' não é reconhecido.\r\n", arg);
  goto show_usage;

show_usage:
  output(usage);

end:
  clear_query();
  list_ch = NULL;
}


/* ************************************************************************** *
 *    MOBILE LISTING                                                          *
 * ************************************************************************** */

ACMD(do_mlist) {
  struct query_data {
    int min, max;
    char name[MAX_INPUT_LENGTH];
    qry_t_range zon;
    qry_t_type sex;
    qry_t_range lvl;
    qry_t_range hit;
    qry_t_range ac;
    qry_t_range gold;
    qry_t_range exp;
    qry_t_range dam;
    qry_t_type bha;
    qry_t_bitv flg;
    qry_t_bitvx aff;
    qry_t_range align;
    SpecProc *spec;
    qry_t_show show;
  };

  enum field_types {
    fldZon,
    fldSex,
    fldLvl,
    fldHit,
    fldAC,
    fldGold,
    fldExp,
    fldDam,
    fldAttack,
    fldFlg,
    fldAff,
    fldAlign,
    fldSpec
  };

  static const char *show_fields[] = {
    "ZON",
    "SEX",
    "LVL",
    "HIT",
    "AC",
    "GOLD",
    "EXP",
    "DAM",
    "BHA",
    "FLG",
    "AFF",
    "ALIGN",
    "SPEC",
    NULL
  };

  static const char *field_title[] = {
    "Área",
    "Sexo",
    "Nível",
    "Hp",
    "AC",
    "Moedas",
    "Experiência",
    "DanoMédio",
    "Ataque",
    "Flags",
    "Afetamentos",
    "Alinhamento",
    "Spec-Proc",
    NULL
  };

  const char *usage =
    "mlist [<nome>] [<intervalo>] [zon:<áreas>] [sex:<sexo>] [lvl:<níveis>]\r\n"
    "      [hit:<valores>] [ac:<valores>] [gold:<valores>] [exp:<valores>]\r\n"
    "      [avgdam:<valores>] [bha:<ataques>] [flg:<flags>] [aff:<flags>]\r\n"
    "      [align:<valores>] [spec:<specproc>] [show:<campos>]\r\n";

  Zone *zone;
  MobProto *mproto;
  char *s;
  struct query_data query;
  struct field_data fields[MAX_SHOW_FIELDS];
  int r, num_fields = 0, show_title = true;
  int ln_tail_sz = LINE_FIELD_LENGTH;
  int i, j, count = 0;
  vmString str;

  float mobhp, mobdam;

  /*
   * Private functions.
   */
  void clear_query(void) {
    query.min = NOBODY;
    query.max = NOBODY;
    query.name[0] = '\0';
    query.spec = NULL;
    clear_qry_t_range(&query.zon);
    clear_qry_t_type(&query.sex);
    clear_qry_t_range(&query.lvl);
    clear_qry_t_range(&query.hit);
    clear_qry_t_range(&query.ac);
    clear_qry_t_range(&query.gold);
    clear_qry_t_range(&query.exp);
    clear_qry_t_range(&query.dam);
    clear_qry_t_type(&query.bha);
    clear_qry_t_bitv(&query.flg);
    clear_qry_t_bitvx(&query.aff);
    clear_qry_t_range(&query.align);
    clear_qry_t_show(&query.show);
  }


  /*
   * Var inits.
   */
  list_ch = ch;
  strvector_listed = false;
  memset(&query, 0, sizeof(query));
  clear_query();

  /*
   * Help message.
   */
  argument = one_argument(argument, arg);

  if (!*arg)
    goto show_usage;

  /*
   * Parse command-line parameters.
   */
  for (; *arg; argument = one_argument(argument, arg)) {
    if ((s = strchr(arg, ':')) != NULL) {
      *(s++) = '\0';

      if (!strcasecmp(arg, "zon")) {
	if ((r = query_range(s, &query.zon)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "sex")) {
	if (*s == '?')
	  list_strvector(arg, genders, NULL);
	else if ((r = query_type(s, &query.sex, genders, NULL)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "lvl")) {
	if ((r = query_range(s, &query.lvl)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "hit")) {
	if ((r = query_range(s, &query.hit)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "ac")) {
	if ((r = query_range(s, &query.ac)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "gold")) {
	if ((r = query_range(s, &query.gold)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "exp")) {
	if ((r = query_range(s, &query.exp)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "avgdam")) {
	if ((r = query_range(s, &query.dam)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "bha")) {
	if (*s == '?')
	  list_strvector(arg, hit_types, NULL);
	else if ((r = query_type(s, &query.bha, hit_types, NULL)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "flg")) {
	if (*s == '?')
	  list_strvector(arg, action_bits, NULL);
	else if ((r = query_bitv(s, &query.flg, action_bits, NULL)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "aff")) {
	if (*s == '?')
	  list_strvector(arg, affected_bits, NULL);
	else if ((r = query_bitvx(s, &query.aff, AFF_BITVECTOR_SZ, affected_bits, NULL)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "align")) {
	if ((r = query_range(s, &query.align)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "spec")) {
	if ((query.spec = find_special(s, 0)) == NULL)
	  goto spec_not_found;
      } else if (!strcasecmp(arg, "show")) {
	if (*s == '?')
	  list_strvector(arg, show_fields, NULL);
	else if ((r = query_show(s, &query.show, show_fields, NULL)) != vmOK)
	  goto query_error;
      } else
	goto arg_error;

    } else if (isdigit(*arg) && strchr(arg, '-') != NULL) {
      if (query.min != NOBODY || query.max != NOBODY) {
	output("Erro: Intervalo de mobs definido múltiplas vezes.\r\n");
	goto end;
      } else if (sscanf(arg, "%d-%d", &query.min, &query.max) != 2) {
	output("Erro no intervalo de mobs: falha na interpretação.\r\n");
	goto end;
      } else if (query.min < 0 || query.max < 0) {
	output("Erro no intervalo de mobs: valores inválidos.\r\n");
	goto end;
      }

      if (query.min > query.max) {
	int tmp = query.min;
	query.min = query.max;
	query.max = tmp;
      }
    } else if (isalpha(*arg) && query.name[0] == '\0') {
      strcpy(query.name, arg);
      transl_name(query.name);
    } else {
      outputf("Parâmetro não reconhecido: %s\r\n", arg);
      goto end;
    }
  }

  if (strvector_listed)
    goto end;

  /*
   * Calculate fields.
   */
  for (i = 0; show_fields[i]; i++) {
    int len;

    if (num_fields >= MAX_SHOW_FIELDS)
      break;

    if (!check_show(i, &query.show))
      continue;

    switch (i) {
      case fldZon:
	len = 3;
	break;
      case fldSex:
	len = 4;
	break;
      case fldLvl:
	len = 3;
	break;
      case fldHit:
      case fldAC:
      case fldDam:
	len = 5;
	break;
      case fldGold:
      case fldExp:
	len = 10;
	break;
      case fldAttack:
	len = 6;
	break;
      case fldFlg:
	len = build_bitlist(NULL, 0, action_bits);
	break;
      case fldAff:
	len = build_bitlistx(NULL, NULL, affected_bits);
	break;
      case fldAlign:
	len = 6;
	break;
      case fldSpec:
	len = 15;
	break;
      default:
	continue;
    }

    ln_tail_sz -= (fields[num_fields].len = len) + 1;
    fields[num_fields].tit = field_title[i];
    fields[num_fields].type = i;
    num_fields++;
  }

  if (ln_tail_sz < 20)
    show_title = false;

  vmStrInit(&str);

  LIST_FOR(zones, zone, zone_list) LIST_FOR(zone->mobs, mproto, in_zone) {
    if (query.min != NOBODY && mproto->vnum < query.min)
      continue;
    if (query.max != NOBODY && mproto->vnum > query.max)
      continue;
    if (!isname(query.name, mproto->keyword))
      continue;
    if (!check_range(mproto->zone->vnum, &query.zon))
      continue;
    if (!check_type(mproto->sex, &query.sex))
      continue;
    if (!check_range(mproto->level, &query.lvl))
      continue;

    mobhp = mproto->hp.num * (mproto->hp.size + 1) / 2.0 + mproto->hp.bonus;

    if (!check_range(mobhp, &query.hit))
      continue;
    if (!check_range(mproto->armor, &query.ac))
      continue;
    if (!check_range(mproto->gold, &query.gold))
      continue;
    if (!check_range(mproto->exp, &query.exp))
      continue;

    mobdam = mproto->bhd.num * (mproto->bhd.size + 1) / 2.0 + mproto->bhd.bonus;

    if (!check_range(mobdam, &query.dam))
      continue;
    if (!check_type(mproto->attack_type, &query.bha))
      continue;
    if (!check_bitv(mproto->flags, &query.flg))
      continue;
    if (!check_bitvx(mproto->affect_bits, &query.aff))
      continue;
    if (!check_range(mproto->align, &query.align))
      continue;

    if (query.spec)
      if (mproto->special != query.spec)
	continue;

    sprintf(buf, "%3d. [&g%5d&n]", ++count, mproto->vnum);

    if (num_fields == 0) {
      sprintf(END_OF(buf), " %s\r\n", mproto->name);
    } else {
      if (show_title)
	sprintf(END_OF(buf), " %-*.*s", ln_tail_sz, ln_tail_sz, mproto->name);

      for (j = 0; j < num_fields; j++) {
	switch (fields[j].type) {
	  case fldZon:
	    sprintf(END_OF(buf), " %*d", fields[i].len, mproto->zone->vnum);
	    break;
	  case fldSex:
	    sprinttype(mproto->sex, genders, buf1);
	    sprintf(END_OF(buf), " %-*.*s", fields[j].len, fields[j].len, buf1);
	    break;
	  case fldLvl:
	    sprintf(END_OF(buf), " %*d", fields[j].len, mproto->level);
	    break;
	  case fldHit:
	    sprintf(END_OF(buf), " %*.0f", fields[j].len, mobhp);
	    break;
	  case fldAC:
	    sprintf(END_OF(buf), " %*d", fields[j].len, mproto->armor);
	    break;
	  case fldGold:
	    sprintf(END_OF(buf), " %*lu", fields[j].len, mproto->gold);
	    break;
	  case fldExp:
	    sprintf(END_OF(buf), " %*lu", fields[j].len, mproto->exp);
	    break;
	  case fldDam:
	    sprintf(END_OF(buf), " %*.1f", fields[j].len, mobdam);
	    break;
	  case fldAttack:
	    sprinttype(mproto->attack_type, hit_types, buf1);
	    sprintf(END_OF(buf), " %-*.*s", fields[j].len, fields[j].len, buf1);
	    break;
	  case fldFlg:
	    build_bitlist(buf1, mproto->flags, action_bits);
	    sprintf(END_OF(buf), " %-*.*s", fields[j].len, fields[j].len, buf1);
	    break;
	  case fldAff:
	    build_bitlistx(buf1, mproto->affect_bits, affected_bits);
	    sprintf(END_OF(buf), " %-*.*s", fields[j].len, fields[j].len, buf1);
	    break;
	  case fldAlign:
	    sprintf(END_OF(buf), " %*d", fields[j].len, mproto->align);
	    break;
	  case fldSpec:
	    sprintf(END_OF(buf), " %-*.*s", fields[j].len, fields[j].len,
		    mproto->special ? mproto->special->id : " - ");
	    break;
	  default:
	    continue;
	}
      }
      strcat(buf, "\r\n");
    }

    vmStrCat(&str, buf);
  }

  if (count) {
    sprintf(buf, "\n  Total: &c%3d&n %s.\r\n",
	    count, PLURAL(count, "monstro", "monstros"));
    vmStrCat(&str, buf);

    sprintf(buf, "&W%-3.3s  %-7.7s", "Número", "VNum");
    if (num_fields == 0)
      sprintf(END_OF(buf), " %s&n\r\n", "Nome");
    else {
      if (show_title)
	sprintf(END_OF(buf), " %-*.*s", ln_tail_sz, ln_tail_sz, "Nome");
      for (j = 0; j < num_fields; j++)
	sprintf(END_OF(buf), " %-*.*s", fields[j].len, fields[j].len,
		fields[j].tit);
      strcat(buf, "&n\r\n");
    }

    new_page_string(DESC(ch), vmStrGet(&str), ps_dynamic, buf);
  } else {
    vmStrFree(&str);
    output("Nenhum monstro.\r\n");
  }

  goto end;

query_error:
  outputf("Erro no parâmetro '%s': %s.\r\n", arg,
	  r == vmErrInternal    ? "erro interno" :
	  r == vmErrParse       ? "falha na interpretação" :
	  r == vmErrAlreadySet  ? "valor ou parâmetro já definido" :
	  r == vmErrUnknownName ? "valor desconhecido" :
	  "erro desconhecido");
  goto show_usage;

spec_not_found:
  outputf("Erro no parâmetro '%s': SpecProc inexistente.\r\n", arg);
  goto end;

arg_error:
  outputf("Erro: parâmetro '%s' não é reconhecido.\r\n", arg);
  goto show_usage;

show_usage:
  output(usage);

end:
  clear_query();
  list_ch = NULL;
}




/* ************************************************************************** *
 *    OBJECT LISTING                                                          *
 * ************************************************************************** */

ACMD(do_olist) {
  struct query_data {
    int min, max;
    char name[MAX_INPUT_LENGTH];
    qry_t_range zon;
    qry_t_type type;
    qry_t_range lvl;
    qry_t_range v[OBJ_VALS];
    qry_t_bitv wear;
    qry_t_bitv flg;
    qry_t_bitvx aff;
    qry_t_mrange aplf;
    qry_t_range apl[TOP_APPLY_NUM];
    SpecProc *spec;
    qry_t_show show;
  };

  enum field_types {
    fldZon,
    fldType,
    fldLvl,
    fldV0,
    fldV1,
    fldV2,
    fldV3,
    fldV4,
    fldV5,
    fldWear,
    fldFlg,
    fldAff,
    fldApl,
    fldAplStr,
    fldAplDex,
    fldAplInt,
    fldAplWis,
    fldAplCon,
    fldAplCha,
    fldAplClass,
    fldAplLevel,
    fldAplAge,
    fldAplWeight,
    fldAplHeight,
    fldAplMana,
    fldAplHit,
    fldAplMove,
    fldAplGold,
    fldAplExp,
    fldAplAC,
    fldAplHitRoll,
    fldAplDamRoll,
    fldAplSavPara,
    fldAplSavRod,
    fldAplSavPetri,
    fldAplSavBreath,
    fldAplSavSpell,
    fldSpec
  };

  const char *show_fields[] = {
    "ZON",
    "TYPE",
    "LVL",
    "V0",
    "V1",
    "V2",
    "V3",
    "V4",
    "V5",
    "WEAR",
    "FLG",
    "AFF",
    "APL",
    "STR",
    "DEX",
    "INT",
    "WIS",
    "CON",
    "CHA",
    "CLASS",
    "LEVEL",
    "AGE",
    "WEIGHT",
    "HEIGHT",
    "MANA",
    "HIT",
    "MOVE",
    "GOLD",
    "EXP",
    "AC",
    "HITROLL",
    "DAMROLL",
    "SAV-PARA",
    "SAV-ROD",
    "SAV-PETRI",
    "SAV-BREATH",
    "SAV-SPELL",
    "SPEC",
    NULL
  };

  const char *field_title[] = {
    "Área",
    "Tipo",
    "Nível",
    "V0",
    "V1",
    "V2",
    "V3",
    "V4",
    "V5",
    "Veste",
    "Flags",
    "Afeta",
    "Aplica",
    "Str",
    "Dex",
    "Int",
    "Wis",
    "Con",
    "Cha",
    "Cl",
    "Nv",
    "Idade",
    "Peso",
    "Altura",
    "Mn",
    "Hp",
    "Mv",
    "Ouro",
    "Exp",
    "AC",
    "Hit",
    "Dam",
    "SPara",
    "SRod",
    "SPetri",
    "SBreath",
    "SSpell",
    "SpecProc",
    NULL
  };

  const query_shortcut show_shortcuts[] = {
    { "COMBAT",	"STR,DEX,AC,HITROLL,DAMROLL"				 },
    { "POINTS",	"HIT,MANA,MOVE"						 },
    { "SAVES",	"SAV-PARA,SAV-ROD,SAV-PETRI,SAV-BREATH,SAV-SPELL"	 },
    { "STATS",	"STR,DEX,INT,WIS,CON,CHA"				 },
    { "ILLEGAL","CLASS,LEVEL,GOLD,EXP"					 },
    { "VS",	"V0,V1,V2,V3"						 },
    { NULL, NULL },
  };

  const char *usage =
    "olist [<nome>] [<intervalo>] [zon:<áreas>] [type:<tipos>] [lvl:<níveis>]\r\n"
    "      [v0:<valores>] [v1:<valores>] [v2:<valores>] [v3:<valores>]\r\n"
    "      [v4:<valores>] [v5:<valores>] [wear:<flags>] [flg:<flags>] [aff:<flags>]\r\n"
    "      [apl:<flags>] [spec:<specproc>] [show:<campos>]\r\n";

  Zone *zone;
  ObjProto *oproto;
  char *s;
  struct query_data query;
  struct field_data fields[MAX_SHOW_FIELDS];
  int r, num_fields = 0, show_title = true;
  int ln_tail_sz = LINE_FIELD_LENGTH;
  int i, j, count = 0;
  bitvector_t tmp;
  vmString str;

  /*
   * Private functions.
   */
  void clear_query(void) {
    int i;

    query.min = NOTHING;
    query.max = NOTHING;
    query.name[0] = '\0';
    query.spec = NULL;
    clear_qry_t_range(&query.zon);
    clear_qry_t_type(&query.type);
    clear_qry_t_range(&query.lvl);
    for (i = 0; i < OBJ_VALS; i++)
      clear_qry_t_range(&query.v[i]);
    clear_qry_t_bitv(&query.wear);
    clear_qry_t_bitv(&query.flg);
    clear_qry_t_bitvx(&query.aff);
    clear_qry_t_mrange(&query.aplf);
    for (i = 0; i < TOP_APPLY_NUM; i++)
      clear_qry_t_range(&query.apl[i]);
    clear_qry_t_show(&query.show);
  }

  int get_affect_for(ObjProto *o, int loc) {
    int i;
    for (i = 0; i < MAX_OBJ_AFFECT; i++)
      if (o->data.affect_fields[i].location == loc)
	return (o->data.affect_fields[i].modifier);
    return (0);
  }


  /*
   * Var inits.
   */
  list_ch = ch;
  strvector_listed = false;
  memset(&query, 0, sizeof(query));
  clear_query();

  /*
   * Help message.
   */
  argument = one_argument(argument, arg);

  if (!*arg)
    goto show_usage;

  /*
   * Parse command-line parameters.
   */
  for (; *arg; argument = one_argument(argument, arg)) {
    if ((s = strchr(arg, ':')) != NULL) {
      *(s++) = '\0';

      if (!strcasecmp(arg, "zon")) {
	if ((r = query_range(s, &query.zon)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "type")) {
	if (*s == '?')
	  list_strvector(arg, item_types, NULL);
	else if ((r = query_type(s, &query.type, item_types, NULL)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "lvl")) {
	if ((r = query_range(s, &query.lvl)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "v0")) {
	if ((r = query_range(s, &query.v[0])) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "v1")) {
	if ((r = query_range(s, &query.v[1])) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "v2")) {
	if ((r = query_range(s, &query.v[2])) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "v3")) {
	if ((r = query_range(s, &query.v[3])) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "v4")) {
	if ((r = query_range(s, &query.v[4])) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "v5")) {
	if ((r = query_range(s, &query.v[5])) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "wear")) {
	if (*s == '?')
	  list_strvector(arg, wear_bits, NULL);
	else if ((r = query_bitv(s, &query.wear, wear_bits, NULL)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "flg")) {
	if (*s == '?')
	  list_strvector(arg, extra_bits, NULL);
	else if ((r = query_bitv(s, &query.flg, extra_bits, NULL)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "aff")) {
	if (*s == '?')
	  list_strvector(arg, affected_bits, NULL);
	else if ((r = query_bitvx(s, &query.aff, AFF_BITVECTOR_SZ, affected_bits, NULL)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "apl")) {
	if (*s == '?')
	  list_strvector(arg, apply_types, NULL);
	else if ((r = query_multirange(s, &query.aplf, query.apl, apply_types, NULL)) != vmOK)
	  goto query_error;
      } else if (!strcasecmp(arg, "spec")) {
	if ((query.spec = find_special(s, 0)) == NULL)
	  goto spec_not_found;
      } else if (!strcasecmp(arg, "show")) {
	if (*s == '?')
	  list_strvector(arg, show_fields, show_shortcuts);
	else if ((r = query_show(s, &query.show, show_fields, show_shortcuts)) != vmOK)
	  goto query_error;
      } else
	goto arg_error;

    } else if (isdigit(*arg) && strchr(arg, '-') != NULL) {
      if (query.min != NOTHING || query.max != NOTHING) {
	output("Erro: Intervalo de objetos definido múltiplas vezes.\r\n");
	goto end;
      } else if (sscanf(arg, "%d-%d", &query.min, &query.max) != 2) {
	output("Erro no intervalo de objetos: falha na interpretação.\r\n");
	goto end;
      } else if (query.min < 0 || query.max < 0) {
	output("Erro no intervalo de objetos: valores inválidos.\r\n");
	goto end;
      }

      if (query.min > query.max) {
	int tmp = query.min;
	query.min = query.max;
	query.max = tmp;
      }
    } else if (isalpha(*arg) && query.name[0] == '\0') {
      strcpy(query.name, arg);
      transl_name(query.name);
    } else {
      outputf("Parâmetro não reconhecido: %s\r\n", arg);
      goto end;
    }
  }

  if (strvector_listed)
    goto end;

  /*
   * Calculate fields.
   */
  for (i = 0; show_fields[i]; i++) {
    int len;

    if (num_fields >= MAX_SHOW_FIELDS)
      break;

    if (!check_show(i, &query.show))
      continue;

    switch (i) {
      case fldZon:
	len = 3;
	break;
      case fldType:
	len = 8;
	break;
      case fldLvl:
	len = 3;
	break;
      case fldV0:
      case fldV1:
      case fldV2:
      case fldV3:
      case fldV4:
      case fldV5:
	len = 5;
	break;
      case fldWear:
	len = build_bitlist(NULL, 0, wear_bits);
	break;
      case fldFlg:
	len = build_bitlist(NULL, 0, extra_bits);
	break;
      case fldAff:
	len = build_bitlistx(NULL, 0, affected_bits);
	break;
      case fldApl:
	len = build_bitlist(NULL, 0, apply_types);
	break;
      case fldAplStr:
      case fldAplDex:
      case fldAplInt:
      case fldAplWis:
      case fldAplCon:
      case fldAplCha:
	len = 3;
	break;
      case fldAplAge:
      case fldAplWeight:
      case fldAplHeight:
      case fldAplMana:
      case fldAplHit:
      case fldAplMove:
      case fldAplAC:
      case fldAplHitRoll:
      case fldAplDamRoll:
      case fldAplSavPara:
      case fldAplSavRod:
      case fldAplSavPetri:
      case fldAplSavBreath:
      case fldAplSavSpell:
	len = 3;
	break;
      case fldAplClass:
      case fldAplLevel:
      case fldAplGold:
      case fldAplExp:
	len = 3;
	break;
      case fldSpec:
	len = 15;
	break;
      default:
	continue;
    }

    ln_tail_sz -= (fields[num_fields].len = len) + 1;
    fields[num_fields].tit = field_title[i];
    fields[num_fields].type = i;
    num_fields++;
  }

  if (ln_tail_sz < 20)
    show_title = false;

  vmStrInit(&str);

  LIST_FOR(zones, zone, zone_list) LIST_FOR(zone->objs, oproto, in_zone) {
    if (query.min != NOTHING && oproto->vnum < query.min)
      continue;
    if (query.max != NOTHING && oproto->vnum > query.max)
      continue;
    if (!isname(query.name, oproto->data.keyword))
      continue;
    if (!check_range(oproto->zone->vnum, &query.zon))
      continue;
    if (!check_type(oproto->data.type, &query.type))
      continue;
    if (!check_range(oproto->data.level, &query.lvl))
      continue;

    for (j = 0; j < OBJ_VALS; j++)
      if (!check_range(oproto->data.value[j], &query.v[j]))
	break;
    if (j < OBJ_VALS)
      continue;

    if (!check_bitv(oproto->data.flags, &query.flg))
      continue;
    if (!check_bitv(oproto->data.wear_flags, &query.wear))
      continue;
    if (!check_bitvx(oproto->data.affect_bits, &query.aff))
      continue;

    if (query.aplf.or) {
      for (j = 0; j < TOP_APPLY_NUM; j++) {
	if (query.apl[j].list &&
	    check_range(get_affect_for(oproto, j), &query.apl[j]))
	  break;
      }
      if (j >= TOP_APPLY_NUM)
	continue;
    } else {
      for (j = 0; j < TOP_APPLY_NUM; j++) {
	if (!check_range(get_affect_for(oproto, j), &query.apl[j]))
	  break;
      }
      if (j < TOP_APPLY_NUM)
	continue;
    }

    if (query.spec)
      if (oproto->special != query.spec)
	continue;

    sprintf(buf, "%3d. [&g%5d&n]", ++count, oproto->vnum);

    if (num_fields == 0) {
      sprintf(END_OF(buf), " %s\r\n", oproto->data.name);
    } else {
      if (show_title) {
	strcpy(buf1, oproto->data.name);
	ColorProcess(buf1, MAX_STRING_LENGTH, clrOff, cpPreProc);
	sprintf(END_OF(buf), " %-*.*s", ln_tail_sz, ln_tail_sz, buf1);
      }
      for (j = 0; j < num_fields; j++) {
	switch (fields[j].type) {
	  case fldZon:
	    sprintf(END_OF(buf), " %*d", fields[i].len, oproto->zone->vnum);
	    break;
	  case fldType:
	    sprinttype(oproto->data.type, item_types, buf1);
	    sprintf(END_OF(buf), " %-*.*s", fields[j].len, fields[j].len, buf1);
	    break;
	  case fldLvl:
	    sprintf(END_OF(buf), " %*d", fields[j].len, oproto->data.level);
	    break;
	  case fldV0:
	  case fldV1:
	  case fldV2:
	  case fldV3:
	  case fldV4:
	  case fldV5:
	    sprintf(END_OF(buf), " %*d", fields[j].len,
		    oproto->data.value[fields[j].type - fldV0]);
	    break;
	  case fldWear:
	    build_bitlist(buf1, oproto->data.wear_flags, wear_bits);
	    sprintf(END_OF(buf), " %-*.*s", fields[j].len, fields[j].len, buf1);
	    break;
	  case fldFlg:
	    build_bitlist(buf1, oproto->data.flags, extra_bits);
	    sprintf(END_OF(buf), " %-*.*s", fields[j].len, fields[j].len, buf1);
	    break;
	  case fldAff:
	    build_bitlistx(buf1, oproto->data.affect_bits, affected_bits);
	    sprintf(END_OF(buf), " %-*.*s", fields[j].len, fields[j].len, buf1);
	    break;
	  case fldApl:
	    tmp = 0;
	    for (i = 0; i < MAX_OBJ_AFFECT; i++)
	      if (oproto->data.affect_fields[i].location != APPLY_NONE)
		SET_BIT(tmp, (1 << oproto->data.affect_fields[i].location));
	    build_bitlist(buf1, tmp, apply_types);
	    sprintf(END_OF(buf), " %-*.*s", fields[j].len, fields[j].len, buf1);
	    break;
	  case fldAplStr:
	  case fldAplDex:
	  case fldAplInt:
	  case fldAplWis:
	  case fldAplCon:
	  case fldAplCha:
	  case fldAplAge:
	  case fldAplWeight:
	  case fldAplHeight:
	  case fldAplMana:
	  case fldAplHit:
	  case fldAplMove:
	  case fldAplAC:
	  case fldAplHitRoll:
	  case fldAplDamRoll:
	  case fldAplSavPara:
	  case fldAplSavRod:
	  case fldAplSavPetri:
	  case fldAplSavBreath:
	  case fldAplSavSpell:
	  case fldAplClass:
	  case fldAplLevel:
	  case fldAplGold:
	  case fldAplExp:
	    sprintf(END_OF(buf), " %*d", fields[j].len,
		    get_affect_for(oproto, (APPLY_STR + (fields[j].type - fldAplStr))));
	    break;
	  case fldSpec:
	    sprintf(END_OF(buf), " %-*.*s", fields[j].len, fields[j].len,
		    oproto->special ? oproto->special->id : " - ");
	    break;
	  default:
	    continue;
	}
      }
      strcat(buf, "\r\n");
    }

    vmStrCat(&str, buf);
  }

  if (count) {
    sprintf(buf, "\n  Total: &c%3d&n %s.\r\n",
	    count, PLURAL(count, "objeto", "objetos"));
    vmStrCat(&str, buf);

    sprintf(buf, "&W%-3.3s  %-7.7s", "Número", "VNum");
    if (num_fields == 0)
      sprintf(END_OF(buf), " %s&n\r\n", "Nome");
    else {
      if (show_title)
	sprintf(END_OF(buf), " %-*.*s", ln_tail_sz, ln_tail_sz, "Nome");
      for (j = 0; j < num_fields; j++)
	sprintf(END_OF(buf), " %-*.*s", fields[j].len, fields[j].len,
		fields[j].tit);
      strcat(buf, "&n\r\n");
    }

    new_page_string(DESC(ch), vmStrGet(&str), ps_dynamic, buf);
  } else {
    vmStrFree(&str);
    output("Nenhum objeto.\r\n");
  }

  goto end;

query_error:
  outputf("Erro no parâmetro '%s': %s.\r\n", arg,
	  r == vmErrInternal    ? "erro interno" :
	  r == vmErrParse       ? "falha na interpretação" :
	  r == vmErrAlreadySet  ? "valor ou parâmetro já definido" :
	  r == vmErrUnknownName ? "valor desconhecido" :
	  "erro desconhecido");
  goto show_usage;

spec_not_found:
  outputf("Erro no parâmetro '%s': SpecProc inexistente.\r\n", arg);
  goto end;

arg_error:
  outputf("Erro: parâmetro '%s' não é reconhecido.\r\n", arg);
  goto show_usage;

show_usage:
  output(usage);

end:
  clear_query();
  list_ch = NULL;
}
