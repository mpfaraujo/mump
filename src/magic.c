/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: magic.c
 *  Usage: low-level functions for magic; spell template code
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */
/*
 * TODO: Translate.
 */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "room.h"
#include "mobile.h"
#include "object.h"

#include "spells.h"
#include "handler.h"
#include "fight.h"
#include "db.h"
#include "interpreter.h"
#include "constants.h"
#include "class.h"

/* External variables _______________________________________________________ */
extern struct spell_info_type spell_info[];

extern int mini_mud;
extern int pk_allowed;
extern int pk_flag;

/* External function prototypes _____________________________________________ */
void weight_change_object(Object * obj, int weight);

/* Local function prototypes ________________________________________________ */
int mag_materials(Character * ch, int item0, int item1, int item2, int extract, int verbose);
void perform_mag_groups(int level, Character * ch, Character * tch, int spellnum, int savetype);
int mag_savingthrow(Character * ch, int type, int modifier);


/* Functions ________________________________________________________________ */

/*
 * Negative apply_saving_throw[] values make saving throws better!
 * Then, so do negative modifiers.  Though people may be used to
 * the reverse of that. It's due to the code modifying the target
 * saving throw instead of the random number of the character as
 * in some other systems.
 */
int mag_savingthrow(Character * ch, int type, int modifier)
{
  /* NPCs use warrior tables according to some book */
  int class_sav = CLASS_WARRIOR;
  int save;

  if (IS_PC(ch))
    class_sav = GET_CLASS(ch);

  save = saving_throws(class_sav, type, GET_LEVEL(ch));
  save += GET_SAVE(ch, type);
  save += modifier;

  /* Throwing a 0 is always a failure */
  if (MAX(1, save) < number(0, 99))
    return (TRUE);

  /* Oops, failed. Sorry. */
  return (FALSE);
}


/*
 *  mag_materials:
 *  Checks for up to 3 vnums (spell reagents) in the player's inventory.
 *
 * No spells implemented in Circle 3.0 use mag_materials, but you can use
 * it to implement your own spells which require ingredients (i.e., some
 * heal spell which requires a rare herb or some such.)
 */
int mag_materials(Character * ch, int item0, int item1, int item2,
		      int extract, int verbose)
{
  Object *tobj;
  Object *obj0 = NULL, *obj1 = NULL, *obj2 = NULL;

  LIST_FOR(ch->carrying, tobj, l_content) {
    if ((item0 > 0) && (GET_OBJ_VNUM(tobj) == item0)) {
      obj0 = tobj;
      item0 = NOTHING;
    } else if ((item1 > 0) && (GET_OBJ_VNUM(tobj) == item1)) {
      obj1 = tobj;
      item1 = NOTHING;
    } else if ((item2 > 0) && (GET_OBJ_VNUM(tobj) == item2)) {
      obj2 = tobj;
      item2 = NOTHING;
    }
  }
  if ((item0 > 0) || (item1 > 0) || (item2 > 0)) {
    if (verbose) {
      switch (number(0, 2)) {
	case 0:
	  ch_printf(ch, "Uma verruga nasce no seu nariz.\r\n");
	  break;
	case 1:
	  ch_printf(ch, "Seus cabelos caem.\r\n");
	  break;
	case 2:
	  ch_printf(ch, "Um enorme caroço nasce no seu dedão.\r\n");
	  break;
      }
    }
    return (FALSE);
  }
  if (extract) {
    if (item0 == NOTHING)
      destroy_object(obj0);
    if (item1 == NOTHING)
      destroy_object(obj1);
    if (item2 == NOTHING)
      destroy_object(obj2);
  }
  if (verbose) {
    ch_printf(ch, "A puff of smoke rises from your pack.\r\n");
    act("A puff of smoke rises from $n's pack.", TRUE, ch, NULL, NULL, TO_ROOM);
  }
  return (TRUE);
}




/*
 * Every spell that does damage comes through here.  This calculates the
 * amount of damage, adds in any modifiers, determines what the saves are,
 * tests for save and calls damage().
 *
 * -1 = dead, otherwise the amount of damage done.
 */

