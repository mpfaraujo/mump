/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: spells.c
 *  Usage: Implementation of "manual spells".  Circle 2.2 spell compat.
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */
/*
 * TODO: Translate.
 *       Fix signs áéí...
 */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "zone.h"
#include "room.h"
#include "mobile.h"
#include "object.h"

#include "spells.h"
#include "handler.h"
#include "db.h"
#include "constants.h"
#include "interpreter.h"
#include "spirits.h"
#include "informative.h"
#include "class.h"
#include "fight.h"

#define ROOM_DENY	ROOM_DEATH | ROOM_NOMAGIC | ROOM_TUNNEL | ROOM_PRIVATE | ROOM_HOUSE

/* External variables _______________________________________________________ */
extern int pk_allowed;

/* External function prototypes _____________________________________________ */
void weight_change_object(Object * obj, int weight);
int mag_savingthrow(Character * ch, int type, int modifier);

/* Functions ________________________________________________________________ */
ASPELL(spell_create_water)
{
  int water;

  if (ch == NULL || obj == NULL)
    return;

  if (GET_OBJ_TYPE(obj) == ITEM_DRINKCON) {
    if ((GET_OBJ_VAL(obj, 2) != LIQ_WATER) && (GET_OBJ_VAL(obj, 1) != 0)) {
      name_from_drinkcon(obj);
      GET_OBJ_VAL(obj, 2) = LIQ_SLIME;
      name_to_drinkcon(obj, LIQ_SLIME);
      act("Hum... alguma coisa deu errado em $p.", FALSE, ch, obj, 0, TO_CHAR);
    } else {
      water = MAX(GET_OBJ_VAL(obj, 0) - GET_OBJ_VAL(obj, 1), 0);
      if (water > 0) {
	if (GET_OBJ_VAL(obj, 1) >= 0)
	  name_from_drinkcon(obj);
	GET_OBJ_VAL(obj, 2) = LIQ_WATER;
	GET_OBJ_VAL(obj, 1) += water;
	name_to_drinkcon(obj, LIQ_WATER);
	weight_change_object(obj, water);
	act("$p foi enchido.", FALSE, ch, obj, 0, TO_CHAR);
      }
    }
  }
}


ASPELL(spell_create_nectar)
{
  int liq;

  if (ch == NULL || obj == NULL)
    return;

  if (GET_OBJ_TYPE(obj) == ITEM_DRINKCON) {
    if ((GET_OBJ_VAL(obj, 2) != LIQ_NECTAR) && (GET_OBJ_VAL(obj, 1) != 0)) {
      name_from_drinkcon(obj);
      GET_OBJ_VAL(obj, 2) = LIQ_BLOOD;
      name_to_drinkcon(obj, LIQ_BLOOD);
      act("Hum... alguma coisa deu errado em $p.", FALSE, ch, obj, 0, TO_CHAR);
    } else {
      liq = MAX(GET_OBJ_VAL(obj, 0) - GET_OBJ_VAL(obj, 1), 0);
      if (liq > 0) {
	if (GET_OBJ_VAL(obj, 1) >= 0)
	  name_from_drinkcon(obj);
	GET_OBJ_VAL(obj, 2) = LIQ_NECTAR;
	GET_OBJ_VAL(obj, 1) += liq;
	name_to_drinkcon(obj, LIQ_NECTAR);
	weight_change_object(obj, liq);
	act("As forças da natureza encheram $p.", FALSE, ch, obj, 0, TO_CHAR);

      }
    }
  }
}


ASPELL(spell_recall)
{
  Character *was_fighting = NULL;
  skill_t using_skill = TYPE_UNDEFINED;

  if (victim == NULL || IS_NPC(victim))
    return;

  if (ZONE_FLAGGED(IN_ROOM(victim)->zone, ZONE_NORECALL)) {
    ch_printf(victim, "Uma estranha força não lhe deixa sair daqui.\r\n");
    return;
  }

  if (FIGHTING(victim)) {
    was_fighting = FIGHTING(victim);
    using_skill = FIGHTSK(victim);
  }

  act("$n desaparece.", TRUE, victim, 0, 0, TO_ROOM);
  char_from_room(victim);
  char_to_room(victim, GET_HOME(ch)->start);
  act("$n aparece no meio da sala.", TRUE, victim, 0, 0, TO_ROOM);
  look_at_room(victim, 0);

  if (was_fighting)
    on_player_flee(victim, was_fighting, using_skill);
}


