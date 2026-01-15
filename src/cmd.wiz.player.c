/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmd.wiz.player.c
 *  Usage: Wizard commands for player interaction and punishment
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "zone.h"
#include "room.h"
#include "object.h"
#include "mobile.h"

#include "interpreter.h"
#include "handler.h"
#include "db.h"
#include "constants.h"
#include "class.h"
#include "spirits.h"
#include "email.h"
#include "informative.h"
#include "spells.h"


/* Command definitions ______________________________________________________ */
game_command_func do_trans;
game_command_func do_teleport;
game_command_func do_ressurect;
game_command_func do_snoop;
game_command_func do_advance;
game_command_func do_restore;
game_command_func do_karma;
game_command_func do_wizutil;
game_command_func do_catch;
game_command_func do_force;
game_command_func do_debit;

Command cmd_advance	= { LVL_CREATOR, POS_DEAD, do_advance };
Command cmd_catch	= { LVL_GOD, POS_SITTING, do_catch };
Command cmd_debit	= { LVL_GRGOD, POS_DEAD, do_debit };
Command cmd_force	= { LVL_GOD, POS_SLEEPING, do_force };
Command cmd_free	= { LVL_GOD, POS_DEAD, do_wizutil };
Command cmd_freeze	= { LVL_FREEZE, POS_DEAD, do_wizutil };
Command cmd_heretic	= { LVL_GOD, POS_DEAD, do_wizutil };
Command cmd_jail	= { LVL_GOD, POS_DEAD, do_wizutil };
Command cmd_karma	= { LVL_DEMIGOD, POS_DEAD, do_karma };
Command cmd_mute	= { LVL_GOD, POS_DEAD, do_wizutil };
Command cmd_notitle	= { LVL_GOD, POS_DEAD, do_wizutil };
Command cmd_pardon	= { LVL_GOD, POS_DEAD, do_wizutil };
Command cmd_reroll	= { LVL_GRGOD, POS_DEAD, do_wizutil };
Command cmd_ressurect	= { LVL_DEMIGOD, POS_DEAD, do_ressurect };
Command cmd_restore	= { LVL_GOD, POS_DEAD, do_restore };
Command cmd_snoop	= { LVL_GOD, POS_DEAD, do_snoop };
Command cmd_stransfer	= { LVL_GRGOD, POS_SLEEPING, do_trans };
Command cmd_teleport	= { LVL_DEMIGOD, POS_DEAD, do_teleport };
Command cmd_thaw	= { LVL_FREEZE, POS_DEAD, do_wizutil };
Command cmd_transfer	= { LVL_DEMIGOD, POS_SLEEPING, do_trans };
Command cmd_unaffect	= { LVL_GOD, POS_DEAD, do_wizutil };


/* Local function prototypes ________________________________________________ */
void stop_snooping(Character *);
void start_snooping(Character *, Descriptor *);


/* Functions ________________________________________________________________ */
void perform_transfer(Character *ch, Character *victim, int silent)
{
  if (!silent)
    act("$n desaparece em uma nuvem de fumaça.", TRUE, victim, 0, 0, TO_ROOM);
  char_from_room(victim);
  char_to_room(victim, IN_ROOM(ch));
  if (IS_MOUNTING(victim)) {
    char_from_room(MOUNTING(victim));
    char_to_room(MOUNTING(victim), IN_ROOM(victim));
  }
  if (!silent) {
    act("$n aparece em um sopro de fumaça.", TRUE, victim, 0, 0, TO_ROOM);
    act("$n transferiu você!", FALSE, ch, 0, victim, TO_VICT);
    look_at_room(victim, 0);
  }
}


ACMD(do_trans)
{
  Descriptor *i;
  Character *vict;

  one_argument(argument, buf);

  if (!*buf)
    send_to_char("Quem você deseja transferir?\r\n", ch);
  else if (!strcasecmp("all", buf) ||
	   !strcasecmp("tudo", buf) ||
	   !strcasecmp("todos", buf)) {			/* Trans All */
    if (GET_LEVEL(ch) < LVL_GRGOD) {
      send_to_char("Melhor não.\r\n", ch);
      return;
    }

    SLIST_FOR(descriptor_list, i) {
      if (STATE(i) != CON_PLAYING || i->character == NULL || i->character == ch)
	continue;
      if (GET_LEVEL(i->character) >= GET_LEVEL(ch))
	continue;

      perform_transfer(ch, i->character, cmd == &cmd_stransfer);
    }
    send_to_char(OK, ch);
  } else if (!strcasecmp("quest", buf)) {		/* Trans Quest */
							/* -- jr - 23/08/99 */
    if (GET_LEVEL(ch) < LVL_GOD) {
      send_to_char("Melhor não.\r\n", ch);
      return;
    }

    SLIST_FOR(descriptor_list, i) {
      if (STATE(i) != CON_PLAYING || i->character == NULL || i->character == ch)
	continue;
      if (GET_LEVEL(i->character) >= GET_LEVEL(ch))
	continue;
      if (!PRF_FLAGGED(i->character, PRF_QUEST))
	continue;

      perform_transfer(ch, i->character, cmd == &cmd_stransfer);
    }
    send_to_char(OK, ch);
  } else {
    if ((vict = get_char_vis(ch, buf, NULL, FIND_CHAR_WORLD)) == NULL)
      send_to_char(NOPERSON, ch);
    else if (vict == ch)
      send_to_char("Isto não faz muito sentido, ou faz?\r\n", ch);
    else if ((GET_LEVEL(ch) < GET_LEVEL(vict)) && !IS_NPC(vict)) {
      send_to_char("Vá transferir alguém do seu tamanho!\r\n", ch);
    } else {
      perform_transfer(ch, vict, cmd == &cmd_stransfer);
      send_to_char(OK, ch);
    }
  }
}


