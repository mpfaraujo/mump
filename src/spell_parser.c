/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: spell_parser.c
 *  Usage: top-level magic routines; outside points of entry to magic sys.
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "object.h"
#include "room.h"
#include "class.h"

#include "interpreter.h"
#include "spells.h"
#include "handler.h"
#include "fight.h"
#include "db.h"

struct spell_info_type spell_info[TOP_SPELL_DEFINE + 1];

#define SINFO spell_info[spellnum]


/* Command definitions ______________________________________________________ */
game_command_func do_cast;

Command cmd_cast	= { 1, POS_SITTING, do_cast };


/* Local function prototypes ________________________________________________ */
void say_spell(Character * ch, int spellnum, Character * tch, Object * tobj);
void spello(int spl, const char *name, int max_mana, int min_mana, int mana_change, int minpos, int targets, int violent, int routines, const char *wearoff);
int mag_manacost(Character * ch, int spellnum);
void unused_spell(int spl);
void mag_assign_spells(void);

/*
 * This arrangement is pretty stupid, but the number of skills is limited by
 * the playerfile.  We can arbitrarily increase the number of skills by
 * increasing the space in the playerfile. Meanwhile, 200 should provide
 * ample slots for skills.
 */

struct syllable {
  const char *org;
  const char *news;
};

struct syllable syls[] = {
  {" ", " "},
  {"ar", "abra"},
  {"ate", "i"},
  {"cau", "kada"},
  {"blind", "nose"},
  {"bur", "mosa"},
  {"cu", "judi"},
  {"de", "oculo"},
  {"dis", "mar"},
  {"ect", "kamina"},
  {"en", "uns"},
  {"gro", "cra"},
  {"light", "dies"},
  {"lo", "hi"},
  {"magi", "kari"},
  {"mon", "bar"},
  {"mor", "zak"},
  {"move", "sido"},
  {"ness", "lacri"},
  {"ning", "illa"},
  {"per", "duda"},
  {"ra", "gru"},
  {"re", "candus"},
  {"son", "sabru"},
  {"tect", "infra"},
  {"tri", "cula"},
  {"ven", "nofo"},
  {"word of", "inset"},
  {"a", "i"}, {"b", "v"}, {"c", "q"}, {"d", "m"}, {"e", "o"}, {"f", "y"},
  {"g", "t"}, {"h", "p"}, {"i", "u"}, {"j", "y"}, {"k", "t"}, {"l", "r"},
  {"m", "w"}, {"n", "b"}, {"o", "a"}, {"p", "s"}, {"q", "d"}, {"r", "f"},
  {"s", "g"}, {"t", "h"}, {"u", "e"}, {"v", "z"}, {"w", "x"}, {"x", "n"},
  {"y", "l"}, {"z", "k"}, {"", ""}
};

const char *unused_spellname = "!UNUSED!"; /* So we can get &unused_spellname */

/* Functions ________________________________________________________________ */
int mag_manacost(Character * ch, int spellnum)
{
  if (HAS_HOLYPOWER(ch, LVL_DEMIGOD))
    return (0);

  if (SINFO.min_level[(int) GET_CLASS(ch)] >= GET_LEVEL(ch))
    return (SINFO.mana_max);

  return MAX(SINFO.mana_max - (SINFO.mana_change * (GET_LEVEL(ch) -
      SINFO.min_level[(int) GET_CLASS(ch)])), SINFO.mana_min);
}


/* say_spell erodes buf, buf1, buf2 */
/* -- jr - 02/07/99 * Imms can see the names of all spells. */
void say_spell(Character * ch, int spellnum, Character * tch,
	            Object * tobj)
{
  char lbuf[256];
  const char *format;

  Character *i;
  int j, ofs = 0;

  *buf = '\0';
  strcpy(lbuf, skill_name(spellnum));

  while (lbuf[ofs]) {
    for (j = 0; *(syls[j].org); j++) {
      if (!strncmp(syls[j].org, lbuf + ofs, strlen(syls[j].org))) {
	strcat(buf, syls[j].news);
	ofs += strlen(syls[j].org);
	break;
      }
    }
    /* i.e., we didn't find a match in syls[] */
    if (!*syls[j].org) {
      log(logWarn, 0, "No entry in syllable table for substring of '%s'", lbuf);
      ofs++;
    }
  }

  if (tch != NULL && IN_ROOM(tch) == IN_ROOM(ch)) {
    if (tch == ch)
      format = "$n fecha seus olhos e expressa as palavras, '%s'.";
    else
      format = "$n olha para $N e expressa as palavras, '%s'.";
  } else if (tobj != NULL &&
	     (tobj->in_room == IN_ROOM(ch) || tobj->carried_by == ch))
    format = "$n olha para $p e expressa as palavras, '%s'.";
  else
    format = "$n expressa as palavras, '%s'.";

  sprintf(buf1, format, skill_name(spellnum));
  sprintf(buf2, format, buf);

  /*
   * Rooms with broadcast option set, we sould use the act().
   * This is a hack.
   *  -- jr - Oct 07, 2001
   */
  if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_BROADCAST))
    act(buf2, FALSE, ch, tobj, tch, TO_NOTVICT);
  else {
    LIST_FOR(IN_ROOM(ch)->people, i, l_room) {
      if (i == ch || i == tch || !i->desc || !AWAKE(i))
	continue;
      if ((GET_CLASS(ch) == GET_CLASS(i)) || (GET_LEVEL(i) >= LVL_IMMORT))
	perform_act(buf1, ch, tobj, tch, i, NULL);
      else
	perform_act(buf2, ch, tobj, tch, i, NULL);
    }
  }

  if (tch != NULL && tch != ch && IN_ROOM(tch) == IN_ROOM(ch)) {
    sprintf(buf1, "$n olha para você e expressa as palavras, '%s'.",
	    (GET_CLASS(ch) == GET_CLASS(tch)) || (GET_LEVEL(tch) >= LVL_IMMORT)
	     ? skill_name(spellnum) : buf);
    act(buf1, FALSE, ch, NULL, tch, TO_VICT);
  }
}

/*
 * This function should be used anytime you are not 100% sure that you have
 * a valid spell/skill number.  A typical for() loop would not need to use
 * this because you can guarantee > 0 and <= TOP_SPELL_DEFINE.
 */
const char *skill_name(int num)
{
  if (num > 0 && num <= TOP_SPELL_DEFINE)
    return (spell_info[num].name);
  else if (num == -1)
    return ("UNUSED");
  else
    return ("UNDEFINED");
}


int find_skill_num(char *name)
{
  int index, ok;
  char *temp, *temp2;
  char first[256], first2[256];

  for (index = 1; index <= TOP_SPELL_DEFINE; index++) {
    if (is_abbrev(name, spell_info[index].name))
      return (index);

    ok = TRUE;
    /* It won't be changed, but other uses of this function elsewhere may. */
    temp = any_one_arg((char *)spell_info[index].name, first);
    temp2 = any_one_arg(name, first2);
    while (*first && *first2 && ok) {
      if (!is_abbrev(first2, first))
	ok = FALSE;
      temp = any_one_arg(temp, first);
      temp2 = any_one_arg(temp2, first2);
    }

    if (ok && !*first2)
      return (index);
  }

  return (-1);
}