ASPELL(spell_raise_dead)
{
  Character *dead;
  level_t loglevel = LVL_GRIMM;

  if (ch == NULL)
    return;

  if (obj && (GET_OBJ_TYPE(obj) == ITEM_CORPSE)) {
    if (GET_OBJ_VAL(obj, 0) == 0) {			/* -- jr - 26/06/99 */
      send_to_char("Não é uma boa idéia trazer monstros devolta à vida.\r\n", ch);
      return;
    } else if (GET_OBJ_VAL(obj, 0) < 0) {		/* -- jr - 15/12/99 */
      send_to_char("Infelizmente, esta pessoa não pode mais ser ressucitada.\r\n", ch);
      return;
    }
    LIST_FOR(character_list, dead, l_global)
      if (IS_PC(dead) && (GET_IDNUM(dead) == GET_OBJ_VAL(obj, 0)))
        break;

    if (!dead)
      send_to_char("Você sente que esta pessoa não está mais entre nós...\r\n", ch);
    else if ALIVE(dead) {
      send_to_char("Você sente que esta pessoa já está viva em algum lugar...\r\n", ch);
      act("$p foi destruído pela magia!", TRUE, NULL, obj, NULL, TO_ROOM);
      destroy_object(obj);
    }
    else if (GET_CON(dead) < 4)
      send_to_char("Você sente que esta pessoa não pode mais ser ressucitada.\r\n", ch);
    else {
      Raise_online(dead, ch, obj, obj->in_room, 1);
      destroy_object(obj);

      /*
       * We need this because the spell can be cast by an NPC.
       */
      if (IS_PC(ch))
	loglevel = MAX(loglevel, GET_INVIS_LEV(ch));

      log(logNrm | logFile, loglevel,
	  "%s has taken back to live by %s (raise dead spell).",
	  GET_NAME(dead), GET_NAME(ch));
    }
  }
  else
    send_to_char("Esta magia deve ser lançada em um corpo.\r\n", ch);
}


ASPELL(spell_ressurect)
{
  Character *dead;
  Object *corpse;
  level_t loglevel = LVL_GRIMM;

  if (ch == NULL)
    return;

  if (obj && (GET_OBJ_TYPE(obj) == ITEM_CORPSE)) {
    if (GET_OBJ_VAL(obj, 0) == 0) {			/* -- jr - 26/06/99 */
      send_to_char("Não é uma boa idéia trazer monstros devolta a vida.\r\n", ch);
      return;
    } else if (GET_OBJ_VAL(obj, 0) < 0) {		/* -- jr - 15/12/99 */
      send_to_char("Infelizmente, esta pessoa não pode mais ser ressucitada.\r\n", ch);
      return;
    }
    LIST_FOR(character_list, dead, l_global)
      if (IS_PC(dead) && (GET_IDNUM(dead) == GET_OBJ_VAL(obj, 0)))
        break;

    if (!dead)
      send_to_char("Você sente que esta pessoa não está mais entre nós...\r\n", ch);
    else if ALIVE(dead) {
      send_to_char("Você sente que esta pessoa já está viva em algum lugar...\r\n", ch);
      act("$p foi destruído pela magia!", TRUE, NULL, obj, NULL, TO_ROOM);
      destroy_object(obj);
    }
    else {
      Raise_online(dead, ch, obj, obj->in_room, 1);
      destroy_object(obj);

      /*
       * We need this because the spell can be cast by an NPC.
       */
      if (IS_PC(ch))
	loglevel = MAX(loglevel, GET_INVIS_LEV(ch));

      log(logNrm | logFile, loglevel,
	  "%s has taken back to live by %s (ressurect spell).",
	  GET_NAME(dead), GET_NAME(ch));
    }
  }
  else if (victim) {
    if (IS_MOB(victim))
      send_to_char("Somente jogadores podem ser ressucitados.\r\n", ch);
    else if (ALIVE(victim)) {
      send_to_char("Você sente que esta pessoa já está viva...\r\n", ch);
    } else {
      LIST_FOR(object_list, corpse, l_global)
	if (GET_OBJ_TYPE(corpse) == ITEM_CORPSE &&
	    GET_OBJ_VAL(corpse, 0) == GET_IDNUM(victim))
	  break;

      Raise_online(victim, ch, corpse, GET_HOME(victim)->ressurect, 1);

      if (corpse)
	destroy_object(corpse);
      else {
	if (IS_PC(ch))
	  loglevel = MAX(LVL_CREATOR, GET_INVIS_LEV(ch));
	else
	  loglevel = LVL_CREATOR;

	log(logWarn | logBrf | logFile, loglevel,
	    "%s used ressurect on %s, but I couldn't find the corpse.",
	    GET_NAME(ch), GET_NAME(victim));
      }

      if (IS_PC(ch))
	loglevel = MAX(loglevel, GET_INVIS_LEV(ch));

      log(logNrm | logFile, loglevel,
	  "%s has taken back to live by %s (ressurect spell).",
	  GET_NAME(victim), GET_NAME(ch));
    }
  }
  else
    send_to_char("Esta magia deve ser lançada em um espírito ou em um corpo.\r\n", ch);
}


