 /* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: room.h
 *  Usage: Header file for room data structure and functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef ROOM_H
#define ROOM_H

#include "common-structs.h"

/* Constants ________________________________________________________________ */
#define NOWHERE		  -1	/* nil reference for room-database	 */


/* Enums ____________________________________________________________________ */
enum {			/* The cardinal directions */
  NORTH,
  EAST,
  SOUTH,
  WEST,
  UP,
  DOWN,
  NORTHWEST,
  NORTHEAST,
  SOUTHEAST,
  SOUTHWEST,

  NUM_OF_DIRS		/* number of directions in a room (nsewud) */
};

enum {			/* Room flags */
  ROOM_DARK		= BIT(0),	/* Dark				 */
  ROOM_DEATH		= BIT(1),	/* Death trap			 */
  ROOM_NOMOB		= BIT(2),	/* MOBs not allowed		 */
  ROOM_INDOORS		= BIT(3),	/* Indoors			 */
  ROOM_PEACEFUL		= BIT(4),	/* Violence not allowed		 */
  ROOM_SOUNDPROOF	= BIT(5),	/* Shouts, gossip blocked	 */
  ROOM_NOTRACK		= BIT(6),	/* Track won't go through	 */
  ROOM_NOMAGIC		= BIT(7),	/* Magic not allowed		 */
  ROOM_TUNNEL		= BIT(8),	/* room for only 1 pers		 */
  ROOM_PRIVATE		= BIT(9),	/* Can't teleport in		 */
  ROOM_JAIL		= BIT(10),	/* Room is a jail		 */
  ROOM_HOUSE		= BIT(11),	/* (R) Room is a house		 */
  ROOM_HOUSE_SAVE	= BIT(12),	/* (R) Room is a house		 */
  ROOM_ARENA		= BIT(13),	/* Room is an arena		 */
  ROOM__UNUSED0		= BIT(14),	/*  -unused-			 */
  ROOM_MARK		= BIT(15),	/* (R) Room mark		 */
  ROOM_HIGH		= BIT(16),	/* Room is high (breathless)	 */
  ROOM_NOMOUNT		= BIT(17),	/* Chars can't enter mounted	 */
  ROOM_NOFLY		= BIT(18),	/* Chars can't enter flying	 */
  ROOM_HEAL		= BIT(19),	/* Better Hp gain		 */
  ROOM_FROZEN		= BIT(20),	/* No Hp/Mn/Mv/cond gain	 */
  ROOM_BROADCAST	= BIT(21)	/* Broadcast acts in room	 */
};

enum {			 /* Exit info */
  /*
   * Exit flags should start at the least significant bit (0) and grow up,
   * running in direction of the most significant bit (15). Do not change
   * the order of these flags, unless you expect to break compatibility.
   */
  EX_ISDOOR		= BIT_16(0),	/* Exit is a door		 */
  EX_PICKPROOF		= BIT_16(1),	/* Lock can't be picked		 */
  EX_GHOSTPROOF		= BIT_16(2),	/* Ghosts can't pass		 */
  EX_HIDDEN		= BIT_16(3),	/* Exit is hidden		 */
  EX_CLIMBUP		= BIT_16(4),	/* Need climb to pass		 */
  EX_CLIMBDOWN		= BIT_16(5),	/* Need climb to pass		 */
  EX_KNOCKABLE		= BIT_16(6),	/* Can be knocked		 */
  EX_DENY_OPEN		= BIT_16(7),	/* Deny ordinary open command	 */
  EX_DENY_CLOSE		= BIT_16(8),	/* Deny ordinary close command	 */
  /*
   * Exit states should start at the most significant bit (15) and grow
   * down, running in direction of the least significant bit (0). It is
   * possible to change the order of these flags without breaking
   * compatibility, but you must remember to change exit_bits[] accordingly.
   */
  EX_CLOSED		= BIT_16(14),	/* The door is closed		 */
  EX_LOCKED		= BIT_16(15)	/* The door is locked		 */
};

enum {			/* Sector types */
  SECT_INSIDE		= 0,	/* Indoors				 */
  SECT_CITY,			/* In a city				 */
  SECT_FIELD,			/* In a field				 */
  SECT_FOREST,			/* In a forest				 */
  SECT_HILLS,			/* In the hills				 */
  SECT_MOUNTAIN,		/* On a mountain			 */
  SECT_WATER_SWIM,		/* Swimmable water			 */
  SECT_WATER_NOSWIM,		/* Water - need a boat			 */
  SECT_UNDERWATER,		/* Underwater				 */
  SECT_FLYING,			/* Wheee!				 */
  SECT_CLIMBING,		/* Climbing				 */

  NUM_SECTORS
};

/* Reserved room vnums */
enum {
  R_VOID		= 0,
  R_LIMBO		= 1,
  R_STORE		= 2,
  R_START		= 50,
  R_DONATION		= 51,
  R_RESSURECT		= 52
};

/* for roomCheckEnter() */
enum {
  RCE_OK,		/* Can enter on room				 */
  RCE_ERROR,		/* No suck room					 */
  RCE_LEVEL,		/* Level room					 */
  RCE_ACCESS,		/* Access to this room denied			 */
  RCE_PRIVATE,		/* Private room					 */
  RCE_HOUSE,		/* Private property				 */
  RCE_FULL,		/* Full tunnel					 */
  RCE_NO_FLY,		/* Can't go that room if flying			 */
  RCE_NO_MOUNT,		/* Can't go that room if mounting		 */
  RCE_NEED_FLY		/* Can't go that room if not flying		 */
};