ACMD(do_teleport)
{
  Character *victim;
  Room *target;

  two_arguments(argument, buf, buf2);

  if (!*buf)
    send_to_char("Quem você deseja teleportar?\r\n", ch);
  else if (!(victim = get_char_vis(ch, buf, NULL, FIND_CHAR_WORLD)))
    send_to_char(NOPERSON, ch);
  else if (victim == ch)
    send_to_char("Use 'goto' para teleportar você mesmo.\r\n", ch);
  else if (IS_PC(victim) && (GET_LEVEL(victim) >= GET_LEVEL(ch)))
    send_to_char("Não é uma boa idéia.\r\n", ch);
  else if (!*buf2)
    send_to_char("Para onde você deseja enviar esta pessoa?\r\n", ch);
  else if ((target = roomFindTarget(ch, buf2)) >= 0 &&
	   roomCanEnter(victim, ch, target) == RCE_OK) {
    send_to_char(OK, ch);
    act("$n desaparece em um nuvem de fumaça.", TRUE, victim, 0, 0, TO_ROOM);
    char_from_room(victim);
    char_to_room(victim, target);
    if (IS_MOUNTING(victim)) {
      char_from_room(MOUNTING(victim));
      char_to_room(MOUNTING(victim), target);
    }
    act("$n aparece em um nuvem de fumaça.", TRUE, victim, 0, 0, TO_ROOM);
    act("$n teleportou você!", FALSE, ch, 0, victim, TO_VICT);
    look_at_room(victim, 0);
  }
}


ACMD(do_ressurect)
{
  Character *vict;
  Object *corpse;

  one_argument(argument, arg);

  if (!*arg)
    ch_printf(ch, "Ressucitar quem?\r\n");
  else if (!(vict = get_char_vis(ch, arg, NULL, FIND_CHAR_WORLD)))
    ch_printf(ch, "Não vejo tal jogador.\r\n");
  else if (ch == vict)
    ch_printf(ch, "Engraçado, não?...\r\n");
  else if (IS_MOB(vict))
    ch_printf(ch, "Somente jogadores podem ser ressucitados.\r\n");
  else if (ALIVE(vict))
    ch_printf(ch, "Este jogador já está vivo.\r\n");
  else {
    LIST_FOR(object_list, corpse, l_global)
      if (GET_OBJ_TYPE(corpse) == ITEM_CORPSE &&
	  GET_OBJ_VAL(corpse, 0) == GET_IDNUM(vict))
	break;

    Raise_online(vict, ch, corpse, GET_HOME(vict)->ressurect, 2);

    if (corpse)
      destroy_object(corpse);
    else
      log(logWarn | logBrf | logFile, MAX(LVL_CREATOR, GET_INVIS_LEV(ch)),
	  "%s used wiz-ressurect on %s, but I couldn't find the corpse.",
	  GET_NAME(ch), GET_NAME(vict));

    log(logBrf | logFile, MAX(LVL_DEMIGOD, GET_INVIS_LEV(ch)),
	"%s has taken back to live by %s (wizard ressurect).",
	GET_NAME(vict), GET_NAME(ch));
  }
}


void stop_snooping(Character * ch)
{
  Descriptor *d;
  int found = FALSE;

  SLIST_FOR(descriptor_list, d) {
    if (d->snoop_by && d->snoop_by == ch->desc) {
      ch_printf(ch, "Você pára de bisbilhotar %s.\r\n",
		GET_NAME(d->original ? d->original : d->character));
      d->snoop_by = NULL;
      found = TRUE;
    }
  }

  if (!found)
    ch_printf(ch, "Você não está bisbilhotando ninguém.\r\n");
}


void start_snooping(Character *ch, Descriptor *d)
{
  Character *vict = d->original ? d->original : d->character;

  if (!vict)
    return;

  if (d->snoop_by) {
    if (d->snoop_by == ch->desc) {
      ch_printf(ch, "Você pára de bisbilhotar %s.\r\n", GET_NAME(vict));
      d->snoop_by = NULL;
    } else
      ch_printf(ch, "Já está ocupado.\r\n");

    return;
  }

  if (GET_LEVEL(vict) >= GET_LEVEL(ch)) {
    ch_printf(ch, "Você não pode fazer isso.\r\n");
    return;
  }

  if (ch->desc->snoop_by && ch->desc->snoop_by == d) {
    /* oops... snooping in circles?? */
    ch_printf(ch, "Você não pode fazer isso.\r\n");
    log(logError, 0,
	"Snooping in circles detected while %s was trying to snoop %s.",
	GET_NAME(ch), GET_NAME(vict));
    return;
  }
  ch_print(ch, OK);

  d->snoop_by = ch->desc;
}


