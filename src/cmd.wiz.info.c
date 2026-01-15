/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmd.wiz.info.c
 *  Usage: Informative wizard commands
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "socket.h"
#include "descriptor.h"
#include "player.h"
#include "mobile.h"
#include "object.h"
#include "room.h"
#include "zone.h"
#include "clan.h"

#include "interpreter.h"
#include "special.h"
#include "handler.h"
#include "db.h"
#include "constants.h"
#include "spells.h"
#include "class.h"
#include "fight.h"

/* Command definitions ______________________________________________________ */
game_command_func do_wwho;
game_command_func do_vnum;
game_command_func do_stat;
game_command_func do_vstat;
game_command_func do_owhere;
game_command_func do_omni;
game_command_func do_users;
game_command_func do_multiconn;
game_command_func do_plrlist;
game_command_func do_last;

Command cmd_last	= { LVL_DEMIGOD, POS_DEAD, do_last };
Command cmd_multiconn	= { LVL_DEMIGOD, POS_DEAD, do_multiconn };
Command cmd_omni	= { LVL_DEMIGOD, POS_DEAD, do_omni };
Command cmd_owhere	= { LVL_GOD, POS_DEAD, do_owhere };
Command cmd_plrlist	= { LVL_GOD, POS_DEAD, do_plrlist };
Command cmd_stat	= { LVL_GRIMM, POS_DEAD, do_stat };
Command cmd_users	= { LVL_DEMIGOD, POS_DEAD, do_users };
Command cmd_vnum	= { LVL_DEMIGOD, POS_DEAD, do_vnum };
Command cmd_vstat	= { LVL_DEMIGOD, POS_DEAD, do_vstat };
Command cmd_wwho	= { LVL_IMMORT, POS_DEAD, do_wwho };


/* External variables _______________________________________________________ */
extern Command cmd_olist, cmd_mlist;
extern struct attack_hit_type attack_hit_text[];
extern int spell_sort_info[MAX_SKILLS+1];


/* Local function prototypes ________________________________________________ */
void do_stat_room(Character *, Room *);
void do_stat_object(Character * ch, Object * j);
void do_stat_character(Character * ch, Character * k);
void do_stat_char_sk(Character * ch, Character * k);


/* Functions ________________________________________________________________ */
/* -- jr - Aug 18, 2000
 * WWHO Command (wizard who)
 */
ACMD(do_wwho)
{
  Descriptor *d;
  Character *tch;
  int lvl, num = 0, numon = 0, numoff = 0;
  vmString str;

  skip_spaces(&argument);
  vmStrInit(&str);

  for (lvl = LVL_IMPL; lvl >= LVL_IMMORT; lvl --)
  {
    SLIST_FOR(descriptor_list, d)
    {
      if (STATE(d) != CON_PLAYING)
	continue;

      if (d->original)
	tch = d->original;
      else if (d->character)
	tch = d->character;
      else
	continue;

      if (!CAN_SEE(ch, tch) || GET_LEVEL(tch) != lvl)
	continue;

      num++;

      if (CHN_FLAGGED(tch, CHN_WIZNET))
	numon++;
      else
	numoff++;

      sprintf(buf, "(%s&n) [&+%c%-12s&+n] &Wi&G%-3d&n  &B%s &w%s&+n",
	      CHN_FLAGGED(tch, CHN_WIZNET) ? "&GOn " : "&ROff",
	      imm_color[GET_LEVEL(tch) - LVL_IMMORT], imm_shortname(tch),
	      GET_INVIS_LEV(tch), GET_NAME(tch), GET_TITLE(tch));

      if (d->original)
	strcat(buf, " &w(&rswitch&w)");
      if (DSC_FLAGGED(d, DSC_AFK))
	strcat(buf, " &g(&caway&g)");

      if (d->mailer)
	strcat(buf, " &g(&Wmailer&g)");
      else if (d->editor)
	strcat(buf, " &g(&Wescrevendo&g)");

      strcat(buf, "&+n\r\n");
      vmStrCat(&str, buf);
    }
  }

  if (num) {
    sprintf(buf, "\r\n&gTotal: %d imorta%s (%d online, %d offline).&n\r\n",
	    num, num == 1 ? "l" : "is", numon, numoff);
    vmStrCat(&str, buf);
    sprintf(buf, "&W%-5.5s %-14.14s %-5.5s %-12.12s&n\r\n",
	    "WzNet", "Nível", "Invis", "Nome");
    new_page_string(ch->desc, vmStrGet(&str), ps_dynamic, buf);
  } else {
    ch_printf(ch, "Nenhum imortal visível.\r\n");
    vmStrFree(&str);
  }
}


/*
 * Changed to be a wrapper for olist/mlist.
 * -- jr - Mar 04, 2001
 */
ACMD(do_vnum)
{
  const char *usage =
    "Uso: vnum { obj | mob } <nome>\r\n";
  char cmd_args[MAX_RAW_INPUT_LENGTH];

  two_arguments(argument, buf, buf2);

  if (!*buf || !*buf2) {
    send_to_char(usage, ch);
    return;
  }

  strcpy(cmd_args, buf2);

  if (is_abbrev(buf, "mob")) {
    ch_printf(ch, "&RAVISO:&n O comando VNUM é obsoleto. Deve-se usar o comando MLIST.\r\n");
    ch_printf(ch, "       O comando equivalente é: &cMLIST %s&n\r\n\n", cmd_args);
    CALL_COMMAND(ch, cmd_mlist, cmd_args);
  } else if (is_abbrev(buf, "obj")) {
    ch_printf(ch, "&RAVISO:&n O comando VNUM é obsoleto. Deve-se usar o comando OLIST.\r\n");
    ch_printf(ch, "       O comando equivalente é: &cOLIST %s&n\r\n\n", cmd_args);
    CALL_COMMAND(ch, cmd_olist, cmd_args);
  } else
    send_to_char(usage, ch);
}


void do_stat_room(Character *ch, Room *rm)
{
  Zone *zone;
  Room *room;
  ExDesc *desc;
  Object *j;
  Character *k;
  char dest[32], key[32];
  int i, found;
  vmString str;

  i = roomCanEnter(ch, NULL, rm);

  if (i == RCE_ERROR || i == RCE_LEVEL || i == RCE_ACCESS ||
      i == RCE_PRIVATE || i == RCE_HOUSE) {
    ch_printf(ch, "Você não tem acesso a esta sala.\r\n");
    return;
  };

  vmStrInit(&str);
  sprintf(buf, "Sala: [&g%5d&n] &c%s&n\r\n", rm->vnum, rm->name);
  vmStrCat(&str, buf);

  sprinttype(rm->sector, sector_types, buf2);
  sprintf(buf, "Zona: [%3d.%d], Nível: [&M%3d&n], Tipo: %s\r\n",
	  rm->zone->vnum, rm->subzone, rm->level, buf2);
  vmStrCat(&str, buf);

  sprintbit(rm->flags, room_bits, buf2);
  sprintf(buf, "SpecProc: %s, Flags: %s\r\n",
	  (rm->special == NULL) ? "--" : rm->special->id, buf2);
  vmStrCat(&str, buf);

  if (rm->objlimit != -1) {
    sprintf(buf, "Limite de objetos: %3d\r\n", rm->objlimit);
    vmStrCat(&str, buf);
  }

  if (rm->description)
    sprintf(buf, "Descrição:\r\n%s", rm->description);
  else
    sprintf(buf, "Sem descrição.\r\n");
  vmStrCat(&str, buf);

  if (rm->extra_desc) {
    sprintf(buf, "Descrições extras:&c");
    for (desc = rm->extra_desc; desc; desc = desc->next)
      sprintf(END_OF(buf), " %s", desc->keyword);
    strcat(buf, "&n\r\n");
    vmStrCat(&str, buf);
  }

  if (!LIST_EMPTY(rm->people)) {
    strcpy(buf, "Personagens:&y");
    found = 0;
    LIST_FOR(rm->people, k, l_room) {
      if (!CAN_SEE(ch, k))
	continue;

      sprintf(buf2, " %s(%s)", GET_NAME(k), IS_PC(k) ? "PC" :
	      IS_MOB(k) ? "MOB" : "NPC");

      if (strlen(buf) + strlen(buf2) >= 78) {
	strcat(buf, ",\r\n");
	vmStrCat(&str, buf);
	*buf = '\0';
	found = 0;
      } else if (found++)
	strcat(buf, ",");

      strcat(buf, buf2);
    }

    strcat(buf, "&n\r\n");
    vmStrCat(&str, buf);
  }

  if (!LIST_EMPTY(rm->contents)) {
    strcpy(buf, "Conteúdo:&g");
    found = 0;
    LIST_FOR(rm->contents, j, l_content) {
      if (!CAN_SEE_OBJ(ch, j))
	continue;

      sprintf(buf2, " %s", GET_OBJ_NAME(j));

      if (strlen(buf) + strlen(buf2) >= 78) {
	strcat(buf, ",\r\n");
	vmStrCat(&str, buf);
	*buf = '\0';
	found = 0;
      } else if (found++)
	strcat(buf, ",");

      strcat(buf, buf2);
    }

    strcat(buf, "&n\r\n");
    vmStrCat(&str, buf);
  }

  if (!PRF_FLAGGED(ch, PRF_COMPACT))
    vmStrCat(&str, "\n");

  if (rm->extra_fields) {
    ExField *ef;

    vmStrCat(&str, "&WCampos extra:&n\r\n");

    for (ef = rm->extra_fields; ef; ef = ef->next) {
      sprintf(buf, "   &c%-10s&n :: %s\r\n", ef->name, ef->value);
      vmStrCat(&str, buf);
    }

    if (!PRF_FLAGGED(ch, PRF_COMPACT))
      vmStrCat(&str, "\n");
  }

  vmStrCat(&str, "&WSaídas:&n\r\n");

  for (i = 0; i < NUM_OF_DIRS; i++) {
    Exit *dir = rm->exit[i];

    if (dir == NULL)
      continue;

    if (dir->room == NULL)
      strcpy(dest, "  &g-&n  ");
    else
      sprintf(dest, "&g%5d&n", dir->room->vnum);

    sprintbit(dir->flags, exit_bits, buf2);

    if (dir->key != NOTHING || dir->name || dir->keyword) {
      if (dir->key == NOTHING)
	strcpy(key, "  -  ");
      else
	sprintf(key, "%5d", dir->key);

      sprintf(buf, "&c%3.3s&n: Destino: [%s] &y%s&n (%s)\r\n",
	      abbr_dirs[i], dest, dir->name || dir->keyword ?
	      door_name(dir) : "-", dir->keyword ? dir->keyword : "-");
      sprintf(END_OF(buf), "%5c  Chave: [%s] %8cFlags: %s\r\n", ' ',
	      key, ' ', buf2);
    } else {
      sprintf(buf, "&c%3.3s&n: Destino: [%s] %8cFlags: %s\r\n",
	      abbr_dirs[i], dest, ' ', buf2);
    }
    vmStrCat(&str, buf);

    /*
    if (dir->description)
      ch_printf(ch, "   %s", dir->description);
    */
  }

  if (!PRF_FLAGGED(ch, PRF_COMPACT))
    vmStrCat(&str, "\n");

  vmStrCat(&str, "&WSalas que trazem a esta:&n\r\n");

  LIST_FOR(zones, zone, zone_list) LIST_FOR(zone->rooms, room, in_zone)
    for (i = 0; i < NUM_OF_DIRS; i++)
      if (room->exit[i] && room->exit[i]->room == rm) {
	sprintf(buf, "   [&g%5d&n:%-2s] %s\r\n", room->vnum, abbr_dirs[i], room->name);
	vmStrCat(&str, buf);
      }

  new_page_string(DESC(ch), vmStrGet(&str), ps_dynamic, NULL);
}