ASPELL(spell_armor)
{
  ChAffection *af, *next;
  int i, j;

  /* Spell order, from the weakiest to the strongest */
  int order[] = {
    SPELL_SKIN_LIKE_WOOD,
    SPELL_ARMOR,
    SPELL_SKIN_LIKE_ROCK,
    SPELL_SKIN_LIKE_STEEL,
    SPELL_IMPROVED_ARMOR,
    SPELL_SKIN_LIKE_DIAMOND,
    TYPE_UNDEFINED	/* Must be the last */
  };

  if (victim == NULL)
    return;

  for (i = 0; order[i] != TYPE_UNDEFINED && order[i] != spell; i++);

  if (order[i] == TYPE_UNDEFINED)
    return;

  for (af = victim->affected; af; af = next) {
    next = af->next;
    for (j = 0; j < i; j++)
      if (af->type == order[j]) {
	affect_remove(victim, af);
	break;
      }
  }
}


ASPELL(spell_teleport)
{
  Zone *zone;
  Room *room = NULL;
  int tries = 5, nrooms = 0, rn;

  if (victim == NULL || IS_NPC(victim))
    return;

  LIST_FOR(zones, zone, zone_list)
    LIST_FOR(zone->rooms, room, in_zone)
      nrooms++;

  while (tries-- > 0) {
    rn = number(1, nrooms);

    LIST_FOR(zones, zone, zone_list)
      LIST_FOR(zone->rooms, room, in_zone)
	if (--rn <= 0)
	  break;

    if (!room)
      break;	/* maybe some strange error */

    if (roomCheckEnter(victim, room) != RCE_OK || room->level)
      continue;
    if (ROOM_FLAGGED(room, ROOM_DENY))
      continue;
    if (ZONE_FLAGGED(room->zone, ZONE_CLOSED | ZONE_ISOLATED))
      continue;

    break;
  }

  if (!room || tries <= 0) {
    ch_printf(ch, "A magia falhou!\r\n");
    return;
  }

  act("$n desaparece.", FALSE, victim, 0, 0, TO_ROOM);
  char_from_room(victim);
  char_to_room(victim, room);
  act("$n aparece.", FALSE, victim, 0, 0, TO_ROOM);
  look_at_room(victim, false);
}

#define SUMMON_FAIL "Você falhou.\r\n"

