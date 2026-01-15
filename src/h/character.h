/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: character.h
 *  Usage: Header file for character related structures and functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef CHARACTER_H
#define CHARACTER_H

#include "common-structs.h"


/* Enums ____________________________________________________________________ */
typedef enum {
  CHAR_PLAYER,
  CHAR_MOBILE
} char_type_t;

enum {			/* Sex */
  SEX_NEUTRAL		= 0,
  SEX_MALE		= 1,
  SEX_FEMALE		= 2,

  NUM_GENRES
};

enum {			/* Positions */
  POS_DEAD,			/* dead			*/
  POS_MORTALLYW,		/* mortally wounded	*/
  POS_INCAP,			/* incapacitated	*/
  POS_STUNNED,			/* stunned		*/
  POS_MEDITATING,		/* meditating		*/
  POS_SLEEPING,			/* sleeping		*/
  POS_RESTING,			/* resting		*/
  POS_SITTING,			/* sitting		*/
  POS_FIGHTING,			/* fighting		*/
  POS_STANDING			/* standing		*/
};

enum {			/* Affect bits (no bit defs, lenght-free bitv) */
  AFF_BLIND,			/* ( 0) (R) Char is blind		 */
  AFF_INVISIBLE,		/* ( 1) Char is invisible		 */
  AFF_DETECT_ALIGN,		/* ( 2) Char is sensitive to align	 */
  AFF_DETECT_INVIS,		/* ( 3) Char can see invis chars	 */
  AFF_DETECT_MAGIC,		/* ( 4) Char is sensitive to magic	 */
  AFF_SENSE_LIFE,		/* ( 5) Char can sense hidden life	 */
  AFF_WATERWALK,		/* ( 6) Char can walk on water		 */
  AFF_SANCTUARY,		/* ( 7) Char protected by sanct.	 */
  AFF_GROUP,			/* ( 8) (R) Char is grouped		 */
  AFF_CURSE,			/* ( 9) Char is cursed			 */
  AFF_INFRAVISION,		/* (10) Char can see in dark		 */
  AFF_POISON,			/* (11) (R) Char is poisoned		 */
  AFF_PROTECT_EVIL,		/* (12) Char protected from evil	 */
  AFF_PROTECT_GOOD,		/* (13) Char protected from good	 */
  AFF_SLEEP,			/* (14) (R) Char magically asleep	 */
  AFF_NOTRACK,			/* (15) Char can't be tracked		 */
  AFF_STONESKIN,		/* (16) Char protected by stnskin	 */
  AFF_FIRESHIELD,		/* (17) Char protected by firshld	 */
  AFF_SNEAK,			/* (18) Char can move quietly		 */
  AFF_HIDE,			/* (19) Char is hidden			 */
  AFF_TALKDEAD,			/* (20) Char can talk with dead		 */
  AFF_CHARM,			/* (21) Char is charmed			 */
  AFF_FLYING,			/* (22) Char is flying			 */
  AFF_BREATH,			/* (23) Ch can breathe underwater	 */
  AFF_PARALYSE,			/* (24) (R) Ch is paralysed		 */
  AFF_LIGHT,			/* (25) Ch is very light		 */
  AFF_FIREFLIES,		/* (26) -- mp - Nov 17, 2001		 */
  AFF_STINGING,			/* (27) -- mp - Nov 17, 2001		 */
  AFF_THISTLECOAT		/* (28) -- mp - Nov 17, 2001		 */
};

enum {			/* Character equipment positions */
  INVENTORY		= -1,
  WEAR_LIGHT		= 0,
  WEAR_FINGER_R,
  WEAR_FINGER_L,
  WEAR_NECK_1,
  WEAR_NECK_2,
  WEAR_BODY,
  WEAR_HEAD,
  WEAR_LEGS,
  WEAR_FEET,
  WEAR_HANDS,
  WEAR_ARMS,
  WEAR_SHIELD,
  WEAR_ABOUT,
  WEAR_WAIST,
  WEAR_WRIST_R,
  WEAR_WRIST_L,
  WEAR_WIELD,
  WEAR_HOLD,
  WEAR_WINGS,
  WEAR_EAR_R,
  WEAR_EAR_L,
  WEAR_FACE,
  WEAR_NOSE,

