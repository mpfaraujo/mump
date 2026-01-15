/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: handler.c
 *  Usage: internal funcs: moving and finding chars/objs
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "zone.h"
#include "room.h"
#include "mobile.h"
#include "object.h"

#include "db.h"
#include "handler.h"
#include "interpreter.h"
#include "spells.h"
#include "quest.h"
#include "fight.h"
#include "constants.h"
#include "class.h"
#include "alias.h"

/* External variable prototypes _____________________________________________ */
extern struct spell_info_type spell_info[TOP_SPELL_DEFINE + 1];

/* External function prototypes _____________________________________________ */
void perform_return(Character *ch);
void unseize(Character *ch);
ACMD(do_return);

/* Local variables __________________________________________________________ */
int extractions_pending = 0;


/* Functions ________________________________________________________________ */
char *firstname(const char *namelist)
{
  static char holder[30];
  char *point;

  for (point = holder; isalpha(*namelist); namelist++, point++)
    *point = *namelist;

  *point = '\0';

  return (holder);
}


/*
 * Improved CircleMUD isname() function.
 * written by Juliano Ravasi Ferraz <jferraz@linkway.com.br>.
 *
 * This will allow players to type more than one of the aliases of a mob or an
 * object to referencing them. For exemple, if there are 3 swords on the floor
 * (a long sword, a short sword and a tempered sword). If you type "get sword",
 * your player will get the first one. With this, you can type "get sword,long"
 * to get the long one.
 *
 * In order to search through signed words, the input should be parsed with
 * transl_name() before being used in isname().
 *
 * Set the following preproc constant to the character that you want as a
 * keyword-separator for the isname() function. The default is a comma.
 *
 * Returns:
 *  0 if there is no match;
 *  1 if one or all parts matched as an abbreviation;
 *  2 if all parts matched the full names;
 */
#define MULTINAME_CHAR	','
int isname(const char *str, const char *namelist)
{
  if (str == NULL || namelist == NULL) {
    flog(logError, 0, "NULL str (%p) or namelist (%p).", str, namelist);
    return (0);
  }

  if (strchr(str, MULTINAME_CHAR)) {
    char token[MAX_INPUT_LENGTH], *tokp;
    int r, match = 2;

    while (*str) {
      while (!isalpha(*str) || *str == MULTINAME_CHAR)
	str++;
      if (!*str)
	break;

      for (tokp = token; *str && *str != MULTINAME_CHAR; str++)
	*tokp++ = *str;
      *tokp = '\0';
      if ((r = single_isname(token, namelist)) == 0)
	return (0);
      if (r < 2)
	match = r;
    }

    return (match);
  } else
    return (single_isname(str, namelist));
}


int single_isname(const char *str, const char *namelist)
{
  const char *curname, *curstr;

  curname = namelist;

  for (;;) {
    for (curstr = str;; curstr++, curname++) {
      if (!*curstr) {
	if (!isalpha(*curname))
	  return (2);
	if (mud.opt.use_abbrevs)
	  return (1);
      }

      if (!*curname)
	return (0);

      if (!*curstr || *curname == ' ')
	break;

      if (*curstr != LOWER(*curname))
	break;
    }

    while (isalpha(*curname))
      curname++;

    if (!*curname)
      return (0);

    curname++;
  }
}


/* -- jr - Jun 10, 2001
 * This version of isname() always accept abbrevs and, if str is an
 * abbreviation, it completes str with the rest of the matched word on
 * namelist.
 *
 * Returns:
 *  0 if there is no match;
 *  1 if matched as an abbreviation;
 *  2 if matched the full name;
 */
int comp_isname(char *str, const char *namelist)
{
  const char *curname;
  char *curstr;

  curname = namelist;
  for (;;) {
    for (curstr = str;; curstr++, curname++) {
      if (!*curstr) {
	if (!isalpha(*curname))
	  return (2);

	while (isalpha(*curname))
	  *curstr++ = *curname++;
	*curstr = '\0';
	return (1);
      }

      if (!*curname)
	return (0);

      if (*curname == ' ')
	break;

      if (*curstr != LOWER(*curname))
	break;
    }

    while (isalpha(*curname))
      curname++;

    if (!*curname)
      return (0);

    curname++;
  }
}


int isexactname(const char *str, const char *namelist)
{
  const char *curname, *curstr;

  curname = namelist;
  for (;;) {
    for (curstr = str;; curstr++, curname++) {
      if (!*curstr && !isalpha(*curname))
	return (1);

      if (!*curname)
	return (0);

      if (!*curstr || *curname == ' ')
	break;

      if (*curstr != LOWER(*curname))
	break;
    }

    while (isalpha(*curname))
      curname++;

    if (!*curname)
      return (0);

    curname++;
  }
}


int get_number(char **name)
{
  char *ppos;
  char number[MAX_INPUT_LENGTH];

  /*
   * These lines was added to make possible the dot sign to be used as a magic
   * char on isname() function.
   */
  if (!isdigit(**name))
    return (1);

  if ((ppos = strchr(*name, '.')) != NULL) {
    *ppos++ = '\0';
    strcpy(number, *name);
    strcpy(*name, ppos);

    if (!is_number(number))
      return (0);

    return (atoi(number));
  }
  return (1);
}



