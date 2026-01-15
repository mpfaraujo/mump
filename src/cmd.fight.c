/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmd.fight.c
 *  Usage: player-level commands of an offensive nature
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "room.h"
#include "mobile.h"
#include "object.h"

#include "constants.h"
#include "interpreter.h"
#include "handler.h"
#include "fight.h"
#include "db.h"
#include "spells.h"


/* Command definitions ______________________________________________________ */
game_command_func do_assist;
game_command_func do_gassist;
game_command_func do_hit;
game_command_func do_kill;
game_command_func do_backstab;
game_command_func do_backflip;
game_command_func do_order;
game_command_func do_flee;
game_command_func do_bash;
game_command_func do_combo;
game_command_func do_rescue;
game_command_func do_kick;

Command cmd_assist	= { 1, POS_FIGHTING, do_assist };
Command cmd_gassist	= { 1, POS_STANDING, do_gassist };
Command cmd_hit		= { 0, POS_FIGHTING, do_hit };
Command cmd_murder	= { 3, POS_FIGHTING, do_hit };
Command cmd_kill	= { 0, POS_FIGHTING, do_kill };
Command cmd_backstab	= { 1, POS_FIGHTING, do_backstab };
Command cmd_backflip	= { 1, POS_FIGHTING, do_backflip };
Command cmd_order	= { 1, POS_RESTING, do_order };
Command cmd_flee	= { 1, POS_FIGHTING, do_flee };
Command cmd_escape	= { 1, POS_FIGHTING, do_flee };
Command cmd_bash	= { 1, POS_FIGHTING, do_bash };
Command cmd_combo	= { 1, POS_FIGHTING, do_combo };
Command cmd_rescue	= { 1, POS_FIGHTING, do_rescue };
Command cmd_kick	= { 1, POS_FIGHTING, do_kick };


/* External variables _______________________________________________________ */
extern int pk_flag;


/* Functions ________________________________________________________________ */
ACMD(do_assist)
{
  Character *helpee, *opponent;

  if (FIGHTING(ch)) {
    ch_printf(ch, "Você já está lutando!  Como você pretende dar assistência a mais alguém?\r\n");
    return;
  }
  one_argument(argument, arg);

  if IS_DEAD(ch) {
    act("Você não pode dar assistência a ninguém, você está mort$r!", FALSE, ch, NULL, NULL, TO_CHAR);
    return;
  }

  if (!*arg)
    ch_printf(ch, "Para quem você deseja dar assistência?\r\n");
  else if (!(helpee = get_char_vis(ch, arg, NULL, FIND_CHAR_ROOM)))
    ch_print(ch, NOPERSON);
  else if (helpee == ch)
    ch_printf(ch, "Você não pode ajudar a si mesmo!\r\n");
  else {
    /*
     * Hit the same enemy the person you're helping is.
     */
    if (FIGHTING(helpee))
      opponent = FIGHTING(helpee);
    else
      LIST_FOR(IN_ROOM(ch)->people, opponent, l_room)
	if (FIGHTING(opponent) == helpee)
	  break;

    if (!opponent)
      act("Mas $L não está lutando com ninguém!", FALSE, ch, 0, helpee, TO_CHAR);
    else if (!CAN_SEE(ch, opponent))
      act("Você não pode ver com quem $L está lutando!", FALSE, ch, 0, helpee, TO_CHAR);
    else if (pk_flag && IS_PC(opponent))	/* prevent accidental pkill */
      act("Use 'murder' se você deseja realmente atacar $N.", FALSE, ch, 0, opponent, TO_CHAR);
    else {
      ch_printf(ch, "Você entra para a luta!\r\n");
      act("$N dá assistência a você!", FALSE, helpee, 0, ch, TO_CHAR);
      act("$n dá assistência a $N.", TRUE, ch, 0, helpee, TO_NOTVICT);
      hit(ch, opponent, TYPE_UNDEFINED);
    }
  }
}


/* -- VP
 * -- jr - 23/06/99 * Rotina reestruturada, para eliminar bugs.
 * -- jr - Apr 16, 2000 * Nova reestruturação da rotina.
 */