ACMD(do_snoop)
{
  Character *vict;

  if (!ch->desc)
    return;

  one_argument(argument, arg);

  if (!*arg)
    stop_snooping(ch);
  else if (!(vict = get_char_vis(ch, arg, NULL, FIND_CHAR_WORLD)))
    send_to_char(NOPERSON, ch);
  else if (!vict->desc)
    send_to_char("Não há conexão, nada para bisbilhotar.\r\n", ch);
  else if (vict == ch)
    stop_snooping(ch);
  else
    start_snooping(ch, vict->desc);
}


ACMD(do_advance)
{
  Character *vict;
  level_t newlevel, oldlevel;

  argument = one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "Avançar quem?\r\n");
    return;
  } else if ((vict = get_char_vis(ch, arg, NULL, FIND_CHAR_WORLD)) == NULL) {
    send_to_char(NOPERSON, ch);
    return;
  } else if (GET_LEVEL(ch) <= GET_LEVEL(vict) && ch != vict) {
    ch_printf(ch, "Provavelmente isto não seja uma boa idéia.\r\n");
    return;
  } else if (IS_NPC(vict)) {
    ch_printf(ch, "NÃO!  Não em NPCs.\r\n");
    return;
  }

  one_argument(argument, arg);

  if (!*arg) {
    newlevel = GET_LEVEL(vict) + 1;
  } else if ((newlevel = atoi(arg)) <= 0) {
    ch_printf(ch, "Isto não é um nível!\r\n");
    return;
  } else if (newlevel > LVL_IMPL) {
    ch_printf(ch, "%d é o maior nível possível.\r\n", LVL_IMPL);
    return;
  }

  if (GET_LEVEL(ch) < LVL_IMPL) {
    if (newlevel >= LVL_CREATOR) {
      ch_printf(ch, "NÃO! Você só pode avançar alguém até o nível %d.\r\n", LVL_CREATOR - 1);
      return;
    } else if (GET_LEVEL(vict) >= LVL_CREATOR) {
      ch_printf(ch, "Você não tem este poder.\r\n");
      return;
    }
  }

  if (newlevel > GET_LEVEL(ch)) {
    ch_printf(ch, "Você tenta, mas não consegue.\r\n");
    return;
  }

  if (newlevel == GET_LEVEL(vict)) {
    ch_printf(ch, "%s já está neste nível.\r\n", GET_NAME(vict));
    return;
  }

  oldlevel = GET_LEVEL(vict);

  if (newlevel < oldlevel) {
    level_t l;
    do_start(vict);
    for (l = 2; l <= newlevel; l++) {
      GET_LEVEL(vict) = l;
      advance_level(vict);
    }
    set_title(vict, NULL);
    check_wiz_flags(vict);
    act("Você é momentaneamente envolvid$r pela escuridão!", FALSE, vict, 0, 0, TO_CHAR);
    act("Você se sente ligeiramente diminuíd$r.", FALSE, vict, 0, 0, TO_CHAR);
  } else {
    act("$n faz alguns gestos estranhos.", FALSE, ch, 0, vict, TO_VICT);
    ch_printf(vict,
	"&+cUma estranha sensação vem sobre você, como uma enorme mão,\r\n"
	"surgindo sob luzes e pegando seu frágil corpo, que começa a\r\n"
	"pulsar com diferentes cores que surgem frente a sua face.\r\n\n");
    ch_printf(vict,
	"Sua cabeça parece ser preenchida com imagens de outro plano,\r\n"
	"e seu corpo se dissolve nos elementos do tempo e do espaço.\r\n\n");
    ch_printf(vict,
	"&+gRepentinamente, uma silenciosa explosão...\r\n"
	"Você abre seus olhos e começa a olhar em volta, recobrando sua\r\n"
	"consciência, retornando à realidade...\r\n\n");
    ch_printf(vict,
	"&+CVocê se sente bem diferente!!!&+n\r\n");
    act("$n é envolvid$r em uma aura brilhante!", TRUE, vict, 0, 0, TO_ROOM);
  }

  send_to_char(OK, ch);

  if (newlevel < oldlevel)
    log(logBrf | logFile, MAX(LVL_GRGOD, GET_INVIS_LEV(ch)),
	"(GC) %s demoted %s from level %d to %d.",
	GET_NAME(ch), GET_NAME(vict), oldlevel, newlevel);
  else
    log(logBrf | logFile, MAX(LVL_GRGOD, GET_INVIS_LEV(ch)),
	"(GC) %s has advanced %s to level %d (from %d)",
	GET_NAME(ch), GET_NAME(vict), newlevel, oldlevel);

  /* -- jr - 15/06/99 */
  if ((newlevel >= LVL_IMMORT) || (oldlevel >= LVL_IMMORT)) {
    GET_KARMA(vict) = 0;
    log(logBrf | logFile, MAX(LVL_GRGOD, GET_INVIS_LEV(ch)),
	"The Karma for %s has been reset.", GET_NAME(vict));
  }

  REMOVE_BIT(PLR_FLAGS(vict), PLR_TRNS);
  gain_exp_regardless(vict,
         level_exp(GET_CLASS(vict), newlevel) - GET_EXP(vict));
  save_char(vict);
}