void do_stat_object(Character * ch, Object * j)
{
  int i, found;
  Object *j2;
  Room *r;
  ExDesc *desc;

  sprintf(buf, "Objeto: [&g%5d&n] '&y%s&n' (%s)\r\n",
	  GET_OBJ_VNUM(j), GET_OBJ_NAME(j), GET_OBJ_KEYWORD(j));
  send_to_char(buf, ch);
  sprinttype(GET_OBJ_TYPE(j), item_types, buf1);
  if (GET_OBJ_SPEC(j))
    strcpy(buf2, GET_OBJ_SPEC(j)->id);
  else
    strcpy(buf2, "--");

  sprintf(buf, "Nivel: [&M%3d&n], Tipo: %s, SpecProc: %s\r\n",
	  GET_OBJ_LEVEL(j), buf1, buf2);
  send_to_char(buf, ch);
  if (GET_OBJ_ROOM_DESCR(j)) {
    sprintf(buf, "L-Des: %s\r\n", GET_OBJ_ROOM_DESCR(j));
    send_to_char(buf, ch);
  }
  if (GET_OBJ_ACT_DESCR(j)) {
    sprintf(buf, "Act-Des: %s\r\n", GET_OBJ_ACT_DESCR(j));
    send_to_char(buf, ch);
  }

  if (GET_OBJ_EX_DESCR(j)) {
    strcpy(buf, "Descricoes extras:&c");
    for (desc = GET_OBJ_EX_DESCR(j); desc; desc = desc->next) {
      strcat(buf, " ");
      strcat(buf, desc->keyword);
    }
    send_to_char(strcat(buf, "&n\r\n"), ch);
  }
  send_to_char("Flags:  ", ch);
  sprintbit(OBJ_FLAGS(j), extra_bits, buf);
  strcat(buf, "\r\n");
  send_to_char(buf, ch);

  send_to_char("Veste:  ", ch);
  sprintbit(OBJ_WEAR(j), wear_bits, buf);
  strcat(buf, "\r\n");
  send_to_char(buf, ch);

  send_to_char("Afeta:  ", ch);
  sprintbit_x(OBJ_AFFECT(j), AFF_BITVECTOR_SZ, affected_bits, buf);
  strcat(buf, "\r\n");
  send_to_char(buf, ch);

  sprintf(buf, "Peso: %d, Valor: %d, Temporizador: %d\r\n",
     GET_OBJ_WEIGHT(j), GET_OBJ_COST(j), GET_OBJ_TIMER(j));
  send_to_char(buf, ch);

  *buf = '\0';
  if (j->in_room)
    sprintf(END_OF(buf), "Na sala: [%5d] %s\r\n", j->in_room->vnum,
            j->in_room->name);

  /*
   * NOTE: In order to make it this far, we must already be able to see the
   *       character holding the object. Therefore, we do not need CAN_SEE().
   */

  if (j->in_obj)
    sprintf(END_OF(buf), "No objeto: %s\r\n", GET_OBJ_NAME(j->in_obj));

  if (j->carried_by)
    sprintf(END_OF(buf), "Carregado por: %s\r\n", GET_NAME(j->carried_by));

  if (*buf)
    send_to_char(buf, ch);

  switch (GET_OBJ_TYPE(j)) {
    case ITEM_LIGHT:
      if (GET_OBJ_VAL(j, 2) == -1)
	strcpy(buf, "Horas restantes: Infinitas");
      else
	sprintf(buf, "Horas restantes: [%d]", GET_OBJ_VAL(j, 2));
      break;
    case ITEM_SCROLL:
    case ITEM_POTION:
      sprintf(buf, "Magias: (Nivel %d) %s, %s, %s", GET_OBJ_VAL(j, 0),
	      skill_name(GET_OBJ_VAL(j, 1)), skill_name(GET_OBJ_VAL(j, 2)),
	      skill_name(GET_OBJ_VAL(j, 3)));
      break;
    case ITEM_WAND:
    case ITEM_STAFF:
      sprintf(buf, "Magia: %s no nivel %d, %d/%d cargas restantes",
	      skill_name(GET_OBJ_VAL(j, 3)), GET_OBJ_VAL(j, 0),
	      GET_OBJ_VAL(j, 2), GET_OBJ_VAL(j, 1));
      break;
    case ITEM_WEAPON:
      sprintf(buf, "Dano: %dd%d (Media: %.1f), Mensagem: %d",
	      GET_OBJ_VAL(j, 1), GET_OBJ_VAL(j, 2),
	      (((GET_OBJ_VAL(j, 2) + 1) / 2.0) * GET_OBJ_VAL(j, 1)),
	      GET_OBJ_VAL(j, 3));
      break;
    case ITEM_ARMOR:
      sprintf(buf, "Aplicacao de AC: [%d]", GET_OBJ_VAL(j, 0));
      break;
    case ITEM_TRAP:
      sprintf(buf, "Gatilho: %d, Dano: %d, Magia: %s, Nível: %d",
	      GET_OBJ_VAL(j, 0), GET_OBJ_VAL(j, 1),
	      skill_name(GET_OBJ_VAL(j, 2)), GET_OBJ_VAL(j, 3));
      break;
    case ITEM_CONTAINER:
      sprintbit(GET_OBJ_VAL(j, 1), container_bits, buf2);
      sprintf(buf, "Capacidade de peso: %d, Tipo de trava: %s, Chave: %d, Corpo: %s",
	      GET_OBJ_VAL(j, 0), buf2, GET_OBJ_VAL(j, 2),
	      YESNO(GET_OBJ_VAL(j, 3)));
      break;
    case ITEM_DRINKCON:
    case ITEM_FOUNTAIN:
      sprinttype(GET_OBJ_VAL(j, 2), drinks, buf2);
      sprintf(buf, "Capacidade: %d, Contem: %d, Envenenado: %s, Liquido: %s",
	      GET_OBJ_VAL(j, 0), GET_OBJ_VAL(j, 1), YESNO(GET_OBJ_VAL(j, 3)),
	      buf2);
      break;
    case ITEM_NOTE:
      sprintf(buf, "Lingua: %d", GET_OBJ_VAL(j, 0));
      break;
    case ITEM_FOOD:
      sprintf(buf, "Alimenta por: %d horas, Envenenado: %s", GET_OBJ_VAL(j, 0),
	      YESNO(GET_OBJ_VAL(j, 3)));
      break;
    case ITEM_MONEY:
      sprintf(buf, "Moedas: %d", GET_OBJ_VAL(j, 0));
      break;
    case ITEM_CORPSE:					/* -- jr - 26/06/99 */
      sprintf(buf, "Personagem: %d - %s", GET_OBJ_VAL(j, 0),
	      GET_OBJ_VAL(j, 0) ? (GET_OBJ_VAL(j, 0) < 0) ? "(undefined)": get_name_by_id(GET_OBJ_VAL(j, 0)) : "(mobile)");
      break;
    case ITEM_PORTAL:					/* -- jr - 24/09/99 */
      r = get_room_by_vnum(GET_OBJ_VAL(j, 0));
      sprintf(buf, "Transporta para a sala: [%5d] %s", GET_OBJ_VAL(j, 0),
	      r ? r->name : "(?)");
      break;
    default:
      sprintf(buf, "Valores 0-3: [%d] [%d] [%d] [%d]",
	      GET_OBJ_VAL(j, 0), GET_OBJ_VAL(j, 1),
	      GET_OBJ_VAL(j, 2), GET_OBJ_VAL(j, 3));
      break;
  }
  send_to_char(strcat(buf, "\r\n"), ch);

  /*
   * I deleted the "equipment status" code from here because it seemed
   * more or less useless and just takes up valuable screen space.
   */

  if (!LIST_EMPTY(j->contains)) {
    strcpy(buf, "Conteudo:&g");
    found = 0;
    LIST_FOR(j->contains, j2, l_content) {
      if (!CAN_SEE_OBJ(ch, j2))
	continue;

      sprintf(buf2, " %s", GET_OBJ_NAME(j2));

      if (strlen(buf) + strlen(buf2) >= 78) {
	strcat(buf, ",\r\n");
	send_to_char(buf, ch);
	*buf = '\0';
	found = 0;
      } else if (found++)
	strcat(buf, ",");

      strcat(buf, buf2);
    }

    strcat(buf, "&n\r\n");
    send_to_char(buf, ch);
  }

  found = 0;
  send_to_char("Afetamentos:", ch);
  for (i = 0; i < MAX_OBJ_AFFECT; i++)
    if (OBJ_APPLY(j, i).modifier) {
      sprinttype(OBJ_APPLY(j, i).location, apply_types, buf2);
      sprintf(buf, "%s %+d para %s", found++ ? "," : "",
	      OBJ_APPLY(j, i).modifier, buf2);
      send_to_char(buf, ch);
    }
  if (!found)
    send_to_char(" Nenhum", ch);

  send_to_char("\r\n", ch);
}