/*
 * This function is the very heart of the entire magic system.  All
 * invocations of all types of magic -- objects, spoken and unspoken PC
 * and NPC spells, the works -- all come through this function eventually.
 * This is also the entry point for non-spoken or unrestricted spells.
 * Spellnum 0 is legal but silently ignored here, to make callers simpler.
 */
#define MANUAL_SPELL(name)	name(spellnum, level, caster, cvict, ovict);
int call_magic(Character * caster, Character * cvict,
	     Object * ovict, int spellnum, int level, int casttype)
{
  int savetype;

  if (spellnum < 1 || spellnum > TOP_SPELL_DEFINE)
    return (0);

  if (!HAS_HOLYPOWER(caster, LVL_GRGOD)) {
    if (ROOM_FLAGGED(IN_ROOM(caster), ROOM_NOMAGIC)) {
      ch_printf(caster, "Sua magia congela repentinamente e morre.\r\n");
      act("A magia de $n congela repentinamente e morre.", FALSE, caster, 0, 0, TO_ROOM);
      return (0);
    }
    if (SINFO.violent || IS_SET(SINFO.routines, MAG_DAMAGE)) {
      if (ROOM_FLAGGED(IN_ROOM(caster), ROOM_PEACEFUL)) {
	ch_printf(caster, "Um flash de luzes brancas preenchem a sala, consumindo sua magia violenta!\r\n");
	act("Luzes brancas repentinamente preenchem a sala e somem logo em seguida.", FALSE, caster, 0, 0, TO_ROOM);
	return (0);
      }
      if (cvict && caster != cvict &&
	  IS_PC_NOKILLER(caster) && IS_PC_NOKILLER(cvict)) {
	act("Use 'murder' se você realmente deseja atacar $N.", FALSE, caster, 0, cvict, TO_CHAR);
	return (0);
      }
    }
  }

  /* determine the type of saving throw */
  switch (casttype) {
    case CAST_STAFF:
    case CAST_SCROLL:
    case CAST_POTION:
    case CAST_WAND:
      savetype = SAVING_ROD;
      break;
    case CAST_SPELL:
      savetype = SAVING_SPELL;
      break;
    default:
      savetype = SAVING_BREATH;
      break;
  }

  if (IS_PC(caster) && BETWEEN(GET_LEVEL(caster), LVL_IMMORT, LVL_DEMIGOD)) {
      /* -- jr - 12/12/99 * ImmLog for CAST */
    if (cvict && IS_PC_MORT(cvict))
      log(logNrm, LVL_GRGOD, "(ImmLog) %s: CAST '%s' upon %s.",
	  GET_NAME(caster), spell_info[spellnum].name, GET_NAME(cvict));
  }

  if (IS_SET(SINFO.routines, MAG_DAMAGE))
    if (mag_damage(level, caster, cvict, spellnum, savetype) < 0)
      return (1);	/* Successful and target died, don't cast again. */

  if (IS_SET(SINFO.routines, MAG_AFFECTS))
    mag_affects(level, caster, cvict, spellnum, savetype);

  if (IS_SET(SINFO.routines, MAG_UNAFFECTS))
    mag_unaffects(level, caster, cvict, spellnum, savetype);

  if (IS_SET(SINFO.routines, MAG_POINTS))
    mag_points(level, caster, cvict, spellnum, savetype);

  if (IS_SET(SINFO.routines, MAG_ALTER_OBJS))
    mag_alter_objs(level, caster, ovict, spellnum, savetype);

  if (IS_SET(SINFO.routines, MAG_GROUPS))
    mag_groups(level, caster, spellnum, savetype);

  if (IS_SET(SINFO.routines, MAG_MASSES))
    mag_masses(level, caster, spellnum, savetype);

  if (IS_SET(SINFO.routines, MAG_AREAS))
    mag_areas(level, caster, spellnum, savetype);

  if (IS_SET(SINFO.routines, MAG_SUMMONS))
    mag_summons(level, caster, ovict, spellnum, savetype);

  if (IS_SET(SINFO.routines, MAG_CREATIONS))
    mag_creations(level, caster, spellnum);

  if (IS_SET(SINFO.routines, MAG_MANUAL))
    switch (spellnum) {
      case SPELL_CHARM:
	MANUAL_SPELL(spell_charm);
	break;
      case SPELL_CREATE_WATER:
	MANUAL_SPELL(spell_create_water);
	break;
      case SPELL_DETECT_POISON:
	MANUAL_SPELL(spell_detect_poison);
	break;
      case SPELL_VENTRILOQUATE:
	MANUAL_SPELL(spell_ventriloquate);
	break;
      case SPELL_ENCHANT_WEAPON:
	MANUAL_SPELL(spell_enchant_weapon);
	break;
      case SPELL_MAGE_IDENTIFY:
	MANUAL_SPELL(spell_identify);
	break;
      case SPELL_IDENTIFY:
	MANUAL_SPELL(spell_identify);
	break;
      case SPELL_LOCATE_OBJECT:
	MANUAL_SPELL(spell_locate_object);
	break;
      case SPELL_SUMMON:
	MANUAL_SPELL(spell_summon);
	break;
      case SPELL_WORD_OF_RECALL:
	MANUAL_SPELL(spell_recall);
	break;
      case SPELL_RAISE_DEAD:
	MANUAL_SPELL(spell_raise_dead);
	break;
      case SPELL_RESSURECT:
	MANUAL_SPELL(spell_ressurect);
	break;
      case SPELL_VAMP_TOUCH:
	MANUAL_SPELL(spell_vamp_touch);
	break;
      case SPELL_YOUTH:
	MANUAL_SPELL(spell_youth);
	break;
      case SPELL_PORTAL:
	MANUAL_SPELL(spell_portal);
	break;
      case SPELL_TELEPORT:
	MANUAL_SPELL(spell_teleport);
	break;
      case SPELL_FURY_OF_AIR:
	MANUAL_SPELL(spell_fury_air);
	break;
      case SPELL_CREATE_NECTAR:
	MANUAL_SPELL(spell_create_nectar);
	break;
      /*
       * Now, more spells other than improved armor need to clean weaker
       * spells from the character, including armor.
       *
       *  -- mp - Nov 27, 2001
       */
      case SPELL_ARMOR:
      case SPELL_IMPROVED_ARMOR:
      case SPELL_SKIN_LIKE_ROCK:
      case SPELL_SKIN_LIKE_STEEL:
      case SPELL_SKIN_LIKE_DIAMOND:
	MANUAL_SPELL(spell_armor);
	break;
    }

  return (1);
}
#undef MANUAL_SPELL

/*
 * mag_objectmagic: This is the entry-point for all magic items.  This should
 * only be called by the 'quaff', 'use', 'recite', etc. routines.
 *
 * For reference, object values 0-3:
 * staff  - [0]	level	[1] max charges	[2] num charges	[3] spell num
 * wand   - [0]	level	[1] max charges	[2] num charges	[3] spell num
 * scroll - [0]	level	[1] spell num	[2] spell num	[3] spell num
 * potion - [0] level	[1] spell num	[2] spell num	[3] spell num
 *
 * Staves and wands will default to level 14 if the level is not specified;
 * the DikuMUD format did not specify staff and wand levels in the world
 * files (this is a CircleMUD enhancement).
 */

