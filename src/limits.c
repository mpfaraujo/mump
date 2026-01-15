/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: limits.c
 *  Usage: limits & gain funcs for HMV, exp, hunger/thirst, idle time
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
#include "house.h"

#include "spells.h"
#include "db.h"
#include "handler.h"
#include "fight.h"
#include "interpreter.h"
#include "spirits.h"
#include "class.h"

/* External variables _______________________________________________________ */
extern int idle_rent_time;
extern int idle_max_level;
extern int idle_void;
extern int free_rent;

/* Local function prototypes ________________________________________________ */
int graf(int age, int p0, int p1, int p2, int p3, int p4, int p5, int p6);

/* External function prototypes _____________________________________________ */
void Crash_rentsave(Character *ch, int cost);

/* Functions ________________________________________________________________ */
/*
 * When age < 15 return the value p0
 * When age in 15..29 calculate the line between p1 & p2
 * When age in 30..44 calculate the line between p2 & p3
 * When age in 45..59 calculate the line between p3 & p4
 * When age in 60..79 calculate the line between p4 & p5
 * When age >= 80 return the value p6
 */
int graf(int age, int p0, int p1, int p2, int p3, int p4, int p5, int p6)
{

  if (age < 15)
    return (p0);		/* < 15   */
  else if (age <= 29)
    return (int) (p1 + (((age - 15) * (p2 - p1)) / 15));	/* 15..29 */
  else if (age <= 44)
    return (int) (p2 + (((age - 30) * (p3 - p2)) / 15));	/* 30..44 */
  else if (age <= 59)
    return (int) (p3 + (((age - 45) * (p4 - p3)) / 15));	/* 45..59 */
  else if (age <= 79)
    return (int) (p4 + (((age - 60) * (p5 - p4)) / 20));	/* 60..79 */
  else
    return (p6);		/* >= 80 */
}


/*
 * The hit_limit, mana_limit, and move_limit functions are gone.  They
 * added an unnecessary level of complexity to the internal structure,
 * weren't particularly useful, and led to some annoying bugs.  From the
 * players' point of view, the only difference the removal of these
 * functions will make is that a character's age will now only affect
 * the HMV gain per tick, and _not_ the HMV maximums.
 */

/* manapoint gain pr. game hour */
int mana_gain(Character * ch)
{
  int gain;

  if (IS_NPC(ch)) {	/* For mobiles */
    gain = GET_LEVEL(ch);
  } else {		/* For players */
    if (IS_DEAD(ch) || PLR_FLAGGED(ch, PLR_FROZEN))
      return (0);

    gain = graf(age(ch)->year, 4, 8, 12, 16, 12, 10, 8);

    /* Condition calculations	*/
    if ((GET_COND(ch, FULL) == 0) || (GET_COND(ch, THIRST) == 0))
      gain /= 4;

    /* Class/Level calculations */
    if (IS_MAGIC_USER(ch) || WAS_MAGIC_USER(ch))
      gain *= 3;
    else if (IS_DRUID(ch) || WAS_DRUID(ch))
      gain *= 2.5;
    else if (IS_CLERIC(ch) || WAS_CLERIC(ch))
      gain *= 2;

    /* Position calculations    */
    switch (GET_POS(ch)) {
      case POS_MEDITATING:
	gain *= 3;
	break;
      case POS_SLEEPING:
	gain *= 2;
	break;
      case POS_RESTING:
	gain += (gain / 2);	/* Divide by 2 */
	break;
      case POS_SITTING:
	gain += (gain / 4);	/* Divide by 4 */
	break;
    }

    /* Skill/Spell calculations */

    /* Room calculations */
    if (IN_ROOM(ch))
      if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_FROZEN))
	gain = 0;
  }

  if (AFF_FLAGGED(ch, AFF_POISON))
    gain /= 4;

  return (gain);
}


