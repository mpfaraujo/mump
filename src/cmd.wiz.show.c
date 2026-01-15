/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmd.wiz.show.c
 *  Usage: Wizard information SHOW command.
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "socket.h"
#include "descriptor.h"
#include "player.h"
#include "zone.h"
#include "room.h"
#include "object.h"
#include "mobile.h"
#include "house.h"
#include "ban.h"

#include "interpreter.h"
#include "special.h"
#include "handler.h"
#include "db.h"
#include "constants.h"
#include "color.h"


/* Command definitions ______________________________________________________ */
game_command_func do_show;
Command cmd_show	= { LVL_GRIMM, POS_DEAD, do_show };


/* External function prototypes _____________________________________________ */
show_command_func show_shops;
show_command_func show_autotext;
show_command_func show_boards;
show_command_func show_schedules;
show_command_func show_ban;
show_command_func show_houses;
show_command_func show_plugins;


/* Local function prototypes ________________________________________________ */
show_command_func show_ralias;
show_command_func show_zone;
show_command_func show_hometowns;
show_command_func show_rent;
show_command_func show_switch;
show_command_func show_sysstats;
show_command_func show_snoop;
show_command_func show_jails;
show_command_func show_etext;
show_command_func show_rusage;
show_command_func show_listen;
show_command_func show_specials;
show_command_func show_mobindex;
show_command_func show_objindex;


/* Local global variables ___________________________________________________ */
struct show_command_info {
  const char *cmd;
  level_t level;
  show_command_func *func;
};

static struct show_command_info *show_commands = NULL;
static int num_cmds_alloc = 32;
static int num_cmds = 0;


/* Functions ________________________________________________________________ */
vmReturn register_show_command(const char *name, level_t level,
			       show_command_func *func) {
  show_commands[num_cmds].cmd = name;
  show_commands[num_cmds].level = level;
  show_commands[num_cmds].func = func;

  if (++num_cmds == num_cmds_alloc) {
    num_cmds_alloc += 32;
    show_commands = realloc(show_commands, num_cmds_alloc * sizeof(struct show_command_info));
  }

  show_commands[num_cmds].cmd = NULL;
  show_commands[num_cmds].level = 0;
  show_commands[num_cmds].func = NULL;
  return (vmOK);
}


vmReturn unregister_show_command(show_command_func *func) {
  int i, j, found = 0;

  if (!func)
    return (vmErrInvalidData);

  for (i = 0; i < num_cmds; i++)
    while (show_commands[i].func == func) {
      /* shift following entries up */
      for (j = i; j < num_cmds; j++)
	show_commands[j] = show_commands[j + 1];

      found++;
      num_cmds--;
    }

  return (found ? vmOK : vmError);
}


static void __attribute__((constructor))
show_constructor(void) {
  show_commands = calloc(num_cmds_alloc, sizeof(struct show_command_info));

  register_show_command("ralias",	LVL_GRIMM,	show_ralias);
  register_show_command("zones",	LVL_GRIMM,	show_zone);
  register_show_command("hometowns",	LVL_DEMIGOD,	show_hometowns);
  register_show_command("jails",	LVL_DEMIGOD,	show_jails);
  register_show_command("shops",	LVL_DEMIGOD,	show_shops);
  register_show_command("sysstats",	LVL_DEMIGOD,	show_sysstats);
  register_show_command("ban",		LVL_GOD,	show_ban);
  register_show_command("boards",	LVL_GOD,	show_boards);
  register_show_command("etext",	LVL_GOD,	show_etext);
  register_show_command("houses",	LVL_GOD,	show_houses);
  register_show_command("rent",		LVL_GOD,	show_rent);
  register_show_command("switch",	LVL_GOD,	show_switch);
  register_show_command("listen",	LVL_GRGOD,	show_listen);
  register_show_command("snoop",	LVL_GRGOD,	show_snoop);
  register_show_command("specials",	LVL_GRGOD,	show_specials);
  register_show_command("autotext",	LVL_CREATOR,	show_autotext);
  register_show_command("mobindex",	LVL_CREATOR,	show_mobindex);
  register_show_command("objindex",	LVL_CREATOR,	show_objindex);
  register_show_command("rusage",	LVL_CREATOR,	show_rusage);
  register_show_command("schedules",	LVL_CREATOR,	show_schedules);
  register_show_command("plugins",	LVL_IMPL,	show_plugins);
}