void affect_modify(Character * ch, char loc, signed char mod,
		   affect_bit_t bitv, bool add)
{
  int i;

  if (add) {
    for (i = 0; i < AFF_BITVECTOR_SZ; i++)
      AFF_FLAGS(ch)[i] |= bitv[i];
  } else {
    mod = -mod;
    for (i = 0; i < AFF_BITVECTOR_SZ; i++)
      AFF_FLAGS(ch)[i] &= ~bitv[i];
  }

  switch (loc) {
    case APPLY_NONE:
      break;

    case APPLY_STR:
      GET_STR(ch) += mod;
      break;
    case APPLY_DEX:
      GET_DEX(ch) += mod;
      break;
    case APPLY_INT:
      GET_INT(ch) += mod;
      break;
    case APPLY_WIS:
      GET_WIS(ch) += mod;
      break;
    case APPLY_CON:
      GET_CON(ch) += mod;
      break;
    case APPLY_CHA:
      GET_CHA(ch) += mod;
      break;

    case APPLY_CLASS:
      /* ??? GET_CLASS(ch) += mod; */
      break;

    /*
     * My personal thoughts on these two would be to set the person to the
     * value of the apply.  That way you won't have to worry about people
     * making +1 level things to be imp (you restrict anything that gives
     * immortal level of course).  It also makes more sense to set someone
     * to a class rather than adding to the class number. -gg
     */

    case APPLY_LEVEL:
      /* ??? GET_LEVEL(ch) += mod; */
      break;

    case APPLY_AGE:
      if (IS_PC(ch))
	PLAYER(ch)->time.birth -= (mod * SECS_PER_MUD_YEAR);
      break;

    case APPLY_CHAR_WEIGHT:
      GET_WEIGHT(ch) += mod;
      break;

    case APPLY_CHAR_HEIGHT:
      GET_HEIGHT(ch) += mod;
      break;

    case APPLY_MANA:
      GET_MAX_MANA(ch) += mod;
      break;

    case APPLY_HIT:
      GET_MAX_HIT(ch) += mod;
      break;

    case APPLY_MOVE:
      GET_MAX_MOVE(ch) += mod;
      break;

    case APPLY_GOLD:
      break;

    case APPLY_EXP:
      break;

    case APPLY_AC:
      GET_AC(ch) += mod;
      break;

    case APPLY_HITROLL:
      GET_HITROLL(ch) += mod;
      break;

    case APPLY_DAMROLL:
      GET_DAMROLL(ch) += mod;
      break;

    case APPLY_SAVING_PARA:
      GET_SAVE(ch, SAVING_PARA) += mod;
      break;

    case APPLY_SAVING_ROD:
      GET_SAVE(ch, SAVING_ROD) += mod;
      break;

    case APPLY_SAVING_PETRI:
      GET_SAVE(ch, SAVING_PETRI) += mod;
      break;

    case APPLY_SAVING_BREATH:
      GET_SAVE(ch, SAVING_BREATH) += mod;
      break;

    case APPLY_SAVING_SPELL:
      GET_SAVE(ch, SAVING_SPELL) += mod;
      break;

    default:
      log(logError, 0, "Unknown apply adjust %d attempt on %s (%s, affect_modify).",
	  loc, GET_NAME(ch), __FILE__);
      break;

  }
}



/* This updates a character by subtracting everything he is affected by */
/* restoring original abilities, and then affecting all again           */
void affect_total(Character * ch)
{
  ChAffection *af;
  int i, j;

  for (i = 0; i < NUM_WEARS; i++) {
    if (GET_EQ(ch, i))
      for (j = 0; j < MAX_OBJ_AFFECT; j++)
	affect_modify(ch, OBJ_APPLY(GET_EQ(ch, i), j).location,
		      OBJ_APPLY(GET_EQ(ch, i), j).modifier,
		      OBJ_AFFECT(GET_EQ(ch, i)), FALSE);
  }


  for (af = ch->affected; af; af = af->next)
    affect_modify(ch, af->location, af->modifier, af->bitvector, FALSE);

  ch->aff_abils = ch->real_abils;

  for (i = 0; i < NUM_WEARS; i++) {
    if (GET_EQ(ch, i))
      for (j = 0; j < MAX_OBJ_AFFECT; j++)
	affect_modify(ch, OBJ_APPLY(GET_EQ(ch, i), j).location,
		      OBJ_APPLY(GET_EQ(ch, i), j).modifier,
		      OBJ_AFFECT(GET_EQ(ch, i)), TRUE);
  }


  for (af = ch->affected; af; af = af->next)
    affect_modify(ch, af->location, af->modifier, af->bitvector, TRUE);

  /* Make certain values are between 0..25, not < 0 and not > 25! */

  i = (IS_NPC(ch) || (GET_LEVEL(ch) >= LVL_GRGOD) ? 25 : 18);

  GET_CHA(ch) = MAX(0, MIN(GET_CHA(ch), i));
  GET_DEX(ch) = MAX(0, MIN(GET_DEX(ch), i));
  GET_INT(ch) = MAX(0, MIN(GET_INT(ch), i));
  GET_WIS(ch) = MAX(0, MIN(GET_WIS(ch), i));
  GET_CON(ch) = MAX(0, MIN(GET_CON(ch), i));
  GET_STR(ch) = MAX(0, GET_STR(ch));

  if (IS_NPC(ch) || (GET_LEVEL(ch) >= LVL_GRGOD)) {
    GET_STR(ch) = MIN(GET_STR(ch), i);
  } else {
    if (GET_STR(ch) > 18) {
      i = GET_ADD(ch) + ((GET_STR(ch) - 18) * 10);
      GET_ADD(ch) = MIN(i, 100);
      GET_STR(ch) = 18;
    }
  }
}



/* Insert an affect_type in a char_data structure
   Automatically sets apropriate bits and apply's */
void affect_to_char(Character * ch, ChAffection * af)
{
  ChAffection *affected_alloc;

  CREATE(affected_alloc, ChAffection, 1);

  *affected_alloc = *af;
  affected_alloc->next = ch->affected;
  ch->affected = affected_alloc;

  affect_modify(ch, af->location, af->modifier, af->bitvector, TRUE);
  affect_total(ch);
}



/*
 * Remove an affected_type structure from a char (called when duration
 * reaches zero). Pointer *af must never be NIL!  Frees mem and calls
 * affect_location_apply
 */
void affect_remove(Character * ch, ChAffection * af)
{
  ChAffection *temp;

  if (ch->affected == NULL) {
    core_dump();
    return;
  }

  affect_modify(ch, af->location, af->modifier, af->bitvector, FALSE);
  REMOVE_FROM_LIST(af, ch->affected, next);
  free(af);
  affect_total(ch);
}



