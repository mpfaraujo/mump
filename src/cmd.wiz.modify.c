/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmd.wiz.modify.c
 *  Usage: Wizard commands for control/creation/modify of the world
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "zone.h"
#include "object.h"
#include "room.h"
#include "mobile.h"
#include "house.h"
#include "clan.h"

#include "interpreter.h"
#include "handler.h"
#include "fight.h"
#include "db.h"
#include "constants.h"
#include "class.h"
#include "informative.h"
#include "spells.h"
#include "do_set.h"

/* Command definitions ______________________________________________________ */
game_command_func do_switch;
game_command_func do_return;
game_command_func do_skillset;
game_command_func do_load;
game_command_func do_purge;
game_command_func do_peace;
game_command_func do_portal;
game_command_func do_plrload;
game_command_func do_set;

Command cmd_load	= { LVL_DEMIGOD, POS_DEAD, do_load };
Command cmd_peace	= { LVL_DEMIGOD, POS_DEAD, do_peace };
Command cmd_plrload	= { LVL_CREATOR, POS_DEAD, do_plrload };
Command cmd_portal	= { LVL_DEMIGOD, POS_DEAD, do_portal };
Command cmd_purge	= { LVL_DEMIGOD, POS_DEAD, do_purge };
Command cmd_return	= { 0, POS_DEAD, do_return };
Command cmd_set		= { LVL_DEMIGOD, POS_DEAD, do_set };
Command cmd_skillset	= { LVL_GRGOD, POS_DEAD, do_skillset };
Command cmd_switch	= { LVL_GRIMM, POS_DEAD, do_switch };


/* External function prototypes _____________________________________________ */
extern Command cmd_whoami;
int Valid_Name(char *newname);
void read_aliases(Character *ch);


/* Functions ________________________________________________________________ */
void perform_return(Character *ch) {
  /*
   * If someone switched into your original body, disconnect them.
   *   - JE 2/22/95
   *
   * Zmey: here we put someone switched in our body to disconnect state
   * but we must also NULL his pointer to our character, otherwise
   * close_socket() will damage our character's pointer to our descriptor
   * (which is assigned below in this function). 12/17/99
   */
  if (DESC(DESC(ch)->original)) {
    DESC(DESC(ch)->original)->character = NULL;
    STATE(DESC(DESC(ch)->original)) = CON_DISCONNECT;
  }

  /* Now our descriptor points to our original body. */
  DESC(ch)->character = DESC(ch)->original;
  DESC(ch)->original = NULL;

  /* And our body's pointer to descriptor now points to our descriptor. */
  DESC(DESC(ch)->character) = DESC(ch);
  DESC(ch) = NULL;
}


ACMD(do_switch)
{
  Character *victim;

  one_argument(argument, arg);

  if (ch->desc->original)
    ch_printf(ch, "Volte para o seu corpo antes...\r\n");
  else if (!*arg)
    ch_printf(ch, "Trocar com quem?\r\n");
  else if (GET_LEVEL(ch) < LVL_DEMIGOD && !PLR_FLAGGED(ch, PLR_QUESTOP))
    ch_printf(ch, "Você não tem permissão para usar este comando.\r\n");
  else if (!(victim = get_char_vis(ch, arg, NULL, FIND_CHAR_WORLD)))
    ch_print(ch, NOPERSON);
  else if (ch == victim)
    ch_printf(ch, "Hehe... engraçado, não?\r\n");
  else if (victim->desc)
    ch_printf(ch, "Você não pode fazer isso, este corpo já está em uso!\r\n");
  else if (IS_PC(victim) && GET_LEVEL(ch) < LVL_CREATOR)
    ch_printf(ch, "Você não é onipotente o suficiente para usar o corpo de um jogador.\r\n");
  else if (IS_PC(victim) && GET_LEVEL(victim) >= GET_LEVEL(ch))
    ch_printf(ch, "Você não pode entrar no corpo de alguém do mesmo nível ou superior.\r\n");
  else if (roomCheckEnter(victim, IN_ROOM(victim)) != RCE_OK)
    ch_printf(ch, "Violação de segurança, sua vítima não poderia estar na sala em que está!\r\n");
  else if (roomCanEnter(ch, NULL, IN_ROOM(victim)) == RCE_OK) {
    ch_print(ch, OK);

    if (IS_PC(victim))
      log(logBrf | logFile, MAX(LVL_GRGOD, MAX(GET_INVIS_LEV(ch), GET_INVIS_LEV(victim))),
	  "(GC) %s switched on %s's body.", GET_NAME(ch), GET_NAME(victim));

    ch->desc->character = victim;
    ch->desc->original = ch;

    victim->desc = ch->desc;
    ch->desc = NULL;

    if (IS_PC(victim))
      on_player_relink(victim);
  }
}


ACMD(do_return)
{
  if (!DESC(ch) || !DESC(ch)->original)
    return;

  ch_printf(ch, "Você volta ao seu corpo original.\r\n");
  perform_return(ch);

  if (IS_PC(ch))
    on_player_linkless(ch);
}


ACMD(do_skillset)
{
  const char *usage =
    "Uso: skillset <jogador> '<habilidade>' <valor>\r\n"
    "     skillset <jogador> '<habilidade>' +|-<flag>\r\n";

  Character *vict;
  char name[MAX_INPUT_LENGTH], val[MAX_INPUT_LENGTH], *s, *t;
  int skill, i, qend;

  if (!ch->desc)
    return;

  argument = one_argument(argument, name);

  if (!*name) {			/* no arguments. print an informative text */
    vmString str;

    vmStrInit(&str);
    vmStrCpy(&str, usage);
    vmStrCat(&str, "As habilidades são:\r\n");

    for (qend = 0, i = 0; i <= TOP_SPELL_DEFINE; i++) {
      if (spell_info[i].name == unused_spellname)	/* This is valid. */
	continue;

      sprintf(buf, "%-20s", spell_info[i].name);
      vmStrCat(&str, buf);

      if (!(++qend % 4))
	vmStrCat(&str, "\r\n");
    }

    page_string(ch->desc, vmStrGet(&str), ps_dynamic);
    return;
  }

  if (!(vict = get_char_vis(ch, name, NULL, FIND_CHAR_WORLD))) {
    ch_print(ch, NOPERSON);
    return;
  } else if (IS_NPC(vict)) {
    ch_print(ch, "Não é possível ajustar habilidades de monstros.\r\n");
    return;
  }

  skip_spaces(&argument);

  if (*argument == '\0') {
    ch_printf(ch, "Digite o nome da habilidade ou magia.\r\n");
    return;
  } else if (*argument == '\'') {
    s = strtok((++argument), "'");
    if (s == NULL) {
      ch_printf(ch, "Os nomes de magias devem estar entre os Sagrados Símbolos Mágicos: '\r\n");
      return;
    }
    t = strtok(NULL, "\0");
  } else {
    s = strtok(argument, " ");
    if (s == NULL) {
      ch_printf(ch, "Forneça o nome da magia!\r\n");
      return;
    }
    t = strtok(NULL, "\0");
  }

  if ((skill = find_skill_num(s)) <= 0) {
    ch_printf(ch, "Habilidade desconhecida.");
    return;
  }

  argument = one_argument(t, val);

  if (!*val) {
    ch_printf(ch, "Ajustar o quê nessa habilidade?\r\n");
    return;
  }

  if (is_number(val)) {
    int value = atoi(val);

    value = RANGE(value, 0, 100);
    GET_SKILL_PRAC(vict, skill) = value;

    ch_printf(ch, "Você alterou a habilidade/magia '%s' de %s para %d%% de treino.\r\n",
	      spell_info[skill].name, GET_NAME(vict), value);
    log(logBrf | logFile, MAX(LVL_GRGOD, GET_INVIS_LEV(ch)),
	"(GC) %s changed %s's %s to %d%% learned.",
	GET_NAME(ch), GET_NAME(vict), spell_info[skill].name, value);
  } else if (val[0] == '+' || val[0] == '-') {
    int fld = search_block(val+1, skill_bits, true);

    if (fld < 0) {
      ch_printf(ch, "Flag desconhecida.");
      return;
    }

    if (val[0] == '+')
      SET_BIT(SKL_FLAGS(vict, skill), (1 << fld));
    else
      REMOVE_BIT(SKL_FLAGS(vict, skill), (1 << fld));

    ch_printf(ch, "Você alterou a habilidade '%s' de %s para %c%s.\r\n",
	      spell_info[skill].name, GET_NAME(vict), val[0], skill_bits[fld]);
    log(logBrf | logFile, MAX(LVL_GRGOD, GET_INVIS_LEV(ch)),
	"(GC) %s changed %s's %s to %c%s.", GET_NAME(ch), GET_NAME(vict),
	spell_info[skill].name, val[0], skill_bits[fld]);
  } else
    ch_print(ch, usage);
}


