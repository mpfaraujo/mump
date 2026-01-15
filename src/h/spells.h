/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: spells.h
 *  Usage: header file: constants and fn prototypes for spell system
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#include "player.h"	/* Needs to know about player classes */

#define DEFAULT_STAFF_LVL	    12
#define DEFAULT_WAND_LVL	    12

#define GOD_LEARNED_PERC	   100	/* % learned for gods			 */
#define IMM_LEARNED_PERC	    95	/* % learned for immortals		 */
#define RETAIN_LEARNED		    90	/* % learned for retained skills	 */

#define CAST_UNDEFINED	-1
#define CAST_SPELL	0
#define CAST_POTION	1
#define CAST_WAND	2
#define CAST_STAFF	3
#define CAST_SCROLL	4


enum {
  MAG_DAMAGE		= BIT_32(0),
  MAG_AFFECTS		= BIT_32(1),
  MAG_UNAFFECTS		= BIT_32(2),
  MAG_POINTS		= BIT_32(3),
  MAG_ALTER_OBJS	= BIT_32(4),
  MAG_GROUPS		= BIT_32(5),
  MAG_MASSES		= BIT_32(6),
  MAG_AREAS		= BIT_32(7),
  MAG_SUMMONS		= BIT_32(8),
  MAG_CREATIONS		= BIT_32(9),
  MAG_MANUAL		= BIT_32(10)
};

enum {
  TAR_IGNORE		= BIT_32(0),
  TAR_CHAR_ROOM		= BIT_32(1),
  TAR_CHAR_WORLD	= BIT_32(2),
  TAR_FIGHT_SELF	= BIT_32(3),
  TAR_FIGHT_VICT	= BIT_32(4),
  TAR_SELF_ONLY		= BIT_32(5), /* Only a check, use with i.e. TAR_CHAR_ROOM */
  TAR_NOT_SELF		= BIT_32(6), /* Only a check, use with i.e. TAR_CHAR_ROOM */
  TAR_OBJ_INV		= BIT_32(7),
  TAR_OBJ_ROOM		= BIT_32(8),
  TAR_OBJ_WORLD		= BIT_32(9),
  TAR_OBJ_EQUIP		= BIT_32(10)
};

enum {
  SAVING_PARA,
  SAVING_ROD,
  SAVING_PETRI,
  SAVING_BREATH,
  SAVING_SPELL
};



#define TYPE_UNDEFINED               -1
#define SPELL_RESERVED_DBC            0  /* SKILL NUMBER ZERO -- RESERVED */

/* PLAYER SPELLS -- Numbered from 1 to MAX_SPELLS */