ACMD(do_gassist)
{
  Character *k, *helpee, *opponent;
  Follower *f;

  if (FIGHTING(ch)) {
    ch_printf(ch, "Você já está lutando!  Como você pretente dar assistência a alguém?\r\n");
    return;
  }

  if IS_DEAD(ch) {
    act("Você não pode dar assistência a ninguém, você está mort$r!", FALSE, ch, NULL, NULL, TO_CHAR);
    return;
  }

  if (!AFF_FLAGGED(ch, AFF_GROUP)) {
    ch_printf(ch, "Mas você não é membro de um grupo!\r\n");
    return;
  }

  k = (ch->master ? ch->master : ch);
  helpee = NULL;

  if ((k != ch) && CAN_SEE(ch, k) && (IN_ROOM(k) == IN_ROOM(ch))
      && FIGHTING(k)) {
    if (!CAN_SEE(ch, FIGHTING(k)))
      act("Você não pode ver com quem $N está lutando.", FALSE, ch, NULL, k, TO_CHAR);
    else
      helpee = k;
  }

  if (!helpee) {
    for (f = k->followers; f && !helpee; f = f->next) {
      if (AFF_FLAGGED(f->follower, AFF_GROUP) && (f->follower != ch)
	  && CAN_SEE(ch, f->follower) && FIGHTING(f->follower)
	  && (IN_ROOM(f->follower) == IN_ROOM(ch))) {
	if (!CAN_SEE(ch, FIGHTING(f->follower)))
	  act("Você não pode ver com quem $N está lutando.", FALSE, ch, NULL, f->follower, TO_CHAR);
	else
	  helpee = f->follower;
      }
    }
  }

  if (!helpee)
    ch_printf(ch, "Você não vê ninguém lutando em seu grupo.\r\n");
  else {
    opponent = FIGHTING(helpee);
    act("Você dá assistência a $N.", FALSE, ch, 0, helpee, TO_CHAR);

    if (pk_flag && IS_PC(opponent))	/* prevent accidental pkill */
      act("Use 'murder' se voce realmente deseja atacar $N.", FALSE, ch, 0, opponent, TO_CHAR);
    else {
      act("$N dá assistência a você!", FALSE, helpee, 0, ch, TO_CHAR);
      act("$n dá assistência a $N.", TRUE, ch, 0, helpee, TO_NOTVICT);
      hit(ch, opponent, TYPE_UNDEFINED);
    }
  }
}


ACMD(do_hit)
{
  Character *vict;

  one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "Bater em quem?\r\n");
    return;
  } else if (!(vict = get_char_vis(ch, arg, NULL, FIND_CHAR_ROOM))) {
    ch_printf(ch, "Esta pessoa não parece estar aqui.\r\n");
    return;
  } else if (vict == ch) {
    act("Você bate em si mesm$r... AI!.", FALSE, ch, 0, 0, TO_CHAR);
    act("$n bate em si mesm$r, e diz AI!", TRUE, ch, 0, 0, TO_ROOM);
    return;
  } else if (!can_fight(ch, vict)) {
    return;
  } else if (AFF_FLAGGED(ch, AFF_CHARM) && (ch->master == vict)) {
    act("$N é amig$R e você não pode atacá-l$R.", FALSE, ch, 0, vict, TO_CHAR);
    return;
  }

  if (pk_flag) {
    if (IS_PC(vict) && IS_PC(ch)) {
      if (cmd != &cmd_murder) {
	ch_printf(ch, "Use 'murder' se você realmente deseja atacar outro jogador.\r\n");
	return;
      } else {
	check_killer(ch, vict);	/* -- jr - 22/08/99 */
      }
    }
    if (AFF_FLAGGED(ch, AFF_CHARM) && !IS_NPC(ch->master) && !IS_NPC(vict))
      return;	/* you can't order a charmed pet to attack a player */
  }
  if ((GET_POS(ch) == POS_STANDING) && (vict != FIGHTING(ch))) {
    hit(ch, vict, TYPE_UNDEFINED);
    if (!HAS_HOLYPOWER(ch, LVL_GOD))
      GET_WAIT_STATE(ch) += PULSE_VIOLENCE + 2;
  } else
    ch_printf(ch, "Você está fazendo o melhor que você pode!\r\n");
}