ACMD(do_restore)
{
  Character *vict;
  int i;

  one_argument(argument, buf);

  if (!*buf)
    ch_printf(ch, "Quem você deseja curar?\r\n");
  else if (!(vict = get_char_vis(ch, buf, NULL, FIND_CHAR_WORLD)))
    ch_print(ch, NOPERSON);
  else {
    GET_HIT(vict) = GET_MAX_HIT(vict);
    GET_MANA(vict) = GET_MAX_MANA(vict);
    GET_MOVE(vict) = GET_MAX_MOVE(vict);

    if (IS_PC(vict) && GET_LEVEL(ch) >= LVL_GRGOD &&
	GET_LEVEL(vict) >= LVL_GRIMM) {
      for (i = 1; i <= MAX_SKILLS; i++)
	GET_SKILL_PRAC(vict, i) = 100;

      if (GET_LEVEL(vict) >= LVL_GRGOD) {
	GET_REAL_STR(vict) = 25;
	GET_REAL_ADD(vict) = 100;
	GET_REAL_INT(vict) = 25;
	GET_REAL_WIS(vict) = 25;
	GET_REAL_DEX(vict) = 25;
	GET_REAL_CON(vict) = 25;
	GET_REAL_CHA(vict) = 25;
	affect_total(vict);
      }
    }

    update_pos(vict);
    ch_print(ch, OK);
    act("Você foi totalmente curad$r por $N!", FALSE, vict, 0, ch, TO_CHAR);
  }
}


/* -- jr - 15/06/99 */
ACMD(do_karma)
{
  Character *vict;
  int count = 0, kpoints, oldkarma;
  char name[MAX_INPUT_LENGTH], value[MAX_INPUT_LENGTH];

  *buf = '\0';
  two_arguments(argument, name, value);

  if (!*name) {
    LIST_FOR(character_list, vict, l_global)
      if (!IS_NPC(vict) && (GET_LEVEL(vict) < GET_LEVEL(ch))) {

        sprintf(END_OF(buf), "[%3d %3s] [%5d] &B%-12s %s%+4d",
                GET_LEVEL(vict), CLASS_ABBR(vict), IN_ROOM(vict)->vnum,
                GET_NAME(vict), (GET_KARMA(vict) < 0) ? "&R" :
                (GET_KARMA(vict) > 0) ? "&B" : "&n", GET_KARMA(vict));

        if (!vict->desc)
          strcat(buf, " &Y(linkless)&n\r\n");
        else
          strcat(buf, "&n\r\n");

        count++;
      }

    if (count)
      new_page_string(ch->desc, buf, 1,
		"&WNivel     Sala    Jogador      Karma&n\r\n");
    else
      ch_printf(ch, "Não há jogadores inferiores a você no jogo!\r\n");

    return;
  }

  if (!(vict = get_char_vis(ch, name, NULL, FIND_CHAR_WORLD))) {
    send_to_char(NOPERSON, ch);
  } else if (IS_NPC(vict)) {
    send_to_char("Monstros não podem ser culpados pelo que fazem... eles não pensam!\r\n", ch);
  } else if ((GET_LEVEL(vict) >= GET_LEVEL(ch)) && (GET_LEVEL(ch) < LVL_IMPL)) {
    send_to_char("Você não tem acesso a esta informação.\r\n", ch);
  } else if (!*value) {
    sprintf(buf, "[%3d %3s] &B%s &n%s&+n\r\n",
            GET_LEVEL(vict), CLASS_ABBR(vict), GET_NAME(vict), GET_TITLE(vict));
    sprintf(buf + strlen(buf), "Que está em: [%5d] %s\r\n",
            IN_ROOM(vict)->vnum, IN_ROOM(vict)->name);
    sprintf(buf + strlen(buf), "Tem uma Karma de: %s%+d&n\r\n",
            (GET_KARMA(vict) < 0) ? "&R" : (GET_KARMA(vict) > 0) ? "&B" : "&n",
            GET_KARMA(vict));
    send_to_char(buf, ch);
  } else if (GET_LEVEL(ch) < LVL_GOD) {
    send_to_char("Você não pode alterar o Karma dos jogadores.\r\n", ch);
  } else if ((kpoints = atoi(value)) == 0) {
    send_to_char("Que mudança você deseja fazer???\r\n", ch);
  } else {
    oldkarma = GET_KARMA(vict);
    GET_KARMA(vict) += kpoints;
    GET_KARMA(vict) = MAX(-100, MIN(100, GET_KARMA(vict)));
    save_char(vict);

    if (GET_KARMA(vict) > oldkarma) {
      kpoints = GET_KARMA(vict) - oldkarma;
      ch_printf(ch, "%s ganhou %d pontos de Karma, ficando com %+d.\r\n",
		GET_NAME(vict), kpoints, GET_KARMA(vict));
      log(logBrf | logFile, GET_LEVEL(ch),
	  "(GC) %s has increased the Karma of %s from %+d to %+d.",
	  GET_NAME(ch), GET_NAME(vict), oldkarma, GET_KARMA(vict));
    } else if (GET_KARMA(vict) < oldkarma) {
      kpoints = GET_KARMA(vict) - oldkarma;
      ch_printf(ch, "%s perdeu %d pontos de Karma, ficando com %+d.\r\n",
		GET_NAME(vict), kpoints, GET_KARMA(vict));
      log(logBrf | logFile, GET_LEVEL(ch),
	  "(GC) %s has decreased the Karma of %s from %+d to %+d.",
	  GET_NAME(ch), GET_NAME(vict), oldkarma, GET_KARMA(vict));
    } else {
      ch_printf(ch, "O Karma de %s está no limite, não pode ser %s.\r\n",
		GET_NAME(vict), kpoints > 0 ? "aumentado" : "diminuído");
    }
  }
}