/*
 * SHOW RALIAS
 */
vmReturn show_ralias(SHOWPRT)
{
  RoomAlias *n;
  int i = 0;

  SLIST_FOR(room_aliases, n) {
    if (GET_ROOM_LEVEL(n->room) > GET_LEVEL(ch))
      continue;
    sprintf(buf, "%3d. &c%-12s&n -> [&g%5d&n] %s\r\n",
	    ++i, n->name, n->room->vnum, n->room->name);
    vmStrCat(str, buf);
  }

  if (i) {
    sprintf(buf2, "&W%-3.3s. %-12.12s    %-7.7s %s&n\r\n",
	    "Núm", "Atalho", "VNum", "Nome");
    *header = buf2;
    return (vmOK);
  } else {
    if (ch)
      ch_printf(ch, "Não há atalhos definidos no momento.");
    return (vmError);
  }
}


/*
 * SHOW ZONE [zone number]
 */
vmReturn show_zone(SHOWPRT)
{
  Zone *zone = NULL;

  argument = one_argument(argument, arg);

  if (!*arg) {
    LIST_FOR(zones, zone, zone_list) {
      room_vnum first = NOWHERE, last = NOWHERE;

      if (!LIST_EMPTY(zone->rooms)) {
	first = LIST_HEAD(zone->rooms)->vnum;
	last = LIST_TAIL(zone->rooms)->vnum;
      }
      sprintf(buf, "[&g%3d&n] %-30.30s : %3d : %3d (%1d) : %5d : ",
	      zone->vnum, zone->name, zone->age, zone->lifespan,
	      zone->reset_mode, zone->top);
      if (first != NOWHERE && last != NOWHERE)
	sprintf(END_OF(buf), "%5d-%-5d\r\n", first, last);
      else
	strcat(buf, "    ---\r\n");
      vmStrCat(str, buf);
    }
    sprintf(buf2, "&W%-5.5s %-30.30s . %-3.3s . %-7.7s . %-5.5s . %-11.11s&n\r\n",
	    "VNum", "Nome", "Idade", "Reset", "Topo", "Salas");
    *header = buf2;
    return (vmOK);
  }

  if (ch && !strcmp(arg, "."))
    zone = IN_ROOM(ch)->zone;
  else if (is_number(arg))
    zone = get_zone_by_vnum(atoi(arg));

  if (!zone) {
    if (ch)
      ch_printf(ch, "Esta não é uma zona válida.\r\n");
    return (vmError);
  }

  sprintf(buf, "Zona: [&g%3d&n] &c%s&n\r\n",
	  zone->vnum, zone->name);
  vmStrCat(str, buf);

  sprintf(buf, "Idade: [%3d], Reset: [%3d], Modo: [%1d], Topo: [%5d]\r\n",
	  zone->age, zone->lifespan, zone->reset_mode, zone->top);
  vmStrCat(str, buf);

  sprintbit(zone->flags, zone_bits, buf1);
  sprintf(buf, "Flags: &g%s&n\r\n", buf1);
  vmStrCat(str, buf);
  return (vmOK);
}


/*
 * SHOW HOMETOWN [hometown number]
 */