int mag_damage(int level, Character * ch, Character * victim,
		     int spellnum, int savetype)
{
  int dam = 0;

  if (victim == NULL || ch == NULL)
    return (0);

  switch (spellnum) {
    /* Mostly mages */
    case SPELL_MAGIC_MISSILE:
    case SPELL_CHILL_TOUCH:	/* chill touch also has an affect */
      if (IS_MAGIC_USER(ch))
	dam = dice(1, 8) + 1;
      else
	dam = dice(1, 6) + 1;
      break;
    case SPELL_BURNING_HANDS:
      if (IS_MAGIC_USER(ch))
	dam = dice(3, 8) + 3;
      else
	dam = dice(3, 6) + 3;
      break;
    case SPELL_SHOCKING_GRASP:
      if (IS_MAGIC_USER(ch))
	dam = dice(5, 8) + 5;
      else
	dam = dice(5, 6) + 5;
      break;
    case SPELL_LIGHTNING_BOLT:
      if (IS_MAGIC_USER(ch))
	dam = dice(7, 8) + 8;
      else
	dam = dice(7, 6) + 8;
      break;
    case SPELL_COLOR_SPRAY:
      if (IS_MAGIC_USER(ch))
	dam = dice(9, 8) + 10;
      else
	dam = dice(9, 6) + 10;
      break;
    case SPELL_FIREBALL:
      if (IS_MAGIC_USER(ch))
	dam = dice(11, 8) + 20;
      else
	dam = dice(11, 6) + 20;
      break;
    case SPELL_DISINTEGRATE:
      if (IS_MAGIC_USER(ch))
	dam = dice(3, 8) + 195;
      else
	dam = dice(3, 5) + 180;
      break;


    /* Mostly druids */
    case SPELL_BURST_OF_FLAME:
      if (IS_DRUID(ch))
	dam = dice(3, 5) + 6;
      else
	dam = dice(3, 3) + 4;
      break;
    case SPELL_BURST_OF_FIRE:
      if (IS_DRUID(ch))
	dam = dice(3, 7) + 9;
      else
	dam = dice(3, 5) + 6;
      break;
    case SPELL_IGNITE:
      if (IS_DRUID(ch))
	dam = dice(3, 9) + 13;
      else
	dam = dice(3, 7) + 9;
      break;
    case SPELL_LIGHTNING_BLAST:
      if (IS_DRUID(ch))
	dam = dice(4, 7) + 195;
      else
	dam = dice(4, 4) + 180;
      break;
    case SPELL_CASCADE_HAIL:
      dam = number(13, 20);
      break;


    /* Mostly clerics */
    case SPELL_DISPEL_EVIL:
      dam = dice(6, 8) + 6;
      if (IS_EVIL(ch)) {
	victim = ch;
	dam = GET_HIT(ch) - 1;
      } else if (IS_GOOD(victim)) {
	act("Os deuses protegem $N.", FALSE, ch, 0, victim, TO_CHAR);
	return (0);
      }
      break;
    case SPELL_DISPEL_GOOD:
      dam = dice(6, 8) + 6;
      if (IS_GOOD(ch)) {
	victim = ch;
	dam = GET_HIT(ch) - 1;
      } else if (IS_EVIL(victim)) {
	act("Os deuses protegem $N.", FALSE, ch, 0, victim, TO_CHAR);
	return (0);
      }
      break;

    case SPELL_CALL_LIGHTNING:
      if (!OUTSIDE(ch)) {				// -- jr - Nov 15, 2000
	ch_printf(ch, "Você não pode ver o céu daquí!\r\n");
	return (0);
      }
      dam = dice(7, 8) + 7;
      break;

    case SPELL_HARM:
      dam = MIN(GET_HIT(victim) - dice(1, 4), 100);	/* -- jr - 20/08/99 */
      break;

    case SPELL_ENERGY_DRAIN:
      if (GET_LEVEL(victim) <= 2)
	dam = 100;
      else
	dam = dice(1, 10);
      break;

    /* Area spells */
    case SPELL_EARTHQUAKE:
      if FLYINGM(victim) /* CHANGED */
	dam = 0;
      else
	dam = dice(2, 8) + level;
      break;

    /* Other spells */
    case SPELL_FIRESTORM:
      dam = dice(-20, 20) + 50 * level;
      break;

  } /* switch(spellnum) */


  /* divide damage by two if victim makes his saving throw */
  if (mag_savingthrow(victim, savetype, 0))
    dam /= 2;

  /* and finally, inflict the damage */
  return (damage(ch, victim, dam, spellnum));
}


/*
 * Every spell that does an affect comes through here.  This determines
 * the effect, whether it is added or replacement, whether it is legal or
 * not, etc.
 *
 * affect_join(vict, aff, add_dur, avg_dur, add_mod, avg_mod)
*/

#define MAX_SPELL_AFFECTS 5	/* change if more needed */