/*
 *  General fn for wizcommands of the sort: cmd <player>
 */
ACMD(do_wizutil)
{
  Character *vict;
  long result;

  one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "Sim, mas para quem?!?\r\n");
    return;
  }
  if (!(vict = get_char_vis(ch, arg, NULL, FIND_CHAR_WORLD))) {
    ch_printf(ch, "Não há tal jogador.\r\n");
    return;
  }
  if (IS_NPC(vict) && cmd != &cmd_unaffect) {
    ch_printf(ch, "Não pode fazer isso em um mob!\r\n");
    return;
  }
  if (GET_LEVEL(vict) > GET_LEVEL(ch)) {
    ch_printf(ch, "Hmmm... melhor não.\r\n");
    return;
  }

  if (cmd == &cmd_reroll) {
    ch_printf(ch, "Sorteando...\r\n");
    roll_real_abils(vict);
    log(logBrf | logFile, MAX(LVL_GRGOD, GET_INVIS_LEV(vict)),
	"(GC) %s has rerolled %s.", GET_NAME(ch), GET_NAME(vict));
    ch_printf(ch, "Novos stats: Str %d/%d, Int %d, Wis %d, Dex %d, Con %d, Cha %d\r\n",
	      GET_STR(vict), GET_ADD(vict), GET_INT(vict), GET_WIS(vict),
	      GET_DEX(vict), GET_CON(vict), GET_CHA(vict));
  } else if (cmd == &cmd_pardon) {
    /* -- jr - 21/09/99 * Changes to use PLR_H_THIEF */
    if (!PLR_FLAGGED(vict, PLR_THIEF | PLR_KILLER | PLR_H_THIEF)) {
      ch_printf(ch, "Sua vítima não é nenhuma fora-da-lei.\r\n");
      return;
    }
    REMOVE_BIT(PLR_FLAGS(vict), PLR_THIEF | PLR_KILLER | PLR_H_THIEF);
    ch_printf(ch, "Perdoado.\r\n");
    act("Você foi perdoad$r pelos Deuses!", FALSE, vict, NULL, NULL, TO_CHAR);
    log(logBrf | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	"(GC) %s pardoned by %s", GET_NAME(vict), GET_NAME(ch));
    auto_karma(vict, +2);				/* -- jr - 11/08/99 */
  } else if (cmd == &cmd_notitle) {
    result = PLR_TOG_CHK(vict, PLR_NOTITLE);
    log(logBrf | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	"(GC) Notitle %s for %s by %s.", ONOFF(result), GET_NAME(vict),
	GET_NAME(ch));

    if (result) {
      auto_karma(vict, -1);
      set_title(vict, NULL);
      ch_printf(ch, "%s perde o direito de ajustar o próprio título.\r\n",
		GET_NAME(vict));
      ch_printf(ch, "O título de %s foi alterado para \"%s\".\r\n",
		GET_NAME(vict), GET_TITLE(vict));
    } else {
      ch_printf(ch, "%s recupera o direito de ajustar o próprio título.\r\n",
		GET_NAME(vict));
    }
  } else if (cmd == &cmd_mute) {
    result = PLR_TOG_CHK(vict, PLR_NOSHOUT);
    log(logBrf | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	"(GC) Squelch %s for %s by %s.", ONOFF(result), GET_NAME(vict),
	GET_NAME(ch));

    if (result) {
      auto_karma(vict, -2);
      ch_printf(ch, "%s perde o direito de usar canais públicos de comunicação.\r\n",
		GET_NAME(vict));
    } else {
      auto_karma(vict, +1);
      ch_printf(ch, "%s recupera o direito de usar canais públicos de comunicação.\r\n",
		GET_NAME(vict));
    }
  } else if (cmd == &cmd_heretic) {
    result = PLR_TOG_CHK(vict, PLR_HERETIC);
    log(logBrf | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	"(GC) Heretic %s for %s by %s.", ONOFF(result), GET_NAME(vict),
	 GET_NAME(ch));

    if (result)
      ch_printf(ch, "As preces de %s não serão mais ouvidas.\r\n", GET_NAME(vict));
    else
      ch_printf(ch, "Agora, as preces de %s passarão a ser ouvidas.\r\n", GET_NAME(vict));
  } else if (cmd == &cmd_jail) {
    if (ch == vict) {
      ch_printf(ch, "Ah, sim, isso é muito inteligente...\r\n");
      return;
    }
    if (PLR_FLAGGED(vict, PLR_JAILED)) {
      ch_printf(ch, "Sua vítima já está encarcerada.\r\n");
      return;
    }
    if (PLR_FLAGGED(vict, PLR_FROZEN)) {
      ch_printf(ch, "Sua vítima está congelada.\r\n");
      return;
    }
    if (GET_LEVEL(vict) >= LVL_IMMORT) {
      ch_printf(ch, "Encarcerar um imortal? Isso não dá certo...\r\n");
      return;
    }
    SET_BIT(PLR_FLAGS(vict), PLR_JAILED);
    auto_karma(vict, -6);				/* -- jr - 11/08/99 */
    ch_printf(vict, "O cenário à sua volta começa a se modificar rapidamente...\r\n");
    ch_printf(ch, "Encarcerado.\r\n");
    act("$n é transportad$r para longe!", FALSE, vict, 0, 0, TO_ROOM);
    char_from_room(vict);
    char_to_room(vict, empty_jail(vict));
    act("$n é trazid$r para cá!", FALSE, vict, 0, 0, TO_ROOM);
    look_at_room(vict, TRUE);
    log(logFile | logBrf, MAX(LVL_DEMIGOD, GET_INVIS_LEV(ch)),
	"(GC) %s jailed by %s.", GET_NAME(vict), GET_NAME(ch));
  } else if (cmd == &cmd_free) {
    if (!PLR_FLAGGED(vict, PLR_JAILED)) {
      ch_printf(ch, "Sinto, mas sua vitima não está encarcerada neste momento.\r\n");
    } else if (PLR_FLAGGED(vict, PLR_FROZEN)) {
      ch_printf(ch, "Sua vítima está congelada.\r\n");
    } else {
      REMOVE_BIT(PLR_FLAGS(vict), PLR_JAILED);
      ch_printf(vict, "O cenário à sua volta começa a se modificar rapidamente...\r\n");
      ch_printf(ch, "Liberado.\r\n");
      act("$n é transportad$r para longe!", FALSE, vict, 0, 0, TO_ROOM);
      char_from_room(vict);
      char_to_room(vict, r_jail_exit_room);
      act("$n aparece repentinamente!", FALSE, vict, 0, 0, TO_ROOM);
      look_at_room(vict, TRUE);
      log(logFile | logBrf, MAX(LVL_DEMIGOD, GET_INVIS_LEV(ch)),
	  "(GC) %s freed by %s.", GET_NAME(vict), GET_NAME(ch));
    }
  } else if (cmd == &cmd_freeze) {
    if (ch == vict) {
      ch_printf(ch, "Ah, sim, isso é muito inteligente...\r\n");
      return;
    }
    if (PLR_FLAGGED(vict, PLR_FROZEN)) {
      ch_printf(ch, "Sua vítima já está bem congelada.\r\n");
      return;
    }
    SET_BIT(PLR_FLAGS(vict), PLR_FROZEN);
    REMOVE_BIT(PLR_FLAGS(vict), PLR_JAILED);
    GET_FREEZE_LEV(vict) = GET_LEVEL(ch);
    auto_karma(vict, -8);				/* -- jr - 11/08/99 */
    ch_printf(vict, "Um vento gelado repentinamente aparece e suga todo o calor do seu corpo!\r\nVocê se sente congelado!\r\n");
    ch_printf(ch, "Congelado.\r\n");
    act("Um forte vento gelado, vindo do nada congela $n!", FALSE, vict, 0, 0, TO_ROOM);
    log(logBrf | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	"(GC) %s frozen by %s.", GET_NAME(vict), GET_NAME(ch));
  } else if (cmd == &cmd_thaw) {
    if (!PLR_FLAGGED(vict, PLR_FROZEN)) {
      ch_printf(ch, "Sinto, mas sua vitima não está congelada neste momento.\r\n");
      return;
    }
    if (GET_FREEZE_LEV(vict) > GET_LEVEL(ch)) {
      ch_printf(ch, "Sinto, mas um Deus de nível %d congelou %s... você não pode descongelar %s.\r\n",
	 GET_FREEZE_LEV(vict), GET_NAME(vict), HMHR(vict));
      return;
    }
    log(logBrf | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	"(GC) %s un-frozen by %s.", GET_NAME(vict), GET_NAME(ch));
    REMOVE_BIT(PLR_FLAGS(vict), PLR_FROZEN);
    ch_printf(vict, "Uma bola de fogo repentinamente explode na frente de você, derretendo o gelo!\r\nVocê se sente descongelado.\r\n");
    ch_printf(ch, "Descongelado.\r\n");
    act("Uma grande bola de fogo vindo do nada descongela $n!", FALSE, vict, 0, 0, TO_ROOM);
  } else if (cmd == &cmd_unaffect) {
    if (!vict->affected) {
      ch_printf(ch, "Sua vítima não tem nenhum afetamento!\r\n");
      return;
    }

    while (vict->affected)
      affect_remove(vict, vict->affected);
    ch_printf(vict, "Você vê um breve flash de luz!\r\n"
	      "Você se sente bem diferente.\r\n");
    ch_printf(ch, "Todas as magias removidas.\r\n");
  } else {
    core_dump();
    return;
  }
  save_char(vict);
}