/* Macros ___________________________________________________________________ */
#define ROOM_FLAGS(r)		((r)->flags)
#define ROOM_FLAGGED(r, f)	(IS_SET(ROOM_FLAGS(r), (f)))

#define EXIT_FLAGGED(ex, f)	(IS_SET((ex)->flags, (f)))

#define SECT(r)			((r)->sector)

#define IS_DARK(r)		( !(r)->light && \
				 (ROOM_FLAGGED(r, ROOM_DARK) || \
				  ( ( SECT(r) != SECT_INSIDE && \
				      SECT(r) != SECT_CITY ) && \
				    (mud.weather.sunlight == SUN_SET || \
				     mud.weather.sunlight == SUN_DARK)) ) )

#define IS_LIGHT(r)		(!IS_DARK(r))

#define HAS_FLOOR(r)		(SECT(r) != SECT_FLYING && \
				 SECT(r) != SECT_CLIMBING)

#define GET_ROOM_SPEC(r)	((r) ? (r)->special : NULL)
#define GET_ROOM_LEVEL(r)	((r)->level)
#define GET_ROOM_OBJLIMIT(r)	((r)->objlimit)

#define EXIT(ch, door)  (IN_ROOM(ch)->exit[door])

#define CAN_GO(ch, door) \
  (EXIT(ch, door) && EXIT(ch, door)->room && \
   (!EXIT_FLAGGED(EXIT(ch, door), EX_CLOSED) || \
    (IS_DEAD(ch) && !EXIT_FLAGGED(EXIT(ch, door), EX_GHOSTPROOF)) || \
    (IS_PC(ch) && GET_LEVEL(ch) >= LVL_DEMIGOD)))

/* Structures _______________________________________________________________ */
struct Room {
  LIST_LINK(Room) in_zone;	/* Linked list: zone room list		 */

  Zone * zone;			/* Parent zone				 */
  room_vnum vnum;		/* Room number				 */
  short subzone;		/* Sub zone				 */

  bitvector_t flags;		/* Room flags (like DARK, DEATH, etc)	 */
  level_t level;		/* Min level to enter room -- jr	 */
  short sector;			/* Sector type (move/hide)		 */

  short objlimit;		/* Room object limit (-1 = no limit)	 */
  short light;			/* Number of lightsources in room	 */

  char * name;			/* Room name				 */
  char * description;		/* Shown when entered			 */
  ExDesc * extra_desc;		/* Used by look <thing>			 */

  Exit * exit[NUM_OF_DIRS];	/* Exits/directions			 */
  SpecProc * special;		/* Special procedure for this room	 */
  ExField * extra_fields;	/* Extra fields (used by specprocs)	 */

  lh_Object_t contents;		/* List of items in room		 */
  lh_Character_t people;	/* List of characters in room		 */
};

struct Exit {
  char * description;		/* When looking to direction		 */
  char * keyword;		/* Exit keywords (open/close/look)	 */
  char * name;			/* Exit name				 */
  char genre;			/* Exit name genre			 */
  bitvector16_t flags;		/* Exit flags				 */
  obj_vnum key;			/* Key number (NOTHING for no key)	 */
  room_vnum to_room;		/* Room connected to this exit (num)	 */
  Room * room;			/* Where direction leads (NOWHERE)	 */
};

struct Jail {
  SLIST_LINK(Jail);		/* List link				 */

  Room * room;			/* Destination room			 */
};

struct RoomAlias {
  SLIST_LINK(RoomAlias);

  char * name;
  Room * room;
};


/* Global constants _________________________________________________________ */
#ifndef ROOM_C
extern const char *dirs[];
extern const char *dirs_pt[];
extern const char *abbr_dirs[];
extern const char *abbr_dirs_pt[];
extern const char *room_bits[];
extern const char *exit_bits[];
extern const char *sector_types[];
#endif


/* Global variables _________________________________________________________ */
#ifndef ROOM_C
extern LIST_HEADER(RoomAlias)	room_aliases;
extern LIST_HEADER(Jail)	jails;
extern Room * r_void;
extern Room * r_limbo;
extern Room * r_store_room;
extern Room * r_start;
extern Room * r_donation;
extern Room * r_ressurect;
extern Room * r_mortal_start_room;
extern Room * r_newbie_start_room;
extern Room * r_immort_start_room;
extern Room * r_frozen_start_room;
extern Room * r_dead_start_room;
extern Room * r_jail_exit_room;
extern int room_load_count;
extern size_t room_byte_count;
#endif

/* Room function prototypes _________________________________________________ */
/* General room utility */
Room * create_room(room_vnum);
Exit * create_exit(void);
void destroy_room(Room *);
void destroy_exit(Exit *);
Room * get_room_by_vnum(room_vnum);
Room * get_room_by_alias(const char *);
Room * get_room(Character *, Room *);
char * door_name(Exit *);

/* Room loading functions */
vmReturn load_rooms(const char *);
void connect_rooms(void);
void check_system_rooms(void);
void clear_system_rooms(void);

/* Character room functions */
Room * roomFindTarget(Character *, char *);
int roomCheckEnter(Character *, Room *);
int roomCanEnter(Character *, Character *, Room *);
int free_fall(Character *);
void send_to_outdoor(const char *);
void send_to_room(const char *, Room *);

#endif /* ROOM_H */