/* Hitpoint gain pr. game hour */
int hit_gain(Character * ch)
{
  int gain;

  if (IS_NPC(ch)) {	/* For mobiles */
    gain = GET_LEVEL(ch);
  } else {		/* For players */
    if (IS_DEAD(ch) || PLR_FLAGGED(ch, PLR_FROZEN))
      return (0);

    gain = graf(age(ch)->year, 8, 12, 20, 32, 16, 10, 4);

    /* Condition calculations	*/
    if ((GET_COND(ch, FULL) == 0) || (GET_COND(ch, THIRST) == 0))
      gain = 0;

    /* Class/Level calculations */
    if (IS_MAGIC_USER(ch) || IS_CLERIC(ch))
      gain /= 2;

    gain += (gain * (GET_MAX_HIT(ch) / 250) / 3);
    gain += MAX(0, (GET_CON(ch) - 10) / 2);

    /* Skill/Spell calculations */

    /* Position calculations */
    switch (GET_POS(ch)) {
      case POS_MEDITATING:
	gain = 0;
	break;
      case POS_SLEEPING:
	gain += (gain / 2);	/* Divide by 2 */
	break;
      case POS_RESTING:
	gain += (gain / 4);	/* Divide by 4 */
	break;
      case POS_SITTING:
	gain += (gain / 8);	/* Divide by 8 */
	break;
    }

    /* Room calculations */
    if (IN_ROOM(ch)) {
      if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_FROZEN) && GET_HIT(ch) > 0) {
	gain = 0;
      } else if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_HEAL)) {
	if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_PEACEFUL))
	  gain += (gain * 0.75);
	else
	  gain += (gain * 0.5);
      }
    }
  }

  if (AFF_FLAGGED(ch, AFF_POISON))
    gain /= 4;

  return (gain);
}


/* move gain pr. game hour */
int move_gain(Character * ch)
{
  int gain;

  if (IS_NPC(ch)) {	/* For mobiles */
    gain = GET_LEVEL(ch);
  } else {		/* For players */
    if (IS_DEAD(ch) || PLR_FLAGGED(ch, PLR_FROZEN))
      return (0);

    gain = graf(age(ch)->year, 16, 20, 24, 20, 16, 12, 10);

    /* Condition calculations	*/
    if ((GET_COND(ch, FULL) == 0) || (GET_COND(ch, THIRST) == 0))
      gain /= 4;

    /* Class/Level calculations */
    gain += (GET_CON(ch) - 10) / 2;

    /* Position calculations    */
    switch (GET_POS(ch)) {
      case POS_MEDITATING:
	gain = 0;
	break;
      case POS_SLEEPING:
	gain += (gain / 2);	/* Divide by 2 */
	break;
      case POS_RESTING:
	gain += (gain / 4);	/* Divide by 4 */
	break;
      case POS_SITTING:
	gain += (gain / 8);	/* Divide by 8 */
	break;
    }

    /* Skill/Spell calculations */

    /* Room calculations */
    if (IN_ROOM(ch))
      if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_FROZEN) && GET_MOVE(ch) > 0)
        gain = 0;
  }

  if (AFF_FLAGGED(ch, AFF_POISON))
    gain /= 4;

  return (gain);
}



void set_title(Character * ch, char *title)
{
  if (GET_TITLE(ch) != NULL)
    free(GET_TITLE(ch));

  if (title == NULL) {
    if (GET_SEX(ch) == SEX_FEMALE)
      GET_TITLE(ch) = strdup(title_female(GET_CLASS(ch), GET_LEVEL(ch)));
    else
      GET_TITLE(ch) = strdup(title_male(GET_CLASS(ch), GET_LEVEL(ch)));
  } else {
    if (strlen(title) > MAX_TITLE_LENGTH)
      title[MAX_TITLE_LENGTH] = '\0';

    GET_TITLE(ch) = strdup(title);
  }
}


void check_autowiz(Character * ch)
{
  if (GET_LEVEL(ch) >= LVL_IMMORT)
    build_immlists();
}


