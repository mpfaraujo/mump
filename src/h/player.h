/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: player.h
 *  Usage: Header file for the player functions and structures
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef PLAYER_H
#define PLAYER_H

#include "character.h"
#include "levels.h"


/* Constants ________________________________________________________________ */
#define MAX_NAME_LENGTH		12	/* USED IN PLAYER FILE		 */
#define MAX_PWD_LENGTH		34	/* USED IN PLAYER FILE		 */
#define MAX_TITLE_LENGTH	80	/* USED IN PLAYER FILE		 */
#define MAX_SKILLS		200	/* USED IN PLAYER FILE		 */
#define MAX_AFFECT		32	/* USED IN PLAYER FILE		 */

#define ETEXT_FIELD_LENGTH	15
#define ETEXT_VALUE_LENGTH	2048
#define NOTES_MAX_TOTSZ		(32 * ETEXT_VALUE_LENGTH)

#define LVL_FREEZE		LVL_GRGOD


/* Enums ____________________________________________________________________ */
enum {			/* Player classes				 */
  CLASS_UNDEFINED	= -1,
  CLASS_MAGIC_USER	= 0,
  CLASS_CLERIC		= 1,
  CLASS_THIEF		= 2,
  CLASS_WARRIOR		= 3,
  CLASS_DRUID		= 4,

  NUM_CLASSES
};

enum {			/* Bitvector representation of Player classes	 */
  BIT_MAGIC_USER	= BIT_16(CLASS_MAGIC_USER),
  BIT_CLERIC		= BIT_16(CLASS_CLERIC),
  BIT_THIEF		= BIT_16(CLASS_THIEF),
  BIT_WARRIOR		= BIT_16(CLASS_WARRIOR),
  BIT_DRUID		= BIT_16(CLASS_DRUID)
};

enum {			/* Player flags					 */
  PLR_KILLER	    = BIT(0),	/* Player is a player-killer		 */
  PLR_THIEF	    = BIT(1),	/* Player is a player-thief		 */
  PLR_FROZEN	    = BIT(2),	/* Player is frozen			 */
  PLR__UNUSED0	    = BIT(3),	/* -unused-				 */
  PLR_INGAME	    = BIT(4),	/* Player is in game			 */
  PLR_QUESTOP	    = BIT(5),	/* Quest operator			 */
  PLR_CRASH	    = BIT(6),	/* Player needs to be crash-saved	 */
  PLR_SITEOK	    = BIT(7),	/* Player has been site-cleared		 */
  PLR_NOSHOUT	    = BIT(8),	/* Player not allowed to shout/goss	 */
  PLR_NOTITLE	    = BIT(9),	/* Player not allowed to set title	 */
  PLR_DELETED	    = BIT(10),	/* Player deleted - space reusable	 */
  PLR_LOADROOM	    = BIT(11),	/* Player uses nonstandard loadroom	 */
  PLR_NOWIZLIST	    = BIT(12),	/* Player shouldn't be on wizlist	 */
  PLR_NODELETE	    = BIT(13),	/* Player shouldn't be deleted		 */
  PLR_INVSTART	    = BIT(14),	/* Player should enter game wizinvis	 */
  PLR_CRYO	    = BIT(15),	/* Player is cryo-saved (purge prog)	 */
  PLR_DEAD	    = BIT(16),	/* Player is dead - spirit		 */
  PLR_H_THIEF	    = BIT(17),	/* Player has stole another player	 */
  PLR_JAILED	    = BIT(18),	/* Player is jailed			 */
  PLR_TRNS	    = BIT(19),	/* Transcendent immortal		 */
  PLR_HERETIC	    = BIT(20)	/* Player not allowed to pray		 */
};