#define SPELL_ARMOR                   1 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_TELEPORT                2 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_BLESS                   3 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_BLINDNESS               4 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_BURNING_HANDS           5 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_CALL_LIGHTNING          6 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_CHARM                   7 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_CHILL_TOUCH             8 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_CLONE                   9 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_COLOR_SPRAY            10 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_CONTROL_WEATHER        11 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_CREATE_FOOD            12 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_CREATE_WATER           13 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_CURE_BLIND             14 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_CURE_CRITIC            15 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_CURE_LIGHT             16 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_CURSE                  17 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_DETECT_ALIGN           18 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_DETECT_INVIS           19 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_DETECT_MAGIC           20 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_DETECT_POISON          21 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_DISPEL_EVIL            22 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_EARTHQUAKE             23 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_ENCHANT_WEAPON         24 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_ENERGY_DRAIN           25 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_FIREBALL               26 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_HARM                   27 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_HEAL                   28 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_INVISIBLE              29 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_LIGHTNING_BOLT         30 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_LOCATE_OBJECT          31 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_MAGIC_MISSILE          32 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_POISON                 33 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_PROT_FROM_EVIL         34 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_REMOVE_CURSE           35 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_SANCTUARY              36 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_SHOCKING_GRASP         37 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_SLEEP                  38 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_STRENGTH               39 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_SUMMON                 40 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_VENTRILOQUATE          41 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_WORD_OF_RECALL         42 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_REMOVE_POISON          43 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_SENSE_LIFE             44 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_ANIMATE_DEAD	     45 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_DISPEL_GOOD	     46 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_GROUP_ARMOR	     47 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_GROUP_HEAL	     48 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_GROUP_RECALL	     49 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_INFRAVISION	     50 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_WATERWALK		     51 /* Reserved Skill[] DO NOT CHANGE */
#define SPELL_STONESKIN		     52 /* -- vp -			 */
#define SPELL_FIRESHIELD	     53 /* -- vp -			 */
#define SPELL_IMPROVED_ARMOR	     54 /* -- vp -			 */
#define SPELL_DISINTEGRATE	     55 /* -- vp -			 */
#define SPELL_MAGE_IDENTIFY	     56 /* -- vp -			 */
#define SPELL_TALKDEAD		     57 /* -- vp -			 */
#define SPELL_RAISE_DEAD	     58 /* -- vp -			 */
#define SPELL_RESSURECT		     59 /* -- vp -			 */
#define SPELL_VAMP_TOUCH	     60 /* -- vp -			 */
#define SPELL_BREATH		     61 /* -- vp -			 */
#define SPELL_FLY		     62 /* -- vp -			 */
#define SPELL_PARALYSE		     63 /* -- vp -			 */
#define SPELL_AID		     64 /* -- jr - Set 07, 1999		 */
#define SPELL_PORTAL		     65 /* -- jr - Set 24, 1999		 */
#define SPELL_SKIN_LIKE_WOOD	     66 /* -- mp - Oct 13, 2001		 */
#define SPELL_SKIN_LIKE_ROCK	     67 /* -- mp - Oct 13, 2001		 */
#define SPELL_SKIN_LIKE_STEEL	     68 /* -- mp - Oct 13, 2001		 */
#define SPELL_SKIN_LIKE_DIAMOND	     69 /* -- mp - Oct 13, 2001		 */
#define SPELL_BURST_OF_FLAME	     70 /* -- ac - Oct 13, 2001		 */
#define SPELL_BURST_OF_FIRE	     71 /* -- ac - Oct 13, 2001		 */
#define SPELL_IGNITE		     72 /* -- ac - Oct 13, 2001		 */
#define SPELL_INVIGOR		     73 /* -- mp - Oct 13, 2001		 */
#define SPELL_MINOR_HEALING	     74 /* -- ac - Oct 14, 2001		 */
#define SPELL_LIGHTNING_BLAST	     75 /* -- ac - Oct 14, 2001		 */
#define SPELL_REGENERATION	     76 /* -- mp - Oct 13, 2001		 */
#define SPELL_THISTLECOAT	     77 /* -- mp -			 */
#define SPELL_CASCADE_HAIL	     78 /* -- mp -			 */
#define SPELL_DANCE_FIREFLIES	     79 /* -- mp -			 */
#define SPELL_STINGING_SWARM	     80 /* -- mp -			 */
#define SPELL_FURY_OF_AIR	     81 /* -- mp - Nov 04, 2001		 */
#define SPELL_EVOKE_CROW	     82 /* -- mp -			 */
#define SPELL_EVOKE_WOLF	     83 /* -- mp -			 */
#define SPELL_EVOKE_BEAR	     84 /* -- mp -			 */
#define SPELL_EVOKE_LION	     85 /* -- mp -			 */
#define SPELL_CREATE_NECTAR	     86 /* -- mp -			 */
/* Insert new spells here, up to MAX_SPELLS */
#define MAX_SPELLS		    130