  NUM_WEARS
};

enum {			/* Modifier constants */
  APPLY_NONE		= 0,		/* No effect			 */
  APPLY_STR,				/* Apply to strength		 */
  APPLY_DEX,				/* Apply to dexterity		 */
  APPLY_INT,				/* Apply to constitution	 */
  APPLY_WIS,				/* Apply to wisdom		 */
  APPLY_CON,				/* Apply to constitution	 */
  APPLY_CHA,				/* Apply to charisma		 */
  APPLY_CLASS,				/* Reserved			 */
  APPLY_LEVEL,				/* Reserved			 */
  APPLY_AGE,				/* Apply to age			 */
  APPLY_CHAR_WEIGHT,			/* Apply to weight		 */
  APPLY_CHAR_HEIGHT,			/* Apply to height		 */
  APPLY_MANA,				/* Apply to max mana		 */
  APPLY_HIT,				/* Apply to max hit points	 */
  APPLY_MOVE,				/* Apply to max move points	 */
  APPLY_GOLD,				/* Reserved			 */
  APPLY_EXP,				/* Reserved			 */
  APPLY_AC,				/* Apply to Armor Class		 */
  APPLY_HITROLL,			/* Apply to hitroll		 */
  APPLY_DAMROLL,			/* Apply to damage roll		 */
  APPLY_SAVING_PARA,			/* Apply to save throw: paralz	 */
  APPLY_SAVING_ROD,			/* Apply to save throw: rods	 */
  APPLY_SAVING_PETRI,			/* Apply to save throw: petrif	 */
  APPLY_SAVING_BREATH,			/* Apply to save throw: breath	 */
  APPLY_SAVING_SPELL,			/* Apply to save throw: spells	 */

  TOP_APPLY_NUM
};

enum {			/* act() targets */
  TO_ROOM		= 1,
  TO_VICT		= 2,
  TO_NOTVICT		= 3,
  TO_CHAR		= 4,
  TO_NOTDEAD		= 5,		/* to all live characters in room */
  TO_DEAD		= 6,		/* to dead characters in room */
  TO_SLEEP		= 128		/* to char, even if sleeping */
};


/* Structures _______________________________________________________________ */
typedef struct ChAbilities	ChAbilities;
typedef struct ChPoints		ChPoints;
typedef struct ChAffection	ChAffection;
typedef struct ChSpecials	ChSpecials;
typedef struct Follower		Follower;

struct ChAbilities {	/* USED IN PLAYER FILE */
  signed char str;
  signed char str_add;
  signed char intel;
  signed char wis;
  signed char dex;
  signed char con;
  signed char cha;
};

struct ChPoints {	/* USED IN PLAYER FILE */
  point_t hit, max_hit;		/* Max hit for PC/NPC			 */
  point_t mana, max_mana;	/* Max mana for PC/NPC			 */
  point_t move, max_move;	/* Max move for PC/NPC			 */

  point_t align;		/* Alignment -1000..+1000		 */
  point_t armor;		/* Internal -100..100 AC		 */
  point_t breath;		/* Breath for PC			 */

  point_t hitroll;		/* Bonus or penalty to the hit roll	 */
  point_t damroll;		/* Bonus or penalty to the damage roll	 */
  point_t saving_throw[5];	/* Saving throw (Bonuses)		 */

  gold_t gold;			/* Money carried			 */
  gold_t bank_gold;		/* Gold the char has in a bank account	 */
  exp_t exp;			/* The experience of the player		 */
};