ACMD(do_load)
{
  const char *usage =
    "Uso: load { obj | mob } <número>\r\n";

  MobProto *mproto;
  ObjProto *oproto;
  Character *mob;
  Object *obj;
  mob_vnum number;

  two_arguments(argument, buf, buf2);

  if (!*buf || !*buf2 || !is_number(buf2)) {
    ch_print(ch, usage);
    return;
  }

  number = atoi(buf2);

  if (is_abbrev(buf, "mob")) {
    if (GET_LEVEL(ch) < LVL_GOD) {                      /* -- jr - 07/06/99 */
      ch_printf(ch, "Você tenta criar um monstro, mas falha.\r\n");
      return;
    }
    if ((mproto = get_mob_by_vnum(number)) == NULL) {
      ch_printf(ch, "Não há monstro com este número.\r\n");
      return;
    }
    mob = create_mobile(mproto);
    char_to_room(mob, IN_ROOM(ch));

    act("$n faz um estranho gesto mágico com uma mão.", TRUE, ch, 0, 0, TO_ROOM);
    act("$n criou $N!", FALSE, ch, 0, mob, TO_ROOM);
    act("Você criou $N.", FALSE, ch, 0, mob, TO_CHAR);
  } else if (is_abbrev(buf, "obj")) {
    if ((oproto = get_obj_by_vnum(number)) == NULL) {
      ch_printf(ch, "Não há objeto com este número.\r\n");
      return;
    }
    obj = create_object(oproto);
    if (mud.opt.load_inv) {
      obj_to_char(obj, ch);
    } else {
      act("$n faz um estranho gesto mágico.", TRUE, ch, 0, 0, TO_ROOM);
      act("$n criou $p!", FALSE, ch, obj, 0, TO_ROOM);
      obj_to_room(obj, IN_ROOM(ch));
    }
    act("Você criou $p.", FALSE, ch, obj, 0, TO_CHAR);
  } else
    ch_printf(ch, "Deve ser 'obj' ou 'mob'.\r\n");
}


/* clean a room of all mobiles and objects */
ACMD(do_purge)
{
  Character *vict;
  Object *obj;
  Zone *zone;
  Room *room;

  int number;
  char *name;

  void purge_room(Room *room) {
    Character *vict, *next_v;
    Object *obj, *next_o;

    send_to_room("O mundo parece um pouco mais limpo.\r\n", room);

    LIST_FOR_SECURE(room->people, vict, next_v, l_room)
      if (IS_NPC(vict))
	extract_char_final(vict);

    LIST_FOR_SECURE(room->contents, obj, next_o, l_content)
      destroy_object(obj);
  }

  argument = one_argument(argument, arg);
  transl_name(arg);

  if (!*arg) {
    if (GET_LEVEL(ch) < LVL_GOD) {                      /* -- jr - 07/06/99 */
      ch_printf(ch, "Limpar o quê?\r\n");
      return;
    }

    act("$n faz alguns gestos... Você é rodeado por grandes chamas!",
	FALSE, ch, 0, 0, TO_ROOM);

    purge_room(IN_ROOM(ch));
    return;
  }

  if (isexactname(arg, "mundo world")) {
    if (GET_LEVEL(ch) < LVL_CREATOR) {
      ch_printf(ch, "Você não pode fazer isso.\r\n");
      return;
    }

    ch_printf(ch, "Limpando o mundo todo.\r\n");
    LIST_FOR(zones, zone, zone_list) LIST_FOR(zone->rooms, room, in_zone)
      if (!ROOM_FLAGGED(room, ROOM_HOUSE_SAVE))
	purge_room(room);

    ch_printf(ch, "Pronto. Você sabe o que fazer agora!\r\n");

    log(logBrf | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	"(GC) %s purged the entire world.", GET_NAME(ch));
    return;
  }

  if (isexactname(arg, "area zone")) {
    if (GET_LEVEL(ch) < LVL_GRGOD) {
      ch_printf(ch, "Você não pode fazer isso.\r\n");
      return;
    }

    argument = one_argument(argument, buf);

    if (!*buf) {
      ch_printf(ch, "Você deve especificar o número de uma área.\r\n");
      return;
    }

    if (*buf == '.')
      zone = IN_ROOM(ch)->zone;
    else
      zone = get_zone_by_vnum(atoi(buf));

    if (!zone) {
      ch_printf(ch, "Número de área inválido.\r\n");
      return;
    }

    ch_printf(ch, "Limpando a área #%d (%s).\r\n", zone->vnum, zone->name);
    LIST_FOR(zone->rooms, room, in_zone)
      if (!ROOM_FLAGGED(room, ROOM_HOUSE_SAVE))
	purge_room(room);

    ch_printf(ch, "Pronto. Recoloque a área agora!\r\n");

    log(logBrf | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	"(GC) %s has purged zone %d (%s)", GET_NAME(ch), zone->vnum , zone->name);
    return;
  }

  name = arg;

  if (!(number = get_number(&name))) {
    ch_printf(ch, "Hã?! Você pode me dizer algo que faça sentido?\r\n");
    return;
  }

  if ((vict = get_char_vis(ch, name, &number, FIND_CHAR_ROOM)) != NULL) {
    if (IS_PC(vict) && GET_LEVEL(ch) < LVL_GOD) {
      ch_printf(ch, "Não!!! Você não tem este poder!\r\n");
      return;
    } else if (IS_PC(vict) && GET_LEVEL(ch) <= GET_LEVEL(vict)) {
      ch_printf(ch, "Fuuuuuuuuu!\r\n");
      return;
    }

    ch_print(ch, OK);
    act("$n desintegra $N.", FALSE, ch, 0, vict, TO_NOTVICT);

    if (IS_PC(vict)) {
      log(logBrf | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	  "(GC) %s has purged %s.", GET_NAME(ch), GET_NAME(vict));
      auto_karma(vict, -6);

      SET_BIT(PLR_FLAGS(vict), PLR_DEAD);

      /*
       * If is a switched character, let extract_char_final() take care for
       * us.
       */
      if (vict->desc && !vict->desc->original) {
	STATE(vict->desc) = CON_CLOSE;
	vict->desc->character = NULL;
	vict->desc = NULL;
      }
    }

    extract_char_final(vict);
  } else if ((obj = get_obj_in_list_vis(ch, name, &number, &IN_ROOM(ch)->contents)) != NULL) {
    ch_print(ch, OK);
    act("$n destrói $p.", FALSE, ch, obj, 0, TO_ROOM);
    destroy_object(obj);
  } else
    ch_printf(ch, "Nada aqui com este nome.\r\n");
}


/* -- jr - May 30, 2000
 * PEACE Command.
 * Stops every figth on current room, or on entire world.
 * Syntax: PEACE [ sala | mundo ]
 */
ACMD(do_peace)
{
  Character *tch;

  skip_spaces(&argument);
  one_argument(argument, buf);

  if ((is_abbrev(buf, "mundo") || is_abbrev(buf, "world")) &&
      GET_LEVEL(ch) >= LVL_GOD) {
    act("Você ergue seus braços e exclama 'Paz!!'. Tudo em sua volta se torna pacífico.",
	FALSE, ch, NULL, NULL, TO_CHAR);
    act("$n ergue os braços, e exclama 'Paz!!'.\r\n"
	"Seu magnífico poder faz com que tudo em volta se torne pacífico.",
	TRUE, ch, NULL, NULL, TO_ROOM);
    LIST_FOR(character_list, tch, l_global) {
      if (FIGHTING(tch)) {
	if (FIGHTING(FIGHTING(tch)) == tch) {
	  stop_fighting(FIGHTING(tch));
	  ch_printf(FIGHTING(tch), "Você sente uma estranha sensação de paz e pára de lutar.\r\n");
	}
	stop_fighting(tch);
	ch_printf(tch, "Você sente uma estranha sensação de paz e pára de lutar.\r\n");
      }
      if (IS_NPC(tch))
	clear_mob_memory(tch);
    }
    log(logNrm, MAX(LVL_DEMIGOD, GET_INVIS_LEV(ch)),
	"(GC) %s makes peace at entire world.", GET_NAME(ch));
  } else {
    act("Você ergue seus braços e exclama 'Paz!'.", FALSE, ch, NULL, NULL, TO_CHAR);
    act("$n ergue os braços, e exclama 'Paz!'.", TRUE, ch, NULL, NULL, TO_ROOM);
    LIST_FOR(IN_ROOM(ch)->people, tch, l_room) {
      if (FIGHTING(tch)) {
	if (FIGHTING(FIGHTING(tch)) == tch) {
	  stop_fighting(FIGHTING(tch));
	  ch_printf(FIGHTING(tch), "Você sente uma estranha sensação de paz e pára de lutar.\r\n");
	}
	stop_fighting(tch);
	ch_printf(tch, "Você sente uma estranha sensação de paz e pára de lutar.\r\n");
      }
      if (IS_NPC(tch))
	clear_mob_memory(tch);
    }
  }
}