void mag_affects(int level, Character * ch, Character * victim,
		      int spellnum, int savetype)
{
  ChAffection af[MAX_SPELL_AFFECTS];
  bool accum_affect = FALSE, accum_duration = FALSE;
  const char *to_vict = NULL, *to_room = NULL;
  int i, j;


  if (victim == NULL || ch == NULL)
    return;

  for (i = 0; i < MAX_SPELL_AFFECTS; i++) {
    af[i].type = spellnum;
    af[i].modifier = 0;
    af[i].duration = 0;
    af[i].location = APPLY_NONE;
    CLRALL(af[i].bitvector);
  }

  switch (spellnum) {

  case SPELL_CHILL_TOUCH:
    af[0].location = APPLY_STR;
    if (mag_savingthrow(victim, savetype, 0))
      af[0].duration = 1;
    else
      af[0].duration = 4;
    af[0].modifier = -1;
    accum_duration = TRUE;
    to_vict = "Você sente sua força indo embora!";
    break;

  case SPELL_SKIN_LIKE_WOOD:	/* -- mp - Oct 13, 2001 */
    if (affected_by_spell(victim, SPELL_ARMOR) ||
	affected_by_spell(victim, SPELL_SKIN_LIKE_ROCK) ||
	affected_by_spell(victim, SPELL_SKIN_LIKE_STEEL) ||
	affected_by_spell(victim, SPELL_IMPROVED_ARMOR) ||
	affected_by_spell(victim, SPELL_SKIN_LIKE_DIAMOND)) {
      act("$N já está $x(protegido,protegida).", FALSE, ch, NULL, victim, TO_CHAR);
      return;
    }

    af[0].location = APPLY_AC;
    af[0].modifier = -15;
    af[0].duration = 24;
    accum_duration = TRUE;
    to_vict = "Você se sente $x(protegido,protegida) pelo GRANDE CARVALHO.";
    break;

  case SPELL_ARMOR:
    if (affected_by_spell(victim, SPELL_SKIN_LIKE_ROCK) ||
	affected_by_spell(victim, SPELL_SKIN_LIKE_STEEL) ||
	affected_by_spell(victim, SPELL_IMPROVED_ARMOR) ||
	affected_by_spell(victim, SPELL_SKIN_LIKE_DIAMOND)) {
      act("$N já está $x(protegido,protegida).", FALSE, ch, NULL, victim, TO_CHAR);
      return;
    }

    af[0].location = APPLY_AC;
    af[0].modifier = -20;
    af[0].duration = 24;
    accum_duration = TRUE;
    to_vict = "Você sente alguém $r protegendo.";
    break;

  case SPELL_SKIN_LIKE_ROCK:	/* -- mp - Oct 13, 2001 */
    if (affected_by_spell(victim, SPELL_SKIN_LIKE_STEEL) ||
	affected_by_spell(victim, SPELL_IMPROVED_ARMOR) ||
	affected_by_spell(victim, SPELL_SKIN_LIKE_DIAMOND)) {
      act("$N já está $x(protegido,protegida).", FALSE, ch, NULL, victim, TO_CHAR);
      return;
    }
    /* -- jr - Jan 24, 2001 * Special case for huge level difference */
    level = MIN(level, (GET_LEVEL(victim) + 10));

    af[0].location = APPLY_AC;
    af[0].modifier = -MIN (level, 35);
    af[0].duration = 24;
    to_vict = "Você se sente $X(protegido,protegida) pelas MONTANHAS DRAGONHELM.";
    break;

  case SPELL_SKIN_LIKE_STEEL:	/* -- mp - Oct 13, 2001 */
    if (affected_by_spell(victim, SPELL_IMPROVED_ARMOR) ||
	affected_by_spell(victim, SPELL_SKIN_LIKE_DIAMOND)) {
      act("$N já está $x(protegido,protegida).", FALSE, ch, NULL, victim, TO_CHAR);
      return;
    }
    /* -- jr - Jan 24, 2001 * Special case for huge level difference */
    level = MIN(level, (GET_LEVEL(victim) + 10));

    af[0].location = APPLY_AC;
    af[0].modifier = - MIN(level, 60);
    af[0].duration = 24;
    to_vict = "Você se sente protegido pelo aço.";
    break;

  case SPELL_IMPROVED_ARMOR:
    if (affected_by_spell(victim, SPELL_SKIN_LIKE_DIAMOND)) {
      act("$N já está $x(protegido,protegida).", FALSE, ch, NULL, victim, TO_CHAR);
      return;
    }
    /* -- jr - Oct 28, 2001 * Special case for huge level difference */
    level = MIN(level, (GET_LEVEL(victim) + 10));

    af[0].location = APPLY_AC;
    af[0].modifier = - MIN((level - 18) * .70 + 30, 80);
    af[0].duration = 24;
    accum_duration = TRUE;
    to_vict = "Você sente alguém $r protegendo.";
    break;

  case SPELL_SKIN_LIKE_DIAMOND:	/* -- mp - Oct 13, 2001 */
    /* -- jr - Jan 24, 2001 * Special case for huge level difference */
    level = MIN(level, (GET_LEVEL(victim) + 10));
    af[0].location = APPLY_AC;
    af[0].modifier = - MIN(level, 90);
    af[0].duration = 24;
    accum_duration = TRUE;
    to_vict = "Você se sente $X(protegido,protegida) como uma pedra preciosa.";
    break;

  case SPELL_BLESS:
    af[0].location = APPLY_HITROLL;
    af[0].modifier = 1 + (1 + (level / 30));
    af[0].duration = 6;

    af[1].location = APPLY_SAVING_SPELL;
    af[1].modifier = -(1 + (level / 30));
    af[1].duration = 6;

    accum_duration = TRUE;
    to_vict = "Você se sente $x(virtuoso,virtuosa).";
    break;

  case SPELL_BLINDNESS:
    if (MOB_FLAGGED(victim,MOB_NOBLIND) || mag_savingthrow(victim, savetype, 0)) {
      ch_printf(ch, "Você falhou.\r\n");
      return;
    }

    af[0].location = APPLY_HITROLL;
    af[0].modifier = -4;
    af[0].duration = 2;
    SET(af[0].bitvector, AFF_BLIND);

    af[1].location = APPLY_AC;
    af[1].modifier = 40;
    af[1].duration = 2;
    SET(af[1].bitvector, AFF_BLIND);

    to_room = "$n parece ter sido cegad$r!";
    to_vict = "Você foi cegad$r!";
    break;

  case SPELL_CURSE:
    if (mag_savingthrow(victim, savetype, 0)) {
      send_to_char(NOEFFECT, ch);
      return;
    }

    af[0].location = APPLY_HITROLL;
    af[0].duration = 1 + (level / 10);
    af[0].modifier = -1 * (1 + (level / 50));
    SET(af[0].bitvector, AFF_CURSE);

    af[1].location = APPLY_DAMROLL;
    af[1].duration = 1 + (level / 10);
    af[1].modifier = -1 * (1 + (level / 50));
    SET(af[1].bitvector, AFF_CURSE);

    accum_duration = TRUE;
    accum_affect = TRUE;
    to_room = "$n brilha avermelhado!";
    to_vict = "Você sente um leve desconforto.";
    break;

  case SPELL_DETECT_ALIGN:
    af[0].duration = 12 + level;
    SET(af[0].bitvector, AFF_DETECT_ALIGN);

    accum_duration = TRUE;
    to_vict = "Você sente suas pupilas se dilatando.";
    break;

  case SPELL_DETECT_INVIS:
    af[0].duration = 12 + level;
    SET(af[0].bitvector, AFF_DETECT_INVIS);

    accum_duration = TRUE;
    to_vict = "Você sente suas pupilas se dilatando.";
    break;

  case SPELL_DETECT_MAGIC:
    af[0].duration = 12 + level;
    SET(af[0].bitvector, AFF_DETECT_MAGIC);

    accum_duration = TRUE;
    to_vict = "Você sente suas pupilas se dilatando.";
    break;

  case SPELL_FIRESHIELD:
    if (affected_by_spell(victim, SPELL_THISTLECOAT)) {
      act("$N já está $x(protegido,protegida).", FALSE, ch, NULL, victim, TO_CHAR);
      return;
    }

    af[0].location = APPLY_AC;
    af[0].duration = level;
    af[0].modifier = -5;
    SET(af[0].bitvector, AFF_FIRESHIELD);

    accum_duration = TRUE;
    to_vict = "Uma ardente aura vermelha envolve você.";
    to_room = "Uma ardente aura vermelha envolve $n.";
    break;

  case SPELL_INFRAVISION:
    af[0].duration = 12 + level;
    SET(af[0].bitvector, AFF_INFRAVISION);

    accum_duration = TRUE;
    to_vict = "Sua visão fica avermelhada.";
    to_room = "Os olhos de $n ficam vermelhos.";
    break;

  case SPELL_INVISIBLE:
    if (!victim)
      victim = ch;

    af[0].duration = 12 + (GET_LEVEL(ch) / 4);
    af[0].modifier = -40;
    af[0].location = APPLY_AC;
    SET(af[0].bitvector, AFF_INVISIBLE);

    accum_duration = TRUE;
    to_vict = "Você desaparece.";
    to_room = "$n começa a ficar mais clar$r e acaba por desaparecer.";
    break;

  case SPELL_PARALYSE:
    if (mag_savingthrow(victim, savetype, 0)) {
      send_to_char(NOEFFECT, ch);
      return;
    }
    af[0].duration = 1;
    SET(af[0].bitvector, AFF_PARALYSE);

    accum_duration = FALSE;
    to_vict = "Você foi paralisad$r!";
    to_room = "$n foi paralisad$r!";
    break;

  case SPELL_POISON:
    if (mag_savingthrow(victim, savetype, 0)) {
      send_to_char(NOEFFECT, ch);
      return;
    }

    af[0].location = APPLY_STR;
    af[0].duration = GET_LEVEL(ch);
    af[0].modifier = -2;
    SET(af[0].bitvector, AFF_POISON);

    to_vict = "Você se sente doente.";
    to_room = "$n fica muito doente!";
    break;

  case SPELL_PROT_FROM_EVIL:
    af[0].duration = 24;
    SET(af[0].bitvector, AFF_PROTECT_EVIL);

    accum_duration = TRUE;
    to_vict = "Você se sente protegid$r!";
    break;

  case SPELL_SANCTUARY:
    af[0].duration = 4;
    SET(af[0].bitvector, AFF_SANCTUARY);

    accum_duration = TRUE;
    to_vict = "Uma aura branca $r envolve por instantes.";
    to_room = "$n é envolvid$r por uma aura branca.";
    break;

  case SPELL_SLEEP:
    if (!pk_allowed && IS_PC(ch) && IS_PC(victim))
      return;

    if (MOB_FLAGGED(victim, MOB_NOSLEEP) ||
	mag_savingthrow(victim, savetype, 0)) {
      send_to_char(NOEFFECT, ch);
      return;
    }

    af[0].duration = 4 + (GET_LEVEL(ch) / 4);
    SET(af[0].bitvector, AFF_SLEEP);

    if (GET_POS(victim) > POS_SLEEPING) {
      send_to_char("Você sente muito sono...  Zzzz......\r\n", victim);
      act("$n dorme.", TRUE, victim, 0, 0, TO_ROOM);
      GET_POS(victim) = POS_SLEEPING;
    }
    break;

  case SPELL_STONESKIN:
    af[0].duration = (GET_LEVEL(ch) / 10);
    SET(af[0].bitvector, AFF_STONESKIN);

    accum_duration = TRUE;
    to_vict = "Você sente sua pele se tornando dura como rocha.";
    to_room = "A pele de $n se torna mais dura.";
    break;

  case SPELL_STRENGTH:
    if (GET_ADD(victim) == 100)
      return;

    af[0].location = APPLY_STR;
    af[0].duration = (GET_LEVEL(ch) / 2) + 4;
    af[0].modifier = 1 + (level > 50);

    accum_duration = TRUE;
    accum_affect = TRUE;
    to_vict = "Você se sente mais forte!";
    break;

  case SPELL_SENSE_LIFE:
    af[0].duration = GET_LEVEL(ch);
    SET(af[0].bitvector, AFF_SENSE_LIFE);

    accum_duration = TRUE;
    to_vict = "Você sente sua sensibilidade aumentar.";
    break;

  case SPELL_TALKDEAD:
    af[0].duration = GET_LEVEL(ch);
    SET(af[0].bitvector, AFF_TALKDEAD);

    accum_duration = TRUE;
    to_vict = "Agora você pode sentir o reino dos mortos.";
    break;

  case SPELL_WATERWALK:
    af[0].duration = 24;
    SET(af[0].bitvector, AFF_WATERWALK);

    accum_duration = TRUE;
    to_vict = "Você sente um tipo de rede surgir sob seus pés.";
    break;

  case SPELL_BREATH:
    af[0].duration = 2;
    SET(af[0].bitvector, AFF_BREATH);

    accum_duration = TRUE;
    to_vict = "Você sente que não precisa mais respirar.";
    break;

  case SPELL_FLY:
    af[0].duration = level / 4;
    af[0].location = APPLY_DEX;
    af[0].modifier = 1;
    SET(af[0].bitvector, AFF_LIGHT);

    accum_duration = TRUE;
    accum_affect = FALSE;
    to_vict = "Você se sente muito leve...";
    break;

  case SPELL_AID:
    if (affected_by_spell(victim, spellnum))
      return;

    af[0].duration = level / 5;
    af[0].location = APPLY_HIT;
    af[0].modifier = MIN(GET_MAX_HIT(victim) / 6, 120);

    accum_duration = TRUE;
    to_vict = "Você sente seu corpo mais resistente.";
    break;

  case SPELL_THISTLECOAT:
    if (affected_by_spell(victim, SPELL_FIRESHIELD)) {
      act("$N já está $x(protegido,protegida).", FALSE, ch, NULL, victim, TO_CHAR);
      return;
    }

    af[0].location = APPLY_AC;
    af[0].modifier = -3;
    af[0].duration = 13;
    SET(af[0].bitvector, AFF_THISTLECOAT);

    to_vict = "Você é recobert$r por um casaco de espinhos!";
    break;

  case SPELL_DANCE_FIREFLIES:
    af[0].duration = 15 + (level / 2);
    SET(af[0].bitvector, AFF_FIREFLIES);
    SET(af[0].bitvector, AFF_INFRAVISION);

    to_vict = "Você percebe que pequenos vaga-lumes surgem e iluminam seu caminho!";
    to_room = "Você se surpreende com a nuvem de pequenos vaga-lumes que apareceram para iluminar $n";
    break;

  case SPELL_STINGING_SWARM:
    if (mag_savingthrow(victim, savetype, 0)) {
      ch_print(ch, NOEFFECT);
      return;
    }
    af[0].duration = number(4, 6) + (level / 4);
    SET(af[0].bitvector, AFF_STINGING);

    to_vict = "Um enxame de abelhas rodeia sua cabeça, cuidado!";
    to_room = "Um enxame de abelhas rodeia a cabeça de $n!";
    break;

  }

  /*
   * If this is a mob that has this affect set in its mob file, do not
   * perform the affect.  This prevents people from un-sancting mobs
   * by sancting them and waiting for it to fade, for example.
   */
  if (IS_NPC(victim) && !affected_by_spell(victim, spellnum))
    for (i = 0; i < MAX_SPELL_AFFECTS; i++)
      for (j = 0; j < AFF_BITVECTOR_SZ; j++)
	if (AFF_FLAGS(victim)[j] & af[i].bitvector[j]) {
	  send_to_char(NOEFFECT, ch);
	  return;
	}

  /*
   * If the victim is already affected by this spell, and the spell does
   * not have an accumulative effect, then fail the spell.
   */
  if (affected_by_spell(victim,spellnum) && !(accum_duration||accum_affect)) {
    send_to_char(NOEFFECT, ch);
    return;
  }

  for (i = 0; i < MAX_SPELL_AFFECTS; i++)
    if (ANYSET(af[i].bitvector) || (af[i].location != APPLY_NONE)) {

      /* -- jr - 13/06/99 * Now, duration has a limit of one day (24 hours) */
      af[i].duration = MIN(af[i].duration, 24);
      affect_join(victim, af+i, accum_duration, FALSE, accum_affect, FALSE);
    }

  if (to_vict != NULL)
    act(to_vict, FALSE, victim, 0, ch, TO_CHAR);
  if (to_room != NULL)
    act(to_room, TRUE, victim, 0, ch, TO_ROOM);
}