ACMD(do_kill)
{
  Character *vict;

  if ((GET_LEVEL(ch) < LVL_CREATOR) || IS_NPC(ch)) {
    CALL_COMMAND(ch, cmd_hit, argument);
    return;
  }

  one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "Matar quem?\r\n");
    return;
  } else if (!(vict = get_char_vis(ch, arg, NULL, FIND_CHAR_ROOM))) {
    ch_printf(ch, "Esta pessoa não está aqui.\r\n");
    return;
  } else if (ch == vict) {
    ch_printf(ch, "Sua mamãe vai ficar triste... :(\r\n");
    return;
  }

  act("Você esmigalha $N em pedaços!  Ah!  Sangue!", FALSE, ch, 0, vict, TO_CHAR);
  act("$N esmigalha você em pedaços!", FALSE, vict, 0, ch, TO_CHAR);
  act("$n brutalmente destrói $N!", FALSE, ch, 0, vict, TO_NOTVICT);
  raw_kill(vict, TRUE);
}


ACMD(do_backstab)
{
  Character *vict;
  int percent, prob;

  one_argument(argument, buf);

  if (IS_NPC(ch) || !GET_SKILL_PRAC(ch, SKILL_BACKSTAB)) {
    ch_printf(ch, "Você não tem idéia de como fazer isso.\r\n");
    return;
  } else if ((vict = get_char_vis(ch, buf, NULL, FIND_CHAR_ROOM)) == NULL) {
    ch_printf(ch, "Esfaquear as costas de quem?\r\n");
    return;
  } else if (vict == ch) {
    ch_printf(ch, "Como você pretende pegar você mesmo de surpresa?\r\n");
    return;
  } else if (!can_fight(ch, vict))
    return;
  else if (IS_PC_NOKILLER(ch) && IS_PC_NOKILLER(vict)) {
    act("Use 'murder' se você realmente deseja atacar $N.", FALSE, ch, 0, vict, TO_CHAR);
    return;
  } else if (!GET_EQ(ch, WEAR_WIELD)) {
    ch_printf(ch, "Voce precisa empunhar uma arma para fazer isso.\r\n");
    return;
  } else if (GET_OBJ_VAL(GET_EQ(ch, WEAR_WIELD), 3) != TYPE_PIERCE - TYPE_HIT) {
    ch_printf(ch, "Somente facas podem ser usadas para esfaquear alguém pelas costas.\r\n");
    return;
  } else if (!(IS_BFLIPPING(ch) && SK_ACTIVE_CH(ch) == vict) && FIGHTING(ch)) {
    ch_printf(ch, "Mas você está lutando agora!!\r\n");
    return;
  } else if (!(IS_BFLIPPED(vict) && SK_PASSIVE_CH(vict) == ch) && FIGHTING(vict)) {
    ch_printf(ch, "Você não pode pegar de surpresa uma pessoa lutando -- ela provavelmente está alerta!\r\n");
    return;
  }

  if (MOB_FLAGGED(vict, MOB_AWARE) && AWAKE(vict)) {
    act("Você percebe $N tentando pegar você desprevinid$r!", FALSE, vict, 0, ch, TO_CHAR);
    act("$l percebeu você tentando pegá-l$r desprevinid$r!", FALSE, vict, 0, ch, TO_VICT);
    act("$n percebeu que $N iria pegá-l$r desprevinid$r!", FALSE, vict, 0, ch, TO_NOTVICT);
    hit(vict, ch, TYPE_UNDEFINED);
    return;
  }

  percent = number(1, 101);	/* 101% is a complete failure */
  prob = GET_SKILL_PRAC(ch, SKILL_BACKSTAB);

  if (AWAKE(vict) && (percent > prob))
    damage(ch, vict, 0, SKILL_BACKSTAB);
  else
    hit(ch, vict, SKILL_BACKSTAB);

  if (IS_BFLIPPED(vict) && SK_PASSIVE_CH(vict) == ch)
    chUnLink(ch);

  if (!HAS_HOLYPOWER(ch, LVL_GOD))
    GET_WAIT_STATE(ch) += 3 * PULSE_VIOLENCE;
}