ASPELL(spell_summon)
{
  if (ch == NULL || victim == NULL)
    return;

  if (GET_LEVEL(victim) > MIN(LVL_IMMORT - 1, level + 3)) {
    send_to_char(SUMMON_FAIL, ch);
    return;
  }

  if (FIGHTING(victim)) {
    act("Uma estranha força impede que $N seja trazid$R até você.",
	FALSE, ch, 0, victim, TO_CHAR);
    return;
  }

  if (MOB_FLAGGED(victim, MOB_AGGRESSIVE)) {
    act("Assim que as palavras saem de seus lábios e $N viaja\r\n"
        "através do tempo e do espaço para você, você percebe\r\n"
        "que $L é agressiv$R e irá lhe machucar, e sabiamente\r\n"
        "$R envia devolta.",
	FALSE, ch, 0, victim, TO_CHAR);
    return;
  }

  if (IS_PC(victim) && !PRF_FLAGGED(victim, PRF_SUMMONABLE) &&
    !PLR_FLAGGED(victim, PLR_KILLER) && !PLR_FLAGGED(victim, PLR_THIEF)) {
    ch_printf(victim, "%s tentou te convocar para: %s.\r\n"
	      "%s falhou porquê você está com a proteção ligada.\r\n"
	      "Digite NOSUMMON para permitir que outros jogadores lhe\r\n"
	      "convoquem para outros lugares.\r\n",
	      GET_NAME(ch), IN_ROOM(ch)->name,
	      GET_SEX(ch) == SEX_FEMALE ? "Ela" : "Ele");

    ch_printf(ch, "Você falhou porquê %s está com a proteção ligada.\r\n",
	      GET_NAME(victim));
    return;
  }

  if (MOB_FLAGGED(victim, MOB_NOSUMMON)
      || (MOB_FLAGGED(victim, MOB_STAY_ZONE)
	  && IN_ROOM(ch)->zone != IN_ROOM(victim)->zone)
      || (IS_NPC(victim) && mag_savingthrow(victim, SAVING_SPELL, 0))) {
    ch_printf(ch, SUMMON_FAIL);
    return;
  }

  /* -- jr - 25/09/99 * Zone flags use
   */
  if (ZONE_FLAGGED(IN_ROOM(ch)->zone, ZONE_NOSUMMON) ||
      ZONE_FLAGGED(IN_ROOM(victim)->zone, ZONE_NOSUMMON)) {
    act("Uma estranha força impede que você traga $N para cá.",
	FALSE, ch, NULL, victim, TO_CHAR);
    return;
  }

  act("$n desaparece repentinamente.", TRUE, victim, 0, 0, TO_ROOM);

  char_from_room(victim);
  char_to_room(victim, IN_ROOM(ch));

  act("$n aparece repentinamente.", TRUE, victim, 0, 0, TO_ROOM);
  act("$n lhe convocou!", FALSE, ch, 0, victim, TO_VICT);
  look_at_room(victim, 0);
}


ASPELL(spell_locate_object)
{
  Object *i;
  char name[MAX_INPUT_LENGTH];
  int j;

  if (ch == NULL || obj == NULL)
    return;

  /*
   * FIXME: This is broken.  The spell parser routines took the argument
   * the player gave to the spell and located an object with that keyword.
   * Since we're passed the object and not the keyword we can only guess
   * at what the player originally meant to search for. -gg
   */
  strcpy(name, firstname(GET_OBJ_NAME(obj)));
  j = level / 2;

  transl_name(name);
  LIST_FOR(object_list, i, l_global) {
    if (j <= 0)
      break;

    if (!isname(name, GET_OBJ_NAME(i)))
      continue;
    if (GET_OBJ_LEVEL(i) > GET_LEVEL(ch))
      continue;
    if (!CAN_SEE_OBJ(ch, i))
      continue;

    if (i->carried_by)
      sprintf(buf, "%s is being %s by %s.\r\n",
	      GET_OBJ_NAME(i), i->worn_on == INVENTORY ? "carried" : "worn",
	      PERS(i->carried_by, ch));
    else if (i->in_room) {
      if (GET_ROOM_LEVEL(i->in_room) > GET_LEVEL(ch))
	continue;
      sprintf(buf, "%s is in %s.\r\n",
	      GET_OBJ_NAME(i), i->in_room->name);
    } else if (i->in_obj)
      sprintf(buf, "%s is in %s.\r\n",
	      GET_OBJ_NAME(i), GET_OBJ_NAME(i->in_obj));
    else
      continue;

    CAP(buf);
    send_to_char(buf, ch);
    j--;
  }

  if (j == level / 2)
    send_to_char("You sense nothing.\r\n", ch);
}


ASPELL(spell_charm)
{
  ChAffection af;

  if (victim == NULL || ch == NULL)
    return;

  if (victim == ch)
    send_to_char("You like yourself even better!\r\n", ch);
  else if (!IS_NPC(victim) && !PRF_FLAGGED(victim, PRF_SUMMONABLE))
    send_to_char("You fail because SUMMON protection is on!\r\n", ch);
  else if (AFF_FLAGGED(victim, AFF_SANCTUARY))
    send_to_char("Your victim is protected by sanctuary!\r\n", ch);
  else if (MOB_FLAGGED(victim, MOB_NOCHARM))
    send_to_char("Your victim resists!\r\n", ch);
  else if (AFF_FLAGGED(ch, AFF_CHARM))
    send_to_char("You can't have any followers of your own!\r\n", ch);
  else if (AFF_FLAGGED(victim, AFF_CHARM) || level < GET_LEVEL(victim))
    send_to_char("You fail.\r\n", ch);
  /* player charming another player - no legal reason for this */
  else if (!pk_allowed && !IS_NPC(victim))
    send_to_char("You fail - shouldn't be doing it anyway.\r\n", ch);
  else if (circle_follow(victim, ch))
    send_to_char("Sorry, following in circles can not be allowed.\r\n", ch);
  else if (mag_savingthrow(victim, SAVING_PARA, 0))
    send_to_char("Your victim resists!\r\n", ch);
  else {
    if (victim->master)
      stop_follower(victim);

    add_follower(victim, ch);

    af.type = SPELL_CHARM;

    if (GET_INT(victim))
      af.duration = 24 * 18 / GET_INT(victim);
    else
      af.duration = 24 * 18;

    af.modifier = 0;
    af.location = 0;
    CLRALL(af.bitvector);
    SET(af.bitvector, AFF_CHARM);
    affect_to_char(victim, &af);

    act("Isn't $n just such a nice fellow?", FALSE, ch, 0, victim, TO_VICT);
    if (IS_NPC(victim)) {
      REMOVE_BIT(MOB_FLAGS(victim), MOB_AGGRESSIVE);
      REMOVE_BIT(MOB_FLAGS(victim), MOB_SPEC);
    }
  }
}