/* Call affect_remove with every spell of spelltype "skill" */
void affect_from_char(Character * ch, int type)
{
  ChAffection *hjp, *next;

  for (hjp = ch->affected; hjp; hjp = next) {
    next = hjp->next;
    if (hjp->type == type)
      affect_remove(ch, hjp);
  }
}


void one_affect_update(Character *ch, int type)
{
  ChAffection *af, *next;

  for (af = ch->affected; af; af = next) {
    next = af->next;

    if (af->type != type)
      continue;

    if (af->duration < 0 && HAS_HOLYPOWER(ch, LVL_GOD))	// GODs only! Unlimited!
      continue;

    if (--af->duration > 0)
      continue;

    if ((af->type > 0) && (af->type <= MAX_SPELLS))
      if (!af->next || (af->next->type != af->type) ||
	  (af->next->duration > 1))
	if (spell_info[af->type].wear_off_msg)
	  act(spell_info[af->type].wear_off_msg, FALSE, ch, NULL, NULL, TO_CHAR);
    affect_remove(ch, af);
  }
}


/* affect_update: called from comm.c (causes spells to wear off) */
void affect_update(void)
{
  ChAffection *af, *next;
  Character *ch;

  LIST_FOR(character_list, ch, l_global)
    for (af = ch->affected; af; af = next) {
      next = af->next;

      if (af->duration < 0 && HAS_HOLYPOWER(ch, LVL_GOD))	// GODs only! Unlimited!
	continue;

      if (--af->duration > 0)
	continue;

      if ((af->type > 0) && (af->type <= MAX_SPELLS))
	if (!af->next || (af->next->type != af->type) ||
	    (af->next->duration > 1))
	  if (spell_info[af->type].wear_off_msg)
	    act(spell_info[af->type].wear_off_msg, FALSE, ch, NULL, NULL, TO_CHAR);
      affect_remove(ch, af);
    }
}


/*
 * Return TRUE if a char is affected by a spell (SPELL_XXX),
 * FALSE indicates not affected.
 */
bool affected_by_spell(Character * ch, int type)
{
  ChAffection *hjp;

  for (hjp = ch->affected; hjp; hjp = hjp->next)
    if (hjp->type == type)
      return (TRUE);

  return (FALSE);
}


void affect_join(Character * ch, ChAffection * af,
		 bool add_dur, bool avg_dur, bool add_mod, bool avg_mod)
{
  ChAffection *hjp, *next;
  bool found = FALSE;

  for (hjp = ch->affected; !found && hjp; hjp = next) {
    next = hjp->next;

    if ((hjp->type == af->type) && (hjp->location == af->location)) {
      if (add_dur)
	af->duration += hjp->duration;
      if (avg_dur)
	af->duration /= 2;

      if (add_mod)
	af->modifier += hjp->modifier;
      if (avg_mod)
	af->modifier /= 2;

      af->duration = MIN(af->duration, 168);

      affect_remove(ch, hjp);
      affect_to_char(ch, af);
      found = TRUE;
    }
  }
  if (!found)
    affect_to_char(ch, af);
}


/* search all over the world for a char num, and return a pointer if found */
Character *get_char_proto(const MobProto *proto)
{
  Character *i;

  LIST_FOR_REVERSE(character_list, i, l_global)
    if (IS_MOB(i) && GET_MOB_PROTO(i) == proto)
      return (i);

  return (NULL);
}


/* Update breath - checks for underwater & high altitude players */
int check_breath(Character *ch) {
  if (IS_NPC(ch))
    return (0);

  if (GET_LEVEL(ch) >= LVL_IMMORT) {
    GET_BREA(ch) = GET_MAX_BREA(ch);
    return (0);
  }

  if (AFF_FLAGGED(ch, AFF_BREATH) || IS_DEAD(ch))
    GET_BREA(ch) += 5;
  else {
    if (SECT(IN_ROOM(ch)) == SECT_UNDERWATER) {
      if (FIGHTING(ch))
	GET_BREA(ch) -= 16;
      else
	GET_BREA(ch) -= 8;
    } else if ROOM_FLAGGED(IN_ROOM(ch), ROOM_HIGH) {
      if (FIGHTING(ch))
	GET_BREA(ch) -= 6;
      else
	GET_BREA(ch) -= 3;
    } else if (FIGHTING(ch))
      GET_BREA(ch) += 2;
    else
      GET_BREA(ch) += 5;
  }

  GET_BREA(ch) = RANGE(GET_BREA(ch), 0, GET_MAX_BREA(ch));

  if (GET_BREA(ch) < 1) {
    log(logBrf | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(ch)),
	"(RIP) %s killed by an insufficient breath at %s",
	GET_NAME(ch), IN_ROOM(ch)->name);
    ch_printf(ch, "&RSinto muito, você morreu por falta de ar...&n\r\n");
    act("&R$n morreu por falta de ar.&n", TRUE, ch, 0, 0, TO_ROOM);
    die(ch, TRUE);
    return (1);
  }

  if (SECT(IN_ROOM(ch)) == SECT_UNDERWATER ||
      ROOM_FLAGGED(IN_ROOM(ch), ROOM_HIGH)) {
    if (GET_BREA(ch) < 12)
      ch_printf(ch, "&WVocê precisa desesperadamente de AR!!!&n\r\n");
    else if (GET_BREA(ch) < 30)
      ch_printf(ch, "Você precisa de ar...\r\n");
  }

  return (0);
}


/* Check one fly - see if character is high and not flying */
int check_fly(Character *ch) {
  if (FLYING(ch) && !can_fly(ch)) {
    CLR(AFF_FLAGS(ch), AFF_FLYING);
    ch_printf(ch, "Repentinamente, você percebe que não pode mais voar.\r\n");
    act("$n parece ter problemas para voar, e cai...", TRUE, ch, NULL, NULL, TO_ROOM);
    return (free_fall(ch));
  }
  return (0);
}


/* Check fly - check characters for being high and not flying */
void check_characters(void) {
  Character *ch, *next_char;

  LIST_FOR_SECURE(character_list, ch, next_char, l_global) {
    if (check_fly(ch))
      return;
    if (check_breath(ch))
      return;
  }
}


