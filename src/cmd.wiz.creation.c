/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmd.wiz.creation.c
 *  Usage: World creation and destruction commands
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "zone.h"
#include "room.h"
#include "player.h"

#include "interpreter.h"

#define LVL_CRT		LVL_CREATOR

/* Type definitions _________________________________________________________ */
typedef void crt_command_func(Character *, char *);


/* Enum _____________________________________________________________________ */
enum {		/* Field types */
  FIELD_BINARY,		/* On/off					 */
  FIELD_NUMBER,		/* Integer value				 */
  FIELD_TYPE,		/* Type value					 */
  FIELD_FLAGS,		/* Flags					 */
  FIELD_STRING,		/* String (oneline)				 */
  FIELD_EDITOR		/* String (editor)				 */
};


/* Command definitions ______________________________________________________ */
game_command_func do_crt;

Command cmd_create	= { LVL_CRT, POS_DEAD, do_crt };
Command cmd_destroy	= { LVL_CRT, POS_DEAD, do_crt };
Command cmd_crset	= { LVL_CRT, POS_DEAD, do_crt };


/* Local Function Prototypes ________________________________________________ */
static crt_command_func do_create_zone;
static crt_command_func do_destroy_zone;
static crt_command_func do_create_room;
static crt_command_func do_destroy_room;
static void list_commands(Character *, Command *);


/* Functions ________________________________________________________________ */
static const struct {
  const char *name_en;
  const char *name_pt;
  crt_command_func *create_func;
  crt_command_func *destroy_func;
  crt_command_func *set_func;
} crt_commands[] = {
  { "zone",	"area",		do_create_zone, do_destroy_zone, NULL	 },
  { "room",	"sala",		do_create_room, do_destroy_room, NULL	 },

  { NULL, NULL, NULL, NULL }
};


/* ************************************************************************** *
 * Zones                                                                      *
 * ************************************************************************** */
static void do_create_zone(Character *ch, char *argument) {
  const char *usage =
    "Uso: create zone <vnum> <topo>\r\n";

  zone_vnum zvn;
  gen_vnum top;

  Zone *zone;

  argument = two_arguments(argument, arg, buf1);

  if (!*arg || !is_number(arg) || !*buf1 || !is_number(buf1)) {
    ch_print(ch, usage);
    return;
  }

  zvn = atoi(arg);
  top = atoi(buf1);

  zone = create_zone(zvn, zvn * 100, top);

  if (!zone) {
    ch_printf(ch, "Erro! Não foi possível criar a área.\r\n");
    switch (vmerr) {
      case vmErrInvalidData:
	ch_printf(ch, "Valores inválidos.\r\n");
	break;
      case vmErrBusy:
	ch_printf(ch, "A numeração sobrepõe a de outra área\r\n");
	break;
      case vmErrAlreadySet:
	ch_printf(ch, "Já existe área com esse número.\r\n");
	break;
      default:
	ch_printf(ch, "Erro desconhecido.\r\n");
	break;
    }
    return;
  }

  ch_printf(ch, "Área construída!\r\n");
  log(logBrf | logFile, MAX(LVL_CRT, GET_INVIS_LEV(ch)),
      "(CREATION) %s built a new zone with vnum %d.",
      GET_NAME(ch), zone->vnum);
}

static void do_destroy_zone(Character *ch, char *argument) {
  const char *usage =
    "Uso: destroy zone <vnum>\r\n";

  Zone *zone;
  zone_vnum vnum;

  argument = one_argument(argument, arg);

  if (!*arg || !is_number(arg)) {
    ch_print(ch, usage);
    return;
  }

  vnum = atoi(arg);
  if ((zone = get_zone_by_vnum(vnum)) == NULL) {
    ch_printf(ch, "Não há área com este número.\r\n");
    return;
  }

  destroy_zone(zone);
  if (!SUCCESS(vmerr)) {
    ch_printf(ch, "Erro! Não foi possível destruir a área #%d.\r\n", vnum);
    return;
  }

  ch_printf(ch, "Área destruida!\r\n");
  log(logBrf | logFile, MAX(LVL_CRT, GET_INVIS_LEV(ch)),
      "(CREATION) %s destroyed zone #%d.",
      GET_NAME(ch), vnum);
}