/*
 * BACKFLIP skill
 */
ACMD(do_backflip)
{
  Character *vict;
  int percent, prob;

  one_argument(argument, arg);

  if (IS_NPC(ch)
      || !GET_SKILL_PRAC(ch, SKILL_BACKFLIP)
      || !GET_SKILL_PRAC(ch, SKILL_BACKSTAB)
      || PLR_FLAGGED(ch, PLR_TRNS)) {
    ch_printf(ch, "Você não tem idéia de como fazer isso.\r\n");
    return;
  } else if (GET_POS(ch) != POS_FIGHTING) {
    ch_printf(ch, "Você deve estar lutando para ter sucesso.\r\n");
    return;
  } else if (IS_BFLIPPING(ch)) {
    ch_printf(ch, "Você já está se escondendo de alguém!\r\n");
    return;
  } else if (IS_MOUNTING(ch)) {
    ch_printf(ch, "Você está montando, não há fazer uma cambalhota!\r\n");
    return;
  } else if (IS_SK_ACTIVE(ch)) {
    ch_printf(ch, "Você não pode fazer uma cambalhota agora!\r\n");
    return;
  }

  if ((vict = get_char_vis(ch, arg, NULL, FIND_CHAR_ROOM)) == NULL) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch)))
      vict = FIGHTING(ch);
    else {
      ch_printf(ch, "Quem?\r\n");
      return;
    }
  }
  if (vict == ch) {
    ch_printf(ch, "Tá... entendí... faz muito sentido...\r\n");
    return;
  }

  if (IS_DEAD(ch)) {
    act("Como você pretende fazer isso? Você está mort$r!", FALSE, ch, NULL, vict, TO_CHAR);
    return;
  } else if (IS_MOUNTED(ch)) {
    act("Ei!! Tem alguém nas suas costas! Como você pretende fazer isso?", FALSE, ch, NULL, vict, TO_CHAR);
    return;
  } else if (IS_SK_PASSIVE(vict)) {
    act("Você não pode fazer uma cambalhota sobre $N agora.", FALSE, ch, NULL, vict, TO_CHAR);
    return;
  }

  percent = number(1, 101);
  prob = GET_SKILL_PRAC(ch, SKILL_BACKFLIP);

  percent += (25 - GET_DEX(ch));
  percent += (25 - GET_STR(ch)) / 2;

  if (percent > prob) {
    act("Você tenta fazer uma cambalhota por sobre $N, mas perde o equilíbrio e cai sentad$r.", FALSE, ch, NULL, vict, TO_CHAR);
    act("$n faz um lindo giro no ar e cai sentad$r no chão, que ridículo...", FALSE, ch, NULL, vict, TO_ROOM);
    GET_POS(ch) = POS_SITTING;
    GET_WAIT_STATE(ch) += 3 * PULSE_VIOLENCE;
  } else {
    if (chLink(ch, vict, SKILL_BACKFLIP) == vmOK) {
      act("Que cambalhota perfeita! $N não sabe onde você está e ficou perdid$R!", FALSE, ch, NULL, vict, TO_CHAR);
      act("$n faz uma cambalhota por sobre $N, que fica confus$R!", FALSE, ch, NULL, vict, TO_NOTVICT);
      act("$n faz uma cambalhota e você $r perde de vista.", FALSE, ch, NULL, vict, TO_VICT);
      GET_WAIT_STATE(ch) += 2 * PULSE_VIOLENCE;
      stop_fighting(vict);
    } else {
      flog(logError, 0, "Coudn't link %s and %s!", GET_NAME(ch), GET_NAME(vict));
      act("Você não conseguiu fazer a cambalhota!", FALSE, ch, NULL, vict, TO_CHAR);
    }
  }
}