/* PLAYER SKILLS - Numbered from MAX_SPELLS+1 to MAX_SKILLS */
#define SKILL_BACKSTAB              131 /* Reserved Skill[] DO NOT CHANGE */
#define SKILL_BASH                  132 /* Reserved Skill[] DO NOT CHANGE */
#define SKILL_HIDE                  133 /* Reserved Skill[] DO NOT CHANGE */
#define SKILL_KICK                  134 /* Reserved Skill[] DO NOT CHANGE */
#define SKILL_PICK_LOCK             135 /* Reserved Skill[] DO NOT CHANGE */
#define SKILL_PUNCH                 136 /* Reserved Skill[] DO NOT CHANGE */
#define SKILL_RESCUE                137 /* Reserved Skill[] DO NOT CHANGE */
#define SKILL_SNEAK                 138 /* Reserved Skill[] DO NOT CHANGE */
#define SKILL_STEAL                 139 /* Reserved Skill[] DO NOT CHANGE */
#define SKILL_TRACK		    140 /* Reserved Skill[] DO NOT CHANGE */
#define SKILL_WEAPON_SWORDS	    141 /* -- jr - 24/08/99 * Wpn-prof	 */
#define SKILL_WEAPON_DAGGERS	    142 /* -- jr - 24/08/99 * Wpn-prof	 */
#define SKILL_WEAPON_WHIPS	    143 /* -- jr - 24/08/99 * Wpn-prof	 */
#define SKILL_WEAPON_TALONOUS_ARMS  144 /* -- jr - 24/08/99 * Wpn-prof	 */
#define SKILL_WEAPON_BLUDGEONS	    145 /* -- jr - 24/08/99 * Wpn-prof	 */
#define SKILL_WEAPON_EXOTICS	    146 /* -- jr - 24/08/99 * Wpn-prof	 */
#define SKILL_SPY		    147 /* -- jr - May 15, 2000		 */
#define SKILL_SEIZE		    148 /* -- jr - Sep 15, 2000		 */
#define SKILL_BACKFLIP		    149	/* -- jr - Apr 07, 2001		 */
#define SKILL_MOUNT		    150 /* -- jr - Apr 07, 2001		 */
#define SKILL_ENVENOM		    151	/* -- jr - Jul 19, 2001		 */
#define SKILL_NIGHTHAMMER	    152	/* -- jr - Oct 07, 2001		 */
#define SKILL_MEDITATE		    153 /* -- jr - Dec 29, 2001		 */
#define SKILL_ESCAPE		    154 /* -- jr - Dec 29, 2001		 */
#define SKILL_COMBO_ATTACK	    155	/* -- jr - Dec 29, 2001		 */
/* New skills may be added here up to MAX_SKILLS (200) */


/*
 *  NON-PLAYER AND OBJECT SPELLS AND SKILLS
 *  The practice levels for the spells and skills below are _not_ recorded
 *  in the playerfile; therefore, the intended use is for spells and skills
 *  associated with objects (such as SPELL_IDENTIFY used with scrolls of
 *  identify) or non-players (such as NPC-only spells).
 */

#define SPELL_IDENTIFY		    201
#define SPELL_FIRE_BREATH	    202
#define SPELL_GAS_BREATH	    203
#define SPELL_FROST_BREATH	    204
#define SPELL_ACID_BREATH	    205
#define SPELL_LIGHTNING_BREATH	    206
#define SPELL_YOUTH		    207
#define SPELL_FIRESTORM		    208	/* -- jr - Apr 08, 2001	 */

#define TOP_SPELL_DEFINE	    299
/* NEW NPC/OBJECT SPELLS can be inserted here up to 299 */


/* WEAPON ATTACK TYPES */

#define TYPE_HIT		    300
#define TYPE_STING		    301
#define TYPE_WHIP		    302
#define TYPE_SLASH		    303
#define TYPE_BITE		    304
#define TYPE_BLUDGEON		    305
#define TYPE_CRUSH		    306
#define TYPE_POUND		    307
#define TYPE_CLAW		    308
#define TYPE_MAUL		    309
#define TYPE_THRASH		    310
#define TYPE_PIERCE		    311
#define TYPE_BLAST		    312
#define TYPE_PUNCH		    313
#define TYPE_STAB		    314