/* -- jr
 * Adicionar:
 *  - Wimpy level      - Hunting
 *  - Freeze level     - Invis level
 *  - Loadroom         - Last tell
 */
void do_stat_character(Character * ch, Character * k)
{
  int i, i2, found;
  Object *j;
  Follower *fol;
  ChAffection *aff;

  sprinttype(GET_SEX(k), genders, buf1);
  CAP(buf1);

  if (IS_PC(k)) {
    ch_printf(ch, "&+W[PC #&G%5ld&W] '&C%s&W' &+n%s&+n\r\n",
	      GET_IDNUM(k), GET_NAME(k), GET_TITLE(k));
    ch_printf(ch, "[&Y%3d&n %3.3s-%1.1s]  XP: [&y%11lu&n]",
	      GET_LEVEL(k), CLASS_ABBR(k), buf1, GET_EXP(k));
    if (IN_ROOM(k))
      ch_printf(ch, "  Sala: [&m%d&n]", IN_ROOM(k)->vnum);
    if (GET_WAS_IN(k))
      ch_printf(ch, "  Estava em: [&m%d&n]", GET_WAS_IN(k)->vnum);
    if (k->desc) {
      sprinttype(STATE(k->desc), connected_types, buf1);
      ch_printf(ch, "  OnLine(%s)\r\n", buf1);
    } else
      ch_printf(ch, "\r\n");

    sprintbit(GET_WAS_CLASS(k), class_abbrevs, buf1);
    ch_printf(ch, "Mortes: [%5d], DTs: [%5d], Enc: [%5d], Classes: [ %s]\r\n",
	      GET_NUM_DEATH(k), GET_NUM_TRAPS(k), GET_INCARNATIONS(k), buf1);
    ch_printf(ch, "E-mail: %s\r\n", EMAIL(k) ? EMAIL(k) : "(nenhum)");
  } else {
    if (IS_MOB(k))
      ch_printf(ch, "&+W[MOB#&G%5d&W] '&C%s&W'&+n (%s)\r\n",
		GET_MOB_VNUM(k), GET_NAME(k), GET_KEYWORD(k));
    else
      ch_printf(ch, "&+W[NPC#&G  -  &W] '&C%s&W'&+n (%s)\r\n",
		GET_NAME(k), GET_KEYWORD(k));

    ch_printf(ch, "[&Y%3d&n %3.3s-%1.1s] XP: [&y%11lu&n]",
	      GET_LEVEL(k), npc_class_types[0], buf1, GET_EXP(k));
    if (IN_ROOM(k))
      ch_printf(ch, "  Sala: [&m%d&n]", IN_ROOM(k)->vnum);
    ch_printf(ch, "\r\nL-Des: %s", (MOBILE(k)->room_descr ? MOBILE(k)->room_descr : "(nenhuma)\r\n"));
  }

  if (IS_PC(k)) {
    strcpy(buf1, (char *) asctime(localtime(&(PLAYER(k)->time.creation))));
    strcpy(buf2, (char *) asctime(localtime(&(PLAYER(k)->time.access))));
    buf1[10] = buf2[10] = '\0';

    ch_printf(ch, "Criado: [%s], Logon: [%s], Jogou: [%2ldh%02ld], Idade: [%d]\r\n",
	    buf1, buf2, PLAYER(k)->time.played / 3600,
	    ((PLAYER(k)->time.played % 3600) / 60), age(k)->year);

#if 0
    {
      long playtime = PLAYER(k)->time.played;

      if (PLR_FLAGGED(k, PLR_INGAME))
	playtime += time(NULL) - PLAYER(k)->time.access;

      ch_printf(ch, "DEBUG: Real playing time: [%2ldh%02ldm%02lds] (%9ld secs)\r\n",
		playtime / 3600,
		(playtime % 3600) / 60,
		(playtime % 3600) % 60, playtime);
    }
#endif

    ch_printf(ch, "Lar: [&g%2d&n: %s], (PRT[%d]/per[%d]/NPRT[%d])",
	      GET_HOME_ID(k), GET_HOME(k)->name, GET_PRACTICES(k),
	      int_app[GET_INT(k)].learn, wis_app[GET_WIS(k)].bonus);

    if (GET_CLAN(k))
      ch_printf(ch, ", Clã: [&%c%s&n: %s]", GET_CLAN(k)->color,
		GET_CLAN(k)->name, GET_RANK_TITLE(k));

    ch_printf(ch, "\r\n");
  }

  ch_printf(ch, "Str: [&c%d/%d&n]  Int: [&c%d&n]  Wis: [&c%d&n]  "
	  "Dex: [&c%d&n]  Con: [&c%d&n]  Cha: [&c%d&n]\r\n",
	  GET_STR(k), GET_ADD(k), GET_INT(k), GET_WIS(k),
	  GET_DEX(k), GET_CON(k), GET_CHA(k));

  ch_printf(ch, "HP: [&g%d/%d+%d&n]  Mana: [&g%d/%d+%d&n]  Move: [&g%d/%d+%d&n]",
	  GET_HIT(k), GET_MAX_HIT(k), hit_gain(k),
	  GET_MANA(k), GET_MAX_MANA(k), mana_gain(k),
	  GET_MOVE(k), GET_MAX_MOVE(k), move_gain(k));

  if (IS_PC(k) && (GET_LEVEL(ch) >= LVL_GOD) && (GET_LEVEL(ch) > GET_LEVEL(k)))
    ch_printf(ch, "  Karma: [%s%+3d&n]", (GET_KARMA(k) < 0) ? "&R" :
	      (GET_KARMA(k) > 0) ? "&B" : "", GET_KARMA(k));
  ch_printf(ch, "\r\n");

  ch_printf(ch, "AC: [%+4d/10]  Alinh: [%+5d]  HitRoll: [%+3d]  DamRoll: [%+3d]  THAC0: [%3d]\r\n",
	  compute_armor_class(k), GET_ALIGNMENT(k), GET_HITROLL(k), GET_DAMROLL(k), compute_thaco(k));

  ch_printf(ch, "Altura: [%3dcm]  Peso: [%3dlb]  Saving throws: [%d/%d/%d/%d/%d]\r\n",
	   GET_HEIGHT(k), GET_WEIGHT(k), GET_SAVE(k, 0), GET_SAVE(k, 1),
	   GET_SAVE(k, 2), GET_SAVE(k, 3), GET_SAVE(k, 4));

  if (IS_PC(k))
    ch_printf(ch, "Fome: [%d]  Sede: [%d]  Embriag: [%d]  Respir: [%d]\r\n",
	      GET_COND(k, FULL), GET_COND(k, THIRST),
	      GET_COND(k, DRUNK), GET_BREA(k));

  ch_printf(ch, "Ouro: [%9ld], Banco: [%9ld] (Total: %ld)\r\n",
	    GET_GOLD(k), GET_BANK_GOLD(k), GET_GOLD(k) + GET_BANK_GOLD(k));

  sprinttype(GET_POS(k), position_types, buf2);
  ch_printf(ch, "Pos: %s, Lutando com: %s (sk: %hd), Ocioso (tics): [%d]\r\n", buf2,
	    FIGHTING(k) ? GET_NAME(FIGHTING(k)) : "(ninguém)",
	    FIGHTSK(k), k->specials.timer);

  if (IS_NPC(k)) {
    sprinttype(GET_DEFAULT_POS(k), position_types, buf2);
    ch_printf(ch, "Posição padrão: %s, Tipo de ataque: %s\r\n",
	      buf2, attack_hit_text[MOBILE(k)->attack_type].form1);

    sprintbit(MOB_FLAGS(k), action_bits, buf2);
    ch_printf(ch, "NPC: &c%s&n\r\n", buf2);
  } else {
    sprintbit(PLR_FLAGS(k), player_bits, buf2);
    ch_printf(ch, "PLR: &c%s&n\r\n", buf2);
    sprintbit(PRF_FLAGS(k), preference_bits, buf2);
    ch_printf(ch, "PRF: &g%s&n\r\n", buf2);
    sprintbit(CHN_FLAGS(k), channel_bits, buf2);
    ch_printf(ch, "CHN: &g%s&n\r\n", buf2);
  }

  if (IS_MOB(k) && GET_MOB_PROTO(k)->special)
    ch_printf(ch, "SpecProc: '&g%s&n'  Estado: [&g%d&n]\r\n",
	      GET_MOB_PROTO(k)->special->id, GET_MOB_VAL(k, 0));

  if (IS_MOB(k))
    ch_printf(ch, "Dano sem armas: %dd%d (media %.1f)\r\n",
	      MOBILE(k)->bhd.num, MOBILE(k)->bhd.size,
	      (((MOBILE(k)->bhd.size + 1) / 2.0) * MOBILE(k)->bhd.num));

  ch_printf(ch, "Carregando: peso: %d, itens: %d; ",
	  IS_CARRYING_W(k), IS_CARRYING_N(k));

  i = 0;
  LIST_FOR(k->carrying, j, l_content)
    i++;
  ch_printf(ch, "Itens em: inventario: %d, ", i);

  for (i = 0, i2 = 0; i < NUM_WEARS; i++)
    if (GET_EQ(k, i))
      i2++;
  ch_printf(ch, "eq: %d\r\n", i2);

  if (IS_SK_ACTIVE(k))
    ch_printf(ch, "Ativo (&c%s&n) em: %s\r\n", skill_name(SK_ACTIVE(k)), PERS(SK_ACTIVE_CH(k), ch));
  if (IS_SK_PASSIVE(k))
    ch_printf(ch, "Passivo (&c%s&n) para: %s\r\n", skill_name(SK_PASSIVE(k)), PERS(SK_PASSIVE_CH(k), ch));

  sprintf(buf, "Mestre: %s", k->master ? GET_NAME(k->master) : "(nenhum)");

  if (k->followers) {
    strcat(buf, ", Seguidores:");
    found = 0;
    for (fol = k->followers; fol; fol = fol->next) {
      if (!CAN_SEE(ch, fol->follower))
	continue;

      sprintf(buf2, " %s", GET_NAME(fol->follower));

      if (strlen(buf) + strlen(buf2) > 78) {
	ch_printf(ch, "%s,\r\n", buf);
	*buf = '\0';
	found = 0;
      } else if (found++)
	strcat(buf, ",");

      strcat(buf, buf2);
    }
  }

  ch_printf(ch, "%s\r\n", buf);

  /* Showing the bitvector */
  sprintbit_x(AFF_FLAGS(k), AFF_BITVECTOR_SZ, affected_bits, buf2);
  ch_printf(ch, "AFF: &y%s&n\r\n", buf2);

  /* Routine to show what spells a char is affected by */
  if (k->affected) {
    for (aff = k->affected; aff; aff = aff->next) {
      *buf2 = '\0';
      sprintf(buf, " SPL: (%3dhr) &c%-21s&n ", aff->duration, skill_name(aff->type));
      if (aff->modifier) {
	sprintf(buf2, "%+d para %s", aff->modifier, apply_types[(int) aff->location]);
	strcat(buf, buf2);
      }
      if (ANYSET(aff->bitvector)) {
	if (*buf2)
	  strcat(buf, ", ");

	strcat(buf, "ajusta ");
	sprintbit_x(aff->bitvector, AFF_BITVECTOR_SZ, affected_bits, buf2);
	strcat(buf, buf2);
      }
      send_to_char(strcat(buf, "\r\n"), ch);
    }
  }
}