ACMD(do_portal)
{
  const char *usage =
    "Uso: portal [ [-d] [-t <ticks>] [-l <nível>] <vnum> ]\r\n";

  Object *portal;
  char mode;
  int double_sided = FALSE, timer = 0, level = 0;
  Room *sroom = NULL, *troom = NULL;

  skip_spaces(&argument);
  strcpy(buf, argument);

  if (!*buf) {				// Listagem dos portais
    Object *obj;
    int found = 0;

    *buf = '\0';
    LIST_FOR(object_list, obj, l_global) {
      if (GET_OBJ_TYPE(obj) == ITEM_PORTAL) {
	switch (GET_OBJ_VNUM(obj)) {
	  case MAGIC_PORTAL:
	    strcpy(buf1, "MAGIC");
	    break;
	  case HOLY_PORTAL:
	    strcpy(buf1, "HOLY");
	    break;
	  case EXIT_PORTAL:
	    strcpy(buf1, "EXIT");
	    break;
	  default:
	    strcpy(buf1, "WORLD");
	    break;
	}

	sprintf(END_OF(buf), "%3d. %-5s &W[&g%5d&W->&g%5d&W]&n   %5d  %5d\r\n",
		++found, buf1, obj->in_room->vnum, GET_OBJ_VAL(obj, 0),
		GET_OBJ_LEVEL(obj), GET_OBJ_TIMER(obj));
      }
    }

    if (found)
      new_page_string(ch->desc, buf, TRUE, "&WNum. Tipo  Transporta       Nível  Temporizador&n\r\n");
    else
      ch_printf(ch, "Não há portais no jogo.\r\n");

    return;
  }

  while (*buf) {
    half_chop(buf, arg, buf1);
    if (*arg == '-') {
      mode = *(arg + 1);
      switch (mode) {
	case 'd':
	  double_sided = TRUE;
	  strcpy(buf, buf1);
	  break;
	case 't':
	  half_chop(buf1, arg, buf);
	  timer = atoi(arg);
	  if (timer < 1 || timer > 100) {
	    ch_printf(ch, "Temporizador inválido.\r\n");
	    return;
	  }
	  break;
	case 'l':
	  half_chop(buf1, arg, buf);
	  level = atoi(arg);
	  if (level < 1 || level > LVL_IMPL) {
	    ch_printf(ch, "Nível inválido.\r\n");
	    return;
	  }
	  break;
	default:
	  ch_print(ch, usage);
	  return;
      }
    } else {
      if (troom || !is_number(arg)) {
	ch_print(ch, usage);
	return;
      }
      if ((troom = get_room_by_vnum(atoi(arg))) == NULL) {
	ch_printf(ch, "Não existe sala com este número.\r\n");
	return;
      }
      strcpy(buf, buf1);
    }
  }

  if (!troom) {
    ch_print(ch, usage);
    return;
  }

  if ((sroom = IN_ROOM(ch)) == NULL) {
    flog(logError, 0, "character not in room");
    ch_printf(ch, "Erro ao criar o portal.\r\n");
    return;
  }

  if (sroom == troom) {
    ch_printf(ch, "Um portal levando para a mesma sala? Estranho...\r\n");
    return;
  }

  if (!HAS_HOLYPOWER(ch, LVL_GRGOD)) {
    if (troom->level > level ||
	ROOM_FLAGGED(troom, ROOM_DEATH | ROOM_TUNNEL | ROOM_PRIVATE | ROOM_HOUSE) ||
	ZONE_FLAGGED(troom->zone, ZONE_ISOLATED)) {
      ch_printf(ch, "A sala de destino está protegida contra portal.\r\n");
      return;
    }
    if (double_sided &&
	(sroom->level > level ||
	 ROOM_FLAGGED(sroom, ROOM_DEATH | ROOM_TUNNEL | ROOM_PRIVATE | ROOM_HOUSE) ||
	 ZONE_FLAGGED(sroom->zone, ZONE_ISOLATED))) {
      ch_printf(ch, "Sua sala está protegida contra portal.\r\n");
      return;
    }
  }

  if (!(portal = create_portal(HOLY_PORTAL, sroom, troom, timer, level))) {
    ch_printf(ch, "Impossível criar o portal.\r\n");
    return;
  }
  act("$n faz alguns gestos mágicos.", TRUE, ch, NULL, NULL, TO_ROOM);
  act("$p aparece repentinamente.", FALSE, NULL, portal, NULL, TO_ROOM);

  if (double_sided) {
    if (!(portal = create_portal(HOLY_PORTAL, troom, sroom, timer, level))) {
      ch_printf(ch, "Impossível criar o segundo lado do portal.\r\n");
      return;
    }
    act("$p aparece repentinamente.", FALSE, NULL, portal, NULL, TO_ROOM);
  }

  ch_printf(ch, "Portal criado, boa viagem!\r\n");
}


ACMD(do_plrload)
{
  PlayerStore chdata;
  Character *tch;
  Descriptor *d;
  idnum_t id;
  int player_i;
  Room *load_room = NULL;

  one_argument(argument, arg);

  if (DESC(ch)->original)
    ch_printf(ch, "Volte para o seu corpo antes...\r\n");
  else if (!*arg)
    ch_printf(ch, "Carregar quem?\r\n");
  else if ((player_i = load_char(arg, &chdata)) < 0)
    ch_printf(ch, "Não existe tal jogador.\r\n");
  else if (chdata.level >= GET_LEVEL(ch))
    ch_printf(ch, "Você não pode fazer isso!\r\n");
  else if (IS_SET(chdata.flags, PLR_DELETED))
    ch_printf(ch, "Este jogador já foi apagado.\r\n");
  else if (chdata.passwd[0] == '\0')
    ch_printf(ch, "Este jogador ainda não tem permissão para entrar no jogo.\r\n");
  else {
    id = chdata.idnum;
    d = DESC(ch);

    LIST_FOR(character_list, tch, l_global) {
      if (IS_NPC(tch))
	continue;
      if (GET_IDNUM(tch) != id)
	continue;

      ch_printf(ch, "Este jogador já está carregado no jogo!\r\n");

      if (IN_ROOM(tch))
	ch_printf(ch, "%s se encontra na sala #%d (%s).\r\n", GET_NAME(tch),
		  IN_ROOM(tch)->vnum, IN_ROOM(tch)->name);

      if (DESC(tch))
	ch_printf(ch, "Desconecte-o e em seguida use o comando SWITCH.\r\n");
      else
	ch_printf(ch, "Use o comando SWITCH para entrar em seu corpo.\r\n");

      return;
    }

    ch_printf(ch, "&W(PlrLoad)&n Carregando %s...\r\n\n", chdata.name);

    tch = create_player();

    d->character = tch;
    d->original = ch;
    DESC(tch) = d;
    DESC(ch) = NULL;

    store_to_char(&chdata, d->character);
    GET_PFILEPOS(d->character) = player_i;

    REMOVE_BIT(PLR_FLAGS(d->character), PLR_QUESTOP | PLR_CRYO);
    REMOVE_BIT(PRF_FLAGS(d->character), PRF_APPEAR | PRF_QUEST);
    CLR(AFF_FLAGS(d->character), AFF_GROUP);
    CLR(AFF_FLAGS(d->character), AFF_FLYING);

    if (PLR_FLAGGED(d->character, PLR_INVSTART))
      GET_INVIS_LEV(d->character) = GET_LEVEL(d->character);

    GET_BAD_PWS(d->character) = 0;
    etext_load_char(d->character);

    read_aliases(d->character);

    if (GET_LOADROOM(d->character) != NOWHERE)
      load_room = get_room_by_vnum(GET_LOADROOM(d->character));

    if (load_room && ZONE_FLAGGED(load_room->zone, ZONE_NOLOAD) &&
	!PLR_FLAGGED(d->character, PLR_LOADROOM))
      load_room = NULL;

    if (PLR_FLAGGED(d->character, PLR_FROZEN))
      load_room = r_frozen_start_room;
    else if (PLR_FLAGGED(d->character, PLR_JAILED))
      load_room = empty_jail(d->character);

    if (!load_room) {
      if (GET_LEVEL(d->character) >= LVL_IMMORT)
	load_room = r_immort_start_room;
      else if (GET_LEVEL(d->character) == 0)
	load_room = r_newbie_start_room;
      else if (IS_DEAD(d->character))
	load_room = r_dead_start_room;
      else
	load_room = GET_HOME(d->character)->start;
    }

    /* Insert it on top of character list and set INGAME */
    LIST_APPEND(character_list, d->character, l_global);
    SET_BIT(PLR_FLAGS(d->character), PLR_INGAME);

    update_pos(d->character);
    char_to_room(d->character, load_room);
    act("$n entrou no jogo.", TRUE, tch, 0, 0, TO_ROOM);

    Crash_load(d->character);
    if (GET_LEVEL(tch) == 0) {
      do_start(tch);
      do_newbie_equip(tch, FALSE);
    }

    PLAYER(d->character)->time.access = time(NULL);
    save_char(d->character);

    log(logFile | logBrf,
	MAX(LVL_GRGOD, MAX(GET_INVIS_LEV(ch), GET_INVIS_LEV(tch))),
	"(GC) %s plrloaded %s.", GET_PC_NAME(ch), GET_PC_NAME(tch));

    look_at_room(d->character, 0);

    if (PLR_FLAGGED(tch, PLR_FROZEN)) {
      ch_printf(d->character, "\n&W(PlrLoad)&n Este personagem está congelado, retornando ao seu corpo original...\r\n");
      d->character = ch;
      d->original = NULL;
      DESC(ch) = d;
      DESC(tch) = NULL;
    } else {
      ch_printf(d->character, "\n&W(PlrLoad)&n Agora você está no corpo de %s.\r\n", GET_PC_NAME(tch));
      ch_printf(d->character, "&W(PlrLoad)&n Para voltar para seu corpo original, use RETURN ou QUIT.\r\n");
    }
  }
}


/* -- jr - 11/08/99 * do_set() improvement */
#define PC   1
#define NPC  2
#define OBJ  4
#define ROOM 8

#define MISC	0
#define BINARY	1
#define NUMBER	2

#define SET_OR_REMOVE(flagset, flags) { \
	if (on) SET_BIT(flagset, flags); \
	else if (off) REMOVE_BIT(flagset, flags); }

#define SET_RANGE(low, high) (value = MAX((low), MIN((high), (value))))