ASPELL(spell_vamp_touch)
{
  int victim_ac, calc_thaco, diceroll, dam, rdam;

  if (ch == NULL || victim == NULL)
    return;

  calc_thaco = compute_thaco(ch);
  victim_ac = compute_armor_class(victim) / 10;
  diceroll = number(1, 20);

  /* decide whether this is a hit or a miss */
  if ((((diceroll < 20) && AWAKE(victim)) &&
       ((diceroll == 1) || ((calc_thaco - diceroll) > victim_ac)))) {
    damage(ch, victim, 0, SPELL_VAMP_TOUCH);
    return;
  }

  /* okay, we know the guy has been hit.  now calculate damage. */
  dam = dice(8, 8) + ((GET_LEVEL(ch) - 22) / 4);
  rdam = damage(ch, victim, dam, SPELL_VAMP_TOUCH);

  if (rdam > 0)
    GET_HIT(ch) += rdam;
  else if (rdam < 0)
    GET_HIT(ch) += (dam / 2);

  GET_HIT(ch) = MIN(GET_HIT(ch), GET_MAX_HIT(ch));
}


ASPELL(spell_identify)
{
  int i;
  int found;

  if (ch == NULL)
    return;

  if (obj) {
    send_to_char("Voce se sente informado:\r\n", ch);
    sprintf(buf, "Objeto '%s', Tipo: ", GET_OBJ_NAME(obj));
    sprinttype(GET_OBJ_TYPE(obj), item_types, buf2);
    strcat(buf, buf2);
    strcat(buf, "\r\n");
    send_to_char(buf, ch);

    if (OBJ_AFFECT(obj)) {
      send_to_char("Este item lhe dara' as seguintes habilidades:  ", ch);
      sprintbit_x(OBJ_AFFECT(obj), AFF_BITVECTOR_SZ, affected_bits, buf);
      strcat(buf, "\r\n");
      send_to_char(buf, ch);
    }
    send_to_char("Item e': ", ch);
    sprintbit(OBJ_FLAGS(obj), extra_bits, buf);
    strcat(buf, "\r\n");
    send_to_char(buf, ch);

    /* -- jr - 23/06/99 */
    sprintf(buf, "Peso: %d, Valor: %d, Nivel: %d\r\n",
	    GET_OBJ_WEIGHT(obj), GET_OBJ_COST(obj), GET_OBJ_LEVEL(obj));
    send_to_char(buf, ch);

    switch (GET_OBJ_TYPE(obj)) {
    case ITEM_SCROLL:
    case ITEM_POTION:
      sprintf(buf, "Este %s lanca: ", item_types[(int) GET_OBJ_TYPE(obj)]);

      if (GET_OBJ_VAL(obj, 1) >= 1)
	sprintf(END_OF(buf), " %s", skill_name(GET_OBJ_VAL(obj, 1)));
      if (GET_OBJ_VAL(obj, 2) >= 1)
        sprintf(END_OF(buf), ", %s", skill_name(GET_OBJ_VAL(obj, 2)));
      if (GET_OBJ_VAL(obj, 3) >= 1)
        sprintf(END_OF(buf), ", %s", skill_name(GET_OBJ_VAL(obj, 3)));
      sprintf(buf, "%s\r\n", buf);
      send_to_char(buf, ch);
      break;
    case ITEM_WAND:
    case ITEM_STAFF:
      sprintf(buf, "Este %s lança: ", item_types[(int) GET_OBJ_TYPE(obj)]);
      sprintf(END_OF(buf), " %s\r\n", skill_name(GET_OBJ_VAL(obj, 3)));
      sprintf(END_OF(buf), "Tem %d cargas maxima%s e %d restantes.\r\n",
	      GET_OBJ_VAL(obj, 1), GET_OBJ_VAL(obj, 1) == 1 ? "" : "s",
	      GET_OBJ_VAL(obj, 2));
      send_to_char(buf, ch);
      break;
    case ITEM_WEAPON:
      sprintf(buf, "Dado de dano é '%dD%d'", GET_OBJ_VAL(obj, 1),
	      GET_OBJ_VAL(obj, 2));
      sprintf(END_OF(buf), " para um dano médio por round de %.1f.\r\n",
	      (((GET_OBJ_VAL(obj, 2) + 1) / 2.0) * GET_OBJ_VAL(obj, 1)));
      send_to_char(buf, ch);
      break;
    case ITEM_ARMOR:
      sprintf(buf, "AC-aplicado é %d\r\n", GET_OBJ_VAL(obj, 0));
      send_to_char(buf, ch);
      break;
    case ITEM_PORTAL:
      {
	Room *room = get_room_by_vnum(GET_OBJ_VAL(obj, 0));

	if (room)
	  ch_printf(ch, "O outro lado deste portal está em %s\r\n", room->name);
	else
	  ch_printf(ch, "Esse portal não leva a lugar algum!\r\n");
      }
      break;
    }

    found = FALSE;
    for (i = 0; i < MAX_OBJ_AFFECT; i++) {
      if (OBJ_APPLY(obj, i).location != APPLY_NONE) {
	if (!found) {
	  send_to_char("Pode afetar voce:\r\n", ch);
	  found = TRUE;
	}
	sprinttype(OBJ_APPLY(obj, i).location, apply_types, buf2);
	sprintf(buf, "   Afeta: %s por %d\r\n", buf2, OBJ_APPLY(obj, i).modifier);
	send_to_char(buf, ch);
      }
    }
  } else if (victim) {		/* victim */
    sprintf(buf, "Nome: %s\r\n", GET_NAME(victim));
    send_to_char(buf, ch);
    if (IS_PC(victim)) {
      sprintf(buf, "%s tem %d anos, %d meses, %d dias e %d horas de vida.\r\n",
	      GET_NAME(victim), age(victim)->year, age(victim)->month,
	      age(victim)->day, age(victim)->hours);
      send_to_char(buf, ch);
    }
    sprintf(buf, "Mede %d cm, Pesa %d libras\r\n",
	    GET_HEIGHT(victim), GET_WEIGHT(victim));
    sprintf(END_OF(buf), "Nivel: %d, Hits: %d, Mana: %d\r\n",
	    GET_LEVEL(victim), GET_HIT(victim), GET_MANA(victim));
    sprintf(END_OF(buf), "AC: %d, Hitroll: %d, Damroll: %d\r\n",
	    compute_armor_class(victim), GET_HITROLL(victim), GET_DAMROLL(victim));
    sprintf(END_OF(buf), "Str: %d/%d, Int: %d, Wis: %d, Dex: %d, Con: %d, Cha: %d\r\n",
	    GET_STR(victim), GET_ADD(victim), GET_INT(victim), GET_WIS(victim),
	    GET_DEX(victim), GET_CON(victim), GET_CHA(victim));
    send_to_char(buf, ch);
  }
}