vmReturn show_hometowns(SHOWPRT)
{
  home_vnum vnum;
  Hometown *ht;

  one_argument(argument, arg);

  if (!*arg) {
    SLIST_FOR(hometowns, ht) {
      sprintf(buf, "%3d. %-40s [&g%5d&n]\r\n",
	      ht->vnum, ht->name, ht->start->vnum);
      vmStrCat(str, buf);
    }
    *header = "&WNum. Nome                                     Início&n\r\n";
    return (vmOK);
  }

  if (!is_number(arg)) {
    if (ch)
      ch_printf(ch, "Informe um número válido.\r\n");
    return (vmError);
  }

  vnum = atoi(arg);
  SLIST_FOR(hometowns, ht)
    if (ht->vnum == vnum)
      break;

  if (!ht) {
    if (ch)
      ch_printf(ch, "Cidade-lar inexistente.\r\n");
    return (vmError);
  }

  sprintf(buf, "&W[&g%5d&W] %s&n\r\n", ht->vnum, ht->name);
  vmStrCat(str, buf);
  if (ht->desc)
    vmStrCat(str, ht->desc);
  vmStrCat(str, "\r\n");

  sprintf(buf, "&WSala inicial........:&n [%5d: %-45s]\r\n",
	  ht->start ? ht->start->vnum : NOWHERE,
	  ht->start ? ht->start->name : "-");
  vmStrCat(str, buf);
  sprintf(buf, "&WSala de doações.....:&n [%5d: %-45s]\r\n",
	  ht->donation ? ht->donation->vnum : NOWHERE,
	  ht->donation ? ht->donation->name : "-");
  vmStrCat(str, buf);
  sprintf(buf, "&WSala de ressurreição:&n [%5d: %-45s]\r\n",
	  ht->ressurect ? ht->ressurect->vnum : NOWHERE,
	  ht->ressurect ? ht->ressurect->name : "-");
  vmStrCat(str, buf);
  return (vmOK);
}


/*
 * SHOW RENT [player name]
 */
vmReturn show_rent(SHOWPRT)
{
  FILE *fl;
  char fname[MAX_INPUT_LENGTH];
  const char *mode;
  ObjStoreHeader ohd;
  ObjStore ost;

  ObjProto *opr;
  Object *obj;

  one_argument(argument, arg);

  if (!*arg) {
    if (ch)
      ch_printf(ch, "Um nome ajudaria.\r\n");
    return (vmError);
  }

  if (!get_filename(arg, fname, CRASH_FILE)) {
    if (ch)
      ch_printf(ch, "Erro interno. Por favor, reporte.\r\n");
    return (vmError);
  }

  if ((fl = fopen(fname, "rb")) == NULL) {
    if (ch)
      ch_printf(ch, "%s não possui arquivo de objetos.\r\n", CAP(arg));
    return (vmError);
  }

  if (!feof(fl))
    fread(&ohd, sizeof(ObjStoreHeader), 1, fl);

  switch (ohd.code) {
    case RENT_QUIT:
      mode = "quit";
      break;
    case RENT_RENTED:
      mode = "rent";
      break;
    case RENT_CRASH:
      mode = "crash";
      break;
    case RENT_CRYO:
      mode = "cryo";
      break;
    case RENT_TIMEDOUT:
    case RENT_FORCED:
      mode = "timed-out";
      break;
    default:
      mode = "undef";
      break;
  }

  strftime(buf1, 64, "%b %d %T", localtime(&ohd.time));
  sprintf(buf, "Arquivo: %s (%s, %s)\r\n", fname, mode, buf1);
  vmStrCat(str, buf);

  while (!feof(fl)) {
    fread(&ost, sizeof(ObjStore), 1, fl);
    if (ferror(fl)) {
      fclose(fl);
      return (vmOK);
    }
    if (!feof(fl))
      if ((opr = get_obj_by_vnum(ost.vnum))) {
	obj = create_object(opr);
	sprintf(buf, " [&g%5d&n] <%2d> %s\r\n",
		ost.vnum, ost.location, GET_OBJ_NAME(obj));
	vmStrCat(str, buf);
	destroy_object(obj);
      }
  }
  fclose(fl);
  return (vmOK);
}


/*
 * SHOW SWITCH
 */