/*
 * This function is used to provide services to mag_groups.  This function
 * is the one you should change to add new group spells.
 */

void perform_mag_groups(int level, Character * ch,
			Character * tch, int spellnum, int savetype)
{
  switch (spellnum) {
  case SPELL_GROUP_HEAL:
    mag_points(level, ch, tch, SPELL_HEAL, savetype);
    break;
  case SPELL_GROUP_ARMOR:
    mag_affects(level, ch, tch, SPELL_ARMOR, savetype);
    break;
  case SPELL_GROUP_RECALL:
    spell_recall(spellnum, level, ch, tch, NULL);
    break;
  }
}


/*
 * Every spell that affects the group should run through here
 * perform_mag_groups contains the switch statement to send us to the right
 * magic.
 *
 * group spells affect everyone grouped with the caster who is in the room,
 * caster last.
 *
 * To add new group spells, you shouldn't have to change anything in
 * mag_groups -- just add a new case to perform_mag_groups.
 */

void mag_groups(int level, Character * ch, int spellnum, int savetype)
{
  Character *tch, *k;
  Follower *f, *f_next;

  if (ch == NULL)
    return;

  if (!AFF_FLAGGED(ch, AFF_GROUP))
    return;
  if (ch->master != NULL)
    k = ch->master;
  else
    k = ch;
  for (f = k->followers; f; f = f_next) {
    f_next = f->next;
    tch = f->follower;
    if (IN_ROOM(tch) != IN_ROOM(ch))
      continue;
    if (!AFF_FLAGGED(tch, AFF_GROUP))
      continue;
    if (ch == tch)
      continue;
    perform_mag_groups(level, ch, tch, spellnum, savetype);
  }

  if ((k != ch) && AFF_FLAGGED(k, AFF_GROUP))
    perform_mag_groups(level, ch, k, spellnum, savetype);
  perform_mag_groups(level, ch, ch, spellnum, savetype);
}