/*
 * Cannot use this spell on an equipped object or it will mess up the
 * wielding character's hit/dam totals.
 */
ASPELL(spell_enchant_weapon)
{
  int i, HIT_AP = 0, DAM_AP = 0;
  int hit_aff = 0, dam_aff = 0, lvl = 0;

  if (ch == NULL || obj == NULL)
    return;

  /* Either already enchanted or not a weapon. */
  if (GET_OBJ_TYPE(obj) != ITEM_WEAPON || OBJ_FLAGGED(obj, ITEM_MAGIC))
    return;

  if (level < 36)       { hit_aff = 1;  dam_aff = 1;  lvl = 0;  }
  else if (level < 38)  { hit_aff = 2;  dam_aff = 1;  lvl = 5;  }
  else if (level < 41)  { hit_aff = 2;  dam_aff = 2;  lvl = 10; }
  else if (level < 45)  { hit_aff = 3;  dam_aff = 2;  lvl = 10; }
  else if (level < 50)  { hit_aff = 3;  dam_aff = 3;  lvl = 15; }
  else if (level < 55)  { hit_aff = 4;  dam_aff = 3;  lvl = 20; }
  else if (level < 60)  { hit_aff = 4;  dam_aff = 4;  lvl = 30; }
  else if (level < 65)  { hit_aff = 5;  dam_aff = 4;  lvl = 40; }
  else                  { hit_aff = 5;  dam_aff = 5;  lvl = 50; }

  for (i = 0; i < MAX_OBJ_AFFECT; i++) {

    if (OBJ_APPLY(obj, i).location == APPLY_HITROLL) {
       OBJ_APPLY(obj, i).modifier += hit_aff;
       HIT_AP = TRUE;
    } else if (OBJ_APPLY(obj, i).location == APPLY_DAMROLL) {
       OBJ_APPLY(obj, i).modifier += dam_aff;
       DAM_AP = TRUE;
    } else if (OBJ_APPLY(obj, i).location == APPLY_NONE) {
      if (!HIT_AP) {
	OBJ_APPLY(obj, i).location = APPLY_HITROLL;
	OBJ_APPLY(obj, i).modifier = hit_aff;
	HIT_AP = TRUE;
      } else if (!DAM_AP) {
	OBJ_APPLY(obj, i).location = APPLY_DAMROLL;
	OBJ_APPLY(obj, i).modifier = dam_aff;
	DAM_AP = TRUE;
      }
    }
  }

  SET_BIT(OBJ_FLAGS(obj), ITEM_MAGIC);
  GET_OBJ_LEVEL(obj) = MAX(lvl, GET_OBJ_LEVEL(obj));

  if (IS_GOOD(ch)) {
    SET_BIT(OBJ_FLAGS(obj), ITEM_ANTI_EVIL);
    act("$p brilha azul.", FALSE, ch, obj, 0, TO_CHAR);
  } else if (IS_EVIL(ch)) {
    SET_BIT(OBJ_FLAGS(obj), ITEM_ANTI_GOOD);
    act("$p brilha vermelho.", FALSE, ch, obj, 0, TO_CHAR);
  } else
    act("$p brilha amarelo.", FALSE, ch, obj, 0, TO_CHAR);
}