void gain_exp(Character * ch, int gain)
{
  level_t top_level, num_levels = 0;

  if (IS_PC(ch) &&
      ((GET_LEVEL(ch) < 1 || GET_LEVEL(ch) >= LVL_GRIMM ||
	PLR_FLAGGED(ch, PLR_TRNS))))
    return;

  if (IS_NPC(ch)) {
    GET_EXP(ch) += gain;
    return;
  }

  if (gain > 0) {
    GET_EXP(ch) += gain;

    if (GET_LEVEL(ch) < LVL_IMMORT)
      top_level = LVL_IMMORT - 1;
    else
      top_level = LVL_GRIMM;

    while (GET_LEVEL(ch) < top_level &&
	   GET_EXP(ch) >= level_exp(GET_CLASS(ch), GET_LEVEL(ch) + 1)) {
      GET_LEVEL(ch) += 1;
      num_levels++;
      advance_level(ch);
    }

    if (GET_LEVEL(ch) == top_level && GET_LEVEL(ch) != LVL_GRIMM &&
	GET_EXP(ch) >= level_exp(GET_CLASS(ch), GET_LEVEL(ch) + 1))
      transcend(ch);

    if (num_levels == 0)
      return;

    log(logBrf | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(ch)),
	"(Lvl) %s advanced %d level%s to level %d.", GET_NAME(ch),
	num_levels, num_levels == 1 ? "" : "s", GET_LEVEL(ch));

    if (ch->desc && STATE(ch->desc) == CON_PLAYING) {
      if (num_levels == 1)
	ch_printf(ch, "\a\a&+WVocê aumentou um nível!&+n\r\n");
      else
	ch_printf(ch, "\a\a&+WVocê aumentou %d níveis!&+n\r\n", num_levels);
    }

    set_title(ch, NULL);
    check_autowiz(ch);
  } else if (gain < 0) {
    exp_t loss = -gain;
    if (loss > GET_EXP(ch))
      GET_EXP(ch) = 0;
    else
      GET_EXP(ch) -= loss;
  }
}


void gain_exp_regardless(Character * ch, int gain)
{
  level_t num_levels = 0;

  if (gain > 0)
    GET_EXP(ch) += gain;
  else {
    exp_t loss = -gain;
    if (loss > GET_EXP(ch))
      GET_EXP(ch) = 0;
    else
      GET_EXP(ch) -= loss;
  }

  if (IS_NPC(ch))
    return;

  while (GET_LEVEL(ch) < LVL_IMPL &&
	 GET_EXP(ch) >= level_exp(GET_CLASS(ch), GET_LEVEL(ch) + 1)) {
    GET_LEVEL(ch) += 1;
    num_levels++;
    advance_level(ch);
  }

  if (num_levels == 0)
    return;

  log(logBrf | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(ch)),
      "(Lvl) %s advanced %d level%s to level %d.", GET_NAME(ch),
      num_levels, num_levels == 1 ? "" : "s", GET_LEVEL(ch));

  if (ch->desc && STATE(ch->desc) == CON_PLAYING) {
    if (num_levels == 1)
      ch_printf(ch, "\a\a&+WVocê aumentou um nível!&+n\r\n");
    else
      ch_printf(ch, "\a\a&+WVocê aumentou %d níveis!&+n\r\n", num_levels);
  }

  set_title(ch, NULL);
  check_autowiz(ch);
}


void gain_condition(Character * ch, int condition, int value)
{
  bool intoxicated;

  if (IS_NPC(ch) || GET_COND(ch, condition) == -1)	/* No change */
    return;

  if (GET_LEVEL(ch) >= LVL_IMMORT) {
    GET_COND(ch, condition) = -1;
    return;
  }

  if (IN_ROOM(ch) && ROOM_FLAGGED(IN_ROOM(ch), ROOM_FROZEN))
    return;

  if (PLR_FLAGGED(ch, PLR_FROZEN))
    return;

  intoxicated = (GET_COND(ch, DRUNK) > 0);

  GET_COND(ch, condition) += value;

  GET_COND(ch, condition) = RANGE(GET_COND(ch, condition), 0, 24);

  if ((GET_COND(ch, condition) > 1) || (ch->desc && ch->desc->editor))
    return;
  else if (GET_COND(ch, condition) == 1)
    switch (condition) {
      case FULL:
	ch_printf(ch, "Você está começando a ter fome.\r\n");
	return;
      case THIRST:
	ch_printf(ch, "Você está começando a ter sede.\r\n");
	return;
    }
  else
    switch (condition) {
      case FULL:
	ch_printf(ch, "Você está com fome.\r\n");
	return;
      case THIRST:
	ch_printf(ch, "Você está com sede.\r\n");
	return;
      case DRUNK:
	if (intoxicated)
	  ch_printf(ch, "Agora você está sóbrio.\r\n");
	return;
    }
}