/* move a player out of a room */
void char_from_room(Character * ch)
{
  if (ch == NULL || IN_ROOM(ch) == NULL) {
    flog(logError, 0, "NULL character or NOWHERE.");
    abort();
  }

  if (FIGHTING(ch) != NULL)
    stop_fighting(ch);

  if (IS_SEIZED(ch))
    chUnLink(SEIZED_BY(ch));
  if (IS_SEIZING(ch))
    chUnLink(ch);

  if (GET_EQ(ch, WEAR_LIGHT) != NULL)
    if (GET_OBJ_TYPE(GET_EQ(ch, WEAR_LIGHT)) == ITEM_LIGHT)
      if (GET_OBJ_VAL(GET_EQ(ch, WEAR_LIGHT), 2))	/* Light is ON */
	IN_ROOM(ch)->light--;

  if (IS_PC(ch))
    REMOVE_BIT(PRF_FLAGS(ch), PRF_APPEAR);

  LIST_REMOVE(IN_ROOM(ch)->people, ch, l_room);
  IN_ROOM(ch) = NULL;
}


/* place a character in a room */
void char_to_room(Character * ch, Room * room)
{
  if (ch == NULL || room == NULL) {
    log(logError, 0, "Illegal value(s) passed to char_to_room. (Room: %p Ch: %p)",
	room, ch);
    return;
  }

  room = get_room(ch, room);

  LIST_APPEND(room->people, ch, l_room);
  IN_ROOM(ch) = room;

  if (GET_EQ(ch, WEAR_LIGHT))
    if (GET_OBJ_TYPE(GET_EQ(ch, WEAR_LIGHT)) == ITEM_LIGHT)
      if (GET_OBJ_VAL(GET_EQ(ch, WEAR_LIGHT), 2))	/* Light ON */
	room->light++;

  /* Stop fighting now, if we left. */
  if (FIGHTING(ch) && IN_ROOM(ch) != IN_ROOM(FIGHTING(ch))) {
    stop_fighting(FIGHTING(ch));
    stop_fighting(ch);
  }
}


/*
 * Returns an empty jail.
 */
Room * empty_jail(Character * ch)
{
  Character *tch;
  Room *room;
  Jail *jail;

  if (ch == NULL) {
    log(logError, 0, "Null ch pointer passed to char_to_jail.");
    return (r_frozen_start_room);
  }

  if (jails.head == NULL) {
    log(logBrf | logError | logFile, MAX(LVL_GRGOD, GET_INVIS_LEV(ch)),
	"No jails defined, dropping %s into icecube.", GET_NAME(ch));
    return (r_frozen_start_room);
  }

  SLIST_FOR(jails, jail) {
    room = jail->room;
    LIST_FOR(room->people, tch, l_room)
      if (IS_PC(tch) && GET_LEVEL(tch) < LVL_DEMIGOD)
	break;
    if (tch)
      continue;

    while (!LIST_EMPTY(room->contents))	// Extract all objs on jail's floor
      destroy_object(LIST_HEAD(room->contents));

    return (room);
  }

  log(logBrf | logError | logFile, MAX(LVL_GRGOD, GET_INVIS_LEV(ch)),
      "Too many jailed players, with insufficient jails defined. Dropping %s into icecube.", GET_NAME(ch));
  return (r_frozen_start_room);
}


/* Return the effect of a piece of armor in position eq_pos */
int apply_ac(Character * ch, int eq_pos)
{
  int factor;

  if (GET_EQ(ch, eq_pos) == NULL) {
    core_dump();
    return (0);
  }

  if (GET_OBJ_TYPE(GET_EQ(ch, eq_pos)) != ITEM_ARMOR)
    return (0);

  switch (eq_pos) {
    case WEAR_BODY:
      factor = 3;
      break;			/* 30% */
    case WEAR_HEAD:
    case WEAR_LEGS:
      factor = 2;
      break;			/* 20% */
    default:
      factor = 1;
      break;			/* all others 10% */
  }

  return (factor * GET_OBJ_VAL(GET_EQ(ch, eq_pos), 0));
}


int invalid_align(Character *ch, Object *obj)
{
  if (OBJ_FLAGGED(obj, ITEM_ANTI_EVIL) && IS_EVIL(ch))
    return (TRUE);
  if (OBJ_FLAGGED(obj, ITEM_ANTI_GOOD) && IS_GOOD(ch))
    return (TRUE);
  if (OBJ_FLAGGED(obj, ITEM_ANTI_NEUTRAL) && IS_NEUTRAL(ch))
    return (TRUE);

  return (FALSE);
}


/* Search a given list for an object number, and return a ptr to that obj */
Object *get_obj_in_list_proto(const ObjProto *proto, lh_Object_t *list)
{
  Object *i;

  LIST_FOR(*list, i, l_content)
    if (GET_OBJ_PROTO(i) == proto)
      return (i);

  return (NULL);
}


/* search the entire world for an object number, and return a pointer  */
Object *get_obj_proto(const ObjProto *proto)
{
  Object *i;

  LIST_FOR(object_list, i, l_global)
    if (GET_OBJ_PROTO(i) == proto)
      return (i);

  return (NULL);
}


/* search a room for a char, and return a pointer if found..  */
Character *get_char_room(char *name, int *number, Room *room)
{
  Character *i;
  int num, r;

  if (!number) {
    number = &num;
    num = get_number(&name);
  }

  if (*number == 0)
    return (NULL);

  transl_name(name);

  for (r = 2; r >= (mud.opt.use_abbrevs ? 1 : 2); r--)
    LIST_FOR(room->people, i, l_room) {
      if (*number == 0)
	break;
      if (isname(name, GET_KEYWORD(i)) == r)
	if (--(*number) == 0)
	  return (i);
    }

  return (NULL);
}