struct ChAffection {	/* USED IN PLAYER FILE */
  skill_t type;			/* The type of spell that caused this	 */
  affect_dur_t duration;	/* For how long its effects will last	 */
  affect_loc_t location;	/* Tells which ability to change (APPLY_) */
  affect_mod_t modifier;	/* This is added to apropriate ability	 */
  affect_bit_t bitvector;	/* Tells which bits to set (AFF_)	 */

  ChAffection *next;
};

struct ChSpecials {
  Character *fighting;		/* Fighting opponent			 */
  Character *hunting;		/* Char hunted by this char		 */

  skill_t fightskill;		/* How fight was started		 */
  pos_t position;		/* Character position (standing, etc)	 */

  struct {			/* Active skill				 */
    skill_t skill;
    Character *character;
  } sk_active;

  struct {			/* Passive skill			 */
    skill_t skill;
    Character *character;
  } sk_passive;

  short carry_weight;		/* Carried weight			 */
  short carry_items;		/* Number of items carried		 */
  int timer;			/* Idle time				 */
  int wait;			/* Wait state				 */
};

struct Follower {
  Character *follower;
  Follower *next;
};


struct Character {
  /* Linked lists */
  LIST_LINK(Character) l_global;	/* Global character list	 */
  LIST_LINK(Character) l_room;		/* Room character list		 */
  LIST_LINK(Character) l_combat;	/* Combat character list	 */

  /* Character type/structure information */
  char_type_t type:4;		/* Character type (Player or Mobile)	 */
  unsigned extract:1;		/* Pending extraction			 */

  /* Character information (common to Mobiles and Players) */
  Descriptor *desc;		/* Controling descriptor		 */
  Room *in_room;		/* Current room				 */
  Room *was_room;		/* Last room				 */

  char *keyword;		/* For commands				 */
  char *name;			/* Character name			 */
  char *descr;			/* Character description (for look)	 */
  sex_t sex;			/* Character sex (male, female)		 */
  level_t level;		/* Character level			 */
  short weight;			/* Character weight			 */
  short height;			/* Character height			 */

  ChAbilities real_abils;	/* Stats without modifiers		 */
  ChAbilities aff_abils;	/* Stats with spells/stones/etc		 */
  ChPoints points;		/* Points				 */
  ChSpecials specials;		/* Character specials			 */

  affect_bit_t aff_flags;	/* Character affections			 */
  ChAffection *affected;	/* Affected by what spells		 */

  Object *equipment[NUM_WEARS];	/* Equipment array			 */
  lh_Object_t carrying;		/* Objects carried			 */

  Follower *followers;		/* Followers list			 */
  Character *master;		/* Who is char following?		 */
};


/* Macros ___________________________________________________________________ */
#define CHARACTER(ch)		((Character *)(ch))

#define IS_PC(ch)		(CHARACTER(ch)->type == CHAR_PLAYER)
#define IS_NPC(ch)		(CHARACTER(ch)->type == CHAR_MOBILE)

#define AFF_FLAGS(ch)		(CHARACTER(ch)->aff_flags)
#define AFF_FLAGGED(ch, flg)	(CHK(AFF_FLAGS(ch), (flg)))

#define DESC(ch)		(CHARACTER(ch)->desc)
#define IN_ROOM(ch)		(CHARACTER(ch)->in_room)
#define GET_WAS_IN(ch)		(CHARACTER(ch)->was_room)

#define GET_KEYWORD(ch)		(CHARACTER(ch)->keyword)
#define GET_NAME(ch)		(CHARACTER(ch)->name)
#define GET_DESCR(ch)		(CHARACTER(ch)->descr)
#define GET_SEX(ch)		(CHARACTER(ch)->sex)
#define GET_LEVEL(ch)		(CHARACTER(ch)->level)
#define GET_WEIGHT(ch)		(CHARACTER(ch)->weight)
#define GET_HEIGHT(ch)		(CHARACTER(ch)->height)
#define GET_EQ(ch, i)		(CHARACTER(ch)->equipment[i])