enum {			/* Preference flags				 */
  PRF_BRIEF	    = BIT(0),	/* Room descs won't normally be shown	 */
  PRF_COMPACT	    = BIT(1),	/* No extra CRLF pair before prompts	 */
  PRF_APPEAR	    = BIT(2),	/* Appear to other people on room	 */
  PRF_PT	    = BIT(3),	/* Portuguese command table		 */
  PRF_DISPHP	    = BIT(4),	/* Display hit points in prompt		 */
  PRF_DISPMANA	    = BIT(5),	/* Display mana points in prompt	 */
  PRF_DISPMOVE	    = BIT(6),	/* Display move points in prompt	 */
  PRF_AUTOEXIT	    = BIT(7),	/* Display exits in a room		 */
  PRF_NOHASSLE	    = BIT(8),	/* Aggr mobs won't attack		 */
  PRF_QUEST	    = BIT(9),	/* On quest				 */
  PRF_SUMMONABLE    = BIT(10),	/* Can be summoned			 */
  PRF_NOREPEAT	    = BIT(11),	/* No repetition of comm commands	 */
  PRF_HOLYLIGHT	    = BIT(12),	/* Can see in dark			 */
  PRF_COLOR_1	    = BIT(13),	/* Color (low bit)			 */
  PRF_COLOR_2	    = BIT(14),	/* Color (high bit)			 */
  PRF_NOUSRCLR	    = BIT(15),	/* No user color			 */
  PRF__UNUSED0	    = BIT(16),	/* -Unused-				 */
  PRF__UNUSED1	    = BIT(17),	/* -Unused-				 */
  PRF__UNUSED2	    = BIT(18),	/* -Unused-				 */
  PRF__UNUSED3	    = BIT(19),	/* -Unused-				 */
  PRF_HOLYPOWER	    = BIT(20),	/* Can use holy powers			 */
  PRF_ROOMFLAGS	    = BIT(21),	/* Can see room flags (ROOM_x)		 */
  PRF_HITBAR	    = BIT(22),	/* Will see hitbar -- jr - 14/05/99	 */
  PRF_ASCII	    = BIT(23)	/* ASCII mode, no accents		 */
};

enum {			/* Channel flags				 */
  CHN_TELL	  = BIT_16(0),	/* Can receive tells			 */
  CHN_GOSSIP	  = BIT_16(1),	/* Can hear the gossip channel		 */
  CHN_SHOUT	  = BIT_16(2),	/* Can hear shouts			 */
  CHN_AUCTION	  = BIT_16(3),	/* Can hear the auction channel		 */
  CHN_GRATS	  = BIT_16(4),	/* Can hear congratulation messages	 */
  CHN_WIZNET	  = BIT_16(5),	/* Is online on the Wiznet channel	 */
  CHN_CLAN	  = BIT_16(6),	/* Can hear clan messages		 */
  CHN_LOG1	  = BIT_16(7),	/* Log messages, low bit		 */
  CHN_LOG2	  = BIT_16(8)	/* Log messages, high bit		 */
};

enum {			/* Skill bits					 */
  SKL_RETAIN		= BIT_8(0),	/* Retained skill		 */
  SKL_BLOCK		= BIT_8(1)	/* Protected against practice	 */
};

enum {			/* Conditions */
  DRUNK,
  FULL,
  THIRST,

  NUM_CONDS
};

typedef enum {
  etext_unknown,	// Unknown, used internaly
  etext_oneline,	// This is a one-line text field
  etext_multiline,	// This is a multi-line text field
} et_type_t;


/* Structures _______________________________________________________________ */
typedef struct Alias		Alias;
typedef struct EText		EText;
typedef struct PlayerSkill	PlayerSkill;
typedef struct PlayerTime	PlayerTime;

struct Alias {
  SLIST_LINK(Alias);		/* Doubly-linked lists support */

  bitvector16_t	flags;		/* Alias flags */
  char *	name;		/* Alias name */
  char **	cmds;		/* Alias results */
};

struct EText {
  et_type_t type;
  char *name;
  char *value;
  size_t length;
  EText *next;
};

struct PlayerSkill {	/* USED IN PLAYER FILE */
  char prac;		/* How much the player practiced it (%)		 */
  bitvector8_t bits;	/* Small per-skill bitvector			 */
};

struct PlayerTime {
  time_t birth;		/* This represents the characters age		 */
  time_t creation;	/* Time of character creation			 */
  time_t access;	/* Time of the last logon			 */
  time_t modify;	/* Time of the last modify (save, set, etc)	 */
  long played;		/* This is the total accumulated played time	 */
};

struct Player {
  Character ch_data;		/* Character class inheritance		 */