void update_char_objects(Character *ch)
{
  int i;

  if (GET_EQ(ch, WEAR_LIGHT) != NULL)
    if (GET_OBJ_TYPE(GET_EQ(ch, WEAR_LIGHT)) == ITEM_LIGHT)
      if (GET_OBJ_VAL(GET_EQ(ch, WEAR_LIGHT), 2) > 0) {
	i = --GET_OBJ_VAL(GET_EQ(ch, WEAR_LIGHT), 2);
	if (i == 1) {
	  ch_printf(ch, "Sua luz começa a enfraquecer e apagar.\r\n");
	  act("A luz de $n começa a enfraquecer e apagar.", FALSE, ch, 0, 0, TO_ROOM);
	} else if (i == 0) {
	  ch_printf(ch, "Sua luz enfraquece e se apaga.\r\n");
	  act("A luz de $n enfraquece e se apaga.", FALSE, ch, 0, 0, TO_ROOM);
	  IN_ROOM(ch)->light--;
	}
      }

  /*
   * Somebody knows what is this?? -- jr
   *
  for (i = 0; i < NUM_WEARS; i++)
    if (GET_EQ(ch, i))
      update_object(GET_EQ(ch, i), 2);

  if (ch->carrying)
    update_object(ch->carrying, 1);
   */
}


/* Extract a ch completely from the world, and leave his stuff behind */
void extract_char_final(Character *ch)
{
  Character *k, *temp;
  Descriptor *d;
  Object *obj;
  int i;

  if (IN_ROOM(ch) == NULL) {
    log(logError, 0, "NOWHERE extracting char %s.", GET_NAME(ch));
    abort();
  }

  if (IS_PC(ch) && PLR_FLAGGED(ch, PLR_INGAME)) {
    /*
     * If the character is the quest owner, it will not be anymore.
     */
    if (quest.owner && quest.owner == ch)
      quest.owner = NULL;

    /*
     * We're booting the character of someone who has switched so first we
     * need to stuff them back into their own body.  This will set ch->desc
     * we're checking below this loop to the proper value.
     */
    if (!ch->desc) {
      SLIST_FOR(descriptor_list, d)
	if (d->original == ch) {
	  do_return(d->character, NULL, 0, 0);
	  break;
	}
    }
  }

  if (ch->desc) {
    /*
     * This time we're extracting the body someone has switched into
     * (not the body of someone switching as above) so we need to put
     * the switcher back to their own body.
     *
     * If this body is not possessed, the owner won't have a
     * body after the removal so dump them to the main menu.
     */
    if (ch->desc->original)
      perform_return(ch);
    else {
      /*
       * Now we boot anybody trying to log in with the same character, to
       * help guard against duping.  CON_DISCONNECT is used to close a
       * descriptor without extracting the d->character associated with it,
       * for being link-dead, so we want CON_CLOSE to clean everything up.
       * If we're here, we know it's a player so no IS_NPC check required.
       */
      SLIST_FOR(descriptor_list, d) {
	if (d == ch->desc)
	  continue;
	if (d->character && GET_IDNUM(ch) == GET_IDNUM(d->character)) {
	  if (STATE(d) == CON_PLAYING)	  /*XXX*/
	    flog(logDebug, 0, "Closing descriptor in CON_PLAYING state");

	  STATE(d) = CON_CLOSE;
	}
      }
      desc_menu(ch->desc, "Até mais... Volte sempre!");
    }
  }

  /* On with the character's assets... */

  if (ch->followers || ch->master)
    die_follower(ch);

  /* transfer objects to room, if any */
  while (!LIST_EMPTY(ch->carrying)) {
    obj = LIST_HEAD(ch->carrying);
    obj_from_char(obj);
    obj_to_room(obj, IN_ROOM(ch));
  }

  /* transfer equipment to room, if any */
  for (i = 0; i < NUM_WEARS; i++)
    if (GET_EQ(ch, i))
      obj_to_room(unequip_char(ch, i), IN_ROOM(ch));

  if (FIGHTING(ch))
    stop_fighting(ch);

  if (IS_SK_ACTIVE(ch))
    chUnLink(ch);
  if (IS_SK_PASSIVE(ch))
    chUnLink(SK_PASSIVE_CH(ch));

  LIST_FOR_SECURE(combat_list, k, temp, l_combat)
    if (FIGHTING(k) == ch)
      stop_fighting(k);

  char_from_room(ch);

  /* pull the char from the list */
  LIST_REMOVE(character_list, ch, l_global);

  if (IS_NPC(ch)) {
    clear_mob_memory(ch);
  } else {
    save_char(ch);

    if (PLR_FLAGGED(ch, PLR_INGAME)) {
      Crash_delete_crashfile(ch);
      clear_aliases(ch);
      /* after saving, remove the INGAME flag from the character */
      REMOVE_BIT(PLR_FLAGS(ch), PLR_INGAME);
    }
  }

  if (IS_NPC(ch) || !ch->desc)
    destroy_character(ch);
}


/*
 * Q: Why do we do this?
 * A: Because trying to iterate over the character
 *    list with 'ch = ch->next' does bad things if
 *    the current character happens to die. The
 *    trivial workaround of 'vict = next_vict'
 *    doesn't work if the _next_ person in the list
 *    gets killed, for example, by an area spell.
 *
 * Q: Why do we leave them on the character_list?
 * A: Because code doing 'vict = vict->next' would
 *    get really confused otherwise.
 */
void extract_char(Character *ch)
{
  Room *dst_room;
  Object *obj;
  int i;

  /*
   * Transfer all objects to room immediately.
   * -- jr - Feb  6, 2002
   */
  dst_room = IN_ROOM(ch) ? IN_ROOM(ch) : r_store_room;

  while (!LIST_EMPTY(ch->carrying)) {
    obj = LIST_HEAD(ch->carrying);
    obj_from_char(obj);
    obj_to_room(obj, dst_room);
  }

  for (i = 0; i < NUM_WEARS; i++)
    if (GET_EQ(ch, i))
      obj_to_room(unequip_char(ch, i), dst_room);

  ch->extract = true;
  extractions_pending++;
}