#define GET_STR(ch)		(CHARACTER(ch)->aff_abils.str)
#define GET_ADD(ch)		(CHARACTER(ch)->aff_abils.str_add)
#define GET_DEX(ch)		(CHARACTER(ch)->aff_abils.dex)
#define GET_INT(ch)		(CHARACTER(ch)->aff_abils.intel)
#define GET_WIS(ch)		(CHARACTER(ch)->aff_abils.wis)
#define GET_CON(ch)		(CHARACTER(ch)->aff_abils.con)
#define GET_CHA(ch)		(CHARACTER(ch)->aff_abils.cha)

#define GET_REAL_STR(ch)	(CHARACTER(ch)->real_abils.str)
#define GET_REAL_ADD(ch)	(CHARACTER(ch)->real_abils.str_add)
#define GET_REAL_DEX(ch)	(CHARACTER(ch)->real_abils.dex)
#define GET_REAL_INT(ch)	(CHARACTER(ch)->real_abils.intel)
#define GET_REAL_WIS(ch)	(CHARACTER(ch)->real_abils.wis)
#define GET_REAL_CON(ch)	(CHARACTER(ch)->real_abils.con)
#define GET_REAL_CHA(ch)	(CHARACTER(ch)->real_abils.cha)

#define GET_ALIGNMENT(ch)	(CHARACTER(ch)->points.align)
#define GET_EXP(ch)		(CHARACTER(ch)->points.exp)
#define GET_AC(ch)		(CHARACTER(ch)->points.armor)
#define GET_HIT(ch)		(CHARACTER(ch)->points.hit)
#define GET_MAX_HIT(ch)		(CHARACTER(ch)->points.max_hit)
#define GET_MOVE(ch)		(CHARACTER(ch)->points.move)
#define GET_MAX_MOVE(ch)	(CHARACTER(ch)->points.max_move)
#define GET_MANA(ch)		(CHARACTER(ch)->points.mana)
#define GET_MAX_MANA(ch)	(CHARACTER(ch)->points.max_mana)
#define GET_BREA(ch)		(CHARACTER(ch)->points.breath)
#define GET_MAX_BREA(ch)	(5 * GET_CON(ch))
#define GET_GOLD(ch)		(CHARACTER(ch)->points.gold)
#define GET_BANK_GOLD(ch)	(CHARACTER(ch)->points.bank_gold)
#define GET_HITROLL(ch)		(CHARACTER(ch)->points.hitroll)
#define GET_DAMROLL(ch)		(CHARACTER(ch)->points.damroll)
#define GET_SAVE(ch, i)		(CHARACTER(ch)->points.saving_throw[i])

#define GET_WAIT_STATE(ch)	(CHARACTER(ch)->specials.wait)
#define GET_POS(ch)		(CHARACTER(ch)->specials.position)
#define IS_CARRYING_W(ch)	(CHARACTER(ch)->specials.carry_weight)
#define IS_CARRYING_N(ch)	(CHARACTER(ch)->specials.carry_items)
#define FIGHTING(ch)		(CHARACTER(ch)->specials.fighting)
#define FIGHTSK(ch)		(CHARACTER(ch)->specials.fightskill)
#define HUNTING(ch)		(CHARACTER(ch)->specials.hunting)