void mag_objectmagic(Character * ch, Object * obj, char *argument)
{
  int i, k;
  Character *tch = NULL;
  Object *tobj = NULL;

  one_argument(argument, arg);

  k = generic_find(arg, FIND_CHAR_ROOM | FIND_OBJ_INV | FIND_OBJ_ROOM |
		   FIND_OBJ_EQUIP, ch, &tch, &tobj);

  switch (GET_OBJ_TYPE(obj)) {
    case ITEM_STAFF:
      act("Você bate $p três vezes no chão.", FALSE, ch, obj, 0, TO_CHAR);
      if (GET_OBJ_ACT_DESCR(obj))
	act(GET_OBJ_ACT_DESCR(obj), FALSE, ch, obj, 0, TO_ROOM);
      else
	act("$n bate $p três vezes no chão.", FALSE, ch, obj, 0, TO_ROOM);

      if (GET_OBJ_VAL(obj, 2) <= 0) {
	ch_printf(ch, "Parece estar sem poderes.\r\n");
	act("Aparentemente, nada aconteceu.", FALSE, ch, obj, 0, TO_ROOM);
      } else {
	GET_OBJ_VAL(obj, 2)--;
	GET_WAIT_STATE(ch) += PULSE_VIOLENCE;

	if (GET_LEVEL(ch) < GET_OBJ_LEVEL(obj)) {
	  ch_printf(ch, "$p brilha, mas nada acontece.\r\n");
	  act("Aparentemente, nada aconteceu.", FALSE, ch, obj, 0, TO_ROOM);
	} else {
	  /* Level to cast spell at. */
	  k = GET_OBJ_VAL(obj, 0) ? GET_OBJ_VAL(obj, 0) : DEFAULT_STAFF_LVL;

	  /*
	   * Problem : Area/mass spells on staves can cause crashes.
	   * Solution: Remove the special nature of area/mass spells on staves.
	   * Problem : People like that behavior.
	   * Solution: We special case the area/mass spells here.
	   *
	   * -- jr - Oct 28, 2001
	   * What?? Casting the area spell one time for each character on the
	   * room?? Those CircleMUD guys are mad! Fixed.
	   */
	  if (HAS_SPELL_ROUTINE(GET_OBJ_VAL(obj, 3), MAG_MASSES | MAG_AREAS)) {
	    call_magic(ch, NULL, NULL, GET_OBJ_VAL(obj, 3), k, CAST_STAFF);
	  } else {
	    LIST_FOR(IN_ROOM(ch)->people, tch, l_room)
	      if (ch != tch)
		call_magic(ch, tch, NULL, GET_OBJ_VAL(obj, 3), k, CAST_STAFF);
	  }
	}
      }
      break;
    case ITEM_WAND:
      if (k == FIND_CHAR_ROOM) {
	if (tch == ch) {
	  act("Você aponta $p para sí mesm$r.", FALSE, ch, obj, 0, TO_CHAR);
	  act("$n aponta $p para sí mesm$r.", FALSE, ch, obj, 0, TO_ROOM);
	} else {
	  act("Você aponta $p para $N.", FALSE, ch, obj, tch, TO_CHAR);
	  if (GET_OBJ_ACT_DESCR(obj))
	    act(GET_OBJ_ACT_DESCR(obj), FALSE, ch, obj, tch, TO_ROOM);
	  else
	    act("$n aponta $p para $N.", TRUE, ch, obj, tch, TO_ROOM);
	}
      } else if (tobj != NULL) {
	act("Você encosta $p em $P.", FALSE, ch, obj, tobj, TO_CHAR);
	if (GET_OBJ_ACT_DESCR(obj))
	  act(GET_OBJ_ACT_DESCR(obj), FALSE, ch, obj, tobj, TO_ROOM);
	else
	  act("$n encosta $p em $P.", TRUE, ch, obj, tobj, TO_ROOM);
      } else if (IS_SET(spell_info[GET_OBJ_VAL(obj, 3)].routines, MAG_AREAS | MAG_MASSES)) {
	/* Wands with area spells don't need to be pointed. */
	act("Você aponta $p ao redor.", FALSE, ch, obj, NULL, TO_CHAR);
	act("$n aponta $p ao redor.", TRUE, ch, obj, NULL, TO_ROOM);
      } else {
	act("Para onde $p deve ser apontado?", FALSE, ch, obj, NULL, TO_CHAR);
	return;
      }

      if (GET_OBJ_VAL(obj, 2) <= 0) {
	ch_printf(ch, "Parece estar sem poderes.\r\n");
	act("Aparentemente, nada aconteceu.", FALSE, ch, obj, 0, TO_ROOM);
      } else {
	GET_OBJ_VAL(obj, 2)--;
	GET_WAIT_STATE(ch) += PULSE_VIOLENCE;

	if (GET_LEVEL(ch) < GET_OBJ_LEVEL(obj)) {
	  ch_printf(ch, "$p brilha, mas nada acontece.\r\n");
	  act("Aparentemente, nada aconteceu.", FALSE, ch, obj, 0, TO_ROOM);
	} else {
	  if (GET_OBJ_VAL(obj, 0))
	    call_magic(ch, tch, tobj, GET_OBJ_VAL(obj, 3),
		       GET_OBJ_VAL(obj, 0), CAST_WAND);
	  else
	    call_magic(ch, tch, tobj, GET_OBJ_VAL(obj, 3),
		       DEFAULT_WAND_LVL, CAST_WAND);
	}
      }
      break;
    case ITEM_SCROLL:
      if (*arg) {
	if (!k) {
	  act("Não há nada aqui que possa ser afetado por $p.", FALSE, ch, obj, NULL, TO_CHAR);
	  return;
	}
      } else
	tch = ch;

      act("Você recita $p, que dissolve.", TRUE, ch, obj, 0, TO_CHAR);
      if (GET_OBJ_ACT_DESCR(obj))
	act(GET_OBJ_ACT_DESCR(obj), FALSE, ch, obj, NULL, TO_ROOM);
      else
	act("$n recita $p.", FALSE, ch, obj, NULL, TO_ROOM);

      GET_WAIT_STATE(ch) += PULSE_VIOLENCE;

      if (GET_LEVEL(ch) < GET_OBJ_LEVEL(obj)) {
	ch_printf(ch, "Estranhamente, nada aconteceu.\r\n");
	act("Aparentemente, nada aconteceu.", FALSE, ch, obj, 0, TO_ROOM);
      } else {
	for (i = 1; i <= 3; i++)
	  if (call_magic(ch, tch, tobj, GET_OBJ_VAL(obj, i),
			 GET_OBJ_VAL(obj, 0), CAST_SCROLL) <= 0)
	    break;
      }

      if (obj != NULL)
	destroy_object(obj);
      break;
    case ITEM_POTION:
      tch = ch;
      act("Você toma $p.", FALSE, ch, obj, NULL, TO_CHAR);
      if (GET_OBJ_ACT_DESCR(obj))
	act(GET_OBJ_ACT_DESCR(obj), FALSE, ch, obj, NULL, TO_ROOM);
      else
	act("$n toma $p.", TRUE, ch, obj, NULL, TO_ROOM);

      WAIT_STATE(ch, PULSE_VIOLENCE);

      if (GET_LEVEL(ch) < GET_OBJ_LEVEL(obj)) {
	ch_printf(ch, "Você sente um gosto estranho, e nada acontece...\r\n");
	act("Aparentemente, nada aconteceu.", FALSE, ch, obj, 0, TO_ROOM);
      } else {
	for (i = 1; i <= 3; i++)
	  if (call_magic(ch, ch, NULL, GET_OBJ_VAL(obj, i),
			   GET_OBJ_VAL(obj, 0), CAST_POTION) <= 0)
	    break;
      }

      if (obj != NULL)
	destroy_object(obj);
      break;
    default:
      log(logError, 0, "Unknown object_type %d in mag_objectmagic.", GET_OBJ_TYPE(obj));
      break;
  }
}