void check_idling(Character * ch)
{
  if (++(ch->specials.timer) > idle_void) {
    if (!GET_WAS_IN(ch) && IN_ROOM(ch)
	&& !PLR_FLAGGED(ch, PLR_DEAD | PLR_FROZEN | PLR_JAILED)) {
      GET_WAS_IN(ch) = IN_ROOM(ch);
      if (FIGHTING(ch)) {
	stop_fighting(FIGHTING(ch));
	stop_fighting(ch);
      }
      act("$n desaparece no vazio.", TRUE, ch, 0, 0, TO_ROOM);
      ch_printf(ch, "Você esteve ocioso e caiu em um vazio.\r\n");
      save_char(ch);
      Crash_crashsave(ch);
      char_from_room(ch);
      char_to_room(ch, r_limbo);
    } else if (ch->specials.timer > idle_rent_time) {
      if (IN_ROOM(ch))
	char_from_room(ch);
      char_to_room(ch, r_store_room);
      if (ch->desc) {
	wtmp_logout(ch, wtmpIdleout);
	STATE(ch->desc) = CON_DISCONNECT;
	/*
	 * For the 'if (d->character)' test in close_socket().
	 * -gg 3/1/98 (Happy anniversary.)
	 */
	ch->desc->character = NULL;
        ch->desc = NULL;
      }
      if (free_rent)
	Crash_rentsave(ch, 0);
      else
	Crash_idlesave(ch);
      log(logNrm | logFile, LVL_GOD,
	  "%s force-rented and extracted (idle).", GET_NAME(ch));
      extract_char(ch);
    }
  }
}



/* Update PCs, NPCs, and objects */
/* -- jr - 26/06/99 * Change corpse handling
 * -- jr - 24/09/99 * Portal vanishing
 */