ACMD(do_order)
{
  char name[MAX_INPUT_LENGTH], message[MAX_INPUT_LENGTH];
  bool found = FALSE;
  Room *org_room;
  Character *vict;
  Follower *k;

  half_chop(argument, name, message);

  if (!*name || !*message)
    ch_printf(ch, "Ordenar quem a fazer o quê?\r\n");
  else if ((vict = get_char_vis(ch, name, NULL, FIND_CHAR_ROOM)) == NULL
	   && !is_abbrev(name, "followers")
	   && !is_abbrev(name, "mountary"))
    ch_printf(ch, "Esta pessoa não está aqui.\r\n");
  else if (ch == vict)
    ch_printf(ch, "Você evidentemente sofre de esquisofrenia.\r\n");
  else if (AFF_FLAGGED(ch, AFF_CHARM))
    ch_printf(ch, "Seu superior não irá aprovar você dando ordens.\r\n");
  else {
    if (vict == NULL && is_abbrev(name, "mountary")) {
      if (IS_MOUNTING(ch))
	vict = MOUNTING(ch);
      else {
	ch_printf(ch, "Você não está montando.\r\n");
	return;
      }
    }
    if (vict) {
      sprintf(buf, "$N ordena você a '%s'", message);
      act(buf, FALSE, vict, 0, ch, TO_CHAR);
      act("$n dá uma ordem a $N.", FALSE, ch, 0, vict, TO_ROOM);

      if ((vict->master != ch) || !AFF_FLAGGED(vict, AFF_CHARM))
	act("$n tem um olhar indiferente.", FALSE, vict, 0, 0, TO_ROOM);
      else {
	ch_print(ch, OK);
	command_interpreter(vict, message);
      }
    } else {			/* This is order "followers" */
      sprintf(buf, "$n dita a ordem '%s'.", message);
      act(buf, FALSE, ch, 0, 0, TO_ROOM);

      org_room = IN_ROOM(ch);

      for (k = ch->followers; k; k = k->next) {
	if (org_room == IN_ROOM(k->follower))
	  if (AFF_FLAGGED(k->follower, AFF_CHARM)) {
	    found = TRUE;
	    command_interpreter(k->follower, message);
	  }
      }
      if (found)
	ch_print(ch, OK);
      else
	ch_printf(ch, "Ninguém aqui é fiel a você!\r\n");
    }
  }
}


/* Added escape skill -- jr - Dec 29, 2001 */
ACMD(do_flee)
{
  int i, attempt;
  int perc, prob, escape = false;
  Character *was_fighting = NULL;
  skill_t old_skill = TYPE_UNDEFINED;

  if (cmd == &cmd_escape) {
    if (IS_NPC(ch) || !GET_SKILL_PRAC(ch, SKILL_ESCAPE)) {
      ch_printf(ch, "Você não tem idéia de como fazer isso.\r\n");
      return;
    }
    perc = number(1, 101);	/* 101% is a complete failure */
    prob = GET_SKILL_PRAC(ch, SKILL_ESCAPE);
    escape = prob > perc;
  }

  if (GET_POS(ch) < POS_FIGHTING) {
    ch_printf(ch, "Você não está em condições de fugir!\r\n");
    return;
  }

  for (i = 0; i < NUM_OF_DIRS; i++) {
    attempt = number(0, NUM_OF_DIRS - 1);	/* Select a random direction */
    if (!CAN_GO(ch, attempt) ||
	ROOM_FLAGGED(EXIT(ch, attempt)->room, ROOM_DEATH))
      continue;

    act("$n entra em pânico, e tenta fugir!", TRUE, ch, 0, 0, TO_ROOM);
    if (!escape)
      was_fighting = FIGHTING(ch);
    old_skill = FIGHTSK(ch);

    if (AFF_FLAGGED(ch, AFF_PARALYSE)) {
      ch_printf(ch, "Você está paralisado! Não pode fugir! Comece a rezar...\r\n");
      act("$n não pode fugir, $l está paralisad$r!", TRUE, ch, 0, 0, TO_ROOM);
    } else if (IS_MOUNTING(ch)) {
      ch_printf(ch, "Como você pretende fugir montando?? Ordene sua montaria!\r\n");
      act("$n tem problemas para se movimentar sobre sua montaria.", TRUE, ch, 0, 0, TO_ROOM);
    } else if (IS_SEIZED(ch)) {
      act("$N está te imobilizando, não tem como fugir!!!", FALSE, ch, NULL, SEIZED_BY(ch), TO_CHAR);
      act("$n não pode fugir, $l está imobilizad$r!", TRUE, ch, NULL, NULL, TO_ROOM);
    } else if (do_simple_move(ch, attempt, TRUE)) {
      ch_printf(ch, "Você foge de pernas para o ar.\r\n");
      if (IS_PC(ch) && was_fighting)
	on_player_flee(ch, was_fighting, old_skill);

    } else {
      ch_printf(ch, "Você tenta fugir, mas não consegue!\r\n");
      act("$n tenta fugir, mas não consegue!", TRUE, ch, 0, 0, TO_ROOM);
    }

    return;
  }

  ch_printf(ch, "&WPÂNICO!!  Você não tem escapatória!&n\r\n");
}