void do_stat_char_sk(Character * ch, Character * k)
{
  int i, sortpos;
  vmString str;

  if (IS_NPC(k)) {
    send_to_char("Válido somente em PCs\r\n", ch);
    return;
  }

  vmStrInit(&str);

  sprintf(buf, "&+W[PC #&G%5ld&W] '&C%s&W' &+n%s&+n\r\n",
	  GET_IDNUM(k), GET_NAME(k), GET_TITLE(k));
  vmStrCat(&str, buf);

  sprintf(buf, "[&Y%3d&n %3s] Lições: [&y%2d&n]  Aprende: [%2d%%]  Bonus: [%2d]\r\n",
	  GET_LEVEL(k), CLASS_ABBR(k), GET_PRACTICES(k),
	  int_app[GET_INT(k)].learn, wis_app[GET_WIS(k)].bonus);
  vmStrCat(&str, buf);

  for (sortpos = 1; sortpos < MAX_SKILLS; sortpos++) {
    i = spell_sort_info[sortpos];

    if (spell_info[i].name == unused_spellname)
      continue;

    if (GET_LEVEL(k) < spell_info[i].min_level[(int) GET_CLASS(k)]
	&& SKL_FLAGS(k, i) == 0 && GET_SKILL_PRAC(k, i) == 0)
      continue;

    sprintbit(SKL_FLAGS(k, i), skill_bits, buf1);
    sprintf(buf, "%-20s [%3d%%] %s : %s%s\r\n",
	    spell_info[i].name, GET_SKILL_PRAC(k, i),
	    gauge(NULL, gg_nowarn, GET_SKILL_PRAC(k, i), 100), buf1,
	    GET_LEVEL(k) < spell_info[i].min_level[(int) GET_CLASS(k)] ?
	    " (**)" : "");

    vmStrCat(&str, buf);
  }

  page_string(ch->desc, vmStrGet(&str), ps_dynamic);
}