void point_update(void)
{
  Character *i, *next_char;
  Object *j, *next_thing, *jj, *next_thing2;

  /* characters */
  LIST_FOR_SECURE(character_list, i, next_char, l_global) {
    gain_condition(i, FULL, -1);
    gain_condition(i, DRUNK, -1);
    gain_condition(i, THIRST, -1);

    if (GET_POS(i) >= POS_STUNNED) {
      GET_HIT(i) = MIN(GET_HIT(i) + hit_gain(i), GET_MAX_HIT(i));
      GET_MANA(i) = MIN(GET_MANA(i) + mana_gain(i), GET_MAX_MANA(i));
      GET_MOVE(i) = MIN(GET_MOVE(i) + move_gain(i), GET_MAX_MOVE(i));

      if (AFF_FLAGGED(i, AFF_POISON))
	if (damage(i, i, 2, SPELL_POISON) < 0)
	  continue;

      if (AFF_FLAGGED(i, AFF_STINGING))		/* -- mp */
	if (damage(i, i, 5, SPELL_STINGING_SWARM) < 0)
	  continue;

      if (IS_PC(i)
	  && !ROOM_FLAGGED(IN_ROOM(i), ROOM_FROZEN)
	  && !PLR_FLAGGED(i, PLR_FROZEN)) {
	if (GET_COND(i, FULL) == 0)
	  if (damage(i, i, RANGE(GET_HIT(i) / 10, 2, 25), TYPE_HUNGRY) < 0)
	    continue;
	if (GET_COND(i, THIRST) == 0)
	  if (damage(i, i, RANGE(GET_HIT(i) / 10, 2, 18), TYPE_THIRSTY) < 0)
	    continue;
      }

      if (GET_POS(i) <= POS_STUNNED)
	update_pos(i);
    } else if (GET_POS(i) == POS_INCAP) {
      if (damage(i, i, 1, TYPE_SUFFERING) < 0)
	continue;

      if (IS_PC(i)
	  && !ROOM_FLAGGED(IN_ROOM(i), ROOM_FROZEN)
	  && !PLR_FLAGGED(i, PLR_FROZEN)) {
	if (GET_COND(i, FULL) == 0)
	  if (damage(i, i, 1, TYPE_HUNGRY) < 0)
	    continue;
	if (GET_COND(i, THIRST) == 0)
	  if (damage(i, i, 1, TYPE_THIRSTY) < 0)
	    continue;
      }
    } else if (GET_POS(i) == POS_MORTALLYW) {
      if (damage(i, i, 2, TYPE_SUFFERING) < 0)
	continue;
    }

    if (IS_PC(i)) {
      update_char_objects(i);
      if (GET_LEVEL(i) < idle_max_level)
	check_idling(i);

      /* -- mp - Jan 27, 2002 */
      if (GET_POS(i) == POS_SLEEPING) {
	if (GET_HIT(i) >= GET_MAX_HIT(i))
	  ch_printf(i, "Você sonha com as maravilhas de Vitália.\r\n");
	else if (GET_HIT(i) >= GET_MAX_HIT(i) / 2)
	  ch_printf(i, "Você sonha com incríveis batalhas.\r\n");
	else if  (GET_HIT(i) >= GET_MAX_HIT(i) / 5)
	  ch_printf(i, "Você sonha com terríveis criaturas.\r\n");
	else
	  ch_printf(i, "Um antigo pesadelo atormenta seu sono.\r\n");
      }
    }
  }

  /* objects */
  LIST_FOR_SECURE(object_list, j, next_thing, l_global) {
    if (GET_OBJ_TIMER(j) <= 0)
      continue;

    GET_OBJ_TIMER(j)--;

    switch (GET_OBJ_TYPE(j)) {
      case ITEM_CORPSE:
	if (GET_OBJ_TIMER(j) != 0)
	  continue;

	switch (AutoRaise_corpse(j)) {
	  case ar_skip:
	    /* Don't touch the corpse, leave it in place */
	    break;
	  case ar_dropobjs:
	    /*
	     * Default action for mobile corpses.
	     * Extract corpse and leave all it's contents in room.
	     */
	    if (j->carried_by)
	      act("$p cai de suas mãos.", FALSE, j->carried_by, j, NULL, TO_CHAR);
	    else if (j->in_room && !LIST_EMPTY(j->in_room->people))
	      act("Uma multidão de vermes consomem $p.", TRUE, NULL, j, NULL, TO_ROOM);

	    LIST_FOR_SECURE(j->contains, jj, next_thing2, l_content) {
	      obj_from_obj(jj);

	      if (j->in_obj)
		obj_to_obj(jj, j->in_obj);
	      else if (j->carried_by)
		obj_to_room(jj, IN_ROOM(j->carried_by));
	      else if (j->in_room)
		obj_to_room(jj, j->in_room);
	      else
		core_dump();
	    }
	    destroy_object(j);
	    break;
	  case ar_extract:
	    /*
	     * Extract entire corpse.
	     * Let's extract all it's contents. After this, next_thing may
	     * point to an unexistent object. We need to re-set it to j->next
	     * before proceding.
	     */
	    while (LIST_HEAD(j->contains))
	      destroy_object(LIST_HEAD(j->contains));

	    next_thing = ITEM_NEXT(j, l_global);
	    destroy_object(j);
	    break;
	}
	break;

      case ITEM_PORTAL:
	if (GET_OBJ_TIMER(j) == 1) {
	  if (j->in_room)
	    act("$p começa a desaparecer!", FALSE, NULL, j, NULL, TO_ROOM);
	} else if (GET_OBJ_TIMER(j) == 0) {
	  if (j->in_room)
	    act("$p desaparece em uma nuvem de fumaça!", FALSE, NULL, j, NULL, TO_ROOM);
	  destroy_object(j);
	}
	break;

      case ITEM_KEY:
	if (GET_OBJ_TIMER(j) != 0)
	  continue;

	if (j->carried_by)
	  act("$p misteriosamente desaparece.", FALSE, j->carried_by, j, NULL, TO_CHAR);
	else if (j->in_room && !LIST_EMPTY(j->in_room->people))
	  act("$p misteriosamente desaparece.", TRUE, NULL, j, NULL, TO_ROOM);

	destroy_object(j);
	break;

      default:
	break;
    }
  }
}