/* -- jr - 16/06/99
 * Some modifications to the skill.
 * Translated.
 */
ACMD(do_bash)
{
  Character *vict;
  int percent, prob;

  one_argument(argument, arg);

  if (IS_NPC(ch) || !GET_SKILL_PRAC(ch, SKILL_BASH)) {
    ch_printf(ch, "Você não tem idéia de como fazer isso.\r\n");
    return;
  } else if (!GET_EQ(ch, WEAR_WIELD)) {
    ch_printf(ch, "Você precisa empunhar uma arma para ter sucesso.\r\n");
    return;
  } else if ((vict = get_char_vis(ch, arg, NULL, FIND_CHAR_ROOM)) == NULL) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch))) {
      vict = FIGHTING(ch);
    } else {
      ch_printf(ch, "Derrubar quem?\r\n");
      return;
    }
  } else if (vict == ch) {
    ch_printf(ch, "Sem gracinhas hoje...\r\n");
    return;
  } else if (!can_fight(ch, vict))
    return;
  else if (IS_PC_NOKILLER(ch) && IS_PC_NOKILLER(vict)) {
    act("Use 'murder' se você realmente deseja atacar $N.", FALSE, ch, 0, vict, TO_CHAR);
    return;
  }

  percent = number(1, 101);	/* 101% is a complete failure */
  prob = GET_SKILL_PRAC(ch, SKILL_BASH);

  if (MOB_FLAGGED(vict, MOB_NOBASH))
    percent = 101;

  if (percent > prob) {
    damage(ch, vict, 0, SKILL_BASH);
    if (!HAS_HOLYPOWER(ch, LVL_GOD)) {
      GET_POS(ch) = POS_SITTING;
      GET_WAIT_STATE(ch) += 2 * PULSE_VIOLENCE;
    }
  } else {
    /*
     * If we bash a player and they wimp out, they will move to the previous
     * room before we set them sitting.  If we try to set the victim sitting
     * first to make sure they don't flee, then we can't bash them!  So now
     * we only set them sitting if they didn't flee. -gg 9/21/98
     */
    if (damage(ch, vict, 2, SKILL_BASH) > 0) {	// -1 = dead, 0 = miss
      GET_WAIT_STATE(vict) += 2 * PULSE_VIOLENCE;
      if (IN_ROOM(ch) == IN_ROOM(vict))
        GET_POS(vict) = POS_SITTING;
    }

    if (!HAS_HOLYPOWER(ch, LVL_GOD))
      GET_WAIT_STATE(ch) += 3 * PULSE_VIOLENCE;
  }
}


/*
 * -- jr - Dec 29, 2001
 * Slash the opponent 2 to 5 (avg 3) times on first round, with greater
 * damage per slash.
 *
 * This is the first skill with improvement enabled.
 */