/*
 * cast_spell is used generically to cast any spoken spell, assuming we
 * already have the target char/obj and spell number.  It checks all
 * restrictions, etc., prints the words, etc.
 *
 * Entry point for NPC casts.  Recommended entry point for spells cast
 * by NPCs via specprocs.
 */

int cast_spell(Character * ch, Character * tch, Object * tobj, int spellnum)
{
  if (spellnum < 0 || spellnum > TOP_SPELL_DEFINE) {
    log(logError, 0, "cast_spell trying to call spellnum %d/%d", spellnum,
	TOP_SPELL_DEFINE);
    return (0);
  }

  if (GET_POS(ch) < SINFO.min_position) {
    switch (GET_POS(ch)) {
      case POS_SLEEPING:
	ch_printf(ch, "Você sonha com grandes poderes mágicos.\r\n");
	break;
      case POS_RESTING:
	ch_printf(ch, "Você não pode se concentrar enquanto descansa.\r\n");
	break;
      case POS_SITTING:
	ch_printf(ch, "Você não pode fazer isso sentado!\r\n");
	break;
      case POS_FIGHTING:
	ch_printf(ch, "Impossível!  Você não pode se concentrar o suficiente!\r\n");
	break;
      default:
	ch_printf(ch, "Você não pode fazer muito disso!\r\n");
	break;
    }
    return (0);
  }
  if (PLR_FLAGGED(ch, PLR_TRNS) /* && !IS_SET(SINFO.targets. TAR_TRNS) */) {
    act("Você não pode lançar essa magia!", FALSE, ch, 0, 0, TO_CHAR);
    return (0);
  }
  if (AFF_FLAGGED(ch, AFF_CHARM) && (ch->master == tch)) {
    act("Você tem medo de machucar $X(seu mestre,sua mestra)!", FALSE, ch, 0, tch, TO_CHAR);
    return (0);
  }
  if ((tch != ch) && IS_SET(SINFO.targets, TAR_SELF_ONLY)) {
    act("Você só pode lançar essa magia em você mesm$r!", FALSE, ch, 0, 0, TO_CHAR);
    return (0);
  }
  if ((tch == ch) && IS_SET(SINFO.targets, TAR_NOT_SELF)) {
    act("Você não pode lançar essa magia em você mesm$r!", FALSE, ch, 0, 0, TO_CHAR);
    return (0);
  }
  if (IS_SET(SINFO.routines, MAG_GROUPS) && !AFF_FLAGGED(ch, AFF_GROUP)) {
    act("Você não pode lançar essa magia se não estiver em grupo!", FALSE, ch, 0, 0, TO_CHAR);
    return (0);
  }
  send_to_char(OK, ch);
  say_spell(ch, spellnum, tch, tobj);

  return (call_magic(ch, tch, tobj, spellnum, GET_LEVEL(ch), CAST_SPELL));
}


/*
 * do_cast is the entry point for PC-casted spells.  It parses the arguments,
 * determines the spell number and finds a target, throws the die to see if
 * the spell can be cast, checks for sufficient mana and subtracts it, and
 * passes control to cast_spell().
 */