ACMD(do_catch)
{
  Character *vict;
  Object *obj;
  char vict_name[MAX_INPUT_LENGTH], obj_name[MAX_INPUT_LENGTH];
  int dotmode, count = 0, howmany = 1;

  argument = one_argument(argument, obj_name);

  if (*obj_name && is_number(obj_name)) {
    howmany = atoi(obj_name);
    argument = one_argument(argument, obj_name);
  }

  argument = one_argument(argument, vict_name);

  if (!howmany || !*obj_name || !*vict_name) {
    ch_printf(ch, "Tomar o quê? E de quem?\r\n");
    return;
  }

  dotmode = find_all_dots(obj_name);

  if ((vict = get_char_vis(ch, vict_name, NULL, FIND_CHAR_WORLD)) == NULL) {
    ch_print(ch, NOPERSON);
    return;
  } else if (vict == ch) {
    ch_printf(ch, "Bateu a cabeça?\r\n");
    return;
  } else if ((GET_LEVEL(vict) >= GET_LEVEL(ch)) && IS_PC(vict)) {
    ch_printf(ch, "Não seria melhor conversar?\r\n");
    return;
  }

  if (dotmode == FIND_INDIV || dotmode == FIND_ALLDOT)
  {
    char *name = obj_name;
    int num = get_number(&name);
    int *number = &num;
    int eq_pos;

    if (howmany > 1 || dotmode == FIND_ALLDOT)
      number = NULL;

    do {
      if ((obj = get_object_in_equip_rec(ch, name, number, vict->equipment, &eq_pos)) != NULL)
      {
	if (obj->in_obj)
	  obj_from_obj(obj);
	else if (obj->carried_by && obj->worn_on != INVENTORY)
	  obj = unequip_char(vict, eq_pos);
	else {
	  core_dump();
	  return;
	}
	obj_to_char(obj, ch);
	act("Você toma $p de $N para si.", FALSE, ch, obj, vict, TO_CHAR);
	count++;
      }
      else if ((obj = get_obj_in_list_rec(ch, name, number, &vict->carrying)) != NULL)
      {
	if (obj->in_obj)
	  obj_from_obj(obj);
	else if (obj->carried_by)
	  obj_from_char(obj);
	else {
	  core_dump();
	  return;
	}
	obj_to_char(obj, ch);
	act("Você toma $p de $N para si.", FALSE, ch, obj, vict, TO_CHAR);
	count++;
      }
      else if (dotmode == FIND_INDIV || count == 0)
	act("$N não tem tal item.", FALSE, ch, 0, vict, TO_CHAR);
    } while (obj && (dotmode == FIND_ALLDOT || --howmany > 0));

    if (IS_PC(vict)) {
      if (obj && count == 1)
	log(logNrm | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	    "(GC) %s catched %s from %s.",
	    GET_NAME(ch), GET_OBJ_NAME(obj), GET_NAME(vict));
      else if (count >= 1)
	log(logNrm | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	    "(GC) %s catched %d object%s from %s",
	    GET_NAME(ch), count, count != 1 ? "s" : "", GET_NAME(vict));
    }
  }
  else		/* dotmode == FIND_ALL */
  {
    int eq_pos;

    for (eq_pos = 0; eq_pos < NUM_WEARS; eq_pos++)
      if ((obj = vict->equipment[eq_pos])) {
	obj_to_char(unequip_char(vict, eq_pos), ch);
	act("Você toma $p de $N para si.", FALSE, ch, obj, vict, TO_CHAR);
	count++;
      }

    while ((obj = LIST_HEAD(vict->carrying))) {
      obj_from_char(obj);
      obj_to_char(obj, ch);
      act("Você toma $p de $N para si.", FALSE, ch, obj, vict, TO_CHAR);
      count++;
    }

    if (count) {
      if (IS_PC(vict))
	log(logNrm | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	    "(GC) %s catched %d object%s from %s",
	    GET_NAME(ch), count, count != 1 ? "s" : "", GET_NAME(vict));
    } else
      act("$N não tem objetos.", FALSE, ch, 0, vict, TO_CHAR);
  }
}


