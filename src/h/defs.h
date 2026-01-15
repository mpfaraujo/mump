/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: defs.h
 *  Usage: Definitions common to the entire source code
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef COMMON_H
# error "Do not include defs.h directely; include common.h instead."
#endif

/* Length-free bitvector macros _____________________________________________ */
#define BITVECTOR_SZ(bits)	((bits + 7) / 8)
#define BITVECTOR(name, bits)	unsigned char name[BITVECTOR_SZ(bits)]
#define CHK(bitv, bit)		((bitv[bit / 8] & (1 << bit % 8)) && 1)
#define SET(bitv, bit)		bitv[bit / 8] |= (1 << bit % 8)
#define CLR(bitv, bit)		bitv[bit / 8] &= ~(1 << bit % 8)
#define TOG(bitv, bit)		bitv[bit / 8] ^= (1 << bit % 8)
#define CLRALL(bitv) ({							\
  int _i_;								\
  for (_i_ = 0; _i_ < sizeof(bitv); _i_++)				\
    bitv[_i_] = (unsigned char) 0;					\
})
#define ANYSET(bitv) ({							\
  int _i_, _r_ = 0;							\
  for (_i_ = 0; _i_ < sizeof(bitv); _i_++)				\
    if (bitv[_i_]) _r_ = 1; _r_;					\
})


/* Common type definitions __________________________________________________ */
typedef enum { false, true } bool;
typedef enum vmReturn {
  vmOK			= 0x00,	/* Everything OK			 */
  vmSkip		= 0x01, /* Partial error, act like all was ok	 */
  vmError		= 0x10, /* Any kind of error			 */
  vmErrInternal,		/* Internal error			 */
  vmErrParse,			/* Parse error				 */
  vmErrAlreadySet,		/* Item/name already set		 */
  vmErrNotFound,		/* Item/name not found			 */
  vmErrUnknownName,		/* Unknown name of identifier		 */
  vmErrNameExists,		/* Name or identifier already exists	 */
  vmErrBusy,			/* Busy					 */
  vmErrTooBig,			/* Too big to store/process		 */
  vmErrInvalidData		/* Invalid data to process		 */
} vmReturn;

#define SUCCESS(r)		((r) < vmError)

#define MAX_AFF_FLAGS		64
#define AFF_BITVECTOR_SZ	BITVECTOR_SZ(MAX_AFF_FLAGS)

typedef struct Txt		Txt;
typedef struct TxtHash		TxtHash;
typedef struct vmString		vmString;
typedef struct Command		Command;
typedef struct Social		Social;

typedef uint8_t			bitvector8_t;
typedef uint16_t		bitvector16_t;
typedef uint32_t		bitvector32_t;
typedef bitvector32_t		bitvector_t;

typedef signed short		level_t;
typedef unsigned long		exp_t;
typedef unsigned long		gold_t;
typedef signed short		point_t;
typedef signed long		idnum_t;
typedef char			sex_t;
typedef char			pos_t;
typedef char			pc_class_t;
typedef char			pc_race_t;
typedef signed short		skill_t;
typedef struct dice_t		dice_t;
typedef signed short		affect_dur_t;
typedef unsigned short		affect_loc_t;
typedef signed short		affect_mod_t;
typedef unsigned char		affect_bit_t [AFF_BITVECTOR_SZ];

typedef signed short		gen_vnum;
typedef signed short		zone_vnum;
typedef signed short		home_vnum;
typedef signed short		room_vnum;
typedef signed short		mob_vnum;
typedef signed short		obj_vnum;
typedef signed short		shop_vnum;
typedef signed short		clan_vnum;
typedef signed short		clan_rank_num;

typedef struct Zone		Zone;
typedef struct ZoneCmd		ZoneCmd;
typedef struct Hometown		Hometown;
typedef struct Room		Room;
typedef struct RoomAlias	RoomAlias;
typedef struct Exit		Exit;
typedef struct Jail		Jail;
typedef struct Character	Character;
typedef struct Player		Player;
typedef struct PlayerStore	PlayerStore;
typedef struct PlayerIndex	PlayerIndex;
typedef struct MobProto		MobProto;
typedef struct Mobile		Mobile;
typedef struct ObjProto		ObjProto;
typedef struct Object		Object;
typedef struct ObjStore		ObjStore;
typedef struct ObjStoreEx	ObjStoreEx;
typedef struct ObjStoreHeader	ObjStoreHeader;
typedef struct ExDesc		ExDesc;
typedef struct ExField		ExField;
typedef struct SpecProc		SpecProc;

typedef struct Descriptor	Descriptor;
typedef struct Mailer		Mailer;
typedef struct Editor		Editor;
typedef struct Board		Board;
typedef struct BoardMsg		BoardMsg;

typedef struct task_schedule		TaskSched;
typedef struct sock_listen_data		Listen;
typedef struct sock_accept_handler	AcceptHnd;
typedef struct last_data		LastEnt;
typedef struct house_data		House;
typedef struct house_guest		HouseGuest;
typedef struct clan_data		Clan;
typedef struct clan_rank_data		ClanRank;
typedef struct clan_log_data		ClanLog;


/* List headers _____________________________________________________________ */
typedef LIST_HEADER(Txt)		lh_Txt_t;
typedef LIST_HEADER(TxtHash)		lh_TxtHash_t;
typedef LIST_HEADER(Character)		lh_Character_t;
typedef LIST_HEADER(Object)		lh_Object_t;