#if 0		/* UNFINISHED */
static void do_crset_zone(Character *ch, char *argument) {
  const char *usage =
    "Uso: crset zone <vnum> <campo> [valor]\r\n";

  struct {
    const char *field;
  } fieldlist[] = {
    { "title" },
    { "reset" },
    { "life" },
    { "flags" },
    { NULL }
  };

  Zone *zone;
  zone_vnum vnum;

  argument = one_argument(argument, arg);

  if (!*arg || !is_number(arg)) {
    ch_print(ch, usage);
    return;
  }

  vnum = atoi(arg);
  if ((zone = get_zone_by_vnum(vnum)) == NULL) {
    ch_printf(ch, "Não há área com este número.\r\n");
    return;
  }

}
#endif


/* ************************************************************************** *
 * Rooms                                                                      *
 * ************************************************************************** */
static void do_create_room(Character *ch, char *argument) {
  const char *usage =
    "Uso: create room <vnum>\r\n";

  Room *room;

  argument = one_argument(argument, arg);

  if (!*arg || !is_number(arg)) {
    ch_print(ch, usage);
    return;
  }

  room = create_room(atoi(arg));

  if (!room) {
    ch_printf(ch, "Erro! Não foi possível criar a sala.\r\n");
    switch (vmerr) {
      case vmErrNotFound:
	ch_printf(ch, "Fora do domínio de qualquer área.\r\n");
	break;
      case vmErrAlreadySet:
	ch_printf(ch, "Já existe sala com esse número.\r\n");
	break;
      default:
	ch_printf(ch, "Erro desconhecido.\r\n");
	break;
    }
    return;
  }

  ch_printf(ch, "Sala construída!\r\n");
  log(logBrf | logFile, MAX(LVL_CRT, GET_INVIS_LEV(ch)),
      "(CREATION) %s built a new room with vnum %d.",
      GET_NAME(ch), room->vnum);
}

static void do_destroy_room(Character *ch, char *argument) {
  const char *usage =
    "Uso: destroy room <vnum>\r\n";

  Room *room;
  room_vnum vnum;

  argument = one_argument(argument, arg);

  if (!*arg || !is_number(arg)) {
    ch_print(ch, usage);
    return;
  }

  vnum = atoi(arg);
  room = get_room_by_vnum(vnum);

  destroy_room(room);
  if (!SUCCESS(vmerr)) {
    ch_printf(ch, "Erro! Não foi possível destruir a sala #%d.\r\n", room->vnum);
    return;
  }

  ch_printf(ch, "Sala destruida!\r\n");
  log(logBrf | logFile, MAX(LVL_CRT, GET_INVIS_LEV(ch)),
      "(CREATION) %s destroyed room #%d.",
      GET_NAME(ch), vnum);
}


static void list_commands(Character *ch, Command *cmd) {
  int i, no = 0;

  ch_printf(ch, "Opções deste comando:\r\n");
  *buf = '\0';

  for (i = 0; crt_commands[i].name_en; i++) {
    if (cmd == &cmd_create && crt_commands[i].create_func == NULL)
      continue;
    if (cmd == &cmd_destroy && crt_commands[i].destroy_func == NULL)
      continue;
    if (cmd == &cmd_crset && crt_commands[i].set_func == NULL)
      continue;

    sprintf(END_OF(buf), "%-10s ", PRF_FLAGGED(ch, PRF_PT) ?
	    crt_commands[i].name_pt : crt_commands[i].name_en);
    if (!(++no % 7))
      strcat(buf, "\r\n");
  }

  if (no % 7)
    strcat(buf, "\r\n");

  ch_print(ch, buf);
  return;
}


/*
 * Usage: CREATE <type> <args...>
 *        DESTROY <type> <args...>
 *        CRSET <type> <args...>
 */
ACMD(do_crt) {
  int cmdn, length;

  argument = any_one_arg(argument, arg);

  if (IS_NPC(ch) || !DESC(ch))
    return;

  if (!*arg) {
    list_commands(ch, cmd);
    return;
  }

  for (length = strlen(arg), cmdn = 0; crt_commands[cmdn].name_en; cmdn++)
    if (!strncmp(PRF_FLAGGED(ch, PRF_PT) ? crt_commands[cmdn].name_pt :
	  crt_commands[cmdn].name_en, arg, length))
      break;

  if (crt_commands[cmdn].name_en == NULL) {
    ch_printf(ch, "Comando não reconhecido.\r\n");
    return;
  }

  skip_spaces(&argument);

  if (cmd == &cmd_create)
    crt_commands[cmdn].create_func(ch, argument);
  else if (cmd == &cmd_destroy)
    crt_commands[cmdn].destroy_func(ch, argument);
  else if (cmd == &cmd_crset)
    crt_commands[cmdn].set_func(ch, argument);
  else
    core_dump();
}