vmReturn show_switch(SHOWPRT)
{
  int count = 0;
  Descriptor *d;

  SLIST_FOR(descriptor_list, d) {
    if (d->character == NULL || STATE(d) != CON_PLAYING)
      continue;
    if (d->original == NULL)
      continue;
    if (GET_LEVEL(d->original) > GET_LEVEL(ch))
      continue;
    if (!CAN_SEE(ch, d->character) || !CAN_SEE(ch, d->original))
      continue;
    if (!IN_ROOM(d->character))
      continue;

    sprintf(buf, "%-12s -> encarnad%c em %s (sala #%d).\r\n",
	    GET_NAME(d->original),
	    GET_SEX(d->original) == SEX_FEMALE ? 'a' : 'o',
	    GET_NAME(d->character), IN_ROOM(d->character)->vnum);
    vmStrCat(str, buf);
    count++;
  }

  if (count)
    *header = "&WImortais encarnados (SWITCH):&n\r\n";
  else
    vmStrCat(str, "Não há imortais encarnados neste momento.\r\n");

  return (vmOK);
}


/*
 * SHOW SYSSTATS
 */
vmReturn show_sysstats(SHOWPRT)
{
  int npcs = 0, pcs = 0, con = 0, objs = 0;
  int nzones = 0, nrooms = 0, nmobs = 0, nobjs = 0;
  Character *vict;
  MobProto *mproto;
  ObjProto *oproto;
  Zone *zone;
  Room *room;
  Object *obj;

  LIST_FOR(character_list, vict, l_global) {
    if (IS_NPC(vict))
      npcs++;
    else if (CAN_SEE(ch, vict)) {
      pcs++;
      if (vict->desc)
	con++;
    }
  }

  LIST_FOR(object_list, obj, l_global)
    objs++;

  LIST_FOR(zones, zone, zone_list) {
    nzones++;
    LIST_FOR(zone->rooms, room, in_zone)
      nrooms++;
    LIST_FOR(zone->mobs, mproto, in_zone)
      nmobs++;
    LIST_FOR(zone->objs, oproto, in_zone)
      nobjs++;
  }

  vmStrCat(str, "Estatísticas do jogo:\r\n");

  sprintf(buf, "  %5d jogadores no jogo  %5d conectados\r\n", pcs, con);
  vmStrCat(str, buf);
  sprintf(buf, "  %5d registrados\r\n", top_of_p_table + 1);
  vmStrCat(str, buf);
  sprintf(buf, "  %5d monstros         %5d protótipos\r\n", npcs, nmobs);
  vmStrCat(str, buf);
  sprintf(buf, "  %5d objetos          %5d protótipos\r\n", objs, nobjs);
  vmStrCat(str, buf);
  sprintf(buf, "  %5d salas            %5d zonas\r\n", nrooms, nzones);
  vmStrCat(str, buf);
  sprintf(buf, "  %5d large bufs\r\n", buf_largecount);
  vmStrCat(str, buf);
  sprintf(buf, "  %5d buf switches     %5d overflows\r\n", buf_switches, buf_overflows);
  vmStrCat(str, buf);

  return (vmOK);
}


/*
 * SHOW SNOOP
 *
 * XXX: Needs ch.
 */
vmReturn show_snoop(SHOWPRT)
{
  int count = 0;
  Descriptor *d;

  SLIST_FOR(descriptor_list, d) {
    if (d->character == NULL || STATE(d) != CON_PLAYING)
      continue;
    if (d->snoop_by == NULL || d->snoop_by->character == NULL)
      continue;
    if (GET_LEVEL(d->snoop_by->character) > GET_LEVEL(ch))
      continue;
    if (!CAN_SEE(ch, d->character) || !CAN_SEE(ch, d->snoop_by->character))
      continue;
    if (!IN_ROOM(d->character))
      continue;

    sprintf(buf, "%s -> bisbilhotado por %s.\r\n",
	    GET_NAME(d->character), GET_NAME(d->snoop_by->character));
    vmStrCat(str, buf);
    count++;
  }

  if (count)
    *header = "&WDeuses bisbilhotando (SNOOP):&n\r\n";
  else
    vmStrCat(str, "Não há Deuses bisbilhotando neste momento.\r\n");

  return (vmOK);
}


/*
 * SHOW JAILS
 */