#define SK_ACTIVE(ch)	  (CHARACTER(ch)->specials.sk_active.skill)
#define SK_ACTIVE_CH(ch)  (CHARACTER(ch)->specials.sk_active.character)
#define SK_PASSIVE(ch)	  (CHARACTER(ch)->specials.sk_passive.skill)
#define SK_PASSIVE_CH(ch) (CHARACTER(ch)->specials.sk_passive.character)
#define IS_SK_ACTIVE(ch)  (SK_ACTIVE(ch) != TYPE_UNDEFINED)
#define IS_SK_PASSIVE(ch) (SK_PASSIVE(ch) != TYPE_UNDEFINED)
#define MOUNTING(ch)	  SK_ACTIVE_CH(ch)
#define MOUNTED(ch)	  SK_PASSIVE_CH(ch)
#define IS_MOUNTING(ch)	  (SK_ACTIVE(ch) == SKILL_MOUNT && MOUNTING(ch))
#define IS_MOUNTED(ch)	  (SK_PASSIVE(ch) == SKILL_MOUNT && MOUNTED(ch))
#define SEIZING(ch)	  SK_ACTIVE_CH(ch)
#define SEIZED_BY(ch)	  SK_PASSIVE_CH(ch)
#define IS_SEIZING(ch)	  (SK_ACTIVE(ch) == SKILL_SEIZE && SEIZING(ch))
#define IS_SEIZED(ch)	  (SK_PASSIVE(ch) == SKILL_SEIZE && SEIZED_BY(ch))
#define IS_BFLIPPING(ch)  (SK_ACTIVE(ch) == SKILL_BACKFLIP && SK_ACTIVE_CH(ch))
#define IS_BFLIPPED(ch)	  (SK_PASSIVE(ch) == SKILL_BACKFLIP && SK_PASSIVE_CH(ch))


/* XXX deprecated */
#define WAIT_STATE(ch, cycle) do { GET_WAIT_STATE(ch) = (cycle); } while(0)
#define GET_MOB_WAIT(ch)      GET_WAIT_STATE(ch)


/* Utils */
#define IS_DEAD(ch)		(PLR_FLAGGED(ch, PLR_DEAD))
#define ALIVE(ch)		(IS_NPC(ch) || !IS_DEAD(ch))
#define FLYING(ch)		AFF_FLAGGED(ch, AFF_FLYING)
#define FLYINGM(ch)		(FLYING(ch) || (IS_MOUNTING(ch) && FLYING(MOUNTING(ch))))

#define GET_REAL_LEVEL(ch) \
   (DESC(ch) && DESC(ch)->original ? \
    GET_LEVEL(DESC(ch)->original) : GET_LEVEL(ch))

#define STRENGTH_APPLY_INDEX(ch) \
        ( ((GET_ADD(ch)==0) || (GET_STR(ch) != 18)) ? GET_STR(ch) :\
          (GET_ADD(ch) <= 50) ? 26 :( \
          (GET_ADD(ch) <= 75) ? 27 :( \
          (GET_ADD(ch) <= 90) ? 28 :( \
          (GET_ADD(ch) <= 99) ? 29 :  30 ) ) )                   \
        )

#define CAN_CARRY_W(ch) (str_app[STRENGTH_APPLY_INDEX(ch)].carry_w)
#define CAN_CARRY_N(ch) (5 + (GET_DEX(ch) / 2) + (GET_LEVEL(ch) / 2))
#define AWAKE(ch)	((GET_POS(ch) > POS_SLEEPING))
#define CAN_SEE_IN_DARK(ch) \
   (AFF_FLAGGED(ch, AFF_INFRAVISION) || (!IS_NPC(ch) && PRF_FLAGGED(ch, PRF_HOLYLIGHT)))

#define IS_GOOD(ch)    (GET_ALIGNMENT(ch) >= 350)
#define IS_EVIL(ch)    (GET_ALIGNMENT(ch) <= -350)
#define IS_NEUTRAL(ch) (!IS_GOOD(ch) && !IS_EVIL(ch))

#define HSHR(ch) (GET_SEX(ch) ? (GET_SEX(ch)==SEX_MALE ? "his":"her") : "its")
#define HSSH(ch) (GET_SEX(ch) ? (GET_SEX(ch)==SEX_MALE ? "he" :"she") : "it")
#define HMHR(ch) (GET_SEX(ch) ? (GET_SEX(ch)==SEX_MALE ? "him":"her") : "it")

#define ELEA(ch) (GET_SEX(ch) ? (GET_SEX(ch)==SEX_MALE ? "ele":"ela") : "ele")
#define ARTI(ch) (GET_SEX(ch) ? (GET_SEX(ch)==SEX_MALE ? "o"  :"a"  ) : "o")