ACMD(do_stat)
{
  const char *usage =
    "Uso: stat [ char | mobile | player | file | object ] <nome>\r\n"
    "     stat room [ sala ]\r\n";

  Character *vict;
  Object *obj;

  if (GET_LEVEL(ch) < LVL_DEMIGOD && !PLR_FLAGGED(ch, PLR_QUESTOP)) {
    ch_printf(ch, "Você não tem permissão para usar este comando.\r\n");
    return;
  }

  argument = one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "Informações sobre quem, ou o quê?\r\n");
    ch_print(ch, usage);
    return;
  }

  if (is_abbrev(arg, "room"))
  {
    Room *room;

    argument = one_argument(argument, arg);
    if (!*arg)
      do_stat_room(ch, IN_ROOM(ch));
    else if (!is_number(arg))
      ch_printf(ch, "Número de sala inválido.\r\n");
    else if ((room = get_room_by_vnum(atoi(arg))) == NULL)
      ch_printf(ch, "Não existe sala com este número.\r\n");
    else
      do_stat_room(ch, room);
  }
  else if (is_abbrev(arg, "char"))
  {
    argument = one_argument(argument, arg);
    if (!*arg)
      ch_printf(ch, "Informações sobre qual personagem?\r\n");
    else if ((vict = get_char_vis(ch, arg, NULL, FIND_CHAR_WORLD)) == NULL)
      ch_printf(ch, "Não há tal personagem por aqui.\r\n");
    else
      do_stat_character(ch, vict);
  }
  else if (is_abbrev(arg, "mob"))
  {
    argument = one_argument(argument, arg);
    if (!*arg)
      ch_printf(ch, "Informações sobre qual monstro?\r\n");
    else if ((vict = get_mobile_vis(ch, arg, NULL, FIND_CHAR_WORLD)) == NULL)
      ch_printf(ch, "Não há tal monstro por aqui.\r\n");
    else
      do_stat_character(ch, vict);
  }
  else if (is_abbrev(arg, "player"))
  {
    argument = one_argument(argument, arg);
    if (!*arg)
      ch_printf(ch, "Informações sobre qual jogador?\r\n");
    else if ((vict = get_player_vis(ch, arg, NULL, FIND_CHAR_WORLD)) == NULL)
      ch_printf(ch, "Não há tal jogador por aqui.\r\n");
    else {
      one_argument(argument, arg);
      if (!*arg)
	do_stat_character(ch, vict);
      else if (is_abbrev(arg, "skills"))
	do_stat_char_sk(ch, vict);
      else
	ch_printf(ch, "Tipo de informação desconhecido.\r\n");
    }
  }
  else if (is_abbrev(arg, "file"))
  {
    argument = one_argument(argument, arg);

    if (!*arg) {
      ch_printf(ch, "Informações sobre qual jogador?\r\n");
      return;
    }
    if ((vict = load_offline_char(arg)) == NULL) {
      ch_printf(ch, "Jogador inexistente.\r\n");
      return;
    }

    etext_load_char(vict);

    if (GET_LEVEL(vict) > GET_LEVEL(ch))
      ch_printf(ch, "Sinto muito, mas você não pode fazer isso.\r\n");
    else {
      one_argument(argument, arg);
      if (!*arg)
	do_stat_character(ch, vict);
      else if (is_abbrev(arg, "skills"))
	do_stat_char_sk(ch, vict);
      else
	ch_printf(ch, "Tipo de informação desconhecido.\r\n");
    }

    destroy_character(vict);
  }
  else if (is_abbrev(arg, "object"))
  {
    argument = one_argument(argument, arg);
    if (!*arg)
      ch_printf(ch, "Informações sobre qual objeto?\r\n");
    else if ((obj = get_obj_vis(ch, arg, NULL)) == NULL)
      ch_printf(ch, "Não há tal objeto por aqui.\r\n");
    else
      do_stat_object(ch, obj);
  }
  else
  {
    char *name = arg;
    int tmp, number = get_number(&name);

    if ((obj = get_object_in_equip_vis(ch, name, &number, ch->equipment, &tmp)) != NULL)
      do_stat_object(ch, obj);
    else if ((obj = get_obj_in_list_vis(ch, name, &number, &ch->carrying)) != NULL)
      do_stat_object(ch, obj);
    else if ((obj = get_obj_in_list_vis(ch, name, &number, &IN_ROOM(ch)->contents)) != NULL)
      do_stat_object(ch, obj);
    else if ((vict = get_char_vis(ch, name, &number, FIND_CHAR_WORLD)) != NULL)
      do_stat_character(ch, vict);
    else if ((obj = get_obj_vis(ch, name, &number)) != NULL)
      do_stat_object(ch, obj);
    else
      ch_printf(ch, "Não há nada aqui com este nome.\r\n");
  }
}


ACMD(do_vstat)
{
  const char *usage =
    "Uso: vstat { obj | mob } <num>\r\n";

  mob_vnum number;	/* or obj_vnum ... */
  MobProto *mproto;
  ObjProto *oproto;
  Character *mob;
  Object *obj;

  two_arguments(argument, buf, buf2);

  if (!*buf || !*buf2 || !is_number(buf2)) {
    ch_print(ch, usage);
    return;
  }

  number = atoi(buf2);

  if (is_abbrev(buf, "mob")) {
    if (!(mproto = get_mob_by_vnum(number))) {
      ch_printf(ch, "Não há monstro com esse número.\r\n");
      return;
    }
    mob = create_mobile(mproto);
    char_to_room(mob, r_void);
    do_stat_character(ch, mob);
    extract_char_final(mob);
  } else if (is_abbrev(buf, "obj")) {
    if (!(oproto = get_obj_by_vnum(number))) {
      ch_printf(ch, "Não há objeto com esse número.\r\n");
      return;
    }
    obj = create_object(oproto);
    do_stat_object(ch, obj);
    destroy_object(obj);
  } else
    ch_printf(ch, "Tem que ser 'obj' ou 'mob'.\r\n");
}


/* -- jr - Aug 06, 2000
 * OWHERE command
 * Syntax: OWHERE object
 */
ACMD(do_owhere)
{
  Zone *zone;
  Room *room;
  Character *tch;
  Object *obj;
  int this_found, found = 0;
  vmString str;

  const char *search_name = NULL;
  obj_vnum search_vnum = NOTHING;

  /*
   * Local functions
   */
  int objwhere_obj(Character *ch, Object *obj, int level) {
    int found = 0, this_found = 0;
    Object *n;

    if (!CAN_SEE_OBJ(ch, obj))
      return (0);

    if ((search_name && isname(search_name, GET_OBJ_KEYWORD(obj))) ||
	(GET_OBJ_PROTO(obj) && GET_OBJ_VNUM(obj) == search_vnum)) {
      this_found++;
      found++;
    }

    LIST_FOR(obj->contains, n, l_content)
      found += objwhere_obj(ch, n, level + 1);

    if (found) {
      strcpy(buf2, buf1);
      *buf1 = '\0';
      for (; level > 0; level--)
	strcat(buf1, "   ");

      sprintf(END_OF(buf1), "%s%s%s", this_found ? "&g" : "",
	      GET_OBJ_NAME(obj), this_found ? "&n" : "");

      if (GET_OBJ_PROTO(obj))
	sprintf(END_OF(buf1), " (obj#%d)\r\n", GET_OBJ_VNUM(obj));
      else
	strcat(buf1, " (obj)\r\n");
      strcat(buf1, buf2);
    }

    return (found);
  }

  int objwhere_char(Character *ch, Character *tch) {
    int i, found = 0, this_found = 0;
    Object *n;

    if (!CAN_SEE(ch, tch))
      return (0);

    if (search_name && isname(search_name, GET_KEYWORD(tch))) {
      this_found++;
      found++;
    }

    for (i = 0; i < NUM_WEARS; i++)
      if (GET_EQ(tch, i))
	found += objwhere_obj(ch, GET_EQ(tch, i), 2);

    LIST_FOR(tch->carrying, n, l_content)
      found += objwhere_obj(ch, n, 2);

    if (found) {
      strcpy(buf2, buf1);
      strcpy(buf1, "   ");

      sprintf(END_OF(buf1), "%s%s%s", this_found ? "&g" : "", GET_NAME(tch),
	      this_found ? "&n" : "");

      if (IS_MOB(tch))
	sprintf(END_OF(buf1), " (mob#%d)\r\n", GET_MOB_VNUM(tch));
      else if (IS_NPC(tch))
	sprintf(END_OF(buf1), " (npc)\r\n");
      else
	sprintf(END_OF(buf1), " (pc)\r\n");
      strcat(buf1, buf2);
    }

    return (found);
  }

  one_argument(argument, arg);
  transl_name(arg);

  if (!ch->desc)
    return;

  if (!*arg) {
    ch_printf(ch, "Onde está o quê?\r\n");
    return;
  }

  if (is_number(arg))
    search_vnum = atoi(arg);
  else
    search_name = arg;

  vmStrInit(&str);
  *buf = '\0';
  *buf1 = '\0';

  LIST_FOR(zones, zone, zone_list) LIST_FOR(zone->rooms, room, in_zone) {
    this_found = 0;

    LIST_FOR(room->people, tch, l_room)
      this_found += objwhere_char(ch, tch);
    LIST_FOR(room->contents, obj, l_content)
      this_found += objwhere_obj(ch, obj, 1);
    if (this_found) {
      found += this_found;
      sprintf(buf, "&C%d: %s&n\r\n", room->vnum, room->name);
      vmStrCat(&str, buf);
      vmStrCat(&str, buf1);
      *buf1 = '\0';
    }
  }

  if (found)
    page_string(ch->desc, vmStrGet(&str), ps_dynamic);
  else
    ch_printf(ch, "Objeto não encontrado.\r\n");
}


/* -- jr - 02/06/99
 * OMNI command
 * -- jr - 13/06/99 * idle and linkless
 */
ACMD(do_omni)
{
  Character *tch;
  int count = 0, idl = 0;
  const char *pos;
  vmString str;

  vmStrInit(&str);

  LIST_FOR(character_list, tch, l_global) {
    if (IS_NPC(tch))
      continue;
    if (GET_LEVEL(tch) >= LVL_DEMIGOD)
      continue;

    idl = (tch->specials.timer * SECS_PER_MUD_HOUR / SECS_PER_REAL_MIN);
    pos = sp_position_types[(int) GET_POS(tch)];

    if (!IS_DEAD(tch)) {
      if (FIGHTING(tch))
	sprintf(buf, "[%3d %3s] [%5d] &B%-12s&n %-12s %-11s &W%s",
		GET_LEVEL(tch), CLASS_ABBR(tch), IN_ROOM(tch)->vnum,
		GET_NAME(tch), gauge(buf1, 0, GET_HIT(tch), GET_MAX_HIT(tch)),
		pos, GET_NAME(FIGHTING(tch)));
      else
	sprintf(buf, "[%3d %3s] [%5d] &B%-12s&n %-12s %-11s",
		GET_LEVEL(tch), CLASS_ABBR(tch), IN_ROOM(tch)->vnum,
		GET_NAME(tch), gauge(buf1, 0, GET_HIT(tch), GET_MAX_HIT(tch)), pos);
    } else
      sprintf(buf, "[%3d %3s] [%5d] &B%-12s&n %-12s %-11s",
	      GET_LEVEL(tch), CLASS_ABBR(tch), IN_ROOM(tch)->vnum,
	      GET_NAME(tch),
	      GET_SEX(tch) == SEX_FEMALE ? "Morta!" : "Morto!", pos);

    if (!tch->desc)
      strcat(buf, " &Y(linkless)");
    else if (idl)
      sprintf(END_OF(buf), " &Y(%dmin ocioso)", idl);

    strcat(buf, "&n\r\n");
    vmStrCat(&str, buf);

    count++;
  }

  if (count) {
    sprintf(buf, "&W%-9.9s %-7.7s %-12.12s %-12.12s %-11.11s&n\r\n",
	    "Nível", "Sala", "Jogador", "Saúde", "Posição");
    new_page_string(ch->desc, vmStrGet(&str), ps_dynamic, buf);
  } else {
    ch_printf(ch, "  Não há jogadores não-deuses no jogo!\r\n");
    vmStrFree(&str);
  }
}