  int pfilepos;			/* Postion inside the playerfile	 */
  idnum_t idnum;		/* Player ID number			 */

  char *title;			/* Player title (for who)		 */
  char *passwd;			/* Player password			 */
  char *poofin;			/* Description on arrival of a god.      */
  char *poofout;		/* Description upon a god's exit.        */
  char *email;			/* Player's e-mail			 */

  home_vnum home_num;		/* Player hometown vnum			 */
  clan_vnum clan_num;		/* Clan number				 */
  clan_rank_num clan_rank;	/* Clan ranking				 */

  Hometown *home;		/* Player's hometown			 */
  Clan *clan;			/* Player's clan			 */

  level_t sublevel;		/* For gods				 */
  level_t invis_level;		/* Invisibility level			 */
  level_t freeze_level;		/* Level of god who froze char, if any	 */
  pc_class_t pc_class;		/* Player class	(Wa, Mu...)		 */
  pc_race_t pc_race;		/* Player race (N/A)			 */
  bitvector_t flags;		/* Player flags (PLR_)			 */
  bitvector_t pref;		/* Preference flags			 */
  bitvector16_t chan;		/* Active communication channels	 */
  bitvector16_t was_class;	/* Classes this character was		 */

  room_vnum load_room;		/* Which room to place char in		 */
  short practices;		/* How many can you learn yet this level */
  point_t karma;		/* Character Karma			 */
  point_t wimp;			/* Below this # of hit points, flee!	 */
  point_t conditions[NUM_CONDS];	/* Drunk, full, thirsty		 */
  PlayerSkill skills[MAX_SKILLS+1];	/* Skills			 */
  PlayerTime time;		/* Time data				 */

  short num_death;		/* Number of deaths			 */
  short num_traps;		/* Number of walked death traps		 */
  short num_incarnations;	/* Number of incarnations		 */

  char term_type;		/* Player terminal type			 */
  unsigned char credits;	/* Credits for reroll			 */
  unsigned char bad_pws;	/* Number of bad password attemps	 */

  LIST_HEADER(Alias) aliases;	/* Player's aliases			 */
  LIST_HEADER(EText) etext;	/* Player's etext fields		 */

  /* Temporary variables (for OLC, etc) */
  idnum_t last_tell;		/* idnum of last tell from		 */
  Clan *clan_edit;		/* clan edit/set control -- jr -	 */
};


/* File Structure for Player */
struct PlayerStore {
  idnum_t idnum;
  char name[MAX_NAME_LENGTH+1];
  char passwd[MAX_PWD_LENGTH+1];	/* character's password		 */
  char title[MAX_TITLE_LENGTH+1];
  sex_t sex;
  pc_class_t chclass;
  pc_race_t chrace;
  level_t level;
  level_t sublevel;
  level_t invis_level;
  level_t freeze_level;
  bitvector_t flags;
  bitvector_t pref;
  bitvector16_t chan;
  bitvector16_t was_class;
  affect_bit_t affected_by;
  point_t karma;
  point_t wimp;
  point_t conditions[NUM_CONDS];
  short weight;
  short height;
  short practices;
  room_vnum load_room;

  home_vnum hometown;
  clan_vnum clan_num;
  clan_rank_num	clan_rank;

  short num_death;
  short num_traps;
  short num_incarnations;

  char term_type;
  unsigned char credits;
  unsigned char bad_pws;

  char spare[32];			/* 32 bytes of spare space	 */

  ChAbilities abilities;
  ChPoints points;
  ChAffection affected[MAX_AFFECT];
  PlayerSkill skills[MAX_SKILLS+1];
  PlayerTime time;

  in_addr_t rawip;			/* raw ip address of last logon */
  char host[HOST_LENGTH+1];		/* host of last logon */
};


/*
 * Structure used in the player index table.
 */
struct PlayerIndex {
   char	*name;
   idnum_t id;
   clan_vnum clan;
   clan_rank_num clan_rank;
};


/* Macros ___________________________________________________________________ */
#define PLAYER(ch)		((Player *)(ch))