/*
 * I'm not particularly pleased with the MOB/PLR
 * hoops that have to be jumped through but it
 * hardly calls for a completely new variable.
 * Ideally it would be its own list, but that
 * would change the '->next' pointer, potentially
 * confusing some code. Ugh. -gg 3/15/2001
 */
void extract_pending_chars(void)
{
  Character *vict, *next_vict;

  if (extractions_pending < 0)
    log(logError, 0, "Negative (%d) extractions pending.", extractions_pending);

  LIST_FOR_SECURE(character_list, vict, next_vict, l_global) {
    if (!extractions_pending)
      break;

    if (!vict->extract)
      continue;

    extract_char_final(vict);
    extractions_pending--;
  }

  if (extractions_pending > 0)
    log(logError, 0, "Couldn't find %d extractions as counted.", extractions_pending);

  extractions_pending = 0;
}


/* ***********************************************************************
* Here follows high-level versions of some earlier routines, ie functions*
* which incorporate the actual player-data                               *
*********************************************************************** */


Character *get_player_vis(Character * ch, char *name, int *number, int inroom)
{
  Character *i;
  int num, r;

  if (!number) {
    number = &num;
    num = get_number(&name);
  }

  if (*number == 0)
    return (NULL);

  transl_name(name);

  for (r = 2; r >= (mud.opt.use_abbrevs ? 1 : 2); r--) {
    /* Search for characters in the current room */
    LIST_FOR(IN_ROOM(ch)->people, i, l_room) {
      if (IS_NPC(i))
	continue;
      if (isname(name, GET_KEYWORD(i)) != r)
	continue;
      if (!CAN_SEE(ch, i))
	continue;
      if (--(*number) != 0)
	continue;

      return (i);
    }

    if (inroom == FIND_CHAR_ROOM)
      continue;

    /* Search for characters not in the current room */
    LIST_FOR(character_list, i, l_global) {
      if (IS_NPC(i))
	continue;
      if (IN_ROOM(ch) == IN_ROOM(i))
	continue;	/* Handled in previous loop */
      if (isname(name, GET_KEYWORD(i)) != r)
	continue;
      if (!CAN_SEE(ch, i))
	continue;
      if (--(*number) != 0)
	continue;

      return (i);
    }
  }

  return (NULL);
}


/* -- jr - 16/08/99 * Auxiliary */
Character *get_mobile_vis(Character * ch, char *name, int *number, int inroom)
{
  Character *i;
  int num, r;

  if (!number) {
    number = &num;
    num = get_number(&name);
  }

  if (*number == 0)
    return (NULL);

  transl_name(name);

  for (r = 2; r >= (mud.opt.use_abbrevs ? 1 : 2); r--) {
    /* Search in room */
    LIST_FOR(IN_ROOM(ch)->people, i, l_room) {
      if (*number == 0)
	break;

      if (IS_PC(i))
	continue;
      if (isname(name, GET_KEYWORD(i)) != r)
	continue;
      if (!CAN_SEE(ch, i))
	continue;
      if (--(*number) != 0)
	continue;

      return (i);
    }

    if (inroom == FIND_CHAR_ROOM)
      continue;

    /* Search in world */
    LIST_FOR(character_list, i, l_global) {
      if (*number == 0)
	break;

      if (IS_PC(i))
	continue;
      if (IN_ROOM(ch) == IN_ROOM(i))
	continue;	/* Handled in previous loop */
      if (isname(name, GET_KEYWORD(i)) != r)
	continue;
      if (!CAN_SEE(ch, i))
	continue;
      if (--(*number) != 0)
	continue;

      return (i);
    }
  }

  return (NULL);
}



Character *get_char_room_vis(Character *ch, char *name, int *number)
{
  Character *i;
  int num, r;

  if (!number) {
    number = &num;
    num = get_number(&name);
  }

  if (!strcasecmp(name, "eu") || !strcasecmp(name, "mim") ||
      !strcasecmp(name, "self") || !strcasecmp(name, "me"))
    return (ch);

  /* 0.<name> means PC with name */
  if (*number == 0)
    return (get_player_vis(ch, name, NULL, FIND_CHAR_ROOM));

  transl_name(name);

  for (r = 2; r >= (mud.opt.use_abbrevs ? 1 : 2); r--)
    LIST_FOR(IN_ROOM(ch)->people, i, l_room) {
      if (*number == 0)
	break;
      if (isname(name, GET_KEYWORD(i)) == r)
	if (CAN_SEE(ch, i))
	  if (--(*number) == 0)
	    return (i);
    }

  return (NULL);
}


Character *get_char_world_vis(Character *ch, char *name, int *number)
{
  Character *i;
  int num, r;

  if (!number) {
    number = &num;
    num = get_number(&name);
  }

  if (!strcasecmp(name, "eu") || !strcasecmp(name, "mim") ||
      !strcasecmp(name, "self") || !strcasecmp(name, "me"))
    return (ch);

  if (*number == 0)
    return (get_player_vis(ch, name, NULL, FIND_CHAR_WORLD));

  transl_name(name);

  for (r = 2; r >= (mud.opt.use_abbrevs ? 1 : 2); r--) {
    /* Search for characters in the current room */
    LIST_FOR(IN_ROOM(ch)->people, i, l_room) {
      if (*number == 0)
	break;

      if (isname(name, GET_KEYWORD(i)) != r)
	continue;
      if (!CAN_SEE(ch, i))
	continue;
      if (--(*number) != 0)
	continue;

      return (i);
    }

    /* Search for characters not in the current room */
    LIST_FOR(character_list, i, l_global) {
      if (*number == 0)
	break;

      if (IN_ROOM(ch) == IN_ROOM(i))
	continue;
      if (isname(name, GET_KEYWORD(i)) != r)
	continue;
      if (!CAN_SEE(ch, i))
	continue;
      if (--(*number) != 0)
	continue;

      return (i);
    }
  }

  return (NULL);
}