/*
 * mass spells affect every creature in the room except the caster.
 *
 * No spells of this class currently implemented as of Circle 3.0.
 */

void mag_masses(int level, Character * ch, int spellnum, int savetype)
{
  Character *tch, *tch_next;

  LIST_FOR_SECURE(IN_ROOM(ch)->people, tch, tch_next, l_room) {
    if (tch == ch)
      continue;

    switch (spellnum) {
      /* ... */
    }
  }
}


/*
 * Every spell that affects an area (room) runs through here.  These are
 * generally offensive spells.  This calls mag_damage to do the actual
 * damage -- all spells listed here must also have a case in mag_damage()
 * in order for them to work.
 *
 *  area spells have limited targets within the room.
*/

void mag_areas(int level, Character * ch, int spellnum, int savetype)
{
  Character *tch, *next_tch;
  const char *to_char = NULL, *to_room = NULL;

  if (ch == NULL)
    return;

  /*
   * to add spells to this fn, just add the message here plus an entry
   * in mag_damage for the damaging part of the spell.
   */
  switch (spellnum) {
    case SPELL_EARTHQUAKE:
      to_char = "Você gesticula e a terra toda começa a tremer em a sua volta!";
      to_room = "$n faz alguns gestos graciosos e a terra começa a tremer violentamente!";
      break;

    case SPELL_CASCADE_HAIL:
      to_char = "Você lança três ondas de granizo sobre todos ao seu redor!";
      to_room = "$n acerta todos com três ondas de granizo!";
      break;
  }

  if (to_char != NULL)
    act(to_char, FALSE, ch, 0, 0, TO_CHAR);
  if (to_room != NULL)
    act(to_room, FALSE, ch, 0, 0, TO_ROOM);

  LIST_FOR_SECURE(IN_ROOM(ch)->people, tch, next_tch, l_room) {
    /*
     * The skips: 1: the caster
     *            2: immortals
     *            3: if no pk on this mud, skips over all players
     *            4: pets (charmed NPCs)
     *            5: dead players	-- jr - 20/08/99
     */

    if (tch == ch)
      continue;
    if (IS_PC(tch) && GET_LEVEL(tch) >= LVL_IMMORT)
      continue;
    if (pk_flag && IS_PC(ch) && IS_PC(tch))
      continue;
    if (IS_PC(ch) && IS_NPC(tch) && AFF_FLAGGED(tch, AFF_CHARM))
      continue;
    if (IS_DEAD(tch))	/* -- jr - 20/08/99 */
      continue;

    /* Doesn't matter if they die here so we don't check. -gg 6/24/98 */
    mag_damage(level, ch, tch, spellnum, 1);
  }
}