ASPELL(spell_detect_poison)
{
  if (ch == NULL)
    return;

  if (victim) {
    if (victim == ch) {
      if (AFF_FLAGGED(victim, AFF_POISON))
        send_to_char("You can sense poison in your blood.\r\n", ch);
      else
        send_to_char("You feel healthy.\r\n", ch);
    } else {
      if (AFF_FLAGGED(victim, AFF_POISON))
        act("You sense that $E is poisoned.", FALSE, ch, 0, victim, TO_CHAR);
      else
        act("You sense that $E is healthy.", FALSE, ch, 0, victim, TO_CHAR);
    }
  }

  if (obj) {
    switch (GET_OBJ_TYPE(obj)) {
    case ITEM_DRINKCON:
    case ITEM_FOUNTAIN:
    case ITEM_FOOD:
      if (GET_OBJ_VAL(obj, 3))
	act("You sense that $p has been contaminated.",FALSE,ch,obj,0,TO_CHAR);
      else
	act("You sense that $p is safe for consumption.", FALSE, ch, obj, 0,
	    TO_CHAR);
      break;
    default:
      send_to_char("You sense that it should not be consumed.\r\n", ch);
    }
  }
}


ASPELL(spell_youth)
{
  if (victim == NULL)
    return;

  if (IS_NPC(victim) || GET_AGE(victim) < 25)
    send_to_char("You fell no special effect...\r\n", ch);
  else {
    PLAYER(victim)->time.birth += 5 * SECS_PER_MUD_YEAR;
    send_to_char("You fell younger!\r\n", victim);
    act("$n looks younger now.", TRUE, victim, 0, 0, TO_ROOM);
  }
}


ASPELL(spell_ventriloquate)
{
}