ACMD(do_cast)
{
  Character *tch = NULL;
  Object *tobj = NULL;
  char *s, *t;
  int mana, spellnum, i, target = 0;

  if (IS_NPC(ch))
    return;

  skip_spaces(&argument);

  if (*argument == '\0') {
    ch_printf(ch, "O quê e aonde?\r\n");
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

  spellnum = find_skill_num(s);

  if ((spellnum < 1) || (spellnum > MAX_SPELLS)) {
    ch_printf(ch, "Lançar o quê?!?\r\n");
    return;
  }
  if (GET_LEVEL(ch) < SINFO.min_level[(int) GET_CLASS(ch)]
      && GET_SKILL_PRAC(ch, spellnum) == 0) {
    ch_printf(ch, "Você não conhece esta magia!\r\n");
    return;
  }
  if (GET_SKILL_PRAC(ch, spellnum) == 0) {
    act("Você não está familiarizad$r com esta magia.", FALSE, ch, NULL, NULL, TO_CHAR);
    return;
  }
  /* Find the target */
  if (t != NULL) {
    one_argument(strcpy(arg, t), t);
    skip_spaces(&t);
    transl_name(t);
  }
  if (IS_SET(SINFO.targets, TAR_IGNORE)) {
    target = TRUE;
  } else if (t != NULL && *t) {
    if (!target && IS_SET(SINFO.targets, TAR_OBJ_INV))
      if ((tobj = get_obj_in_list_vis(ch, t, NULL, &ch->carrying)) != NULL)
	target = TRUE;

    if (!target && IS_SET(SINFO.targets, TAR_OBJ_EQUIP))
      for (i = 0; !target && i < NUM_WEARS; i++)
	if (GET_EQ(ch, i) && isname(t, GET_OBJ_KEYWORD(GET_EQ(ch, i)))) {
	  tobj = GET_EQ(ch, i);
	  target = TRUE;
	}

    if (!target && (IS_SET(SINFO.targets, TAR_CHAR_ROOM)))
      if ((tch = get_char_vis(ch, t, NULL, FIND_CHAR_ROOM)) != NULL)
	target = TRUE;

    if (!target && IS_SET(SINFO.targets, TAR_OBJ_ROOM))
      if ((tobj = get_obj_in_list_vis(ch, t, NULL, &IN_ROOM(ch)->contents)) != NULL)
	target = TRUE;

    if (!target && IS_SET(SINFO.targets, TAR_CHAR_WORLD))
      if ((tch = get_char_vis(ch, t, NULL, FIND_CHAR_WORLD)) != NULL)
	target = TRUE;

    if (!target && IS_SET(SINFO.targets, TAR_OBJ_WORLD))
      if ((tobj = get_obj_vis(ch, t, NULL)) != NULL)
	target = TRUE;

  } else {			/* if target string is empty */
    if (!target && IS_SET(SINFO.targets, TAR_FIGHT_SELF))
      if (FIGHTING(ch) != NULL) {
	tch = ch;
	target = TRUE;
      }
    if (!target && IS_SET(SINFO.targets, TAR_FIGHT_VICT))
      if (FIGHTING(ch) != NULL) {
	tch = FIGHTING(ch);
	target = TRUE;
      }
    /* if no target specified, and the spell isn't violent, default to self */
    if (!target && IS_SET(SINFO.targets, TAR_CHAR_ROOM) &&
	!SINFO.violent) {
      tch = ch;
      target = TRUE;
    }
    if (!target) {
      ch_printf(ch, "Sobre %s esta magia deve ser lançada?\r\n",
	 IS_SET(SINFO.targets, TAR_OBJ_ROOM | TAR_OBJ_INV | TAR_OBJ_WORLD | TAR_OBJ_EQUIP)
	 ? "o quê" : "quem");
      return;
    }
  }

  if (target && (tch == ch) && SINFO.violent) {
    act("Você não pode lançar em você mesm$r -- pode ser ruim para sua saúde!", FALSE, ch, NULL, NULL, TO_CHAR);
    return;
  }
  if (!target) {
    ch_printf(ch, "Não foi possível encontrar o alvo de sua magia!\r\n");
    return;
  }

  mana = mag_manacost(ch, spellnum);

  if (mana > 0 && GET_MANA(ch) < mana) {
    ch_printf(ch, "Você não tem energia para lançar esta magia!\r\n");
    return;
  }

  /* You throws the dice and you takes your chances.. 101% is total failure */
  if (number(0, 101) > GET_SKILL_PRAC(ch, spellnum)) {
    WAIT_STATE(ch, PULSE_VIOLENCE);
    if (!tch || !skill_message(0, ch, tch, spellnum))
      ch_printf(ch, "Você perde a concentração!\r\n");
    if (mana > 0)
      GET_MANA(ch) = MAX(0, MIN(GET_MAX_MANA(ch), GET_MANA(ch) - (mana / 2)));
    if (SINFO.violent && tch && IS_NPC(tch))
      hit(tch, ch, TYPE_UNDEFINED);
  } else { /* cast spell returns 1 on success; subtract mana & set waitstate */
    if (cast_spell(ch, tch, tobj, spellnum)) {
      if (!HAS_HOLYPOWER(ch, LVL_GOD))
	GET_WAIT_STATE(ch) += PULSE_VIOLENCE;
      if (mana > 0)
	GET_MANA(ch) = MAX(0, MIN(GET_MAX_MANA(ch), GET_MANA(ch) - mana));
    }
  }
}


void spell_level(int spell, int chclass, int level)
{
  int bad = 0;

  if (spell < 0 || spell > TOP_SPELL_DEFINE) {
    log(logError, 0, "attempting assign to illegal spellnum %d/%d",
	spell, TOP_SPELL_DEFINE);
    return;
  }

  if (chclass < 0 || chclass >= NUM_CLASSES) {
    log(logError, 0, "assigning '%s' to illegal class %d/%d",
	skill_name(spell), chclass, NUM_CLASSES - 1);
    bad = 1;
  }

  if (level < 1 || level > LVL_IMPL) {
    log(logError, 0, "assigning '%s' to illegal level %d/%d",
	skill_name(spell), level, LVL_IMPL);
    bad = 1;
  }

  if (!bad)
    spell_info[spell].min_level[chclass] = level;
}


void improve_skill(Character *ch, int skill, int difficult) {
  int learned = GET_SKILL_PRAC(ch, skill);

  if (learned >= spell_info[skill].max_improv)
    return;
  if (SKL_FLAGGED(ch, skill, SKL_RETAIN | SKL_BLOCK))
    return;
  if (difficult && number(0, difficult))
    return;

  learned += 2;
  GET_SKILL_PRAC(ch, skill) = MIN(learned, spell_info[skill].max_improv);

  ch_printf(ch, "Você aperfeiçoa %ssua técnica na %s %s.\r\n",
	    learned >= spell_info[skill].max_improv ? "ao máximo " : "",
	    PRAC_NAME(skill), skill_name(skill));
}


void worsen_skill(Character *ch, int skill) {
  int learned = GET_SKILL_PRAC(ch, skill);
  int max_learn;

  if (learned <= 0)
    return;
  if (SKL_FLAGGED(ch, skill, SKL_BLOCK))
    return;
  if (GET_LEVEL(ch) >= LVL_DEMIGOD)
    return;

  max_learn =
    GET_LEVEL(ch) >= LVL_DEMIGOD ? GOD_LEARNED_PERC :
    GET_LEVEL(ch) >= LVL_IMMORT ? IMM_LEARNED_PERC :
    MIN(LEARNED(ch), spell_info[skill].max_learn);

  if (learned > spell_info[skill].max_learn)
    learned -= 2;
  else
    learned -= 10;

  GET_SKILL_PRAC(ch, skill) = MAX(learned, 0);

  ch_printf(ch, "Sua técnica na %s %s se deteriora%s.\r\n",
	    PRAC_NAME(skill), skill_name(skill),
	    learned >= spell_info[skill].max_improv ? " totalmente" : "");
}


/* Assign the spells on boot up */
void spello(int spl, const char *name, int max_mana, int min_mana,
	    int mana_change, int minpos, int targets, int violent, int routines,
	    const char *wearoff)
{
  int i;

  for (i = 0; i < NUM_CLASSES; i++)
    spell_info[spl].min_level[i] = LVL_IMMORT;
  spell_info[spl].mana_max = max_mana;
  spell_info[spl].mana_min = min_mana;
  spell_info[spl].mana_change = mana_change;
  spell_info[spl].max_learn = 100;
  spell_info[spl].max_improv = 0;
  spell_info[spl].min_position = minpos;
  spell_info[spl].targets = targets;
  spell_info[spl].violent = violent;
  spell_info[spl].routines = routines;
  spell_info[spl].name = name;
  spell_info[spl].wear_off_msg = wearoff;
}


void unused_spell(int spl)
{
  int i;

  for (i = 0; i < NUM_CLASSES; i++)
    spell_info[spl].min_level[i] = LVL_IMPL + 1;
  spell_info[spl].mana_max = 0;
  spell_info[spl].mana_min = 0;
  spell_info[spl].mana_change = 0;
  spell_info[spl].max_learn = 0;
  spell_info[spl].max_improv = 0;
  spell_info[spl].min_position = 0;
  spell_info[spl].targets = 0;
  spell_info[spl].violent = 0;
  spell_info[spl].routines = 0;
  spell_info[spl].name = unused_spellname;
}

#define skillo(skill, name) spello(skill, name, 0, 0, 0, 0, 0, 0, 0, NULL);


/*
 * Arguments for spello calls:
 *
 * spellnum, spellname, maxmana, minmana, manachng, minpos, targets, violent?,
 * routines.
 *
 * spellnum:  Number of the spell.  Usually the symbolic name as defined in
 * spells.h (such as SPELL_HEAL).
 *
 * spellname: The name of spell.
 *
 * maxmana :  The maximum mana this spell will take (i.e., the mana it
 * will take when the player first gets the spell).
 *
 * minmana :  The minimum mana this spell will take, no matter how high
 * level the caster is.
 *
 * manachng:  The change in mana for the spell from level to level.  This
 * number should be positive, but represents the reduction in mana cost as
 * the caster's level increases.
 *
 * minpos  :  Minimum position the caster must be in for the spell to work
 * (usually fighting or standing). targets :  A "list" of the valid targets
 * for the spell, joined with bitwise OR ('|').
 *
 * violent :  TRUE or FALSE, depending on if this is considered a violent
 * spell and should not be cast in PEACEFUL rooms or on yourself.  Should be
 * set on any spell that inflicts damage, is considered aggressive (i.e.
 * charm, curse), or is otherwise nasty.
 *
 * routines:  A list of magic routines which are associated with this spell
 * if the spell uses spell templates.  Also joined with bitwise OR ('|').
 *
 * See the CircleMUD documentation for a more detailed description of these
 * fields.
 */

/*
 * NOTE: SPELL LEVELS ARE NO LONGER ASSIGNED HERE AS OF Circle 3.0 bpl9.
 * In order to make this cleaner, as well as to make adding new classes
 * much easier, spell levels are now assigned in class.c.  You only need
 * a spello() call to define a new spell; to decide who gets to use a spell
 * or skill, look in class.c.  -JE 5 Feb 1996
 */

void mag_assign_spells(void)
{
  int i;

  /* Do not change the loop below. */
  for (i = 0; i <= TOP_SPELL_DEFINE; i++)
    unused_spell(i);
  /* Do not change the loop above. */

  spello(SPELL_AID, "aid", 180, 120, 5, POS_STANDING,	/* -- jr - 07/09/99 */
	TAR_CHAR_ROOM | TAR_SELF_ONLY, FALSE,
	MAG_AFFECTS | MAG_POINTS | MAG_UNAFFECTS,
	"Você sente seu corpo menos resistente.");

  spello(SPELL_ANIMATE_DEAD, "animate dead", 35, 10, 3, POS_STANDING,
	TAR_OBJ_ROOM, FALSE, MAG_SUMMONS,
	NULL);

  spello(SPELL_ARMOR, "armor", 30, 15, 3, POS_FIGHTING,
	TAR_CHAR_ROOM, FALSE, MAG_AFFECTS | MAG_MANUAL,
	"Você se sente menos protegid$r.");

  spello(SPELL_BREATH, "breath", 30, 15, 3, POS_STANDING,
        TAR_CHAR_ROOM, FALSE, MAG_AFFECTS,
	"Você sente necessidade de respirar novamente.");

  spello(SPELL_IMPROVED_ARMOR, "improved armor", 60, 5, 10, POS_FIGHTING,
	TAR_CHAR_ROOM, FALSE, MAG_AFFECTS | MAG_MANUAL,
	"Você se sente menos protegid$r.");

  spello(SPELL_BLESS, "bless", 35, 5, 3, POS_STANDING,
	TAR_CHAR_ROOM | TAR_OBJ_INV, FALSE, MAG_AFFECTS | MAG_ALTER_OBJS,
	"Você se sente menos abençoad$r.");

  spello(SPELL_BLINDNESS, "blindness", 35, 25, 1, POS_STANDING,
	TAR_CHAR_ROOM | TAR_NOT_SELF, FALSE, MAG_AFFECTS,
	"Você volta a enxergar.");

  spello(SPELL_BURNING_HANDS, "burning hands", 30, 10, 3, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE,
	NULL);

  spello(SPELL_CALL_LIGHTNING, "call lightning", 40, 25, 3, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE,
	NULL);

  spello(SPELL_CHARM, "charm person", 75, 50, 2, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_NOT_SELF, TRUE, MAG_MANUAL,
	"Você se sente mais auto-confiante.");

  spello(SPELL_CHILL_TOUCH, "chill touch", 30, 10, 3, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE | MAG_AFFECTS,
	"Você se sente retomando suas forças.");

  spello(SPELL_CLONE, "clone", 80, 65, 5, POS_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_ONLY, FALSE, MAG_SUMMONS,
	NULL);

  spello(SPELL_COLOR_SPRAY, "color spray", 30, 15, 3, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE,
	NULL);

  spello(SPELL_CONTROL_WEATHER, "control weather", 75, 25, 5, POS_STANDING,
	TAR_IGNORE, FALSE, MAG_MANUAL,
	NULL);

  spello(SPELL_CREATE_FOOD, "create food", 30, 5, 4, POS_STANDING,
	TAR_IGNORE, FALSE, MAG_CREATIONS,
	NULL);

  spello(SPELL_CREATE_WATER, "create water", 30, 5, 4, POS_STANDING,
	TAR_OBJ_INV | TAR_OBJ_EQUIP, FALSE, MAG_MANUAL,
	NULL);

  spello(SPELL_CURE_BLIND, "cure blind", 30, 5, 2, POS_STANDING,
	TAR_CHAR_ROOM, FALSE, MAG_UNAFFECTS,
	NULL);

  spello(SPELL_CURE_CRITIC, "cure critic", 30, 10, 2, POS_FIGHTING,
	TAR_CHAR_ROOM, FALSE, MAG_POINTS,
	NULL);

  spello(SPELL_CURE_LIGHT, "cure light", 30, 10, 2, POS_FIGHTING,
	TAR_CHAR_ROOM, FALSE, MAG_POINTS,
	NULL);

  spello(SPELL_CURSE, "curse", 80, 50, 2, POS_STANDING,
	TAR_CHAR_ROOM | TAR_OBJ_INV, TRUE,
	MAG_AFFECTS | MAG_DAMAGE | MAG_ALTER_OBJS,
	"Você se sente mais otimista.");

  spello(SPELL_DETECT_ALIGN, "detect alignment", 20, 10, 2, POS_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_ONLY, FALSE, MAG_AFFECTS,
	"Você perde sua sensibilidade.");

  spello(SPELL_DETECT_INVIS, "detect invisibility", 20, 10, 2, POS_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_ONLY, FALSE, MAG_AFFECTS,
	"Suas pupilas voltam ao normal.");

  spello(SPELL_DETECT_MAGIC, "detect magic", 20, 10, 2, POS_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_ONLY, FALSE, MAG_AFFECTS,
	"Suas pupilas voltam ao normal.");

  spello(SPELL_DETECT_POISON, "detect poison", 15, 5, 1, POS_STANDING,
	TAR_CHAR_ROOM | TAR_OBJ_INV | TAR_OBJ_ROOM, FALSE, MAG_MANUAL,
	"A detecção de veneno se encerra.");

  spello(SPELL_DISINTEGRATE, "disintegrate", 90, 50, 10, POS_FIGHTING,
        TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE,
	NULL);

  spello(SPELL_DISPEL_EVIL, "dispel evil", 40, 25, 3, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE,
	NULL);

  spello(SPELL_DISPEL_GOOD, "dispel good", 40, 25, 3, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE,
	NULL);

  spello(SPELL_EARTHQUAKE, "earthquake", 40, 25, 3, POS_FIGHTING,
	TAR_IGNORE, TRUE, MAG_AREAS,
	NULL);

  spello(SPELL_ENCHANT_WEAPON, "enchant weapon", 150, 100, 10, POS_STANDING,
	TAR_OBJ_INV, FALSE, MAG_MANUAL,
	NULL);

  spello(SPELL_ENERGY_DRAIN, "energy drain", 40, 25, 1, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE | MAG_MANUAL,
	NULL);

  spello(SPELL_GROUP_ARMOR, "group armor", 50, 30, 2, POS_STANDING,
	TAR_IGNORE, FALSE, MAG_GROUPS,
	NULL);

  spello(SPELL_FIREBALL, "fireball", 40, 30, 2, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE,
	NULL);

  spello(SPELL_FIRESHIELD, "fireshield", 150, 100, 10, POS_STANDING,
        TAR_CHAR_ROOM, FALSE, MAG_AFFECTS,
	"A aura de fogo ao redor de seu corpo desaparece.");

  spello(SPELL_FLY, "fly", 80, 40, 3, POS_FIGHTING,
	TAR_CHAR_ROOM, FALSE, MAG_AFFECTS,
	"Você se sente pesad$r novamente.");

  spello(SPELL_GROUP_HEAL, "group heal", 80, 60, 5, POS_STANDING,
	TAR_IGNORE, FALSE, MAG_GROUPS,
	NULL);

  spello(SPELL_HARM, "harm", 75, 45, 3, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE,
	NULL);

  spello(SPELL_HEAL, "heal", 60, 40, 3, POS_FIGHTING,
	TAR_CHAR_ROOM, FALSE, MAG_POINTS | MAG_UNAFFECTS,
	NULL);

  spello(SPELL_MAGE_IDENTIFY, "identify", 40, 20, 5, POS_STANDING,
        TAR_CHAR_ROOM | TAR_OBJ_INV | TAR_OBJ_EQUIP, FALSE, MAG_MANUAL,
	NULL);

  spello(SPELL_INFRAVISION, "infravision", 25, 10, 1, POS_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_ONLY, FALSE, MAG_AFFECTS,
	"Sua visão noturna parece desaparecer.");

  spello(SPELL_INVISIBLE, "invisibility", 35, 25, 1, POS_STANDING,
	TAR_CHAR_ROOM | TAR_OBJ_INV | TAR_OBJ_ROOM, FALSE, MAG_AFFECTS | MAG_ALTER_OBJS,
	"Você se sente expost$r.");

  spello(SPELL_LIGHTNING_BOLT, "lightning bolt", 30, 15, 1, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE,
	NULL);

  spello(SPELL_LOCATE_OBJECT, "locate object", 25, 20, 1, POS_STANDING,
	TAR_OBJ_WORLD, FALSE, MAG_MANUAL,
	NULL);

  spello(SPELL_MAGIC_MISSILE, "magic missile", 25, 10, 3, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE,
	NULL);

  spello(SPELL_STONESKIN, "stoneskin", 200, 100, 10, POS_STANDING,
	TAR_CHAR_ROOM, FALSE, MAG_AFFECTS,
	"Sua pele perde a dureza.");

  spello(SPELL_PARALYSE, "paralyse", 50, 20, 3, POS_STANDING,
	TAR_CHAR_ROOM | TAR_NOT_SELF, TRUE, MAG_AFFECTS,
	"Você pode andar novamente.");

  spello(SPELL_POISON, "poison", 50, 20, 3, POS_STANDING,
	TAR_CHAR_ROOM | TAR_NOT_SELF | TAR_OBJ_INV, TRUE,
	MAG_AFFECTS | MAG_ALTER_OBJS,
	"Você se sente menos doente.");

  spello(SPELL_PORTAL, "portal", 160, 90, 5, POS_STANDING,  // -- jr - 24/04/99
	TAR_CHAR_WORLD | TAR_NOT_SELF, FALSE, MAG_MANUAL,
	NULL);

  spello(SPELL_PROT_FROM_EVIL, "protection from evil", 40, 10, 3, POS_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_ONLY, FALSE, MAG_AFFECTS,
	"Você se sente menos protegid$r.");

  spello(SPELL_RAISE_DEAD, "raise dead", 100, 60, 8, POS_STANDING,
	TAR_OBJ_ROOM, FALSE, MAG_MANUAL,
	NULL);

  spello(SPELL_REMOVE_CURSE, "remove curse", 45, 25, 5, POS_STANDING,
	TAR_CHAR_ROOM | TAR_OBJ_INV | TAR_OBJ_EQUIP, FALSE,
	MAG_UNAFFECTS | MAG_ALTER_OBJS,
	NULL);

  spello(SPELL_REMOVE_POISON, "remove poison", 40, 8, 4, POS_STANDING,
	TAR_CHAR_ROOM | TAR_OBJ_INV | TAR_OBJ_ROOM, FALSE,
	MAG_UNAFFECTS | MAG_ALTER_OBJS,
	NULL);

  spello(SPELL_RESSURECT, "ressurect", 180, 80, 10, POS_STANDING,
	TAR_OBJ_ROOM | TAR_CHAR_WORLD | TAR_NOT_SELF, FALSE, MAG_MANUAL,
	NULL);

  spello(SPELL_SANCTUARY, "sanctuary", 110, 85, 5, POS_STANDING,
	TAR_CHAR_ROOM, FALSE, MAG_AFFECTS,
	"A aura branca ao redor de seu corpo desaparece.");

  spello(SPELL_SENSE_LIFE, "sense life", 20, 10, 2, POS_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_ONLY, FALSE, MAG_AFFECTS,
	"Você se sente menos sensível às coisas ao seu redor.");

  spello(SPELL_SHOCKING_GRASP, "shocking grasp", 30, 15, 3, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE,
	NULL);

  spello(SPELL_SLEEP, "sleep", 40, 25, 5, POS_STANDING,
	TAR_CHAR_ROOM, TRUE, MAG_AFFECTS,
	"Você se sente menos cansad$r.");

  spello(SPELL_STRENGTH, "strength", 35, 30, 1, POS_STANDING,
	TAR_CHAR_ROOM, FALSE, MAG_AFFECTS,
	"Você se sente mais frac$r.");

  spello(SPELL_SUMMON, "summon", 75, 50, 3, POS_STANDING,
	TAR_CHAR_WORLD | TAR_NOT_SELF, FALSE, MAG_MANUAL,
	NULL);

  spello(SPELL_TALKDEAD, "talk with dead", 50, 20, 5, POS_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_ONLY, FALSE, MAG_AFFECTS,
	"Você não consegue mais sentir o mundo dos mortos.");

  spello(SPELL_TELEPORT, "teleport", 75, 50, 3, POS_STANDING,
	TAR_CHAR_ROOM, FALSE, MAG_MANUAL,
	NULL);

  spello(SPELL_VAMP_TOUCH, "vampiric touch", 30, 15, 1, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_MANUAL,
	NULL);

  spello(SPELL_VENTRILOQUATE, "ventriloquate", 30, 15, 3, POS_FIGHTING,
	TAR_CHAR_ROOM, FALSE, MAG_MANUAL,
	NULL);

  spello(SPELL_WATERWALK, "waterwalk", 80, 40, 5, POS_STANDING,
	TAR_CHAR_ROOM, FALSE, MAG_AFFECTS,
	"Seus pés parecem menos boiantes.");	/* -- jr - 09/07/99 */

  spello(SPELL_WORD_OF_RECALL, "word of recall", 20, 10, 2, POS_STANDING,
	TAR_CHAR_ROOM, FALSE, MAG_MANUAL,
	NULL);

  /* Druid spells -- mp - Jul 13, 2001 */

  spello(SPELL_SKIN_LIKE_WOOD, "skin like wood", 30, 10, 5, POS_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_ONLY, FALSE, MAG_AFFECTS,
	"Você se sente menos protegid$r.");

  spello(SPELL_SKIN_LIKE_ROCK, "skin like rock", 70, 15, 5, POS_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_ONLY, FALSE, MAG_AFFECTS | MAG_POINTS|MAG_MANUAL,
	"Você se sente menos protegid$r.");

  spello(SPELL_SKIN_LIKE_STEEL, "skin like steel", 100, 20, 5, POS_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_ONLY, FALSE, MAG_AFFECTS | MAG_POINTS | MAG_MANUAL,
	"Você se sente menos protegid$r.");

  spello(SPELL_CREATE_NECTAR, "create nectar", 30, 5, 4, POS_STANDING,
	TAR_OBJ_INV | TAR_OBJ_EQUIP, FALSE, MAG_MANUAL,
	NULL);

  spello(SPELL_SKIN_LIKE_DIAMOND, "skin like diamond", 110, 35, 5, POS_STANDING,
	TAR_CHAR_ROOM | TAR_SELF_ONLY, FALSE, MAG_AFFECTS | MAG_MANUAL,
	"Você se sente menos protegid$r.");

  spello(SPELL_INVIGOR, "invigor", 40, 15, 3, POS_STANDING,
	TAR_CHAR_ROOM, FALSE, MAG_POINTS,
	NULL);

  spello(SPELL_REGENERATION, "regeneration", 60, 15, 3, POS_FIGHTING,
	TAR_CHAR_ROOM, FALSE, MAG_POINTS,
	NULL);

  spello(SPELL_FURY_OF_AIR, "fury of air", 360, 220, 5, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_MANUAL,
	NULL);

  /* -- ac - Jul 13, 2001 */

  spello(SPELL_BURST_OF_FLAME, "burst of flame", 20, 10, 3, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE,
	NULL);

  spello(SPELL_BURST_OF_FIRE, "burst of fire", 25, 15, 3, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE,
	NULL);

  spello(SPELL_IGNITE, "ignite", 30, 20, 3, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE,
	NULL);

  spello(SPELL_MINOR_HEALING, "minor healing", 30, 10, 2, POS_FIGHTING,
	TAR_CHAR_ROOM, FALSE, MAG_POINTS,
	NULL);

  spello(SPELL_LIGHTNING_BLAST, "lightning blast", 150, 75, 40, POS_FIGHTING,
	TAR_CHAR_ROOM | TAR_FIGHT_VICT, TRUE, MAG_DAMAGE,
	NULL); /* -- ac - Jul 14, 2001 */

  /* EDIN */
  spello(SPELL_DANCE_FIREFLIES, "dance of fireflies", 70, 65, 4, POS_STANDING,
	TAR_CHAR_ROOM, FALSE, MAG_AFFECTS,
	"Você observa os vaga-lumes indo embora, um a um.");

  spello(SPELL_STINGING_SWARM, "stinging swarm", 65, 60, 4, POS_STANDING,
	TAR_CHAR_ROOM | TAR_NOT_SELF, TRUE, MAG_AFFECTS,
	"Você nota que o enxame já não é tão grande e que está se desfazendo.");

  spello(SPELL_THISTLECOAT, "thistlecoat", 30, 20, 3, POS_STANDING,
	TAR_CHAR_ROOM, FALSE, MAG_AFFECTS,
	"Você percebe que seu casaco de espinhos se desfez.");

  spello(SPELL_CASCADE_HAIL, "cascade of hail", 62, 57, 4, POS_FIGHTING,
	TAR_IGNORE, TRUE, MAG_AREAS,
	NULL);

  spello(SPELL_EVOKE_CROW, "evoke crow", 130, 120, 3, POS_STANDING,
	TAR_IGNORE, FALSE, MAG_SUMMONS,
	NULL);

  spello(SPELL_EVOKE_WOLF, "evoke wolf", 190, 150, 3, POS_STANDING,
	TAR_IGNORE, FALSE, MAG_SUMMONS,
	NULL);

  spello(SPELL_EVOKE_BEAR, "evoke bear", 220, 170, 3, POS_STANDING,
	TAR_IGNORE, FALSE, MAG_SUMMONS,
	NULL);

  spello(SPELL_EVOKE_LION, "evoke lion", 280, 200, 3, POS_STANDING,
	TAR_IGNORE, FALSE, MAG_SUMMONS,
	NULL);

  /* NON-castable spells should appear here */
  spello(SPELL_IDENTIFY, "identify", 0, 0, 0, 0,
	TAR_CHAR_ROOM | TAR_OBJ_INV | TAR_OBJ_ROOM, FALSE, MAG_MANUAL,
	NULL);

  spello(SPELL_YOUTH, "youth", 0, 0, 0, 0,
	TAR_CHAR_ROOM | TAR_SELF_ONLY, FALSE, MAG_MANUAL,
	NULL);

  spello(SPELL_FIRESTORM, "fire storm", 0, 0, 0, 0,
	 TAR_CHAR_ROOM | TAR_NOT_SELF, TRUE, MAG_DAMAGE,
	 NULL);

  /*
   * These spells are currently not used, not implemented, and not castable.
   * Values for the 'breath' spells are filled in assuming a dragon's breath.
   */

  spello(SPELL_FIRE_BREATH, "fire breath", 0, 0, 0, POS_SITTING,
	TAR_IGNORE, TRUE, 0,
	NULL);

  spello(SPELL_GAS_BREATH, "gas breath", 0, 0, 0, POS_SITTING,
	TAR_IGNORE, TRUE, 0,
	NULL);

  spello(SPELL_FROST_BREATH, "frost breath", 0, 0, 0, POS_SITTING,
	TAR_IGNORE, TRUE, 0,
	NULL);

  spello(SPELL_ACID_BREATH, "acid breath", 0, 0, 0, POS_SITTING,
	TAR_IGNORE, TRUE, 0,
	NULL);

  spello(SPELL_LIGHTNING_BREATH, "lightning breath", 0, 0, 0, POS_SITTING,
	TAR_IGNORE, TRUE, 0,
	NULL);

  /*
   * Declaration of skills - this actually doesn't do anything except
   * set it up so that immortals can use these skills by default.  The
   * min level to use the skill for other classes is set up in class.c.
   */

  skillo(SKILL_BACKSTAB, "backstab");
  skillo(SKILL_BASH, "bash");
  skillo(SKILL_HIDE, "hide");
  skillo(SKILL_KICK, "kick");
  skillo(SKILL_PICK_LOCK, "pick lock");
  skillo(SKILL_PUNCH, "punch");
  skillo(SKILL_RESCUE, "rescue");
  skillo(SKILL_SEIZE, "seize");
  skillo(SKILL_SNEAK, "sneak");
  skillo(SKILL_SPY, "spy");
  skillo(SKILL_STEAL, "steal");
  skillo(SKILL_TRACK, "track");
  skillo(SKILL_BACKFLIP, "backflip");
  skillo(SKILL_MOUNT, "mount");
  skillo(SKILL_ENVENOM, "envenom");
  skillo(SKILL_NIGHTHAMMER, "nighthammer");
  skillo(SKILL_WEAPON_SWORDS, "swords");
  skillo(SKILL_WEAPON_DAGGERS, "daggers");
  skillo(SKILL_WEAPON_WHIPS, "whips");
  skillo(SKILL_WEAPON_TALONOUS_ARMS, "talonous arms");
  skillo(SKILL_WEAPON_BLUDGEONS, "bludgeons");
  skillo(SKILL_WEAPON_EXOTICS, "exotics");
  skillo(SKILL_MEDITATE, "meditate");
  skillo(SKILL_ESCAPE, "escape");
  skillo(SKILL_COMBO_ATTACK, "combo attack");

  /*
   * The infernal exceptions...
   * -- jr - Dec 29, 2001
   */
  spell_info[SKILL_WEAPON_SWORDS].max_learn = 80;
  spell_info[SKILL_WEAPON_DAGGERS].max_learn = 80;
  spell_info[SKILL_WEAPON_WHIPS].max_learn = 80;
  spell_info[SKILL_WEAPON_TALONOUS_ARMS].max_learn = 80;
  spell_info[SKILL_WEAPON_BLUDGEONS].max_learn = 80;
  spell_info[SKILL_WEAPON_EXOTICS].max_learn = 80;

  /*
   * Other special parameters
   */
  spell_info[SKILL_COMBO_ATTACK].max_learn = 75;
  spell_info[SKILL_COMBO_ATTACK].max_improv = 85;
}