/*
 *  Every spell which summons/gates/conjours a mob comes through here.
 *
 *  None of these spells are currently implemented in Circle 3.0; these
 *  were taken as examples from the JediMUD code.  Summons can be used
 *  for spells like clone, ariel servant, etc.
 *
 * 10/15/97 (gg) - Implemented Animate Dead and Clone.
 */

/*
 * These use act(), don't put the \r\n.
 */
const char *mag_summon_msgs[] = {
  "\r\n",
  "$n makes a strange magical gesture; you feel a strong breeze!",
  "$n animates a corpse!",
  "$N appears from a cloud of thick blue smoke!",
  "$N appears from a cloud of thick green smoke!",
  "$N appears from a cloud of thick red smoke!",
  "$N disappears in a thick black cloud!"
  "As $n makes a strange magical gesture, you feel a strong breeze.",
  "As $n makes a strange magical gesture, you feel a searing heat.",
  "As $n makes a strange magical gesture, you feel a sudden chill.",
  "As $n makes a strange magical gesture, you feel the dust swirl.",
  "$n magically divides!",
  "$n animates a corpse!",
  "$n convoca a ajuda de um corvo!",
  "$n convoca a ajuda de um lobo!",
  "$n convoca a ajuda de um urso!",
  "$n convoca a ajuda de um leão!"
};

/*
 * Keep the \r\n because these use send_to_char.
 */
const char *mag_summon_fail_msgs[] = {
  "\r\n",
  "There are no such creatures.\r\n",
  "Uh oh...\r\n",
  "Oh dear.\r\n",
  "Gosh durnit!\r\n",
  "The elements resist!\r\n",
  "You failed.\r\n",
  "There is no corpse!\r\n"
};

/* These mobiles do not exist */
#define MOB_MONSUM_I		130
#define MOB_MONSUM_II		140
#define MOB_MONSUM_III		150
#define MOB_GATE_I		160
#define MOB_GATE_II		170
#define MOB_GATE_III		180

/* Defined mobiles. */
#define MOB_CLONE		10
#define MOB_ZOMBIE		11
#define MOB_CROW		12
#define MOB_WOLF		13
#define MOB_BEAR		14
#define MOB_LION		15
#define MOB_AERIALSERVANT	19
#define MOB_ELEMENTAL_BASE	20


