/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: zone.h
 *  Usage: Header file for zone and hometown data structures and functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef ZONE_H
#define ZONE_H

/* Constants ________________________________________________________________ */
#define ZCMD_ARGS	3	/* Number of arguments per zone command	 */

/* Enums ____________________________________________________________________ */
enum {			/* Zone flags */
  ZONE_CLOSED		= BIT_32(0),
  ZONE_ISOLATED		= BIT_32(1),
  ZONE_NORECALL		= BIT_32(2),
  ZONE_NOSUMMON		= BIT_32(3),
  ZONE_NOLOAD		= BIT_32(4)
};

typedef enum {			/* Reset modes */
  ZRESET_NONE,
  ZRESET_EMPTY,
  ZRESET_ALWAYS
} zreset_mode_t;

typedef enum {
  ZCMD_COMMENT		= '*',
  ZCMD_LOAD_MOB		= 'M',
  ZCMD_LOAD_OBJ		= 'O',
  ZCMD_GIVE_OBJ		= 'G',
  ZCMD_EQUIP_OBJ	= 'E',
  ZCMD_PUT_OBJ		= 'P',
  ZCMD_SET_DOOR		= 'D',
  ZCMD_REMOVE_OBJ	= 'R',
  ZCMD_END		= 'S'
} zcmd_command_t;


/* Macros ___________________________________________________________________ */
#define ZONE_FLAGS(z)		((z)->flags)
#define ZONE_FLAGGED(z, f)	(IS_SET(ZONE_FLAGS(z), (f)))


/* Structures _______________________________________________________________ */
struct Zone {
  /* Linked lists. */
  LIST_LINK(Zone) zone_list;	/* master zone list			 */
  LIST_LINK(Zone) reset_list;	/* reset queue				 */

  /* Zone data. */
  zone_vnum vnum;		/* virtual number of this zone		 */
  gen_vnum bot, top;		/* limits for vnums in this zone	 */
  char *name;			/* name of this zone			 */
  bitvector32_t flags;		/* zone flags				 */
  zreset_mode_t reset_mode;	/* conditions for reset			 */
  int lifespan;			/* how long between resets (minutes)	 */
#if SERVER
  int age;			/* current age of this zone (minutes)	 */
#endif

  LIST_HEADER(ZoneCmd) cmds;
  LIST_HEADER(Room) rooms;
  LIST_HEADER(MobProto) mobs;
  LIST_HEADER(ObjProto) objs;
  /*LIST_HEADER(Shop) shps;*/
};

typedef union {
  int num;
  Room * room;
  MobProto * mob;
  ObjProto * obj;
} ZoneCmdArg;

struct ZoneCmd {
  SLIST_LINK(ZoneCmd);

  int line;			/* line number				 */

  zcmd_command_t command:8;	/* current command			 */
  unsigned indent:8;		/* exe only if preceding exe'd		 */
  unsigned disabled:1;		/* command disabled			 */
  unsigned resolved:1;		/* arguments was resolved to pointers	 */

  ZoneCmdArg arg[ZCMD_ARGS];	/* arguments to the command		 */

#if BUILDER
  char *comment;	/* comments					 */
#endif
};

struct Hometown {
  SLIST_LINK(Hometown);

  home_vnum vnum;		/* Virtual number of this hometown	 */
  char *name;			/* Hometown name			 */
  char *desc;			/* Hometown description			 */
  Room *start;			/* Start room				 */
  Room *donation;		/* Donation room			 */
  Room *ressurect;		/* Ressurect room			 */
};


/* Variable prototypes ______________________________________________________ */
#ifndef ZONE_C

/* Global variables */
extern LIST_HEADER(Zone) zones;
extern LIST_HEADER(Zone) reset_queue;
extern LIST_HEADER(Hometown) hometowns;
extern int zone_load_count;
extern size_t zone_byte_count;
extern int hometown_load_count;
extern size_t hometown_byte_count;

/* Global constants */
extern const char *zone_bits[];

#endif


/* Zone function prototypes _________________________________________________ */
/* General zone & hometown utility */
Zone * create_zone(zone_vnum, gen_vnum, gen_vnum);
void destroy_zone(Zone *);
Hometown * create_hometown(home_vnum vnum);
void destroy_hometown(Hometown *);
Zone * get_zone_by_vnum(zone_vnum);
Hometown * get_home_by_vnum(home_vnum);
Hometown * find_hometown(home_vnum);
int zone_is_empty(Zone *);

/* Zone loading */
vmReturn load_zone(const char *);
void translate_zone_table(void);
void untranslate_zcmd(ZoneCmd *);

/* Zone reseting */
void reset_zone(Zone *);
void zone_update(void);

/* Hometown loading */
vmReturn load_hometown(const char *);


#endif /* ZONE_H */