ACMD(do_force)
{
  Descriptor *i, *next_desc;
  Character *vict, *next_force;
  char to_force[MAX_INPUT_LENGTH + 2];
  char *force_msg;

  half_chop(argument, arg, to_force);

  sprintf(buf1, "$n forçou você a '%s'.", to_force);
  force_msg = strdup(buf1);

  if (!*arg || !*to_force)
    send_to_char("Quem você deseja forçar? E a fazer o quê?\r\n", ch);
  else if ((GET_LEVEL(ch) < LVL_GRGOD) ||
	   (strcasecmp("todos", arg) && strcasecmp("sala", arg))) {
    if (!(vict = get_char_vis(ch, arg, NULL, FIND_CHAR_WORLD)))
      send_to_char(NOPERSON, ch);
    else if (!IS_NPC(vict) && (GET_LEVEL(ch) <= GET_LEVEL(vict)))
      send_to_char("Não, não, não!\r\n", ch);
    else {
      send_to_char(OK, ch);
      if (CAN_SEE(vict, ch))
	act(force_msg, FALSE, ch, NULL, vict, TO_VICT);
      log(logNrm | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	  "(GC) %s forced %s to %s", GET_NAME(ch), GET_NAME(vict), to_force);
      command_interpreter(vict, to_force);
    }
  } else if (!strcasecmp("sala", arg)) {
    send_to_char(OK, ch);
    log(logNrm | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	"(GC) %s forced room %d to %s",
	GET_NAME(ch), IN_ROOM(ch)->vnum, to_force);

    LIST_FOR_SECURE(IN_ROOM(ch)->people, vict, next_force, l_room) {
      if (IS_PC(vict) && GET_LEVEL(vict) >= GET_LEVEL(ch))
	continue;
      if (CAN_SEE(vict, ch))
	act(force_msg, FALSE, ch, NULL, vict, TO_VICT);
      command_interpreter(vict, to_force);
    }
  } else { /* force todos */
    send_to_char(OK, ch);
    log(logNrm | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	"(GC) %s forced all to %s", GET_NAME(ch), to_force);

    SLIST_FOR_SECURE(descriptor_list, i, next_desc) {
      if (STATE(i) != CON_PLAYING || !(vict = i->character) || (!IS_NPC(vict) && GET_LEVEL(vict) >= GET_LEVEL(ch)))
	continue;
      if (CAN_SEE(vict, ch))
	act(force_msg, FALSE, ch, NULL, vict, TO_VICT);
      command_interpreter(vict, to_force);
    }
  }

  free(force_msg);
}