/* Various macros building up to CAN_SEE */

#define LIGHT_OK(sub)	(!AFF_FLAGGED(sub, AFF_BLIND) && \
   (IS_LIGHT(IN_ROOM(sub)) || AFF_FLAGGED((sub), AFF_INFRAVISION)))

#define INVIS_OK(sub, obj) (  \
  ( !AFF_FLAGGED((obj), AFF_INVISIBLE) || AFF_FLAGGED(sub, AFF_DETECT_INVIS) ) && \
  ( !AFF_FLAGGED((obj), AFF_HIDE) || AFF_FLAGGED(sub, AFF_SENSE_LIFE) ) && \
  ( !PLR_FLAGGED((obj), PLR_DEAD) || AFF_FLAGGED(sub, AFF_TALKDEAD) || PLR_FLAGGED(sub, PLR_DEAD) ) \
)

#define MORT_CAN_SEE(sub, obj) (LIGHT_OK(sub) && INVIS_OK(sub, obj))

#define IMM_CAN_SEE(sub, obj) \
   (MORT_CAN_SEE(sub, obj) || (IS_PC(sub) && PRF_FLAGGED(sub, PRF_HOLYLIGHT)))

#define SELF(sub, obj)  ((sub) == (obj))

/* Can subject see character "obj"? */
#define CAN_SEE(sub, obj) \
  (SELF(sub, obj) || (IMM_CAN_SEE(sub, obj) && (IS_NPC(obj) || \
  (GET_REAL_LEVEL(sub) >= GET_INVIS_LEV(obj)) || \
  (IN_ROOM(sub) == IN_ROOM(obj) && PRF_FLAGGED(obj, PRF_APPEAR)))))

#define CAN_SEE_NO_APPEAR(sub, obj) \
  (SELF(sub, obj) || (IMM_CAN_SEE(sub, obj) && (IS_NPC(obj) || \
  (GET_REAL_LEVEL(sub) >= GET_INVIS_LEV(obj)))))

/* End of CAN_SEE */

#define PERS(ch, vict)   (CAN_SEE(vict, ch) ? GET_NAME(ch) : "alguém")

#define OUTSIDE(ch) (!ROOM_FLAGGED(IN_ROOM(ch), ROOM_INDOORS))

#define SWIMMING(ch) (SECT(IN_ROOM(ch)) == SECT_WATER_SWIM || \
                      SECT(IN_ROOM(ch)) == SECT_UNDERWATER)

/* Compatibility */
#define send_to_char(msg, ch) ch_print((ch), (msg))


#ifndef UTIL		/* No var/function prototypes on utils */
/* Variable prototypes ______________________________________________________ */
#ifndef CHARACTER_C
/* Constant data */
extern const char *pos_types[];
extern const char *affected_bits[];
extern const char *apply_types[];

/* Variables */
extern lh_Character_t character_list;
#endif


/* Function prototypes ______________________________________________________ */
/* Character handling functions */
Character * create_character(char_type_t);
void destroy_character(Character *);

/* 'Character' events. */
void on_player_linkless(Character *);
void on_player_relink(Character *);
void on_player_flee(Character *, Character *, skill_t);

/* Character utils */
int can_fly(Character *);
int can_walk_on_water(Character *);
int can_fight(Character *, Character *);
int can_rebegin(Character *);
int can_elevate(Character *);
vmReturn chLink(Character *, Character *, int);
vmReturn chUnLink(Character *);
void transcend(Character *);
void rebegin(Character *);
void elevate(Character *);
void check_wiz_flags(Character *);

/* Output functions */
void ch_print(Character *, const char *);
void ch_vprintf(Character *, const char *, va_list);
void ch_printf(Character *, const char *, ...) __attribute__ ((format (printf, 2, 3)));
void perform_act(const char *, Character *, Object *, const void *, const Character *, const char *);
void act(const char *, int, Character *, Object *, const void *, int);

#endif	/* UTIL */

#endif	/* CHARACTER_H */