vmReturn show_jails(SHOWPRT)
{
  Jail *jail;
  int i = 0;

  SLIST_FOR(jails, jail)  {
    sprintf(buf, "%2d: [%5d] %s\r\n", ++i, jail->room->vnum, jail->room->name);
    vmStrCat(str, buf);
  }
  *header = "&WCalabouços:&n\r\n";
  return (vmOK);
}


/*
 * SHOW ETEXT [[player] field]
 *
 * XXX: Manual handling!
 * XXX: Needs ch.
 */
vmReturn show_etext(SHOWPRT)
{
  Character *vict;
  EText *et;
  PlayerStore vbuf;
  char field[MAX_INPUT_LENGTH];

  argument = one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "Um nome ajudaria.\r\n");
    return (vmError);
  }

  if (load_char(arg, &vbuf) < 0) {
    ch_printf(ch, "Não existe tal jogador.\r\n");
    return (vmError);
  } else if (vbuf.level >= GET_LEVEL(ch)) {
    ch_printf(ch, "Você não pode fazer isso.\r\n");
    return (vmError);
  }

  vict = create_player();
  store_to_char(&vbuf, vict);

  if ((et = etext_load(vict))) {
    one_argument(argument, field);
    if (*field)
      etext_show(ch, et, field);
    else
      etext_show(ch, et, NULL);
    etext_free(et);
  } else
    ch_printf(ch, "%s não possui nenhum campo etext salvo.\r\n", GET_NAME(vict));

  destroy_character(vict);

  return (vmError);	/* To prevent automatic handling */
}


/*
 * SHOW RUSAGE
 */
vmReturn show_rusage(SHOWPRT)
{
  struct rusage ru;

  getrusage(RUSAGE_SELF, &ru);
  sprintf(buf, "user time: %ld.%06ld sec\r\n", ru.ru_utime.tv_sec, ru.ru_utime.tv_usec);
  vmStrCat(str, buf);
  sprintf(buf, "system time: %ld.%06ld sec\r\n", ru.ru_stime.tv_sec, ru.ru_stime.tv_usec);
  vmStrCat(str, buf);
  sprintf(buf, "max res size: %ld\r\n", ru.ru_maxrss);
  vmStrCat(str, buf);

  return (vmOK);
}


/*
 * SHOW LISTEN
 */
vmReturn show_listen(SHOWPRT)
{
  Listen *sock;

  *header = "&W  Desc . Endereço        . Porta . Handler&n\r\n";

  SLIST_FOR(lsock_list, sock) {
    sprintf(buf, "%s %4d : %-15s : %5d : %s&n\r\n",
	    sock->port == mud.dflt_port->port ? "&W*&g" : " ",
	    sock->desc, inet_ntoa(sock->addr), sock->port,
	    sock->handler->id);
    vmStrCat(str, buf);
  }

  return (vmOK);
}


/*
 * SHOW SPECIALS
 */
vmReturn show_specials(SHOWPRT)
{
  int i;
  SpecProc *spec;

  vmStrCat(str, "&GEspeciais de salas:&n\r\n");
  i = 0;
  SLIST_FOR(special_list, spec) {
    if (!IS_SET(spec->flags, spRoom))
      continue;
    sprintbits(spec->flags, sp_bits, buf1);
    sprintf(buf, "%3d.  %-10s  %s\r\n", ++i, buf1, spec->id);
    vmStrCat(str, buf);
  }
  if (i == 0)
    vmStrCat(str, "  (nenhum)\r\n");

  vmStrCat(str, "\n&GEspeciais de monstros:&n\r\n");
  i = 0;
  SLIST_FOR(special_list, spec) {
    if (!IS_SET(spec->flags, spMobile))
      continue;
    sprintbits(spec->flags, sp_bits, buf1);
    sprintf(buf, "%3d.  %-10s  %s\r\n", ++i, buf1, spec->id);
    vmStrCat(str, buf);
  }
  if (i == 0)
    vmStrCat(str, "  (nenhum)\r\n");

  vmStrCat(str, "\n&GEspeciais de objetos:&n\r\n");
  i = 0;
  SLIST_FOR(special_list, spec) {
    if (!IS_SET(spec->flags, spObject))
      continue;
    sprintbits(spec->flags, sp_bits, buf1);
    sprintf(buf, "%3d.  %-10s  %s\r\n", ++i, buf1, spec->id);
    vmStrCat(str, buf);
  }
  if (i == 0)
    vmStrCat(str, "  (nenhum)\r\n");

  *header = "&+WNúm.  Flags       Nome&+n\r\n";

  return (vmOK);
}