/* -- jr - 20/08/99 * Many adjusts... now clone spell works! */
void mag_summons(int level, Character * ch, Object * obj,
		 int spellnum, int savetype)
{
  MobProto *proto;
  Character *mob = NULL;
  Object *tobj, *next_obj;
  int pfail = 0, msg = 0, fmsg = 0, num = 1, handle_corpse = FALSE, i;
  mob_vnum mob_num;

  if (ch == NULL)
    return;

  switch (spellnum) {
    case SPELL_CLONE:
      msg = 10;
      fmsg = number(2, 6);	/* Random fail message. */
      mob_num = MOB_CLONE;
      pfail = 50;
      break;

    case SPELL_EVOKE_CROW:
      msg = 12;
      fmsg = number(2, 6);	/* Random fail message. */
      mob_num = MOB_CROW;
      pfail = 50;
      break;
    case SPELL_EVOKE_WOLF:
      msg = 13;
      fmsg = number(2, 6);	/* Random fail message. */
      mob_num = MOB_WOLF;
      pfail = 50;
      break;
    case SPELL_EVOKE_BEAR:
      msg = 14;
      fmsg = number(2, 6);	/* Random fail message. */
      mob_num = MOB_BEAR;
      pfail = 50;
      break;
    case SPELL_EVOKE_LION:
      msg = 15;
      fmsg = number(2, 6);	/* Random fail message. */
      mob_num = MOB_LION;
      pfail = 50;
      break;

    case SPELL_ANIMATE_DEAD:
      if ((obj == NULL) || (GET_OBJ_TYPE(obj) != ITEM_CORPSE) ||
	  (GET_OBJ_VAL(obj, 0))) {			/* -- jr - 26/06/99 */
	act(mag_summon_fail_msgs[7], FALSE, ch, 0, 0, TO_CHAR);
	return;
      }
      handle_corpse = TRUE;
      msg = 11;
      fmsg = number(2,6);	/* Random fail message. */
      mob_num = MOB_ZOMBIE;
      pfail = 10;		/* 10% failure, should vary in the future. */
      break;

    default:
      return;
  }

  if (AFF_FLAGGED(ch, AFF_CHARM)) {
    send_to_char("You are too giddy to have any followers!\r\n", ch);
    return;
  }
  if (number(0, 101) < pfail) {
    send_to_char(mag_summon_fail_msgs[fmsg], ch);
    return;
  }
  for (i = 0; i < num; i++) {
    if (!(proto = get_mob_by_vnum(mob_num))) {
      send_to_char("You don't quite remember how to make that creature.\r\n", ch);
      return;
    }
    mob = create_mobile(proto);
    char_to_room(mob, IN_ROOM(ch));
    IS_CARRYING_W(mob) = 0;
    IS_CARRYING_N(mob) = 0;
    SET(AFF_FLAGS(mob), AFF_CHARM);
    if (spellnum == SPELL_CLONE) {
      sprintf(buf, "%s clone", GET_KEYWORD(ch));
      GET_KEYWORD(mob) = strdup(buf);
      sprintf(buf, "o clone de %s", GET_NAME(ch));
      GET_NAME(mob) = strdup(buf);
      if (GET_DESCR(ch))
        GET_DESCR(mob) = strdup(GET_DESCR(ch));
    }
    act(mag_summon_msgs[msg], FALSE, ch, 0, mob, TO_ROOM);
    add_follower(mob, ch);
  }
  if (handle_corpse) {
    LIST_FOR_SECURE(obj->contains, tobj, next_obj, l_content) {
      obj_from_obj(tobj);
      obj_to_char(tobj, mob);
    }
    destroy_object(obj);
  }
}


void mag_points(int level, Character * ch, Character * victim,
		     int spellnum, int savetype)
{
  int hit = 0, move = 0;

  if (victim == NULL)
    return;

  switch (spellnum) {
    case SPELL_CURE_LIGHT:
      hit = dice(1, 8) + 1 + (level / 4);
      ch_printf(victim, "Você se sente melhor.\r\n");
      break;
    case SPELL_CURE_CRITIC:
      hit = dice(3, 8) + 3 + (level / 4);
      ch_printf(victim, "Você se sente muito melhor!\r\n");
      break;
    case SPELL_HEAL:
      hit = 100 + dice(3, 8);
      ch_printf(victim, "Uma calorosa sensação percorre o seu corpo.\r\n");
      break;
    case SPELL_AID:
      hit = 150 + dice(6, 8);
      move = 8 + dice(1, 8);
      ch_printf(victim, "Você sente uma grande energia curando seu corpo.\r\n");
      break;
    case SPELL_INVIGOR:		/* -- mp - Oct 13, 2001 */
      move = 8 + dice(1, 8);
      act("Você se sente mais dispost$r.", FALSE, victim, NULL, ch, TO_CHAR);
      break;
    case SPELL_MINOR_HEALING:	/* -- ac - Oct 13, 2001 */
      hit = 2 + dice(2, 8) + (level/4);
      ch_printf(victim, "Uma onda de calor atravessa seu corpo, fazendo você se sentir melhor.\r\n");
      break;
    case SPELL_SKIN_LIKE_ROCK:	/* -- mp - Oct 14, 2001 */
      hit = dice(4, 8);
      ch_printf(victim, "Você sente uma grande energia curando seu corpo.\r\n");
      break;
    case SPELL_SKIN_LIKE_STEEL:	/* -- mp - Oct 14, 2001 */
      hit = dice(6, 8);
      ch_printf(victim, "Você sente uma grande energia curando seu corpo.\r\n");
      break;
    case SPELL_REGENERATION:	/* -- mp - Oct 13, 2001 */
      hit = dice(6, 8);
      move = 10 + dice(2, 6);
      ch_printf(victim, "Você sente o poder da natureza curando seu corpo.\r\n");
      break;
  }
  GET_HIT(victim) = MIN(GET_MAX_HIT(victim), GET_HIT(victim) + hit);
  GET_MOVE(victim) = MIN(GET_MAX_MOVE(victim), GET_MOVE(victim) + move);
  update_pos(victim);
}