ASPELL(spell_portal)
{
  Object *portal;

  if (ch == NULL || victim == NULL)
    return;

  if (level < 1 || level > LVL_IMPL) {
    core_dump();
    return;
  }

  if (!IN_ROOM(ch) || !IN_ROOM(victim))
    ch_printf(ch, "A magia falhou.\r\n");
  else if (IN_ROOM(ch)->level || ROOM_FLAGGED(IN_ROOM(ch), ROOM_DENY))
    ch_printf(ch, "A magia de Eldritch lhe obstrui.\r\n");
  else if (IN_ROOM(victim)->level || ROOM_FLAGGED(IN_ROOM(victim), ROOM_DENY))
    ch_printf(ch, "Seu destino está protegido contra a sua magia.\r\n");
  else if (MOB_FLAGGED(victim, MOB_NOSUMMON)
	   || (IS_PC(victim) && !PRF_FLAGGED(victim, PRF_SUMMONABLE)))
    ch_printf(ch, "Seu destino está protegido contra a sua magia.\r\n");
  else if ((ZONE_FLAGGED(IN_ROOM(ch)->zone, ZONE_ISOLATED) ||
	    ZONE_FLAGGED(IN_ROOM(victim)->zone, ZONE_ISOLATED)) &&
	   (IN_ROOM(ch)->zone != IN_ROOM(victim)->zone))
    ch_printf(ch, "Sua magia não tem forças para chegar ao destino.\r\n");
  else if (ZONE_FLAGGED(IN_ROOM(ch)->zone, ZONE_CLOSED) ||
	   ZONE_FLAGGED(IN_ROOM(victim)->zone, ZONE_CLOSED))
    ch_printf(ch, "Uma estranha força lhe impede de abrir o portal.\r\n");
  else {
    Room *srcroom = IN_ROOM(ch);
    Room *dstroom = IN_ROOM(victim);
    int ptimer = level / 20;
    int plevel = level - 5;

    switch (number(0, 9)) {
      case 0:
      case 1:
      {
	Zone *zone = dstroom->zone;
	int tries = 5, nrooms = 0, rn;

	LIST_FOR(zone->rooms, dstroom, in_zone)
	  nrooms++;

	while (tries-- > 0) {
	  rn = number(1, nrooms);

	  LIST_FOR(zone->rooms, dstroom, in_zone)
	    if (--rn <= 0)
	      break;

	  if (!dstroom)
	    break;	/* maybe some strange error */

	  if (roomCheckEnter(victim, dstroom) != RCE_OK || dstroom->level)
	    continue;
	  if (ROOM_FLAGGED(dstroom, ROOM_DENY))
	    continue;
	  if (ZONE_FLAGGED(dstroom->zone, ZONE_CLOSED | ZONE_ISOLATED))
	    continue;

	  break;
	}

	if (!dstroom || tries <= 0)
	  dstroom = IN_ROOM(victim);
      }

	break;
    }

    portal = create_portal(MAGIC_PORTAL, srcroom, dstroom, ptimer, plevel);
    if (!portal) {
      ch_printf(ch, "Não foi possível criar o portal.\r\n");
      return;
    }

    act("$p aparece do nada!", FALSE, NULL, portal, NULL, TO_ROOM);

    portal = create_portal(MAGIC_PORTAL, dstroom, srcroom, ptimer, plevel);
    if (!portal)
      return;

    act("$p aparece do nada!", FALSE, victim, portal, NULL, TO_ROOM);
    act("$p aparece diante de você!", FALSE, victim, portal, NULL, TO_CHAR);
  }
}


/* -- mp - Oct 30, 2001 */
ASPELL(spell_fury_air)
{
  if (ch == NULL || victim == NULL)
    return;

  if (MOB_FLAGGED(victim, MOB_NOBASH)) {
    act("O forte vento parece não abalar $N.", FALSE, ch, NULL, victim, TO_CHAR);
    return;
  }

  if (GET_POS(victim) < POS_SITTING) {
    act("A magia parece ser inútil nessas condições.", FALSE, ch, NULL, victim, TO_CHAR);
    return;
  }

  if (GET_POS(victim) == POS_SITTING) {
    act("Um vento forte levanta $N.", FALSE, ch, NULL, victim, TO_CHAR);
    GET_POS(victim) = POS_STANDING;
    return;
  }

  if (damage(ch, victim, 2, SPELL_FURY_OF_AIR) > 0) {
    if (!HAS_HOLYPOWER(victim, LVL_GOD))
      GET_WAIT_STATE(victim) += 2 * PULSE_VIOLENCE;
    if (IN_ROOM(ch) == IN_ROOM(victim))
      GET_POS(victim) = POS_SITTING;
  }

  if (!HAS_HOLYPOWER(ch, LVL_GOD))
    GET_WAIT_STATE(ch) += 2 * PULSE_VIOLENCE;
}