ACMD(do_users)
{
  const char *usage =
    "Uso: users [-l min[-max]] [-n name] [-h host] [-c class] [-1 | -2] [-o] [-p]\r\n";
  char classname[32], timec[32];
  char mode, name_search[MAX_INPUT_LENGTH], host_search[MAX_INPUT_LENGTH];
  Character *tch;
  Descriptor *d;
  size_t i;
  int usermode = 0, low = 0, high = LVL_IMPL, num_can_see = 0;
  int showclass = 0, outlaws = 0, playing = 0, deadweight = 0;
  vmString str;

  host_search[0] = name_search[0] = '\0';

  strcpy(buf, argument);
  while (*buf) {
    half_chop(buf, arg, buf1);
    if (*arg == '-') {
      mode = *(arg + 1);  /* just in case; we destroy arg in the switch */
      switch (mode) {
      case 'o':
	outlaws = 1;
	playing = 1;
	strcpy(buf, buf1);
	break;
      case 'p':
	playing = 1;
	strcpy(buf, buf1);
	break;
      case 'd':
	deadweight = 1;
	strcpy(buf, buf1);
	break;
      case 'l':
	playing = 1;
	half_chop(buf1, arg, buf);
	sscanf(arg, "%d-%d", &low, &high);
	break;
      case 'n':
	playing = 1;
	half_chop(buf1, name_search, buf);
	break;
      case 'h':
	playing = 1;
	half_chop(buf1, host_search, buf);
	break;
      case 'c':
	playing = 1;
	half_chop(buf1, arg, buf);
	for (i = 0; i < strlen(arg); i++)
	  showclass |= find_class_bitvector(arg[i]);
	break;
      case '1':
	usermode = 1;
	strcpy(buf, buf1);
	break;
      case '2':
	usermode = 2;
	strcpy(buf, buf1);
	break;
      default:
	ch_print(ch, usage);
	return;
      }				/* end of switch */

    } else {			/* endif */
      ch_print(ch, usage);
      return;
    }
  }				/* end while (parser) */

  vmStrInit(&str);

  SLIST_FOR(descriptor_list, d) {
    if (STATE(d) != CON_PLAYING && playing)
      continue;
    if (STATE(d) == CON_PLAYING && deadweight)
      continue;
    if (STATE(d) == CON_PLAYING) {
      if (!(tch = d->original) && !(tch = d->character)) {
	log(logError, 0, "Socket on CON_PLAYING state with no character pointer.");
	continue;
      }

      if (*host_search && !strstr(d->host, host_search))
	continue;
      if (*name_search && str_cmp(GET_NAME(tch), name_search))
	continue;
      if (!CAN_SEE(ch, tch) || GET_LEVEL(tch) < low || GET_LEVEL(tch) > high)
	continue;
      if (outlaws && !PLR_FLAGGED(tch, PLR_KILLER) &&
	  !PLR_FLAGGED(tch, PLR_THIEF))
	continue;
      if (showclass && !(showclass & (1 << GET_CLASS(tch))))
	continue;
      if (GET_INVIS_LEV(tch) > GET_LEVEL(ch))
	continue;

      sprintf(classname, "[%3d %s]", GET_LEVEL(tch), CLASS_ABBR(tch));
    } else {
      if ((tch = d->character)) {
	if (GET_INVIS_LEV(tch) > GET_LEVEL(ch))
	  continue;
      }
      *classname = '\0';
    }

    if (STATE(d) == CON_NSLOOKUP)	// -- jr - May 15, 2000
      strcpy(buf, "&+y");
    else if (STATE(d) != CON_PLAYING)
      strcpy(buf, "&+g");
    else
      *buf = '\0';

    if (tch && GET_NAME(tch))
      sprintf(END_OF(buf), "%3d %-9s %-12s ", d->id, classname, GET_NAME(tch));
    else
      sprintf(END_OF(buf), "%3d %-9s %-12s ", d->id, "", "INDEFINIDO");

    if (usermode == 1)
      sprintf(END_OF(buf), "%-14s ", (STATE(d) == CON_PLAYING && d->original) ?
	      "Switched" : connected_types[STATE(d)]);
    else
      sprintf(END_OF(buf), "%-4s ", (STATE(d) == CON_PLAYING && d->original) ?
	      "SWIT" : conn_types[STATE(d)]);

    if (usermode != 2) {
      if (usermode == 0)
	sprintf(END_OF(buf), "%2ldm ",
		(time(0) - d->act_time) / SECS_PER_REAL_MIN);
      else
	sprintf(END_OF(buf), "%2ldm%02lds ",
		(time(0) - d->act_time) / SECS_PER_REAL_MIN,
		(time(0) - d->act_time) % SECS_PER_REAL_MIN);

      if (usermode == 0)
	strftime(timec, 32, "%H:%M ", localtime(&d->login_time));
      else
	strftime(timec, 32, "%H:%M:%S ", localtime(&d->login_time));
      timec[31] = '\0';
      strcat(buf, timec);
    }

    if (usermode == 0)
      sprintf(END_OF(buf), "%08lx %.28s&+n\r\n",
	      (unsigned long) d->addr, d->host);
    else if (usermode == 1) {
      int ip[4];
      ip[0] = (d->addr & 0xFF000000ul) >> 24;
      ip[1] = (d->addr & 0x00FF0000ul) >> 16;
      ip[2] = (d->addr & 0x0000FF00ul) >> 8;
      ip[3] = (d->addr & 0x000000FFul);

      sprintf(END_OF(buf), "%d.%d.%d.%d&+n\r\n", ip[0], ip[1], ip[2], ip[3]);
    } else if (usermode == 2)
      sprintf(END_OF(buf), "%s&+n\r\n", d->host);

    vmStrCat(&str, buf);
    num_can_see++;
  }

  sprintf(buf, "\n%d conexões visíveis.\r\n", num_can_see);
  vmStrCat(&str, buf);

  if (usermode == 0)
    sprintf(buf, "&W%-3.3s %-9.9s %-12.12s %-4.4s %-3.3s %-5.5s %-8.8s %s&n\r\n",
	    "Núm", "Classe", "Nome", "Status", "Ocioso", "Login", "IP", "Site");
  else if (usermode == 1)
    sprintf(buf, "&W%-3.3s %-9.9s %-12.12s %-14.14s %-6.6s %-8.8s %s&n\r\n",
	    "Núm", "Classe", "Nome", "Status", "Ocioso", "Login", "IP");
  else if (usermode == 2)
    sprintf(buf, "&W%-3.3s %-9.9s %-12.12s %-4.4s %s&n\r\n",
	    "Núm", "Classe", "Nome", "Status", "Site");

  new_page_string(ch->desc, vmStrGet(&str), ps_dynamic, buf);
}


/* -- jr - Mar 06, 2000 * Multi-connection scanner */
struct clone_ip_info {
  unsigned long addr;
  int descs;
  struct clone_ip_info *next;
};