#define GET_PC_NAME(ch)		GET_NAME(ch)
#define GET_IDNUM(ch)		(PLAYER(ch)->idnum)
#define GET_TITLE(ch)		(PLAYER(ch)->title)
#define GET_SUBLEV(ch)		(PLAYER(ch)->sublevel)
#define GET_PASSWD(ch)		(PLAYER(ch)->passwd)
#define GET_PFILEPOS(ch)	(PLAYER(ch)->pfilepos)
#define GET_CLASS(ch)		(PLAYER(ch)->pc_class)
#define GET_RACE(ch)		(PLAYER(ch)->pc_race)
#define GET_HOME_ID(ch)		(PLAYER(ch)->home_num)
#define GET_HOME(ch)		(PLAYER(ch)->home)

#define PLR_FLAGS(ch)		(PLAYER(ch)->flags)
#define PLR_FLAGGED(ch, flg)	(IS_PC(ch) && IS_SET(PLR_FLAGS(ch), (flg)))
#define PLR_TOG_CHK(ch, flg)	((TOGGLE_BIT(PLR_FLAGS(ch), (flg))) & (flg))

#define PRF_FLAGS(ch)		(PLAYER(ch)->pref)
#define PRF_FLAGGED(ch, flg)	(IS_SET(PRF_FLAGS(ch), (flg)))
#define PRF_TOG_CHK(ch, flg)	((TOGGLE_BIT(PRF_FLAGS(ch), (flg))) & (flg))

#define CHN_FLAGS(ch)		(PLAYER(ch)->chan)
#define CHN_FLAGGED(ch, flg)	(IS_SET(CHN_FLAGS(ch), (flg)))
#define CHN_TOG_CHK(ch, flg)	((TOGGLE_BIT(CHN_FLAGS(ch), (flg))) & (flg))

#define GET_SKILL(pl, i)	(PLAYER(pl)->skills[i])
#define GET_SKILL_PRAC(pl, i)	(GET_SKILL((pl), (i)).prac)
#define SKL_FLAGS(pl, i)	(GET_SKILL((pl), (i)).bits)
#define SKL_FLAGGED(ch, i, flg)	(IS_PC(ch) && IS_SET(SKL_FLAGS((ch), (i)), (flg)))

#define GET_COND(ch, i)		(PLAYER(ch)->conditions[(i)])
#define GET_LOADROOM(ch)	(PLAYER(ch)->load_room)
#define GET_PRACTICES(ch)	(PLAYER(ch)->practices)
#define GET_INVIS_LEV(ch)	(PLAYER(ch)->invis_level)
#define GET_FREEZE_LEV(ch)	(PLAYER(ch)->freeze_level)
#define GET_WIMP_LEV(ch)	(PLAYER(ch)->wimp)
#define GET_BAD_PWS(ch)		(PLAYER(ch)->bad_pws)
#define GET_KARMA(ch)		(PLAYER(ch)->karma)
#define GET_NUM_DEATH(ch)	(PLAYER(ch)->num_death)
#define GET_NUM_TRAPS(ch)	(PLAYER(ch)->num_traps)
#define GET_INCARNATIONS(ch)	(PLAYER(ch)->num_incarnations)
#define GET_WAS_CLASS(ch)	(PLAYER(ch)->was_class)
#define GET_TERM_TYPE(ch)	(PLAYER(ch)->term_type)
#define GET_CREDITS(ch)		(PLAYER(ch)->credits)
#define GET_ALIASES(ch)		(PLAYER(ch)->aliases)
#define GET_LAST_TELL(ch)	(PLAYER(ch)->last_tell)
#define POOFIN(ch)		(PLAYER(ch)->poofin)
#define POOFOUT(ch)		(PLAYER(ch)->poofout)
#define EMAIL(ch)		(PLAYER(ch)->email)

#define IS_PC_CLASS(ch, cl)	(IS_PC(ch) && GET_CLASS(ch) == (cl))
#define IS_MAGIC_USER(ch)	(IS_PC_CLASS(ch, CLASS_MAGIC_USER))
#define IS_CLERIC(ch)		(IS_PC_CLASS(ch, CLASS_CLERIC))
#define IS_THIEF(ch)		(IS_PC_CLASS(ch, CLASS_THIEF))
#define IS_WARRIOR(ch)		(IS_PC_CLASS(ch, CLASS_WARRIOR))
#define IS_DRUID(ch)		(IS_PC_CLASS(ch, CLASS_DRUID))