Character *get_char_vis(Character * ch, char *name, int *number, int where)
{

  if (!name || !*name)
    return (NULL);
  else if (where == FIND_CHAR_ROOM)
    return (get_char_room_vis(ch, name, number));
  else if (where == FIND_CHAR_WORLD)
    return (get_char_world_vis(ch, name, number));
  else
    return (NULL);
}


Object *get_obj_in_list_vis(Character *ch, char *name, int *number,
			    lh_Object_t *list)
{
  Object *obj;
  int num, r;

  if (!number) {
    number = &num;
    num = get_number(&name);
  }

  if (*number == 0)
    return (NULL);

  transl_name(name);

  for (r = 2; r >= (mud.opt.use_abbrevs ? 1 : 2); r--)
    LIST_FOR(*list, obj, l_content) {
      if (!CAN_SEE_OBJ(ch, obj))
	continue;
      if (isname(name, GET_OBJ_KEYWORD(obj)) != r)
	continue;
      if (--(*number) != 0)
	continue;

      return (obj);
    }

  return (NULL);
}


/*
 * Recursive version of get_obj_in_list_vis().
 * -- jr - May 01, 2001
 */
Object *get_obj_in_list_rec(Character *ch, char *name, int *number,
			    lh_Object_t *list)
{
  Object *obj, *obj2;
  int num, r;

  if (!number) {
    number = &num;
    num = get_number(&name);
  }

  if (*number == 0)
    return (NULL);

  transl_name(name);

  for (r = 2; r >= (mud.opt.use_abbrevs ? 1 : 2); r--)
    LIST_FOR(*list, obj, l_content) {
      if (!CAN_SEE_OBJ(ch, obj))
	continue;
      if (!LIST_EMPTY(obj->contains))
	if ((obj2 = get_obj_in_list_rec(ch, name, number, &obj->contains)))
	  return (obj2);
      if (isname(name, GET_OBJ_KEYWORD(obj)) != r)
	continue;
      if (--(*number) != 0)
	continue;

      return (obj);
    }

  return (NULL);
}


/* search the entire world for an object, and return a pointer  */
Object *get_obj_vis(Character *ch, char *name, int *number)
{
  Object *obj;
  int num, r;

  if (!number) {
    number = &num;
    num = get_number(&name);
  }

  if (*number == 0)
    return (NULL);

  /* scan items carried */
  if ((obj = get_obj_in_list_vis(ch, name, number, &ch->carrying)) != NULL)
    return (obj);

  /* scan room */
  if ((obj = get_obj_in_list_vis(ch, name, number, &IN_ROOM(ch)->contents)) != NULL)
    return (obj);

  transl_name(name);

  if (*number == 0)
    return (NULL);

  /* ok.. no luck yet. scan the entire obj list   */
  for (r = 2; r >= (mud.opt.use_abbrevs ? 1 : 2); r--)
    LIST_FOR(object_list, obj, l_global) {
      if (!CAN_SEE_OBJ(ch, obj))
	continue;
      if (isname(name, GET_OBJ_KEYWORD(obj)) != r)
	continue;
      if (obj->carried_by == ch)
	continue;
      if (obj->in_room == IN_ROOM(ch))
	continue;
      if (--(*number) != 0)
	continue;

      return (obj);
    }

  return (NULL);
}


Object *get_object_in_equip_vis(Character *ch, char *arg, int *number,
				Object *equipment[], int *j)
{
  int num, r;

  if (!number) {
    number = &num;
    num = get_number(&arg);
  }

  transl_name(arg);

  for (r = 2; r >= (mud.opt.use_abbrevs ? 1 : 2); r--)
    for ((*j) = 0; (*j) < NUM_WEARS; (*j)++) {
      if (equipment[(*j)] == NULL)
	continue;
      if (!CAN_SEE_OBJ(ch, equipment[(*j)]))
	continue;
      if (isname(arg, GET_OBJ_KEYWORD(equipment[(*j)])) != r)
	continue;
      if (--(*number) != 0)
	continue;

      return (equipment[(*j)]);
    }

  return (NULL);
}


Object *get_object_in_equip_rec(Character *ch, char *name, int *number,
				Object *equipment[], int *j)
{
  int num, r;
  Object *obj;

  if (!number) {
    number = &num;
    num = get_number(&name);
  }

  transl_name(name);

  for (r = 2; r >= (mud.opt.use_abbrevs ? 1 : 2); r--)
    for ((*j) = 0; (*j) < NUM_WEARS; (*j)++) {
      if (equipment[(*j)] == NULL)
	continue;
      if (!CAN_SEE_OBJ(ch, equipment[(*j)]))
	continue;
      if (!LIST_EMPTY(equipment[(*j)]->contains))
	if ((obj = get_obj_in_list_rec(ch, name, number, &equipment[(*j)]->contains)))
	  return (obj);
      if (isname(name, GET_OBJ_KEYWORD(equipment[(*j)])) != r)
	continue;
      if (--(*number) != 0)
	continue;
      return (equipment[(*j)]);
    }

  return (NULL);
}


const char *money_desc(int amount)
{
  int cnt;
  struct {
    int limit;
    const char *description;
  } money_table[] = {
    {          1, "uma moeda de ouro"				},
    {         10, "algumas moedas de ouro"			},
    {         20, "uma minuscula pilha de moedas de ouro"	},
    {         75, "um punhado de moedas de ouro"		},
    {        200, "uma pequena pilha de moedas de ouro"		},
    {       1000, "uma pilha de moedas de ouro"			},
    {       5000, "uma grande pilha de moedas de ouro"		},
    {      10000, "um grande amontoado de moedas de ouro"	},
    {      20000, "um pequeno morro de moedas de ouro"		},
    {      75000, "um grande morro de moedas de ouro"		},
    {     150000, "uma pequena montanha de moedas de ouro"	},
    {     250000, "uma montanha de moedas de ouro"		},
    {     500000, "uma grande montanha de moedas de ouro"	},
    {    1000000, "uma enorme montanha de moedas de ouro"	},
    {          0, NULL						},
  };

  if (amount <= 0) {
    log(logError, 0, "Try to create negative or 0 money. (%d)", amount);
    return (NULL);
  }

  for (cnt = 0; money_table[cnt].limit; cnt++)
    if (amount <= money_table[cnt].limit)
      return (money_table[cnt].description);

  return ("uma montanha absolutamente colossal de moedas de ouro");
}