ACMD(do_multiconn)
{
  Descriptor *d;
  Character *tch = NULL;
  struct clone_ip_info *clones = NULL, *c = NULL, *temp;
  char classname[32], playername[32], found_clone = FALSE;

  *buf = '\0';

  SLIST_FOR(descriptor_list, d) {
    if (d->original)
      tch = d->original;
    else if (!(tch = d->character))
      continue;
    else if (!CAN_SEE(ch, tch) || GET_INVIS_LEV(tch) > GET_LEVEL(ch))
      continue;

    for (c = clones; c; c = c->next)
      if (c->addr == d->addr) {
	c->descs++;
	break;
      }

    if (!c) {
      CREATE(c, struct clone_ip_info, 1);
      c->addr = d->addr;
      c->descs = 1;
      c->next = clones;
      clones = c;
    }
  }

  while (clones) {
    if (clones->descs > 1) {
      if (found_clone)
	strcat(buf, "\r\n");

      sprintf(END_OF(buf), "&+W[&YIP: &n%08x&W] - Número de conexões:&+n %d\r\n", (unsigned int) clones->addr, clones->descs);
      found_clone = TRUE;

      SLIST_FOR(descriptor_list, d) {
	if (d->addr != clones->addr)
	  continue;

	tch = NULL;

	if (d->original)
	  tch = d->original;
	else if (!(tch = d->character))
	  continue;
	else if (!CAN_SEE(ch, tch) || GET_INVIS_LEV(tch) > GET_LEVEL(ch))
	  continue;

	if (tch)
	  sprintf(classname, "%3d %s", GET_LEVEL(tch), CLASS_ABBR(tch));
	else
	  strcpy(classname, "   -   ");

	if (d->original && GET_NAME(d->original))
	  strcpy(playername, GET_NAME(d->original));
	else if (d->character && GET_NAME(d->character))
	  strcpy(playername, GET_NAME(d->character));
	else
	  strcpy(playername, "UNDEFINED");

	sprintf(END_OF(buf), "  &+W%3d&+n [%-7s] &B%-12s&n (%-4s) -> %s\r\n",
		d->id, classname, playername, conn_types[STATE(d)], d->host);
      }
    }

    REMOVE_FROM_LIST(clones, clones, next);
  }

  if (!found_clone)
    strcpy(buf, "Esfrie a cabeça... Nenhuma multi-conexão foi encontrada.\r\n");

  send_to_char(buf, ch);
}


/* -- jr - 18/09/99 * PLRLIST command
 */
ACMD(do_plrlist)
{
  const char *usage =
    "Uso: plrlist [-l min[-max]] [-n nome] [-h host|-i ip] [-c classes] [-a|-d] [-o] [-p] [-s]\r\n";

  PlayerStore vbuf;
  char mode;
  char name_search[MAX_INPUT_LENGTH], host_search[MAX_INPUT_LENGTH];
  int low = 0, high = LVL_IMPL, showclass = 0;
  int deleted = FALSE, only_deleted = FALSE, outlaw = FALSE, punished = FALSE;
  int spirit = FALSE;
  int i, count = 0, ok = FALSE;
  int is_deleted, is_spirit, is_outlaw, is_frozen, is_jailed, is_mute,
      is_siteok;
  vmString str;
  in_addr_t addr = 0, mask = 0;

  skip_spaces(&argument);
  strcpy(buf, argument);
  host_search[0] = name_search[0] = '\0';

  while (*buf) {
    half_chop(buf, arg, buf1);
    if (*arg == '-') {
      mode = *(arg + 1);
      switch (mode) {
	case 'n':
	  ok = TRUE;
	  half_chop(buf1, name_search, buf);
	  transl_name(name_search);
	  break;
	case 'h':
	  if (host_search[0] || mask) {
	    send_to_char(usage, ch);
	    return;
	  }
	  ok = TRUE;
	  half_chop(buf1, host_search, buf);
	  break;
	case 'i':
	  if (host_search[0] || mask) {
	    send_to_char(usage, ch);
	    return;
	  }
	  ok = TRUE;
	  half_chop(buf1, arg, buf);
	  if (ip_addr(arg, &addr, &mask) == 0) {
	    ch_printf(ch, "Endereço IP inválido.\r\n");
	    return;
	  } else if (mask == 0) {
	    ch_printf(ch, "Não faz sentido usar máscara zero (0).\r\n");
	    return;
	  }
	  addr &= mask;
	  break;
	case 'l':
	  ok = TRUE;
	  half_chop(buf1, arg, buf);
	  sscanf(arg, "%d-%d", &low, &high);
	  break;
	case 'c':
	  ok = TRUE;
	  half_chop(buf1, arg, buf);
	  for (i = 0; i < (int) strlen(arg); i++)
	    showclass |= find_class_bitvector(arg[i]);
	  break;
	case 'a':
	  if (only_deleted) {
	    ch_printf(ch, "As opções '-a' e '-d' não podem ser usadas ao mesmo tempo.\r\n");
	    return;
	  }
	  deleted = TRUE;
	  strcpy(buf, buf1);
	  break;
	case 'd':
	  if (deleted) {
	    ch_printf(ch, "As opções '-a' e '-d' não podem ser usadas ao mesmo tempo.\r\n");
	    return;
	  }
	  only_deleted = TRUE;
	  strcpy(buf, buf1);
	  break;
	case 'o':
	  ok = TRUE;
	  outlaw = TRUE;
	  strcpy(buf, buf1);
	  break;
	case 'p':
	  ok = TRUE;
	  punished = TRUE;
	  strcpy(buf, buf1);
	  break;
	case 's':
	  ok = TRUE;
	  spirit = TRUE;
	  strcpy(buf, buf1);
	  break;
	default:
	  ch_print(ch, usage);
	  return;
      }
    } else {
      ch_print(ch, usage);
      return;
    }
  }

  if (!ok) {
    ch_print(ch, usage);
    return;
  }

  vmStrInit(&str);
  for (i = 0; i <= top_of_p_table; i++) {
    if (load_char_raw(i, &vbuf) < 0)
      continue;

    if (*name_search && !isname(name_search, vbuf.name))
      continue;
    if (*host_search && !strstr(vbuf.host, host_search))
      continue;
    if (mask && (vbuf.rawip & mask) != addr)
      continue;
    if (vbuf.level < low || vbuf.level > high || vbuf.level > GET_LEVEL(ch))
      continue;
    if (showclass && !(showclass & (1 << vbuf.chclass)))
      continue;

    is_deleted = IS_SET(vbuf.flags, PLR_DELETED);
    is_spirit =  IS_SET(vbuf.flags, PLR_DEAD);
    is_outlaw =  IS_SET(vbuf.flags, PLR_THIEF | PLR_KILLER);
    is_frozen =  IS_SET(vbuf.flags, PLR_FROZEN);
    is_jailed =  IS_SET(vbuf.flags, PLR_JAILED);
    is_mute =    IS_SET(vbuf.flags, PLR_NOSHOUT);
    is_siteok =  IS_SET(vbuf.flags, PLR_SITEOK);

    if ((!deleted && !only_deleted && is_deleted) || (only_deleted && !is_deleted))
      continue;
    if (outlaw && !is_outlaw)
      continue;
    if (punished && !(is_frozen || is_jailed || is_mute))
      continue;
    if (spirit && !is_spirit)
      continue;

    count++;
    sprintf(buf, "[%5ld] [%3d %3s] %-12.12s %-30.30s %-10.10s %c%c%c%c%c%c\r\n",
	    vbuf.idnum, vbuf.level, class_abbrevs[(int) vbuf.chclass],
	    vbuf.name, vbuf.host, asctime(localtime(&vbuf.time.access)),
	    is_deleted ? 'D' : '-',
	    is_spirit  ? 'S' : '-',
	    is_outlaw  ? 'O' : '-',
	    is_frozen  ? 'F' : is_jailed ? 'J' : '-',
	    is_mute    ? 'M' : '-',
	    is_siteok  ? 'C' : '-');
    vmStrCat(&str, buf);
  }

  if (count) {
    sprintf(buf, "\nTotal: %d registros.\r\n", count);
    vmStrCat(&str, buf);
    sprintf(buf, "&W%-7.7s %-9.9s %-12.12s %-30.30s %-10.10s %-6.6s&n\r\n",
	    "IDNum", "Classe", "Nome", "Site", "Logon", "Flags");
    new_page_string(ch->desc, vmStrGet(&str), ps_dynamic, buf);
  } else {
    ch_printf(ch, "Ninguém ao todo!\r\n");
    vmStrFree(&str);
  }
}


/* tdiff */
struct tdiff {
  bool future;
  int d, h, m, s;
};

static void tdiffcalc(struct tdiff *td, time_t *t1)
{
  time_t now = time(0);
  time_t diff = now - *t1;

  if (diff < 0) {
    td->future = TRUE;
    diff *= -1;
  } else
    td->future = FALSE;

  td->d = diff / SECS_PER_REAL_DAY;
  diff -= td->d * SECS_PER_REAL_DAY;
  td->h = diff / SECS_PER_REAL_HOUR;
  diff -= td->h * SECS_PER_REAL_HOUR;
  td->m = diff / SECS_PER_REAL_MIN;
  diff -= td->m * SECS_PER_REAL_MIN;
  td->s = diff;
}


/* New LAST command with WTMP support -- jr - May 30, 2001 */
#define DEFAULT_WTMP_LIST	50