#define WAS_PC_CLASS(ch, cl)	(IS_PC(ch) && (IS_SET(GET_WAS_CLASS(ch), BIT_16(cl))))
#define WAS_MAGIC_USER(ch)	(WAS_PC_CLASS(ch, CLASS_MAGIC_USER))
#define WAS_CLERIC(ch)		(WAS_PC_CLASS(ch, CLASS_CLERIC))
#define WAS_THIEF(ch)		(WAS_PC_CLASS(ch, CLASS_THIEF))
#define WAS_WARRIOR(ch)		(WAS_PC_CLASS(ch, CLASS_WARRIOR))
#define WAS_DRUID(ch)		(WAS_PC_CLASS(ch, CLASS_DRUID))

#define IS_PC_GOD(ch)		(IS_PC(ch) && (GET_LEVEL(ch) >= LVL_DEMIGOD))
#define IS_PC_MORT(ch)		(IS_PC(ch) && (GET_LEVEL(ch) < LVL_IMMORT))
#define IS_PC_IMM(ch)		(IS_PC(ch) && \
				 (GET_LEVEL(ch) >= LVL_IMMORT) && \
				 (GET_LEVEL(ch) < LVL_DEMIGOD))
#define IS_IMMKILLER(ch)	(GET_LEVEL(ch) >= LVL_IMMORT)
#define IS_PC_NOKILLER(ch)	(IS_PC(ch) && !PLR_FLAGGED(ch, PLR_KILLER) && \
				 !ROOM_FLAGGED(IN_ROOM(ch), ROOM_ARENA))

#define GET_AGE(ch)		(IS_PC(ch) ? age(ch)->year : 0)

#define HAS_HOLYPOWER(ch, lvl)	\
  (IS_PC(ch) && GET_LEVEL(ch) >= (lvl) && PRF_FLAGGED(ch, PRF_HOLYPOWER))

#define CLASS_ABBR(ch)		\
  (IS_PC(ch) ? class_abbrevs[(int)GET_CLASS(ch)] : "Mob")


#ifndef UTIL		/* No var/function prototypes in utils */

/* Global variables _________________________________________________________ */
#ifndef PLAYER_C
/* Constant data */
extern const char *class_abbrevs[];
extern const char *pc_class_types[];
extern const char *pc_class_names[][NUM_GENRES];
extern const char *godclass_abbrevs[];
extern const char *god_class_types[];
extern const char *position_types[];
extern const char *sp_position_types[];
extern const char *player_bits[];
extern const char *action_bits[];
extern const char *preference_bits[];
extern const char *channel_bits[];
extern const char *skill_bits[];

/* Variables */
extern FILE *player_fl;
extern PlayerIndex *player_table;
extern int top_of_p_table;
extern idnum_t top_idnum;
#endif


/* Function prototypes ______________________________________________________ */
/* Player handling functions */
Character * create_player(void);
void init_new_player(Character *);

/* Player index handling functions */
int get_ptable_by_name(const char *);
int get_ptable_by_id(idnum_t id);
idnum_t get_id_by_name(const char *);
const char *get_name_by_id(idnum_t);
int create_entry(const char *);

/* Player loading/storing functions */
int load_char_raw(int, PlayerStore *);
int load_char(const char *, PlayerStore *);
int load_char_by_id(idnum_t, PlayerStore *);
Character *load_offline_char(const char *);
Character *load_offline_char_by_id(idnum_t);
void save_char(Character *);
void store_to_char(PlayerStore *, Character *);
void char_to_store(Character *, PlayerStore *);

/* Password handling functions */
int check_passwd(Character *, const char *);
void set_passwd(Character *, const char *);

/* EText handling functions */
EText *etext_load(Character *);
int etext_save(Character *, EText *);
int etext_valid_name(const char *);
void etext_free(EText *);
void etext_load_char(Character *);
void etext_save_char(Character *);
char *etext_get(EText *, const char *, et_type_t);
int etext_set(EText **, const char *, const char *, et_type_t);
void etext_show(Character *, EText *, const char *);

#endif	/* UTIL */

#endif  /* PLAYER_H */