/* new attack types can be added here - up to TYPE_SUFFERING */
#define TYPE_SUFFERING		    399

/* special attack types */
#define TYPE_FIRING		    400 /* For use of FireShield Spell */
#define TYPE_HUNGRY		    401
#define TYPE_THIRSTY		    402
#define TYPE_FALLING		    403


struct spell_info_type {
   char min_position;	/* Position for caster				 */
   int mana_min;	/* Min amount of mana used by a spell (highest lev) */
   int mana_max;	/* Max amount of mana used by a spell (lowest lev) */
   int mana_change;	/* Change in mana used by spell from lev to lev	 */
   int max_learn;	/* % max learned				 */
   int max_improv;	/* % max for improvement			 */

   int min_level[NUM_CLASSES];
   bitvector32_t routines;
   bitvector32_t targets;         /* See below for use with TAR_XXX  */
   char violent;
   const char *name;
   const char *wear_off_msg;
};


/* Attacktypes with grammar */

struct attack_hit_type {
   const char	*form1;
   const char	*form2;
   const char	*form3;
   const char	*form4;
   const char	*form5;
};


#define SPELL_ROUTINES(spl)	(spell_info[spl].routines)
#define HAS_SPELL_ROUTINE(spl, flag) (IS_SET(SPELL_ROUTINES(spl), (flag)))
#define PRAC_NAME(i)	(i <= MAX_SPELLS ? "magia" : "habilidade")

ASPELL(spell_create_water);
ASPELL(spell_recall);
ASPELL(spell_teleport);
ASPELL(spell_summon);
ASPELL(spell_locate_object);
ASPELL(spell_charm);
ASPELL(spell_ventriloquate); /* NEW */
ASPELL(spell_armor);
ASPELL(spell_information);
ASPELL(spell_identify);
ASPELL(spell_enchant_weapon);
ASPELL(spell_detect_poison);
ASPELL(spell_raise_dead); /* NEW */
ASPELL(spell_ressurect); /* NEW */
ASPELL(spell_vamp_touch); /* NEW */
ASPELL(spell_youth); /* NEW */
ASPELL(spell_portal);		/* -- jr - 24/09/99 */
ASPELL(spell_fury_air);		/* -- mp */
ASPELL(spell_skinrock);		/* -- mp */
ASPELL(spell_skinsteel);	/* -- mp */
ASPELL(spell_skindiamond);	/* -- mp */
ASPELL(spell_create_nectar);	/* -- mp */

/* global variables */
extern struct spell_info_type spell_info[];
extern const char *unused_spellname;	/* spell_parser.c */

/* basic magic calling functions */

int find_skill_num(char *name);

int mag_damage(int level, Character *ch, Character *victim,
  int spellnum, int savetype);

void mag_affects(int level, Character *ch, Character *victim,
  int spellnum, int savetype);

void mag_groups(int level, Character *ch, int spellnum, int savetype);

void mag_masses(int level, Character *ch, int spellnum, int savetype);

void mag_areas(int level, Character *ch, int spellnum, int savetype);

void mag_summons(int level, Character *ch, Object *obj,
 int spellnum, int savetype);

void mag_points(int level, Character *ch, Character *victim,
 int spellnum, int savetype);

void mag_unaffects(int level, Character *ch, Character *victim,
  int spellnum, int type);

void mag_alter_objs(int level, Character *ch, Object *obj,
  int spellnum, int type);

void mag_creations(int level, Character *ch, int spellnum);

int	call_magic(Character *caster, Character *cvict,
  Object *ovict, int spellnum, int level, int casttype);

void	mag_objectmagic(Character *ch, Object *obj,
			char *argument);

int	cast_spell(Character *ch, Character *tch,
  Object *tobj, int spellnum);

void improve_skill(Character *ch, int skill, int difficult);
void worsen_skill(Character *ch, int skill);

/* other prototypes */
void spell_level(int spell, int chclass, int level);
const char *skill_name(int num);