ACMD(do_combo)
{
  Character *vict;
  Object *weapon;
  int perc, prob, hits, basedam, dam, i;
  int can_improve = true;

  one_argument(argument, arg);

  if (IS_NPC(ch) || !GET_SKILL_PRAC(ch, SKILL_COMBO_ATTACK)) {
    ch_printf(ch, "Você não tem idéia de como fazer isso.\r\n");
    return;
  }
  if (!(weapon = GET_EQ(ch, WEAR_WIELD))) {
    ch_printf(ch, "Você precisa empunhar uma arma para ter sucesso.\r\n");
    return;
  }
  if (FIGHTING(ch)) {
    ch_printf(ch, "Você não sabe como fazer isso durante a luta...\r\n");
    return;
  }
  if (GET_OBJ_TYPE(weapon) != ITEM_WEAPON ||
      GET_OBJ_VAL(weapon, 3) + TYPE_HIT != TYPE_SLASH) {
    act("$p não é uma arma apropriada para isso.", FALSE, ch, weapon, NULL, TO_CHAR);
    return;
  }
  if ((vict = get_char_vis(ch, arg, NULL, FIND_CHAR_ROOM)) == NULL) {
    ch_printf(ch, "Atacar quem?\r\n");
    return;
  }
  if (vict == ch) {
    ch_printf(ch, "Sem gracinhas hoje...\r\n");
    return;
  }
  if (!can_fight(ch, vict))
    return;
  if (IS_PC_NOKILLER(ch) && IS_PC_NOKILLER(vict)) {
    act("Use 'murder' se você realmente deseja atacar $N.", FALSE, ch, 0, vict, TO_CHAR);
    return;
  }

  perc = number(1, 101);	/* 101% is a complete failure */
  prob = GET_SKILL_PRAC(ch, SKILL_COMBO_ATTACK);

  if (GET_CLASS(ch) != CLASS_WARRIOR)
    perc += 5;
  if (MOB_FLAGGED(vict, MOB_AWARE))
    perc += 10;
  if (GET_LEVEL(vict) > GET_LEVEL(ch))
    perc += GET_LEVEL(vict) - GET_LEVEL(ch);

  if (GET_LEVEL(ch) > GET_LEVEL(vict) + 5)
    can_improve = false;

  if (perc > prob) {
    damage(ch, vict, 0, SKILL_COMBO_ATTACK);
    if (!HAS_HOLYPOWER(ch, LVL_GOD))
      GET_WAIT_STATE(ch) = 2 * PULSE_VIOLENCE;
    return;
  }

  /*
   * Calculate how many hits.
   * After throwing 1 million times, the following expression gave:
   * 2:  249657 (24.97%)
   * 3:  459093 (45.91%)
   * 4:  249631 (24.96%)
   * 5:   41619 ( 4.16%)
   */
  hits = 2 + !number(0, 1) + !number(0, 2) + !number(0, 3);

  /*
   * Calculate base damage.
   */
  basedam = str_app[STRENGTH_APPLY_INDEX(ch)].todam;
  basedam += GET_DAMROLL(ch);

  for (i = 0; i < hits; i++) {
    /*
     * Calculate how much damage.
     * Note the dice is thrown twice.
     */
    dam = basedam;
    dam += dice(GET_OBJ_VAL(weapon, 1), GET_OBJ_VAL(weapon, 2));
    dam += dice(GET_OBJ_VAL(weapon, 1), GET_OBJ_VAL(weapon, 2));

    if ((dam = damage(ch, vict, dam, TYPE_SLASH)) < 0)	/* -1 = died */
      break;
    if (FIGHTSK(ch) == TYPE_SLASH)
      FIGHTSK(ch) = SKILL_COMBO_ATTACK;
    if (IN_ROOM(ch) != IN_ROOM(vict))
      break;
    if (dam == 0)
      can_improve = false;
  }

  if (can_improve && i == 5)
    improve_skill(ch, SKILL_COMBO_ATTACK, 0);

  if (!HAS_HOLYPOWER(ch, LVL_GOD))
    GET_WAIT_STATE(ch) = 3 * PULSE_VIOLENCE;
}