/* Function types ___________________________________________________________ */
typedef void		game_command_func(Character *, Command *, const char *, char *);
typedef vmReturn	show_command_func(vmString *, const char **, Character *, char *);

#define ACMD(name) \
  void (name)(Character *ch, Command *cmd, const char *cmdname, char *argument)
#define ASPELL(name) \
  void (name)(int spell, int level, Character *ch, Character *victim, Object *obj)
#define SHOWPRT \
  vmString *str, const char **header, Character *ch, char *argument
#define TSCHEDPRT \
  void


/* Backwards compatibility __________________________________________________ */
#define FALSE false
#define TRUE  true


/* Pulses ___________________________________________________________________ */
/*
 * OPT_USEC determines how many commands will be processed by the MUD per
 * second and how frequently it does socket I/O.  A low setting will cause
 * actions to be executed more frequently but will increase overhead due to
 * more cycling to check.  A high setting (e.g. 1 Hz) may upset your players
 * as actions (such as large speedwalking chains) take longer to be executed.
 * You shouldn't need to adjust this.
 */
#define OPT_USEC	100000	/* 10 passes per second */
#define PASSES_PER_SEC	(1000000 / OPT_USEC)
#define RL_SEC		* PASSES_PER_SEC

#define PULSE_ZONE	(10 RL_SEC)
#define PULSE_MOBILE	(10 RL_SEC)
#define PULSE_OBJECT	(10 RL_SEC)
#define PULSE_CHARS	( 8 RL_SEC)
#define PULSE_VIOLENCE	( 2 RL_SEC)
#define PULSE_AUTOSAVE	(60 RL_SEC)
#define PULSE_CHKIDLE	(15 RL_SEC)
#define PULSE_SANITY	(30 RL_SEC)
#define PULSE_SCHEDULE	( 1 RL_SEC)
#define PULSE_USAGE	(5 * 60 RL_SEC)	/* 5 mins */

/* MUD Time configuration ___________________________________________________ */
/* mud-life time */
#define SECS_PER_MUD_HOUR	75
#define SECS_PER_MUD_DAY	(24*SECS_PER_MUD_HOUR)
#define SECS_PER_MUD_MONTH	(35*SECS_PER_MUD_DAY)
#define SECS_PER_MUD_YEAR	(17*SECS_PER_MUD_MONTH)

/* real-life time (remember Real Life?) */
#define SECS_PER_REAL_MIN	60
#define SECS_PER_REAL_HOUR	(60*SECS_PER_REAL_MIN)
#define SECS_PER_REAL_DAY	(24*SECS_PER_REAL_HOUR)
#define SECS_PER_REAL_YEAR	(365*SECS_PER_REAL_DAY)


/* Limits ___________________________________________________________________ */
#define PAGE_LENGTH     22
#define PAGE_WIDTH      80

#define NUM_RESERVED_DESCS	8
#define MAX_SOCK_BUF	    (12 * 1024)	/* Size of kernel's sock buf	 */
#define MAX_LINE_LENGTH		256	/* Max line length		 */
#define MAX_STRING_LENGTH	8192	/* Max length of strings	 */
#define MAX_INPUT_LENGTH	384	/* Max length per line of input	 */
#define MAX_RAW_INPUT_LENGTH	1024	/* Max size of raw input	 */
#define SMALL_BUF		64	/* Buffer for small things	 */
#define HOST_LENGTH		50  /* Used in char_file_u *DO*NOT*CHANGE* */
#define READ_SIZ		256


/* Common macros ____________________________________________________________ */

/* Fixed length bitvector macros */
#define BIT(bit) ((bitvector_t) 1 << bit)
#define BIT_8(bit) ((bitvector8_t) 1 << bit)
#define BIT_16(bit) ((bitvector16_t) 1 << bit)
#define BIT_32(bit) ((bitvector32_t) 1 << bit)

#define IS_SET(flag,bit)  ((flag) & (bit))
#define SET_BIT(var,bit)  ((var) |= (bit))
#define REMOVE_BIT(var,bit)  ((var) &= ~(bit))
#define TOGGLE_BIT(var,bit) ((var) = (var) ^ (bit))

/* Memory allocation macros */
#define CREATE(result, type, number) ({  \
  if ((number) * sizeof(type) <= 0)	\
    log(logError | logFile, 0, "%d bytes requested at %s:%d.", (number) * sizeof(type), __FILE__, __LINE__);	\
  if (!((result) = (type *) calloc ((number), sizeof(type)))) {		\
    perror("SYSERR: malloc failure");	\
    abort();				\
  }					\
})

#define RECREATE(result, type, number) ({	\
  if (!((result) = (type *) realloc ((result), sizeof(type) * (number)))) { \
    perror("SYSERR: realloc failure");	\
    abort();				\
  }					\
})


/*
 * Single-linked-lists remove macro.
 * This is deprecated, and we need to rip it from the source.
 */
#define REMOVE_FROM_LIST(item, head, next)	\
   if ((item) == (head))		\
      head = (item)->next;		\
   else {				\
      temp = head;			\
      while (temp && (temp->next != (item))) \
	 temp = temp->next;		\
      if (temp)				\
         temp->next = (item)->next;	\
   }