/*
 * SHOW MOBINDEX
 */
vmReturn show_mobindex(SHOWPRT)
{
  Zone *zone;
  MobProto *mob;
  int count = 0;

  argument = one_argument(argument, arg);
  transl_name(arg);

  if (!*arg) {
    if (ch)
      ch_printf(ch, "Um nome ajudaria.\r\n");
    return (vmError);
  }

  LIST_FOR(zones, zone, zone_list) LIST_FOR(zone->mobs, mob, in_zone)
    if (isname(arg, mob->keyword)) {
      sprintf(buf, "%3d. [&g%5d&n] %-40s %-15s %4d\r\n",
	      ++count, mob->vnum, mob->name,
	      mob->special ? mob->special->id : "", mob->load_count);
      vmStrCat(str, buf);
    }

  if (!count)
    vmStrCpy(str, "Nenhum monstro.");

  *header = "&+WNúm. VNum    Monstro                                  SpecProc        Carr&+n\r\n";

  return (vmOK);
}


/*
 * SHOW OBJPROTO
 */
vmReturn show_objindex(SHOWPRT)
{
  Zone *zone;
  ObjProto *obj;
  int count = 0;

  argument = one_argument(argument, arg);
  transl_name(arg);

  if (!*arg) {
    if (ch)
      ch_printf(ch, "Um nome ajudaria.\r\n");
    return (vmError);
  }

  update_soft_obj_counters();

  LIST_FOR(zones, zone, zone_list) LIST_FOR(zone->objs, obj, in_zone)
    if (isname(arg, obj->data.keyword)) {
      strcpy(buf1, obj->data.name);
      ColorProcess(buf1, MAX_STRING_LENGTH, clrOff, cpPreProc);

      sprintf(buf, "%3d. [&g%5d&n] %-38s %-15s %4d %4d\r\n",
	      ++count, obj->vnum, buf1, obj->special ? obj->special->id :
	      "", obj->load_count, obj->soft_count);
      vmStrCat(str, buf);
    }

  if (!count)
    vmStrCpy(str, "Nenhum objeto.");

  *header = "&+WNúm. VNum    Monstro                                SpecProc        Carr Soft&+n\r\n";

  return (vmOK);
}



/*
 * The SHOW command itself...
 */
ACMD(do_show)
{
  char field[MAX_INPUT_LENGTH], value[MAX_INPUT_LENGTH];
  const char *header;
  int i, j;
  vmString str;

  skip_spaces(&argument);

  if (!*argument) {
    strcpy(buf, "Opções do comando SHOW:\r\n");
    for (i = 0, j = 0; show_commands[i].cmd; i++)
      if (show_commands[i].level <= GET_LEVEL(ch))
	sprintf(END_OF(buf), "%-15s%s", show_commands[i].cmd, (!(++j % 5) ? "\r\n" : ""));
    strcat(buf, "\r\n");
    send_to_char(buf, ch);
    return;
  }

  half_chop(argument, field, value);

  for (i = 0; show_commands[i].cmd; i++)
    if (!strncmp(field, show_commands[i].cmd, strlen(field)))
      break;

  if (show_commands[i].cmd == NULL || show_commands[i].func == NULL) {
    ch_printf(ch, "Desculpe-me, mas eu não posso entender isso.\r\n");
    return;
  } else if (GET_LEVEL(ch) < show_commands[i].level) {
    ch_printf(ch, "Você não é tão onipotente para isso!\r\n");
    return;
  }

  vmStrInit(&str);
  header = NULL;

  j = show_commands[i].func(&str, &header, ch, value);

  if (j == vmOK)
    new_page_string(ch->desc, vmStrGet(&str), ps_dynamic, header);
  else
    vmStrFree(&str);
}