ACMD(do_set)
{
  int i, l, found = FALSE;
  room_vnum rvnum;
  Character *vict = NULL, *cbuf = NULL;
  Object *obj = NULL;
  Room *room;
  PlayerStore tmp_store;
  char field[MAX_INPUT_LENGTH], name[MAX_INPUT_LENGTH], val_arg[MAX_INPUT_LENGTH];
  int on = 0, off = 0, value = 0;
  char is_file = 0, is_mob = 0, is_player = 0, is_obj = 0;
  int player_i = 0;
  int dicenum = 0, dicesize = 0;
  char tmp_name[MAX_INPUT_LENGTH], old_name[MAX_INPUT_LENGTH];	// SET NAME
  int pos;						// SET NAME

  struct set_struct {
    const char *cmd;
    const char level;
    const char pcnpc;
    const char type;
    const char *desc;
    const int func;
  }          fields[] = {
   { "class",     LVL_GRGOD,   PC,       MISC,   "Classe do personagem (G, L, C, M)", SET_PC_CLASS },
   { "godclass",  LVL_CREATOR, PC,       MISC,   "Classe do Deus (I, D, R)", SET_PC_GODCLASS },
   { "level",     LVL_IMPL,    PC,       NUMBER, "Nível do personagem", SET_PC_LEVEL },
   { "trns",      LVL_CREATOR, PC,       BINARY, "Personagem transcendido", SET_PC_TRNS },
   { "level",     LVL_GRGOD,   NPC,      NUMBER, "Nível do monstro", SET_NPC_LEVEL },
   { "exp",       LVL_GRGOD,   PC,       NUMBER, "Experiência do personagem", SET_EXP },
   { "exp",       LVL_GOD,     NPC,      NUMBER, "Experiência do monstro", SET_EXP },
   { "name",      LVL_GRGOD,   PC,       MISC,   "Nome do personagem", SET_PC_NAME },
   { "idnum",     LVL_IMPL,    PC,       NUMBER, "Número identificador do personagem", SET_PC_IDNUM },
   { "title",     LVL_GOD,     PC,       MISC,   "Título", SET_PC_TITLE },
   { "room",      LVL_CREATOR, PC | NPC, NUMBER, "Mover para outra sala", SET_ROOM },
   { "age",       LVL_GRGOD,   PC,       NUMBER, "Idade", SET_PC_AGE },
   { "sex",       LVL_GRGOD,   PC | NPC, MISC,   "Sexo (M, F, N)", SET_SEX },
   { "gold",      LVL_GOD,     PC | NPC, NUMBER, "Dinheiro carregado nas mãos", SET_GOLD },
   { "bank",      LVL_GOD,     PC,       NUMBER, "Dinheiro depositado no banco", SET_PC_BANK },
   { "invis",     LVL_CREATOR, PC,       NUMBER, "Nível de invisibilidade", SET_PC_INVIS },
   { "hometown",  LVL_GRGOD,   PC,       NUMBER, "Cidade-lar", SET_PC_HOMETOWN },
   { "maxhit",    LVL_GRGOD,   PC | NPC, NUMBER, "Valor máximo de energia (Hp)", SET_MAXHIT },
   { "maxmana",   LVL_GRGOD,   PC | NPC, NUMBER, "Valor máximo de magia (Mn)", SET_MAXMANA },
   { "maxmove",   LVL_GRGOD,   PC | NPC, NUMBER, "Valor máximo de movimentos (Mv)", SET_MAXMOVE },
   { "hit",       LVL_GRGOD,   PC | NPC, NUMBER, "Energia (Hp)", SET_HIT },
   { "mana",      LVL_GRGOD,   PC | NPC, NUMBER, "Magia (Mn)", SET_MANA },
   { "move",      LVL_GRGOD,   PC | NPC, NUMBER, "Movimentos (Mv)", SET_MOVE },
   { "align",     LVL_GOD,     PC | NPC, NUMBER, "Alinhamento", SET_ALIGN },
   { "str",       LVL_GRGOD,   PC | NPC, NUMBER, "Força", SET_STR },
   { "stradd",    LVL_GRGOD,   PC | NPC, NUMBER, "Força adicional", SET_STRADD },
   { "int",       LVL_GRGOD,   PC | NPC, NUMBER, "Inteligência", SET_INT },
   { "wis",       LVL_GRGOD,   PC | NPC, NUMBER, "Sabedoria", SET_WIS },
   { "dex",       LVL_GRGOD,   PC | NPC, NUMBER, "Dextreza", SET_DEX },
   { "con",       LVL_GRGOD,   PC | NPC, NUMBER, "Constituição", SET_CON },
   { "cha",       LVL_GRGOD,   PC | NPC, NUMBER, "Carisma", SET_CHA },
   { "ac",        LVL_GRGOD,   PC | NPC, NUMBER, "Classe de armadura", SET_AC },
   { "hitroll",   LVL_GRGOD,   PC | NPC, NUMBER, "Hitroll", SET_HITROLL },
   { "damroll",   LVL_GRGOD,   PC | NPC, NUMBER, "Damroll", SET_DAMROLL },
   { "height",    LVL_GOD,     PC | NPC, NUMBER, "Altura (em centímetros)", SET_HEIGHT },
   { "weight",    LVL_GOD,     PC | NPC, NUMBER, "Peso (em libras)", SET_WEIGHT },
   { "practices", LVL_GRGOD,   PC,       NUMBER, "Número de seções de práticas", SET_PC_PRACTICE },
   { "drunk",     LVL_GRGOD,   PC,       MISC,   "Horas de embreaguez", SET_PC_DRUNK },
   { "hunger",    LVL_GRGOD,   PC,       MISC,   "Horas para ficar com fome", SET_PC_HUNGER },
   { "thirst",    LVL_GRGOD,   PC,       MISC,   "Horas para ficar com sede", SET_PC_THIRST },
   { "breath",    LVL_GOD,     PC,       NUMBER, "Quantidade de respiração", SET_PC_BREATH },
   { "killer",    LVL_GOD,     PC,       BINARY, "Jogador assassino", SET_PC_KILLER },
   { "thief",     LVL_GOD,     PC,       BINARY, "Jogador ladrão", SET_PC_THIEF },
   { "h-thief",   LVL_GOD,     PC,       BINARY, "Jogador roubou sem ser descoberto", SET_PC_H_THIEF },
   { "jailed",    LVL_GOD,     PC,       BINARY, "Jogador encarcerado", SET_PC_JAILED },
   { "frozen",    LVL_FREEZE,  PC,       BINARY, "Jogador congelado", SET_PC_FROZEN },
   { "siteok",    LVL_GRGOD,   PC,       BINARY, "Logon permitido de site banido", SET_PC_SITEOK },
   { "noshout",   LVL_GOD,     PC,       BINARY, "Não pode usar o canal gossip (mute)", SET_PC_NOSHOUT },
   { "notitle",   LVL_GOD,     PC,       BINARY, "Não pode alterar o título", SET_PC_NOTITLE },
   { "heretic",   LVL_GOD,     PC,       BINARY, "Não pode usar o canal pray", SET_PC_HERETIC },
   { "loadroom",  LVL_GRGOD,   PC,       MISC,   "Sala de entrada no jogo", SET_PC_LOADROOM },
   { "nowizlist", LVL_GOD,     PC,       BINARY, "Ocultar personagem da lista de Deuses", SET_PC_NOWIZLST },
   { "nodelete",  LVL_GOD,     PC,       BINARY, "Não pode ser apagado", SET_PC_NODELETE },
   { "invstart",  LVL_GRGOD,   PC,       BINARY, "Invisível ao se conectar", SET_PC_INVSTART },
   { "brief",     LVL_GOD,     PC,       BINARY, "Não mostrar descrições de sala", SET_PC_BRIEF },
   { "shout",     LVL_GOD,     PC,       BINARY, "Canal shout", SET_PC_SHOUT },
   { "gossip",    LVL_GOD,     PC,       BINARY, "Canal gossip", SET_PC_GOSSIP },
   { "auction",   LVL_GOD,     PC,       BINARY, "Canal auction", SET_PC_AUCTION },
   { "grats",     LVL_GOD,     PC,       BINARY, "Canal grats", SET_PC_GRATS },
   { "wiznet",    LVL_GOD,     PC,       BINARY, "Canal wiznet", SET_PC_WIZNET },
   { "tell",      LVL_GOD,     PC,       BINARY, "Canal de mensagens telepáticas", SET_PC_TELL },
   { "disphit",   LVL_DEMIGOD, PC,       BINARY, "Exibir energia (Hp) no prompt", SET_PC_DISPHIT },
   { "dispmana",  LVL_DEMIGOD, PC,       BINARY, "Exibir magia (Mn) no prompt", SET_PC_DISPMANA },
   { "dispmove",  LVL_DEMIGOD, PC,       BINARY, "Exibir movimentos (Mv) no prompt", SET_PC_DISPMOVE },
   { "hitbar",    LVL_DEMIGOD, PC,       BINARY, "Exibir barra com a energia do oponente", SET_PC_HITBAR },
   { "autoexit",  LVL_DEMIGOD, PC,       BINARY, "Exibir saídas das salas", SET_PC_AUTOEX },
   { "nohassle",  LVL_GRGOD,   PC,       BINARY, "Não pode ser atacado por mobs agressivos", SET_PC_NOHASSLE },
   { "quest",     LVL_DEMIGOD, PC,       BINARY, "Está participando da quest atual", SET_PC_QUEST },
   { "summon",    LVL_GRGOD,   PC,       BINARY, "Pode ser convocado com summon", SET_PC_SUMMON },
   { "holylight", LVL_CREATOR, PC,       BINARY, "Pode ver todos as coisas invisíveis", SET_PC_HOLYLIGHT },
   { "holypower", LVL_CREATOR, PC,       BINARY, "Pode usar poderes divinos", SET_PC_HOLYPOWER },
   { "color",     LVL_DEMIGOD, PC,       BINARY, "Utiliza terminal colorido", SET_PC_COLOR },
   { "syslog",    LVL_CREATOR, PC,       BINARY, "Ver mensagens de log", SET_PC_SYSLOG },
   { "roomflag",  LVL_GRGOD,   PC,       BINARY, "Ver as flags das salas", SET_PC_ROOMFLAG },
   { "pt",        LVL_GOD,     PC,       BINARY, "Usar comandos em português", SET_PC_PT },
   { "clan",      LVL_GRGOD,   PC,       MISC,   "Clã o qual o jogador pertence (0 = nenhum)", SET_PC_CLAN },
   { "rank",      LVL_GRGOD,   PC,       NUMBER, "Posição dentro do clã", SET_PC_CLANRANK },
   { "spec",      LVL_CREATOR, NPC,      BINARY, "Executar specprocs", SET_NPC_SPEC },
   { "sentinel",  LVL_GOD,     NPC,      BINARY, "Não pode sair do lugar", SET_NPC_SENT },
   { "scavenger", LVL_GOD,     NPC,      BINARY, "Deve recolher itens na sala", SET_NPC_SCAV },
   { "aware",     LVL_GOD,     NPC,      BINARY, "Nao pode ser roubado", SET_NPC_AWARE },
   { "aggr",      LVL_GRGOD,   NPC,      BINARY, "Ataca outros jogadores", SET_NPC_AGGR },
   { "aggr-good", LVL_GRGOD,   NPC,      BINARY, "Ataca personagens bons", SET_NPC_AGGR_GOOD },
   { "aggr-neut", LVL_GRGOD,   NPC,      BINARY, "Ataca personagens neutros", SET_NPC_AGGR_NEUT },
   { "aggr-evil", LVL_GRGOD,   NPC,      BINARY, "Ataca personagens maus", SET_NPC_AGGR_EVIL },
   { "stayzone",  LVL_GRGOD,   NPC,      BINARY, "Não deve sair de sua área", SET_NPC_STAYZON },
   { "wimpy",     LVL_GRGOD,   NPC,      BINARY, "Foge da luta se ficar pouco Hp", SET_NPC_WIMPY },
   { "helper",    LVL_GRGOD,   NPC,      BINARY, "Deve ajudar outros mobs lutando", SET_NPC_HELPER },
   { "nocharm",   LVL_GRGOD,   NPC,      BINARY, "Não pode ser encantado", SET_NPC_NOCHARM },
   { "nosleep",   LVL_GRGOD,   NPC,      BINARY, "Não pode dormir pela magia sleep", SET_NPC_NOSLEEP },
   { "nosummon",  LVL_GRGOD,   NPC,      BINARY, "Não pode ser convocado", SET_NPC_NOSUMMN },
   { "nobash",    LVL_GRGOD,   NPC,      BINARY, "Não sofre nada pela habilidade bash", SET_NPC_NOBASH },
   { "noblind",   LVL_GRGOD,   NPC,      BINARY, "Não pode ser cegado", SET_NPC_NOBLIND },
   { "nokill",    LVL_GRGOD,   NPC,      BINARY, "Não pode ser atacado", SET_NPC_NOKILL },
   { "bhd",       LVL_CREATOR, NPC,      MISC,   "Dano causado sem armas", SET_NPC_BHD },
   { "bha",       LVL_CREATOR, NPC,      NUMBER, "Mensagem de dano sem armas", SET_NPC_BHA },
   { "deleted",   LVL_CREATOR, PC,       BINARY, "Apagar o personagem", SET_PC_DELETED },
   { "passwd",    LVL_IMPL,    PC,       MISC,   "Alterar a senha para logon", SET_PC_PASSWD },
   { "playtime",  LVL_IMPL,    PC,       NUMBER, "Tempo de jogo, em segundos", SET_PC_PLAYTIME },

   { "type",      LVL_CREATOR, OBJ,      MISC,   "Tipo de objeto", SET_OBJ_TYPE },
   { "val0",      LVL_CREATOR, OBJ,      NUMBER, "Valor 0", SET_OBJ_VAL0 },
   { "val1",      LVL_CREATOR, OBJ,      NUMBER, "Valor 1", SET_OBJ_VAL1 },
   { "val2",      LVL_CREATOR, OBJ,      NUMBER, "Valor 2", SET_OBJ_VAL2 },
   { "val3",      LVL_CREATOR, OBJ,      NUMBER, "Valor 3", SET_OBJ_VAL3 },
   { "level",     LVL_GRGOD,   OBJ,      NUMBER, "Nível mínimo para usar o objeto", SET_OBJ_LEVEL },
   { "timer",     LVL_GRGOD,   OBJ,      NUMBER, "Temporizador para a auto-destruição", SET_OBJ_TIMER },
   { "glow",      LVL_GRGOD,   OBJ,      BINARY, "Possui uma aura brilhante", SET_OBJ_GLOW },
   { "hum",       LVL_GRGOD,   OBJ,      BINARY, "Emite uma fraca melodia", SET_OBJ_HUM },
   { "norent",    LVL_CREATOR, OBJ,      BINARY, "Não pode ser guardado quando sair do jogo", SET_OBJ_NORENT },
   { "nodonate",  LVL_GRGOD,   OBJ,      BINARY, "Não pode ser doado", SET_OBJ_NODONATE },
   { "noinvis",   LVL_GRGOD,   OBJ,      BINARY, "Não pode ser usado a magia invisibility", SET_OBJ_NOINVIS },
   { "invis",     LVL_GRGOD,   OBJ,      BINARY, "Objeto invisível", SET_OBJ_INVIS },
   { "magic",     LVL_CREATOR, OBJ,      BINARY, "Objeto possui uma aura mágica", SET_OBJ_MAGIC },
   { "nodrop",    LVL_CREATOR, OBJ,      BINARY, "Objeto amaldiçoado", SET_OBJ_NODROP },
   { "bless",     LVL_GRGOD,   OBJ,      BINARY, "Objeto abençoado", SET_OBJ_BLESS },
   { "nogood",    LVL_GRGOD,   OBJ,      BINARY, "Não pode ser usado por personagens bons", SET_OBJ_NOGOOD },
   { "noneutral", LVL_GRGOD,   OBJ,      BINARY, "Não pode ser usado por personagens neutros", SET_OBJ_NONEUTRAL },
   { "noevil",    LVL_GRGOD,   OBJ,      BINARY, "Não pode ser usado por personagens maus", SET_OBJ_NOEVIL },
   { "nomage",    LVL_CREATOR, OBJ,      BINARY, "Não pode ser usado por magos", SET_OBJ_NOMAGE },
   { "nocleric",  LVL_CREATOR, OBJ,      BINARY, "Não pode ser usado por clérigos", SET_OBJ_NOCLERIC },
   { "nothief",   LVL_CREATOR, OBJ,      BINARY, "Não pode ser usado por ladrões", SET_OBJ_NOTHIEF },
   { "nowarrior", LVL_CREATOR, OBJ,      BINARY, "Não pode ser usado por guerreiros", SET_OBJ_NOWARRIOR },
   { "nosell",    LVL_CREATOR, OBJ,      BINARY, "Não pode ser vendido para lojistas", SET_OBJ_NOSELL },
   { "two-hands", LVL_CREATOR, OBJ,      BINARY, "(Weapon) Precisa das duas mãos para empunhar", SET_OBJ_TWO_HANDS },

   { NULL, 0, 0, 0, "", SET_NULL }
  };

  half_chop(argument, name, buf);
  if (is_abbrev(name, "file")) {
    is_file = 1;
    half_chop(buf, name, buf);
  } else if (is_abbrev(name, "player")) {
    is_player = 1;
    half_chop(buf, name, buf);
  } else if (is_abbrev(name, "mob")) {
    is_mob = 1;
    half_chop(buf, name, buf);
  } else if (is_abbrev(name, "object")) {
    is_obj = 1;
    half_chop(buf, name, buf);
  }
  half_chop(buf, field, buf);
  strcpy(val_arg, buf);

  *buf = '\0';
  if (!*name) {
    if (!is_file && !is_player && !is_mob && !is_obj) {
      ch_printf(ch, "Uso: set { file | player | mob | object } [ <vitima> <campo> <valor> ]\r\n");
      return;
    }

    for (l = 0; fields[l].cmd; l++) {
      if ((GET_LEVEL(ch) >= fields[l].level) &&
          (((is_player || is_file) && (fields[l].pcnpc & PC)) ||
	   (is_mob && (fields[l].pcnpc & NPC)) ||
	   (is_obj && (fields[l].pcnpc & OBJ)))) {
        sprintf(END_OF(buf), "[&+%c%-3d&+n] &G%12s&n (%6s) :: &c%s&n\r\n",
	        imm_color[fields[l].level - LVL_IMMORT], fields[l].level,
		fields[l].cmd, fields[l].type == MISC ? " misc " :
		fields[l].type == BINARY ? "binary" : "number", fields[l].desc);
        found = TRUE;
      }
    }
    if (!found)
      ch_printf(ch, "Não há opções disponíveis para você.\r\n");
    else
      new_page_string(ch->desc, buf, TRUE, "&WNivel Campo        Tipo        Descricao&n\r\n");
    return;
  } else if (!*field) {
    ch_printf(ch, "Uso: set { file | player | mob | object } [ <vitima> <campo> <valor> ]\r\n");
    return;
  }
  if (!is_file) {
    if (is_player) {
      if (!(vict = get_player_vis(ch, name, NULL, FIND_CHAR_WORLD))) {
	ch_printf(ch, "Não existe tal jogador.\r\n");
	return;
      }
    } else if (is_mob) {
      if (!(vict = get_mobile_vis(ch, name, NULL, FIND_CHAR_WORLD))) {
	ch_printf(ch, "Não existe tal monstro.\r\n");
	return;
      }
    } else if (is_obj) {  /* -- jr * 11/12/99 */
      if (!(obj = get_obj_vis(ch, name, NULL))) {
	ch_printf(ch, "Não existe tal objeto.\r\n");
	return;
      }
    } else {
      if (!(vict = get_char_vis(ch, name, NULL, FIND_CHAR_WORLD))) {
	ch_printf(ch, "Não existe tal criatura.\r\n");
	return;
      }
      if (IS_NPC(vict))
	is_mob = TRUE;
      else
	is_player = TRUE;
    }
  } else if (is_file) {
    if ((player_i = load_char(name, &tmp_store)) > -1) {
      cbuf = create_player();
      GET_PFILEPOS(cbuf) = player_i;
      store_to_char(&tmp_store, cbuf);

      if (is_important(cbuf) || GET_LEVEL(cbuf) >= GET_LEVEL(ch)) {
	destroy_character(cbuf);
	ch_printf(ch, "Sinto muito, mas você não pode fazer isso.\r\n");
	return;
      }
      vict = cbuf;
    } else {
      ch_printf(ch, "Não existe tal jogador.\r\n");
      return;
    }
  }
  if ((GET_LEVEL(ch) != LVL_IMPL) && (is_player || is_mob)) {
    if (IS_PC(vict) && GET_LEVEL(ch) <= GET_LEVEL(vict) && vict != ch) {
      ch_printf(ch, "Isso não é uma boa idéia...\r\n");
      return;
    }
  }
  if (is_player || is_file || is_mob) {
    for (l = 0; fields[l].cmd; l++)
      if ( (!strncmp(field, fields[l].cmd, strlen(field))) &&
           ( (IS_NPC(vict) && (fields[l].pcnpc & NPC)) ||
	     (IS_PC(vict) && (fields[l].pcnpc & PC)) ) &&
	   (GET_LEVEL(ch) >= fields[l].level) )
        break;
  } else if (is_obj) {
    for (l = 0; fields[l].cmd; l++)
      if ( (!strncmp(field, fields[l].cmd, strlen(field))) &&
           (fields[l].pcnpc & OBJ) &&
	   (GET_LEVEL(ch) >= fields[l].level) )
        break;
  } else {
    log(logError, 0, "invalid set-mode in do_set");
    ch_printf(ch, "Erro interno, favor reporte.\r\n");
    return;
  }

  if (fields[l].type == BINARY) {
    if (!strcmp(val_arg, "on") || !strcmp(val_arg, "yes"))
      on = 1;
    else if (!strcmp(val_arg, "off") || !strcmp(val_arg, "no"))
      off = 1;
    if (!(on || off)) {
      ch_printf(ch, "O valor deve ser 'on' ou 'off'.\r\n");
      return;
    }
  } else if (fields[l].type == NUMBER) {
    value = atoi(val_arg);
  }

  strcpy(buf, "Okay.");  /* can't use OK macro here 'cause of \r\n */
  switch (fields[l].func) {
    case SET_PC_CLASS:	/* PC specific fields */
      if ((i = parse_class(*val_arg)) == CLASS_UNDEFINED) {
	ch_printf(ch, "Isto não é uma classe.\r\n");
	return;
      }
      GET_CLASS(vict) = i;
      break;
    case SET_PC_GODCLASS:
      if (GET_LEVEL(vict) != LVL_DEMIGOD) {
	ch_printf(ch, "Apenas os Deuses de nível %d podem pertencer a diferentes classes.\r\n", LVL_DEMIGOD);
	return;
      }
      if ((i = search_block(val_arg, god_class_types, FALSE)) < 0) {
	ch_printf(ch, "Valor Inválido.\r\n");
	return;
      }
      GET_SUBLEV(vict) = i;
      break;
    case SET_PC_LEVEL:
      if (value > GET_LEVEL(ch) || value > LVL_IMPL) {
	ch_printf(ch, "Você não pode fazer isso.\r\n");
	return;
      }
      SET_RANGE(0, LVL_IMPL);
      GET_LEVEL(vict) = (level_t) value;
      break;
    case SET_PC_TRNS:
      SET_OR_REMOVE(PLR_FLAGS(vict), PLR_TRNS);
      break;
    case SET_PC_NAME:	/* -- jr - 19/09/99 */
      if (is_file) {
	ch_printf(ch, "Este comando não pode ser executado para o arquivo.\r\n");
	return;
      }

      if (!*val_arg) {
	ch_printf(ch, "Por favor, forneça um nome.\r\n");
	return;
      } else if (_parse_name(val_arg, tmp_name)) {
	ch_printf(ch, "Nome inválido (parse).\r\n");
	return;
      } else if (strlen(tmp_name) < 2 || strlen(tmp_name) > MAX_NAME_LENGTH) {
	ch_printf(ch, "Nome muito curto ou muito extenso.\r\n");
	return;
      } else if (!Valid_Name(tmp_name) || fill_word(strcpy(buf, tmp_name)) || reserved_word(buf)) {
	ch_printf(ch, "Nome inválido (validate).\r\n");
	return;
      } else if (get_ptable_by_name(tmp_name) >= 0) {
	ch_printf(ch, "Nome já utilizado por outro personagem.\r\n");
	return;
      }

      middle_case(tmp_name);

      Crash_delete_file(GET_NAME(vict));

      strcpy(old_name, GET_NAME(vict));
      free(GET_PC_NAME(vict));
      GET_KEYWORD(vict) = GET_NAME(vict) = strdup(tmp_name);

      pos = GET_PFILEPOS(vict);
      free(player_table[pos].name);
      CREATE(player_table[pos].name, char, strlen(tmp_name) + 1);
      for (i = 0; (player_table[pos].name[i] = LOWER(tmp_name[i])); i++);

      Crash_crashsave(vict);

      /* Etext file */
      if (get_filename(old_name, buf, ETEXT_FILE) &&
	  get_filename(GET_NAME(vict), buf1, ETEXT_FILE))
	rename(buf, buf1);

      /* Mail file */
      if (get_filename(old_name, buf, MAIL_FILE) &&
	  get_filename(GET_NAME(vict), buf1, MAIL_FILE))
	rename(buf, buf1);

      ch_printf(vict, "\r\n\a\a&+WSeu nome foi alterado pelos Deuses!&+n\r\n");
      CALL_COMMAND(vict, cmd_whoami, NULL);

      log(logBrf | logFile, MAX(LVL_DEMIGOD, GET_INVIS_LEV(ch)),
	  "(GC) %s changed the name of %s to %s.", GET_NAME(ch), old_name, tmp_name);

      sprintf(buf, "%s agora passa a se chamar %s.", old_name, tmp_name);
      break;
    case SET_PC_TITLE:
      set_title(vict, val_arg);
      sprintf(buf, "O título de %s agora é: %s", GET_NAME(vict), GET_TITLE(vict));
      break;
    case SET_PC_AGE:
      if (GET_LEVEL(vict) < LVL_IMMORT)
	SET_RANGE(17, 120);
      else SET_RANGE(17, 2000);
      PLAYER(vict)->time.birth = time(NULL) -
	((value - 17 + number(0, 99) * 0.01) * SECS_PER_MUD_YEAR);
      break;
    case SET_PC_BANK:
      GET_BANK_GOLD(vict) = SET_RANGE(0, 100000000);
      break;
    case SET_PC_INVIS:
      if (GET_LEVEL(ch) < LVL_CREATOR && ch != vict) {
	ch_printf(ch, "Você não é onipotente suficiente para isso!\r\n");
	return;
      }
      GET_INVIS_LEV(vict) = SET_RANGE(0, GET_LEVEL(vict));
      break;
    case SET_PC_PRACTICE:
      GET_PRACTICES(vict) = SET_RANGE(0, 100);
      break;
    case SET_PC_DRUNK:
    case SET_PC_HUNGER:
    case SET_PC_THIRST:
      if (!str_cmp(val_arg, "off")) {
	GET_COND(vict, (fields[l].func - SET_PC_DRUNK)) = (char) -1;
	sprintf(buf, "Campo %s de %s está agora desligado.", fields[l].cmd, GET_NAME(vict));
      } else if (is_number(val_arg)) {
	value = atoi(val_arg);
	SET_RANGE(0, 24);
	GET_COND(vict, (fields[l].func - SET_PC_DRUNK)) = (char) value;
	sprintf(buf, "Campo %s de %s ajustado para %d.", fields[l].cmd, GET_NAME(vict),
		value);
      } else {
	ch_printf(ch, "Deve ser 'off' ou um valor entre 0 e 24.\r\n");
	return;
      }
      break;
    case SET_PC_BREATH:
      GET_BREA(vict) = SET_RANGE(1, GET_MAX_BREA(vict));
      break;
    case SET_PC_PASSWD:
      if (!is_file) {
	ch_printf(ch, "Este comando deve ser executado para o arquivo.\r\n");
	return;
      } else if (!is_important(ch)) {			/* -- jr - 23/06/99 */
	ch_printf(ch, "Por favor, não utilize este comando.\r\n");
	return;
      } else if (GET_LEVEL(vict) >= LVL_GRGOD) {
	ch_printf(ch, "Você não pode mudar isso.\r\n");
	return;
      }
      set_passwd(vict, val_arg);
      sprintf(buf, "Senha de %s alterada para '%s'.", GET_NAME(vict), val_arg);
      break;
    case SET_PC_KILLER:
      SET_OR_REMOVE(PLR_FLAGS(vict), PLR_KILLER);
      break;
    case SET_PC_THIEF:
      SET_OR_REMOVE(PLR_FLAGS(vict), PLR_THIEF);
      break;
    case SET_PC_H_THIEF:
      SET_OR_REMOVE(PLR_FLAGS(vict), PLR_H_THIEF);
      break;
    case SET_PC_JAILED:
      if (ch == vict && on) {
	ch_printf(ch, "Isso não soa ridículo???\r\n");
	return;
      }
      SET_OR_REMOVE(PLR_FLAGS(vict), PLR_JAILED);
      break;
    case SET_PC_FROZEN:
      if (ch == vict && on) {
	ch_printf(ch, "Melhor não -- pode ser um longo inverno!\r\n");
	return;
      }
      SET_OR_REMOVE(PLR_FLAGS(vict), PLR_FROZEN);
      break;
    case SET_PC_SITEOK:
      SET_OR_REMOVE(PLR_FLAGS(vict), PLR_SITEOK);
      break;
    case SET_PC_NOSHOUT:
      SET_OR_REMOVE(PLR_FLAGS(vict), PLR_NOSHOUT);
      break;
    case SET_PC_NOTITLE:
      SET_OR_REMOVE(PLR_FLAGS(vict), PLR_NOTITLE);
      break;
    case SET_PC_HERETIC:
      SET_OR_REMOVE(PLR_FLAGS(vict), PLR_HERETIC);
      break;
    case SET_PC_DELETED:
      SET_OR_REMOVE(PLR_FLAGS(vict), PLR_DELETED);
      if (IS_SET(PLR_FLAGS(vict), PLR_DELETED))
	clear_char_clan(vict);
      break;
    case SET_PC_LOADROOM:
      if (!str_cmp(val_arg, "off"))
	REMOVE_BIT(PLR_FLAGS(vict), PLR_LOADROOM);
      else if (!str_cmp(val_arg, "on"))
	SET_BIT(PLR_FLAGS(vict), PLR_LOADROOM);
      else if (is_number(val_arg)) {
	rvnum = atoi(val_arg);
	if (get_room_by_vnum(rvnum)) {
	  GET_LOADROOM(vict) = rvnum;
	  sprintf(buf, "%s irá entrar na sala #%d.", GET_NAME(vict),
		  GET_LOADROOM(vict));
	} else
	  sprintf(buf, "Esta sala não existe!");
      } else
	strcpy(buf, "Deve ser 'on', 'off' ou um numero virtual de sala.\r\n");
      break;
    case SET_PC_NOWIZLST:
      SET_OR_REMOVE(PLR_FLAGS(vict), PLR_NOWIZLIST);
      break;
    case SET_PC_NODELETE:
      SET_OR_REMOVE(PLR_FLAGS(vict), PLR_NODELETE);
      break;
    case SET_PC_INVSTART:
      SET_OR_REMOVE(PLR_FLAGS(vict), PLR_INVSTART);
      break;
    case SET_PC_BRIEF:
      SET_OR_REMOVE(PRF_FLAGS(vict), PRF_BRIEF);
      break;
    case SET_PC_SHOUT:
      SET_OR_REMOVE(CHN_FLAGS(vict), CHN_SHOUT);
      break;
    case SET_PC_TELL:
      SET_OR_REMOVE(CHN_FLAGS(vict), CHN_TELL);
      break;
    case SET_PC_DISPHIT:
      SET_OR_REMOVE(PRF_FLAGS(vict), PRF_DISPHP);
      break;
    case SET_PC_DISPMANA:
      SET_OR_REMOVE(PRF_FLAGS(vict), PRF_DISPMANA);
      break;
    case SET_PC_DISPMOVE:
      SET_OR_REMOVE(PRF_FLAGS(vict), PRF_DISPMOVE);
      break;
    case SET_PC_AUTOEX:
      SET_OR_REMOVE(PRF_FLAGS(vict), PRF_AUTOEXIT);
      break;
    case SET_PC_NOHASSLE:
      SET_OR_REMOVE(PRF_FLAGS(vict), PRF_NOHASSLE);
      break;
    case SET_PC_QUEST:
      SET_OR_REMOVE(PRF_FLAGS(vict), PRF_QUEST);
      break;
    case SET_PC_SUMMON:
      SET_OR_REMOVE(PRF_FLAGS(vict), PRF_SUMMONABLE);
      break;
    case SET_PC_HOLYLIGHT:
      SET_OR_REMOVE(PRF_FLAGS(vict), PRF_HOLYLIGHT);
      break;
    case SET_PC_HOLYPOWER:
      SET_OR_REMOVE(PRF_FLAGS(vict), PRF_HOLYPOWER);
      break;
    case SET_PC_COLOR:
      SET_OR_REMOVE(PRF_FLAGS(vict), PRF_COLOR_1 | PRF_COLOR_2);
      break;
    case SET_PC_WIZNET:
      SET_OR_REMOVE(CHN_FLAGS(vict), CHN_WIZNET);
      break;
    case SET_PC_SYSLOG:
      SET_OR_REMOVE(CHN_FLAGS(vict), CHN_LOG1 | CHN_LOG2);
      break;
    case SET_PC_AUCTION:
      SET_OR_REMOVE(CHN_FLAGS(vict), CHN_AUCTION);
      break;
    case SET_PC_GOSSIP:
      SET_OR_REMOVE(CHN_FLAGS(vict), CHN_GOSSIP);
      break;
    case SET_PC_GRATS:
      SET_OR_REMOVE(CHN_FLAGS(vict), CHN_GRATS);
      break;
    case SET_PC_ROOMFLAG:
      SET_OR_REMOVE(PRF_FLAGS(vict), PRF_ROOMFLAGS);
      break;
    case SET_PC_PT:
      SET_OR_REMOVE(PRF_FLAGS(vict), PRF_PT);
      break;
    case SET_PC_HITBAR:
      SET_OR_REMOVE(PRF_FLAGS(vict), PRF_HITBAR);
      break;
    case SET_PC_IDNUM:
      if (!is_important(ch)) {
	ch_printf(ch, "Por favor, não utilize este comando.\r\n");
	return;
      } else if (GET_IDNUM(vict) == 1) {
	ch_printf(ch, "Não é permitido alterar o ID do dono do mud!\r\n");
	return;
      } else if (value <= 1) {
	ch_printf(ch, "Valor ID inválido.\r\n");
	return;
      }
      GET_IDNUM(vict) = value;
      break;
    case SET_PC_PLAYTIME:
      PLAYER(vict)->time.played = value;
      break;
    case SET_PC_CLAN:
      if (!str_cmp(val_arg, "0")) {
	clear_char_clan(vict);
	ch_printf(ch, "%s não pertence mais a nenhum clã.\r\n", GET_NAME(vict));
      } else {
	Clan *clan;

	if ((clan = find_clan(ch, val_arg)) == NULL)
	  return;

	if (GET_LEVEL(ch) < LVL_CREATOR && (CLAN_FLAGGED(clan, CLAN_HOLY) ||
		CLAN_FLAGGED(GET_CLAN(vict), CLAN_HOLY))) {
	  ch_printf(ch, "Você não pode fazer isso.\r\n");
	  return;
	}

	set_char_clan(vict, clan);
	set_char_rank(vict, 0);
	ch_printf(ch, "%s agora pertence ao clã '%s'.\r\n", GET_NAME(vict),
		  clan->name);
      }
      break;
    case SET_PC_CLANRANK:
      if (GET_CLAN(vict) == NULL) {
	ch_printf(ch, "%s não possui clã.\r\n", GET_NAME(vict));
	return;
      } else if (GET_LEVEL(ch) < LVL_CREATOR &&
		 CLAN_FLAGGED(GET_CLAN(vict), CLAN_HOLY)) {
	ch_printf(ch, "Você não pode fazer isso.\r\n");
	return;
      } else if (value < 0 || value >= GET_CLAN(vict)->num_ranks) {
	ch_printf(ch, "Posição inválida.\r\n");
	return;
      }
      set_char_rank(vict, value);
      ch_printf(ch, "%s agora tem a posição de '%s' no clã '%s'.\r\n",
	  GET_NAME(vict), GET_RANK_TITLE(vict), GET_CLAN(vict)->name);
      break;

    case SET_PC_HOMETOWN:
    {
      Hometown *ht = get_home_by_vnum(value);

      if (!ht) {
	ch_printf(ch, "Não existe cidade-lar com esse número.\r\n");
	ch_printf(ch, "Use SHOW HOMETOWNS para ver as cidades-lar existente.\r\n");
	return;
      }
      GET_HOME(vict) = ht;
      GET_HOME_ID(vict) = ht->vnum;
      break;
    }

    case SET_NPC_LEVEL:	/* NPC specific fields */
      SET_RANGE(0, LVL_IMPL);
      GET_LEVEL(vict) = (level_t) value;
      break;
    case SET_NPC_SPEC:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_SPEC);
      break;
    case SET_NPC_SENT:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_SENTINEL);
      break;
    case SET_NPC_SCAV:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_SCAVENGER);
      break;
    case SET_NPC_AWARE:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_AWARE);
      break;
    case SET_NPC_AGGR:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_AGGRESSIVE);
      break;
    case SET_NPC_AGGR_GOOD:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_AGGR_GOOD);
      break;
    case SET_NPC_AGGR_NEUT:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_AGGR_NEUTRAL);
      break;
    case SET_NPC_AGGR_EVIL:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_AGGR_EVIL);
      break;
    case SET_NPC_STAYZON:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_STAY_ZONE);
      break;
    case SET_NPC_WIMPY:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_WIMPY);
      break;
    case SET_NPC_HELPER:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_HELPER);
      break;
    case SET_NPC_NOCHARM:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_NOCHARM);
      break;
    case SET_NPC_NOSLEEP:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_NOSLEEP);
      break;
    case SET_NPC_NOSUMMN:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_NOSUMMON);
      break;
    case SET_NPC_NOBASH:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_NOBASH);
      break;
    case SET_NPC_NOBLIND:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_NOBLIND);
      break;
    case SET_NPC_NOKILL:
      SET_OR_REMOVE(MOB_FLAGS(vict), MOB_NOKILL);
      break;
    case SET_NPC_BHD:
      i = sscanf(val_arg, "%dd%d", &dicenum, &dicesize);
      if (i < 2) {
	ch_printf(ch, "Utilize um número no formato xdy.\r\n");
	return;
      }
      MOBILE(vict)->bhd.num = dicenum;
      MOBILE(vict)->bhd.size = dicesize;
      break;
    case SET_NPC_BHA:
      MOBILE(vict)->attack_type = SET_RANGE(0, 14);
      break;

    case SET_MAXHIT:	/* Both PC & NPC specific fields */
      if (IS_NPC(vict) || GET_LEVEL(vict) >= LVL_GOD)
	SET_RANGE(1, 30000);
      else
	SET_RANGE(1, 5000);
      GET_MAX_HIT(vict) = value;
      affect_total(vict);
      break;
    case SET_MAXMANA:
      if (IS_NPC(vict) || GET_LEVEL(vict) >= LVL_GOD)
	SET_RANGE(1, 30000);
      else
	SET_RANGE(1, 5000);
      GET_MAX_MANA(vict) = value;
      affect_total(vict);
      break;
    case SET_MAXMOVE:
      if (IS_NPC(vict) || GET_LEVEL(vict) >= LVL_GOD)
	SET_RANGE(1, 30000);
      else
	SET_RANGE(1, 5000);
      GET_MAX_MOVE(vict) = value;
      affect_total(vict);
      break;
    case SET_HIT:
      GET_HIT(vict) = SET_RANGE(-9, GET_MAX_HIT(vict));
      affect_total(vict);
      update_pos(vict);
      break;
    case SET_MANA:
      GET_MANA(vict) = SET_RANGE(0, GET_MAX_MANA(vict));
      affect_total(vict);
      break;
    case SET_MOVE:
      GET_MOVE(vict) = SET_RANGE(0, GET_MAX_MOVE(vict));
      affect_total(vict);
      break;
    case SET_ALIGN:
      GET_ALIGNMENT(vict) = SET_RANGE(-1000, 1000);
      affect_total(vict);
      break;
    case SET_STR:
      if (IS_NPC(vict) || GET_LEVEL(vict) >= LVL_GRGOD)
	SET_RANGE(3, 25);
      else
	SET_RANGE(3, 18);
      GET_REAL_STR(vict) = value;
      GET_REAL_ADD(vict) = 0;
      affect_total(vict);
      break;
    case SET_STRADD:
      GET_REAL_ADD(vict) = SET_RANGE(0, 100);
      if (value > 0)
	GET_REAL_STR(vict) = 18;
      affect_total(vict);
      break;
    case SET_INT:
      if (IS_NPC(vict) || GET_LEVEL(vict) >= LVL_GRGOD)
	SET_RANGE(3, 25);
      else
	SET_RANGE(3, 18);
      GET_REAL_INT(vict) = value;
      affect_total(vict);
      break;
    case SET_WIS:
      if (IS_NPC(vict) || GET_LEVEL(vict) >= LVL_GRGOD)
	SET_RANGE(3, 25);
      else
	SET_RANGE(3, 18);
      GET_REAL_WIS(vict) = value;
      affect_total(vict);
      break;
    case SET_DEX:
      if (IS_NPC(vict) || GET_LEVEL(vict) >= LVL_GRGOD)
	SET_RANGE(3, 25);
      else
	SET_RANGE(3, 18);
      GET_REAL_DEX(vict) = value;
      affect_total(vict);
      break;
    case SET_CON:
      if (IS_NPC(vict) || GET_LEVEL(vict) >= LVL_GRGOD)
	SET_RANGE(3, 25);
      else
	SET_RANGE(3, 18);
      GET_REAL_CON(vict) = value;
      affect_total(vict);
      break;
    case SET_CHA:
      if (IS_NPC(vict) || GET_LEVEL(vict) >= LVL_GRGOD)
	SET_RANGE(3, 25);
      else
	SET_RANGE(3, 18);
      GET_REAL_CHA(vict) = value;
      affect_total(vict);
      break;
    case SET_SEX:
      if ((i = search_block(val_arg, genders, FALSE)) < 0) {
	ch_printf(ch, "Deve ser 'masculino', 'feminino', ou 'neutro'.\r\n");
	return;
      }
      GET_SEX(vict) = i;
      break;
    case SET_AC:
      GET_AC(vict) = SET_RANGE(-300, 100);
      affect_total(vict);
      break;
    case SET_GOLD:
      GET_GOLD(vict) = SET_RANGE(0, 100000000);
      break;
    case SET_EXP:
      GET_EXP(vict) = SET_RANGE(0, 1000000000);
      break;
    case SET_HITROLL:
      GET_HITROLL(vict) = SET_RANGE(-20, 100);
      affect_total(vict);
      break;
    case SET_DAMROLL:
      GET_DAMROLL(vict) = SET_RANGE(-20, 100);
      affect_total(vict);
      break;
    case SET_ROOM:
      if ((room = get_room_by_vnum(value)) == NULL) {
	ch_printf(ch, "Não existe sala com este número.\r\n");
	return;
      }
      if (GET_LEVEL(ch) < LVL_IMPL && roomCanEnter(vict, ch, room) != RCE_OK)
	return;

      if (IN_ROOM(vict))
	char_from_room(vict);
      char_to_room(vict, room);
      break;
    case SET_HEIGHT:
      GET_HEIGHT(vict) = value;
      affect_total(vict);
      break;
    case SET_WEIGHT:
      GET_WEIGHT(vict) = value;
      affect_total(vict);
      break;

    case SET_OBJ_TYPE:	/* OBJ specific fields */
      if ((i = search_block(val_arg, item_types, FALSE)) < 0) {
	ch_printf(ch, "Tipo de objeto inválido.\r\n");
	return;
      }
      GET_OBJ_TYPE(obj) = i;
      sprintf(buf, "Tipo do objeto '%s' alterado para %s.",
	      GET_OBJ_NAME(obj), item_types[i]);
      break;
    case SET_OBJ_VAL0:
    case SET_OBJ_VAL1:
    case SET_OBJ_VAL2:
    case SET_OBJ_VAL3:
      GET_OBJ_VAL(obj, fields[l].func - SET_OBJ_VAL0) = SET_RANGE(-32000, +32000);
      break;
    case SET_OBJ_LEVEL:
      GET_OBJ_LEVEL(obj) = SET_RANGE(0, LVL_IMPL);
      break;
    case SET_OBJ_TIMER:
      GET_OBJ_TIMER(obj) = SET_RANGE(-1, 32000);
      break;
    case SET_OBJ_GLOW:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_GLOW);
      break;
    case SET_OBJ_HUM:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_HUM);
      break;
    case SET_OBJ_NORENT:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_NORENT);
      break;
    case SET_OBJ_NODONATE:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_NODONATE);
      break;
    case SET_OBJ_NOINVIS:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_NOINVIS);
      break;
    case SET_OBJ_INVIS:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_INVISIBLE);
      break;
    case SET_OBJ_MAGIC:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_MAGIC);
      break;
    case SET_OBJ_NODROP:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_NODROP);
      break;
    case SET_OBJ_BLESS:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_BLESS);
      break;
    case SET_OBJ_NOGOOD:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_ANTI_GOOD);
      break;
    case SET_OBJ_NOEVIL:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_ANTI_EVIL);
      break;
    case SET_OBJ_NONEUTRAL:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_ANTI_NEUTRAL);
      break;
    case SET_OBJ_NOMAGE:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_ANTI_MAGIC_USER);
      break;
    case SET_OBJ_NOCLERIC:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_ANTI_CLERIC);
      break;
    case SET_OBJ_NOTHIEF:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_ANTI_THIEF);
      break;
    case SET_OBJ_NOWARRIOR:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_ANTI_WARRIOR);
      break;
    case SET_OBJ_NOSELL:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_NOSELL);
      break;
    case SET_OBJ_TWO_HANDS:
      SET_OR_REMOVE(OBJ_FLAGS(obj), ITEM_TWO_HANDS);
      break;


    default:
      sprintf(buf, "Voce não pode ajustar isso!");
      break;
  }

  if (fields[l].type == BINARY) {
    if (is_obj)
      sprintf(buf, "Campo %s do objeto '%s' ajustado para %s.\r\n", fields[l].cmd,
	      GET_OBJ_NAME(obj), ONOFF(on));
    else
      sprintf(buf, "Campo %s de %s ajustado para %s.\r\n", fields[l].cmd,
	      GET_NAME(vict), ONOFF(on));
  } else if (fields[l].type == NUMBER) {
    if (is_obj)
      sprintf(buf, "%s do objeto '%s' ajustado para %d.\r\n", fields[l].cmd,
	      GET_OBJ_NAME(obj), value);
    else
      sprintf(buf, "%s de %s ajustado para %d.\r\n", fields[l].cmd,
	      GET_NAME(vict), value);
    CAP(buf);
  } else
    strcat(buf, "\r\n");
  send_to_char(buf, ch);

  if (is_player)
    save_char(vict);

  if (is_file) {
    char_to_store(vict, &tmp_store);
    fseek(player_fl, (player_i) * sizeof(PlayerStore), SEEK_SET);
    fwrite(&tmp_store, sizeof(PlayerStore), 1, player_fl);
    destroy_character(cbuf);
    ch_printf(ch, "Gravado no arquivo.\r\n");
  }
}