/*
 * Command to debit a certain amount of a player's bank account.
 * This can be used as a base to commands that should modify player if it is
 * online of offline.
 */
ACMD(do_debit)
{
  const char *usage =
    "Uso: DEBIT <jogador> <valor>\r\n"
    "Você não pode abreviar o nome do jogador.\r\n";

  char name[MAX_INPUT_LENGTH], value[MAX_INPUT_LENGTH];
  Character *vict = NULL, *tch;
  Descriptor *d;
  int modified = false;
  gold_t amount;

  two_arguments(argument, name, value);
  if (!*name || !*value || (amount = atol(value)) <= 0 ) {
    ch_print(ch, usage);
    return;
  }
  transl_name(name);

  /* Try to load victim from the game */
  LIST_FOR(character_list, tch, l_global) {
    if (IS_NPC(tch))
      continue;
    if (isname(name, GET_NAME(tch)) != 2)
      continue;

    vict = tch;
    break;
  }

  /* Try to load it from the store */
  if (!vict)
    vict = load_offline_char(name);

  if (!vict) {
    ch_printf(ch, "Não conheço ninguém com esse nome.\r\n");
    ch_printf(ch, "Lembre-se que você não pode abreviar o nome do jogador.\r\n");
    return;
  }

  /* Check permissions */
  if (GET_LEVEL(vict) >= GET_LEVEL(ch)) {
    ch_printf(ch, "Você não pode fazer isso.\r\n");
    goto end;
  }

  /* Sanity check! */
  if (!PLR_FLAGGED(vict, PLR_INGAME)) {
    SLIST_FOR(descriptor_list, d) {
      if ((tch = d->character) && GET_IDNUM(tch) == GET_IDNUM(vict))
	goto err_loaded;
      else if ((tch = d->original) && GET_IDNUM(tch) == GET_IDNUM(vict))
	goto err_loaded;
    }

    LIST_FOR(character_list, tch, l_global)
      if (IS_PC(tch) && GET_IDNUM(tch) == GET_IDNUM(vict))
	goto err_loaded;
  }

  /* Check account */
  if (GET_BANK_GOLD(vict) < amount) {
    ch_printf(ch, "%s não tem saldo suficiente em sua conta bancária.\r\n", GET_NAME(vict));
    goto end;
  }

  /* Do the debit */
  GET_BANK_GOLD(vict) -= amount;
  modified = true;
  ch_printf(ch, "Você debitou %lu moedas da conta bancária de %s.\r\n", amount, GET_NAME(vict));
  log(logNrm | logFile, MAX(GET_INVIS_LEV(ch), LVL_GRGOD),
      "(GC) %s debited %lu coins from %s's account.",
      GET_NAME(ch), amount, GET_NAME(vict));

  goto end;

err_loaded:
  ch_printf(ch, "Houve um erro ao tentar carregar o jogador.\r\n");
  goto end;

end:
  if (modified)
    save_char(vict);

  if (!PLR_FLAGGED(vict, PLR_INGAME))
    destroy_character(vict);
}