Object *create_money(int amount)
{
  Object *obj;
  ExDesc *new_descr;
  char buf[200];

  if (amount <= 0) {
    log(logError, 0, "Try to create negative or 0 money. (%d)", amount);
    return (NULL);
  }

  obj = create_object(NULL);
  CREATE(new_descr, ExDesc, 1);

  if (amount == 1) {
    GET_OBJ_KEYWORD(obj) = strdup("moeda ouro");
    GET_OBJ_NAME(obj) = strdup("uma moeda de ouro");
    GET_OBJ_ROOM_DESCR(obj) = strdup("Uma miserável moeda de ouro foi deixada aqui.");
    new_descr->keyword = strdup("moeda ouro");
    new_descr->description = strdup("Não é nada mais do que uma pequena e miserável moeda de ouro.");
  } else {
    GET_OBJ_KEYWORD(obj) = strdup("moedas ouro");
    GET_OBJ_NAME(obj) = strdup(money_desc(amount));
    sprintf(buf, "%s está aqui.", money_desc(amount));
    GET_OBJ_ROOM_DESCR(obj) = strdup(CAP(buf));

    if (amount < 10)
      sprintf(buf, "Há %d moedas.", amount);
    else if (amount < 100)
      sprintf(buf, "Há cerca de %d moedas.", 10 * (amount / 10));
    else if (amount < 1000)
      sprintf(buf, "Aparenta ter em torno de %d moedas.", 100 * (amount / 100));
    else if (amount < 100000)
      sprintf(buf, "Você supõe ter, algo como, %d moedas.",
	      1000 * ((amount / 1000) + number(0, (amount / 1000))));
    else
      strcpy(buf, "Há MUITAS moedas.");

    new_descr->keyword = strdup("moeda ouro");
    new_descr->description = strdup(buf);
  }

  new_descr->next = NULL;
  GET_OBJ_EX_DESCR(obj) = new_descr;

  GET_OBJ_TYPE(obj) = ITEM_MONEY;
  OBJ_WEAR(obj) = ITEM_WEAR_TAKE;
  GET_OBJ_VAL(obj, 0) = amount;
  GET_OBJ_COST(obj) = amount;

  return (obj);
}


/* Generic Find, designed to find any object/character
 *
 * Calling:
 *  *arg     is the pointer containing the string to be searched for.
 *           This string doesn't have to be a single word, the routine
 *           extracts the next word itself.
 *  bitv..   All those bits that you want to "search through".
 *           Bit found will be result of the function
 *  *ch      This is the person that is trying to "find"
 *  **tar_ch Will be NULL if no character was found, otherwise points
 * **tar_obj Will be NULL if no object was found, otherwise points
 *
 * The routine used to return a pointer to the next word in *arg (just
 * like the one_argument routine), but now it returns an integer that
 * describes what it filled in.
 */
int generic_find(char *arg, bitvector_t bitvector, Character * ch,
		 Character ** tar_ch, Object ** tar_obj)
{
  int i, found, number;
  char name_val[MAX_INPUT_LENGTH];
  char *name = name_val;

  *tar_ch = NULL;
  *tar_obj = NULL;

  one_argument(arg, name);

  if (!*name)
    return (0);
  if (!(number = get_number(&name)))
    return (0);

  transl_name(arg);

  if (IS_SET(bitvector, FIND_CHAR_ROOM)) {	/* Find person in room */
    if ((*tar_ch = get_char_room_vis(ch, name, &number)) != NULL)
      return (FIND_CHAR_ROOM);
  }

  if (IS_SET(bitvector, FIND_CHAR_WORLD)) {
    if ((*tar_ch = get_char_world_vis(ch, name, &number)) != NULL)
      return (FIND_CHAR_WORLD);
  }

  if (IS_SET(bitvector, FIND_OBJ_EQUIP)) {
    for (found = FALSE, i = 0; i < NUM_WEARS && !found; i++)
      if (GET_EQ(ch, i) && isname(name, GET_OBJ_KEYWORD(GET_EQ(ch, i))) && --number == 0) {
	*tar_obj = GET_EQ(ch, i);
	found = TRUE;
      }
    if (found)
      return (FIND_OBJ_EQUIP);
  }

  if (IS_SET(bitvector, FIND_OBJ_INV)) {
    if ((*tar_obj = get_obj_in_list_vis(ch, name, &number, &ch->carrying)) != NULL)
      return (FIND_OBJ_INV);
  }

  if (IS_SET(bitvector, FIND_OBJ_ROOM)) {
    if ((*tar_obj = get_obj_in_list_vis(ch, name, &number, &IN_ROOM(ch)->contents)) != NULL)
      return (FIND_OBJ_ROOM);
  }

  if (IS_SET(bitvector, FIND_OBJ_WORLD)) {
    if ((*tar_obj = get_obj_vis(ch, name, &number)))
      return (FIND_OBJ_WORLD);
  }

  return (0);
}


/* a function to scan for "all" or "all.x" */
int find_all_dots(char *arg)
{
  if (!strcasecmp(arg, "all") ||
      !strcasecmp(arg, "tudo") ||
      !strcasecmp(arg, "todos") ||
      !strcasecmp(arg, "todas"))
    return (FIND_ALL);
  else if (!strncasecmp(arg, "all.", 4)) {
    strcpy(arg, arg + 4);
    return (FIND_ALLDOT);
  } else if (!strncasecmp(arg, "tudo.", 5)) {
    strcpy(arg, arg + 5);
    return (FIND_ALLDOT);
  } else if (!strncasecmp(arg, "todos.", 6) ||
	     !strncasecmp(arg, "todas.", 6)) {
    strcpy(arg, arg + 6);
    return (FIND_ALLDOT);
  } else
    return (FIND_INDIV);
}