ACMD(do_last)
{
  const char *usage =
    "Uso: last [-w num] [-h host|-i ip] [-t data/hora] [-1|-2] [jogador]\r\n";

  vmString str;
  LastEnt lent;
  char name[MAX_INPUT_LENGTH], host[MAX_INPUT_LENGTH];
  int recs, mode, count = 0, wtmp_list = 0, list_mode = 0;
  idnum_t chid;
  time_t search_time;
  in_addr_t addr = 0, mask = 0;

  skip_spaces(&argument);
  strcpy(buf, argument);
  name[0] = '\0';
  host[0] = '\0';
  search_time = 0;

  while (*buf) {
    half_chop(buf, arg, buf1);
    if (arg[0] == '-') {
      mode = arg[1];
      switch (mode) {
	case 'w':
	  if (!mud.sys.wtmp) {
	    ch_printf(ch, "O serviço WTMP está desabilitado, provavelmente por um problema técnico.");
	    return;
	  } else if (wtmp_list) {
	    send_to_char(usage, ch);
	    return;
	  }
	  half_chop(buf1, arg, buf);
	  if ((wtmp_list = atoi(arg)) == 0) {
	    send_to_char(usage, ch);
	    return;
	  }
	  break;
	case 'h':
	  if (host[0] || mask) {
	    send_to_char(usage, ch);
	    return;
	  }
	  half_chop(buf1, host, buf);
	  break;
	case 'i':
	  if (host[0] || mask) {
	    send_to_char(usage, ch);
	    return;
	  }

	  half_chop(buf1, arg, buf);
	  if (ip_addr(arg, &addr, &mask) == 0) {
	    ch_printf(ch, "Endereço IP inválido.\r\n");
	    return;
	  } else if (mask == 0) {
	    ch_printf(ch, "Não faz sentido usar máscara zero (0).\r\n");
	    return;
	  }
	  addr &= mask;
	  break;
	case 't':
	  if (search_time) {
	    send_to_char(usage, ch);
	    return;
	  }
	  {
	    int t[3];
	    time_t now = time(0);
	    struct tm *tmp = localtime(&now);

	    half_chop(buf1, arg, buf);
	    if (strchr(arg, '-')) {
	      if (sscanf(arg, "%d-%d:%d", &t[0], &t[1], &t[2]) < 3) {
		send_to_char(usage, ch);
		return;
	      }
	    } else {
	      t[0] = tmp->tm_mday;
	      if (sscanf(arg, "%d:%d", &t[1], &t[2]) < 2) {
		send_to_char(usage, ch);
		return;
	      }
	    }

	    if (t[0] > tmp->tm_mday) {
	      if (tmp->tm_mon == 0) {
		tmp->tm_mon = 11;
		tmp->tm_year--;
	      } else
		tmp->tm_mon--;
	    }

	    tmp->tm_mday = t[0];
	    tmp->tm_hour = t[1];
	    tmp->tm_min = t[2];
	    tmp->tm_sec = 0;

	    search_time = mktime(tmp);
	  }
	  break;
	case '1':
	case '2':
	  if (list_mode) {
	    send_to_char(usage, ch);
	    return;
	  }
	  list_mode = mode - '0';
	  strcpy(buf, buf1);
	  break;
	default:
	  send_to_char(usage, ch);
	  return;
      }
    } else {
      if (name[0]) {
	send_to_char(usage, ch);
	return;
      }
      strcpy(name, arg);
      strcpy(buf, buf1);
    }
  }

  vmStrInit(&str);

  if (*name) {
    if (!strcasecmp(name, "system")) {
      chid = 0;
      if (wtmp_list == 0)
	wtmp_list = DEFAULT_WTMP_LIST;
    } else {
      PlayerStore chdata;
      struct tdiff diff_creation, diff_modify, diff_access;

      if (load_char(name, &chdata) < 0) {
	ch_printf(ch, "Não existe tal jogador.\r\n");
	vmStrFree(&str);
	return;
      } else if (chdata.level > GET_LEVEL(ch)) {
	ch_printf(ch, "Você não pode fazer isso!\r\n");
	vmStrFree(&str);
	return;
      }

      chid = chdata.idnum;
      tdiffcalc(&diff_creation, &chdata.time.creation);
      tdiffcalc(&diff_modify, &chdata.time.modify);
      tdiffcalc(&diff_access, &chdata.time.access);

      sprintf(buf, "[%5ld] [%3d %s] %-12s : %08lx : %s\r\n",
	      chdata.idnum, (int) chdata.level,
	      class_abbrevs[(int) chdata.chclass], chdata.name,
	      (unsigned long) chdata.rawip, chdata.host);
      sprintf(END_OF(buf), "Criação:            %-24.24s (%c%5dd %02d:%02d:%02d)\r\n",
	      ctime(&chdata.time.creation), diff_creation.future ? '-' : ' ',
	      diff_creation.d, diff_creation.h, diff_creation.m, diff_creation.s);
      sprintf(END_OF(buf), "Última modificação: %-24.24s (%c%5dd %02d:%02d:%02d)\r\n",
	      ctime(&chdata.time.modify), diff_modify.future ? '-' : ' ',
	      diff_modify.d, diff_modify.h, diff_modify.m, diff_modify.s);
      sprintf(END_OF(buf), "Último acesso:      %-24.24s (%c%5dd %02d:%02d:%02d)\r\n",
	      ctime(&chdata.time.access), diff_access.future ? '-' : ' ',
	      diff_access.d, diff_access.h, diff_access.m, diff_access.s);

      if (wtmp_list)
	strcat(buf, "\n");

      vmStrCat(&str, buf);
      count++;
    }
  } else {
    chid = -1;
    if (wtmp_list == 0)
      wtmp_list = DEFAULT_WTMP_LIST;
  }

  if (!wtmp_list)
    goto end;

  if (!mud.sys.wtmp) {
    ch_printf(ch, "O serviço WTMP está desabilitado, provavelmente por um problema técnico.");
    goto end;
  }

  fseek(wtmp, 0, SEEK_END);
  recs = (ftell(wtmp) - WTMP_HEADER_SIZE) / sizeof(LastEnt);

  while (wtmp_list > 0 && recs > 0) {
    if (fseek(wtmp, - sizeof(LastEnt), SEEK_CUR)
	|| fread(&lent, sizeof(LastEnt), 1, wtmp) == 0
	|| fseek(wtmp, - sizeof(LastEnt), SEEK_CUR))
      break;

    recs--;

    if (lent.level > GET_LEVEL(ch))
      continue;
    if (chid != -1 && chid != lent.ch)
      continue;
    if (host[0] && (lent.ch == 0 || !strstr(lent.host, host)))
      continue;
    if (mask && (lent.ch == 0 || (lent.addr & mask) != addr))
      continue;

    if (search_time) {
      if (search_time + SECS_PER_REAL_MIN < lent.connect.time)
	continue;
      if (lent.disconnect.time && search_time > lent.disconnect.time)
	continue;
      if (!lent.disconnect.time && lent.disconnect.type != wtmpPlaying)
	continue;
    }

    wtmp_list--;

    if (lent.ch) {
      sprintf(buf, "%-12.12s ", get_name_by_id(lent.ch));
      CAP(buf);
    } else
      strcpy(buf, "&c  -system-  " " ");

    if (list_mode == 1 || list_mode == 2) {
      if (lent.addr)
	sprintf(END_OF(buf), "%08lx ", (unsigned long) lent.addr);
      else
	strcat(buf, "        " " ");
    }

    if (list_mode == 0) {
      sprintf(END_OF(buf), "%-25.25s ", lent.host);
    } else if (list_mode == 1) {
      sprintf(END_OF(buf), "%-16.16s ", lent.host);
    } else {
      strcat(buf, " ");
    }

    strftime(END_OF(buf), 64, "%a %b %d %H:%M ", localtime(&lent.connect.time));

    if (list_mode == 2) {
      if (is_valid_wtmp(lent.connect.type))
	sprintf(END_OF(buf), "[%-5.5s] ", wtmp_types[lent.connect.type]);
      else
	strcat(buf, "[  ?  ] ");
    }

    if (lent.disconnect.type == wtmpPlaying)
      strcat(buf, "  até agora...&n\r\n");
    else {
      if (lent.disconnect.time && lent.disconnect.time > lent.connect.time) {
	time_t diff = lent.disconnect.time - lent.connect.time;

	if (diff < SECS_PER_REAL_DAY)
	  strftime(END_OF(buf), 64, "- %H:%M  ", localtime(&lent.disconnect.time));
	else
	  strftime(END_OF(buf), 64, "- %b %d ", localtime(&lent.disconnect.time));

	if (diff < 4*SECS_PER_REAL_DAY)
	  sprintf(END_OF(buf), "(%02d:%02d) ",
		(int) diff / SECS_PER_REAL_HOUR,
		(int) (diff % SECS_PER_REAL_HOUR) / SECS_PER_REAL_MIN);
	else
	  sprintf(END_OF(buf), "(%4dd) ",
		(int) diff / SECS_PER_REAL_DAY);
      } else
	strcat(buf, "       " " " "        " " ");

      if (is_valid_wtmp(lent.disconnect.type)) {
	if (list_mode == 0 || list_mode == 1)
	  strcat(buf, wtmp_abbr_types[lent.disconnect.type]);
	else if (list_mode == 2)
	  sprintf(END_OF(buf), "[%-10.10s]", wtmp_types[lent.disconnect.type]);
      }

      strcat(buf, "&n\r\n");
    }

    vmStrCat(&str, buf);
    count++;
  }

end:
  if (count == 0) {
    vmStrFree(&str);
    ch_printf(ch, "Nenhum registro.\r\n");
  } else
    page_string(ch->desc, vmStrGet(&str), ps_dynamic);
}