ACMD(do_rescue)
{
  Character *vict, *tmp_ch;
  int percent, prob;

  one_argument(argument, arg);

  if (IS_NPC(ch) || !GET_SKILL_PRAC(ch, SKILL_RESCUE)
      || PLR_FLAGGED(ch, PLR_TRNS)) {
    ch_printf(ch, "Você não tem idéia de como fazer isso.\r\n");
    return;
  } else if ((vict = get_char_vis(ch, arg, NULL, FIND_CHAR_ROOM)) == NULL) {
    ch_printf(ch, "Quem você deseja resgatar?\r\n");
    return;
  } else if (IS_DEAD(ch)) {
    act("Você não pode ajudar $N, você está mort$r!",FALSE,ch,0,vict,TO_CHAR);
    return;
  } else if (IS_DEAD(vict)) {
    act("Como você pretende ajudar $N? $L já está mort$R!",FALSE, ch, 0, vict, TO_CHAR);
    return;
  } else if (vict == ch) {
    ch_printf(ch, "Fugir não seria melhor?\r\n");
    return;
  } else if (FIGHTING(ch) == vict) {
    ch_printf(ch, "Como você pretende resgatar alguém que você está tentando matar?\r\n");
    return;
  }

  LIST_FOR(IN_ROOM(ch)->people, tmp_ch, l_room)
    if (FIGHTING(tmp_ch) == vict)
      break;

  if (!tmp_ch) {
    act("Mas ninguém está lutando com $N!", FALSE, ch, 0, vict, TO_CHAR);
    return;
  }

  if (IS_PC_NOKILLER(ch) && IS_PC_NOKILLER(tmp_ch)) {
    act("Use 'murder' se você realmente deseja atacar $N.", FALSE, ch, 0, tmp_ch, TO_CHAR);
    return;
  }

  percent = number(1, 101);	/* 101% is a complete failure */
  prob = GET_SKILL_PRAC(ch, SKILL_RESCUE);

  if (percent > prob) {
    ch_printf(ch, "Você falhou no resgate!\r\n");
    return;
  }

  ch_printf(ch, "Banzai!  Ao resgate...\r\n");
  act("Você foi resgatado por $N! Você fica confuso...", FALSE, vict, 0, ch, TO_CHAR);
  act("$n heroicamente resgata $N!", FALSE, ch, 0, vict, TO_NOTVICT);

  if (FIGHTING(vict) == tmp_ch)
    stop_fighting(vict);
  if (FIGHTING(tmp_ch))
    stop_fighting(tmp_ch);
  if (FIGHTING(ch))
    stop_fighting(ch);

  set_fighting(ch, tmp_ch, SKILL_RESCUE);
  set_fighting(tmp_ch, ch, TYPE_UNDEFINED);

  if (!HAS_HOLYPOWER(ch, LVL_GOD))
    GET_WAIT_STATE(vict) += 2 * PULSE_VIOLENCE;
}


ACMD(do_kick)
{
  Character *vict;
  int percent, prob;

  one_argument(argument, arg);

  if (IS_NPC(ch) || !GET_SKILL_PRAC(ch, SKILL_KICK)) {
    ch_printf(ch, "Você não tem idéia de como fazer isso.\r\n");
    return;
  } else if ((vict = get_char_vis(ch, arg, NULL, FIND_CHAR_ROOM)) == NULL) {
    if (FIGHTING(ch)) {
      vict = FIGHTING(ch);
    } else {
      ch_printf(ch, "Chutar quem?\r\n");
      return;
    }
  } else if (vict == ch) {
    ch_printf(ch, "Chega de gracinhas hoje...\r\n");
    return;
  } else if (!can_fight(ch, vict))
    return;
  else if (IS_PC_NOKILLER(ch) && IS_PC_NOKILLER(vict)) {
    act("Use 'murder' se você realmente deseja atacar $N.", FALSE, ch, 0, vict, TO_CHAR);
    return;
  }

  /* 101% is a complete failure */
  percent = ((10 - (compute_armor_class(vict) / 10)) * 2) + number(1, 101);
  prob = GET_SKILL_PRAC(ch, SKILL_KICK);

  if (percent > prob) {
    damage(ch, vict, 0, SKILL_KICK);
  } else
    damage(ch, vict, GET_LEVEL(ch), SKILL_KICK);

  if (!HAS_HOLYPOWER(ch, LVL_GOD))
    GET_WAIT_STATE(ch) += PULSE_VIOLENCE * 3;
}
