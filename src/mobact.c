/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: mobact.c
 *  Usage: Functions for generating intelligent (?) behavior in mobiles
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

/* -- jr - 26/09/99 * Lots of changes to update code to bpl16 */

#include "common.h"
#include "descriptor.h"
#include "room.h"
#include "mobile.h"
#include "object.h"

#include "db.h"
#include "interpreter.h"
#include "handler.h"
#include "fight.h"
#include "spells.h"
#include "constants.h"
#include "special.h"

/* External functions _______________________________________________________ */
int perform_get_from_room(Character *, Object *);
ACMD(do_get);

/* Functions ________________________________________________________________ */
#define MOB_AGGR_TO_ALIGN (MOB_AGGR_EVIL | MOB_AGGR_NEUTRAL | MOB_AGGR_GOOD)

void mobile_activity(void)
{
  Character *ch, *next_ch, *vict;
  Object *obj, *best_obj;
  const SpecProc *spec;
  int door, found, max;
  MobMemory *names;

  LIST_FOR_SECURE(character_list, ch, next_ch, l_global) {
    if (!IS_MOB(ch))
      continue;

    if (IS_SEIZED(ch) || IS_SEIZING(ch))		// -- jr - Sep 16, 2000
      continue;

    /* Examine call for special procedure */
    if (MOB_FLAGGED(ch, MOB_SPEC) && !no_specials) {
      if ((spec = GET_MOB_PROTO(ch)->special) == NULL) {
	log(logError, 0, "%s (#%d): Attempting to call non-existing mob function.",
	    GET_NAME(ch), GET_MOB_VNUM(ch));
	REMOVE_BIT(MOB_FLAGS(ch), MOB_SPEC);
      } else {
	if (mob_event_special(ch, ch, spEvPulse))
	  continue;		/* go to next char */
      }
    }

    /* If the mob has no specproc, do the default actions */
    if (FIGHTING(ch) || !AWAKE(ch))
      continue;

    /* Scavenger (picking up objects) */
    if (MOB_FLAGGED(ch, MOB_SCAVENGER) && !FIGHTING(ch) && AWAKE(ch))
      if (!LIST_EMPTY(IN_ROOM(ch)->contents) && !number(0, 10)) {
	max = 1;
	best_obj = NULL;
	LIST_FOR(IN_ROOM(ch)->contents, obj, l_content)
	  if (CAN_GET_OBJ(ch, obj) && GET_OBJ_COST(obj) > max) {
	    best_obj = obj;
	    max = GET_OBJ_COST(obj);
	  }
	if (best_obj)
	  perform_get_from_room(ch, best_obj);
      }

    /* Mob Movement */
    if (!MOB_FLAGGED(ch, MOB_SENTINEL) && (GET_POS(ch) == POS_STANDING) &&
	((door = number(0, 18)) < NUM_OF_DIRS) && CAN_GO(ch, door) &&
	!ROOM_FLAGGED(EXIT(ch, door)->room, ROOM_NOMOB | ROOM_DEATH) &&
	(!MOB_FLAGGED(ch, MOB_STAY_ZONE) ||
	 (EXIT(ch, door)->room->zone == IN_ROOM(ch)->zone))) {
      perform_move(ch, door, 1);
    }

    /* Aggressive Mobs */
    if (MOB_FLAGGED(ch, MOB_AGGRESSIVE | MOB_AGGR_TO_ALIGN)) {
      found = FALSE;

      LIST_FOR(IN_ROOM(ch)->people, vict, l_room) {
	if (found)
	  break;

	if (IS_NPC(vict) || !CAN_SEE(ch, vict) || PRF_FLAGGED(vict, PRF_NOHASSLE))
	  continue;
	if (MOB_FLAGGED(ch, MOB_WIMPY) && AWAKE(vict))
	  continue;
	if (IS_BFLIPPED(ch) && SK_PASSIVE_CH(ch) == vict)
	  continue;
	/*
	 * Preserved bpl17 version, for compatibility
	 *
	if (MOB_FLAGGED(ch, MOB_AGGRESSIVE)
	    || (MOB_FLAGGED(ch, MOB_AGGR_EVIL   ) && IS_EVIL(vict))
	    || (MOB_FLAGGED(ch, MOB_AGGR_NEUTRAL) && IS_NEUTRAL(vict))
	    || (MOB_FLAGGED(ch, MOB_AGGR_GOOD   ) && IS_GOOD(vict))) {
	 *
	 */
	if (!MOB_FLAGGED(ch, MOB_AGGR_TO_ALIGN) ||
	    (MOB_FLAGGED(ch, MOB_AGGR_EVIL) && IS_EVIL(vict)) ||
	    (MOB_FLAGGED(ch, MOB_AGGR_NEUTRAL) && IS_NEUTRAL(vict)) ||
	    (MOB_FLAGGED(ch, MOB_AGGR_GOOD) && IS_GOOD(vict))) {
	  hit(ch, vict, TYPE_UNDEFINED);
	  found = TRUE;
	}
      }
    }

    /* Mob Memory */
    if (MOB_FLAGGED(ch, MOB_MEMORY) && MEMORY(ch)) {
      found = FALSE;

      LIST_FOR(IN_ROOM(ch)->people, vict, l_room) {
	if (found)
	  break;

	if (IS_NPC(vict) || !CAN_SEE(ch, vict) || PRF_FLAGGED(vict, PRF_NOHASSLE))
	  continue;
	if (IS_BFLIPPED(ch) && SK_PASSIVE_CH(ch) == vict)
	  continue;
	for (names = MEMORY(ch); names && !found; names = names->next)
	  if (names->id == GET_IDNUM(vict)) {
	    found = TRUE;
	    act("'Ei!  Você é o demônio que me atacou!!!', exclama $n.",
		FALSE, ch, 0, 0, TO_ROOM);
	    hit(ch, vict, TYPE_UNDEFINED);
	  }
      }
    }

    /* Helper Mobs */
    if (MOB_FLAGGED(ch, MOB_HELPER) &&
	!AFF_FLAGGED(ch, AFF_BLIND) &&
	!AFF_FLAGGED(ch, AFF_CHARM)) {
      found = FALSE;

      LIST_FOR(IN_ROOM(ch)->people, vict, l_room) {
	if (found)
	  break;

	if (ch == vict || IS_PC(vict) || !FIGHTING(vict))
	  continue;
	if (IS_NPC(FIGHTING(vict)) || ch == FIGHTING(vict))
	  continue;

	act("$n se arremessa para salvar $N!", FALSE, ch, 0, vict, TO_ROOM);
	hit(ch, FIGHTING(vict), TYPE_UNDEFINED);
	found = TRUE;
      }
    }

    /* Intelligent Mobs *
    if (MOB_FLAGGED(ch, MOB_INTELLIGENT)) {
      perform_intelligence(ch);
    }
    */

    /* Add new mobile actions here */

  }				/* end for() */
}


/* Mob Memory Routines */

/* make ch remember victim */
void remember(Character * ch, Character * victim)
{
  MobMemory *tmp;
  int present = FALSE;

  if (!IS_NPC(ch) || IS_NPC(victim) || PRF_FLAGGED(victim, PRF_NOHASSLE))
    return;

  for (tmp = MEMORY(ch); tmp && !present; tmp = tmp->next)
    if (tmp->id == GET_IDNUM(victim))
      present = TRUE;

  if (!present) {
    CREATE(tmp, MobMemory, 1);
    tmp->next = MEMORY(ch);
    tmp->id = GET_IDNUM(victim);
    MEMORY(ch) = tmp;
  }
}


/* make ch forget victim */
void forget(Character * ch, Character * victim)
{
  MobMemory *curr, *prev = NULL;

  if (!(curr = MEMORY(ch)))
    return;

  while (curr && curr->id != GET_IDNUM(victim)) {
    prev = curr;
    curr = curr->next;
  }

  if (!curr)
    return;			/* person wasn't there at all. */

  if (curr == MEMORY(ch))
    MEMORY(ch) = curr->next;
  else
    prev->next = curr->next;

  free(curr);
}