void mag_unaffects(int level, Character * ch, Character * victim,
		        int spellnum, int type)
{
  int spell = 0;
  const char *to_vict = NULL, *to_room = NULL;

  if (victim == NULL)
    return;

  switch (spellnum) {
    case SPELL_CURE_BLIND:
    case SPELL_HEAL:
    case SPELL_AID:	/* -- jr - 07/08/99 */
      spell = SPELL_BLINDNESS;
      to_vict = "Your vision returns!";
      to_room = "There's a momentary gleam in $n's eyes.";
      break;
    case SPELL_REMOVE_POISON:
      spell = SPELL_POISON;
      to_vict = "A warm feeling runs through your body!";
      to_room = "$n looks better.";
      break;
    case SPELL_REMOVE_CURSE:
      spell = SPELL_CURSE;
      to_vict = "You don't feel so unlucky.";
      break;
    default:
      slog("SYSERR: unknown spellnum %d passed to mag_unaffects", spellnum);
      return;
  }

  if (!affected_by_spell(victim, spell)) {
    if ((spellnum != SPELL_HEAL) &&	/* 'cure blindness' message. */
	(spellnum != SPELL_AID ))	/* -- jr - 08/08/99 */
      send_to_char(NOEFFECT, ch);
    return;
  }

  affect_from_char(victim, spell);
  if (to_vict != NULL)
    act(to_vict, FALSE, victim, 0, ch, TO_CHAR);
  if (to_room != NULL)
    act(to_room, TRUE, victim, 0, ch, TO_ROOM);

}


void mag_alter_objs(int level, Character * ch, Object * obj,
		         int spellnum, int savetype)
{
  const char *to_char = NULL, *to_room = NULL;

  if (obj == NULL)
    return;

  switch (spellnum) {
    case SPELL_BLESS:
      if (GET_OBJ_TYPE(obj) == ITEM_WEAPON &&
	  !OBJ_FLAGGED(obj, ITEM_BLESS) &&
	  OBJ_FLAGGED(obj, ITEM_ANTI_EVIL) &&
	  GET_OBJ_WEIGHT(obj) <= 5 * GET_LEVEL(ch))
      {
	int i;

	SET_BIT(OBJ_FLAGS(obj), ITEM_BLESS);
	for (i = 0; i < MAX_OBJ_AFFECT; i++) {
	  if (OBJ_APPLY(obj, i).location == APPLY_HITROLL) {
	    OBJ_APPLY(obj, i).modifier += 2;
	    break;
	  } else if (OBJ_APPLY(obj, i).location == APPLY_NONE) {
	    OBJ_APPLY(obj, i).location = APPLY_HITROLL;
	    OBJ_APPLY(obj, i).modifier = 2;
	    break;
	  }
	}
	to_char = "$p brilha por alguns instantes.";
      }
      break;
    case SPELL_CURSE:
      if (!OBJ_FLAGGED(obj, ITEM_NODROP)) {
	SET_BIT(OBJ_FLAGS(obj), ITEM_NODROP);
	if (GET_OBJ_TYPE(obj) == ITEM_WEAPON)
	  GET_OBJ_VAL(obj, 2)--;
	to_char = "$p briefly glows red.";
      }
      break;
    case SPELL_INVISIBLE:
      if (!OBJ_FLAGGED(obj, ITEM_NOINVIS | ITEM_INVISIBLE)) {
        SET_BIT(OBJ_FLAGS(obj), ITEM_INVISIBLE);
        to_char = "$p vanishes.";
      }
      break;
    case SPELL_POISON:
      if (((GET_OBJ_TYPE(obj) == ITEM_DRINKCON) ||
         (GET_OBJ_TYPE(obj) == ITEM_FOUNTAIN) ||
         (GET_OBJ_TYPE(obj) == ITEM_FOOD)) && !GET_OBJ_VAL(obj, 3)) {
      GET_OBJ_VAL(obj, 3) = 1;
      to_char = "$p steams briefly.";
      }
      break;
    case SPELL_REMOVE_CURSE:
      if (OBJ_FLAGGED(obj, ITEM_NODROP)) {
        REMOVE_BIT(OBJ_FLAGS(obj), ITEM_NODROP);
        if (GET_OBJ_TYPE(obj) == ITEM_WEAPON)
          GET_OBJ_VAL(obj, 2)++;
        to_char = "$p briefly glows blue.";
      }
      break;
    case SPELL_REMOVE_POISON:
      if (((GET_OBJ_TYPE(obj) == ITEM_DRINKCON) ||
         (GET_OBJ_TYPE(obj) == ITEM_FOUNTAIN) ||
         (GET_OBJ_TYPE(obj) == ITEM_FOOD)) && GET_OBJ_VAL(obj, 3)) {
        GET_OBJ_VAL(obj, 3) = 0;
        to_char = "$p steams briefly.";
      }
      break;
  }

  if (to_char == NULL)
    send_to_char(NOEFFECT, ch);
  else
    act(to_char, TRUE, ch, obj, 0, TO_CHAR);

  if (to_room != NULL)
    act(to_room, TRUE, ch, obj, 0, TO_ROOM);
  else if (to_char != NULL)
    act(to_char, TRUE, ch, obj, 0, TO_ROOM);

}



void mag_creations(int level, Character * ch, int spellnum)
{
  Object *tobj;
  ObjProto *opr;
  obj_vnum z;

  if (ch == NULL)
    return;

  switch (spellnum) {
    case SPELL_CREATE_FOOD:
      z = IS_DRUID(ch) ? 11 : 10;
      break;
    default:
      ch_printf(ch, "Magia não implementada.\r\n");
      return;
  }

  if (!(opr = get_obj_by_vnum(z))) {
    ch_printf(ch, "Não é possível criar seu alimento.\r\n");
    log(logError | logFile, 0,
	"spell_creations, spell %d, obj %d: obj not found",
	spellnum, z);
    return;
  }
  tobj = create_object(opr);
  obj_to_char(tobj, ch);
  act("$n criou $p.", FALSE, ch, tobj, 0, TO_ROOM);
  act("Você criou $p.", FALSE, ch, tobj, 0, TO_CHAR);
}
