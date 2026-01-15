/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: mob-proto.h
 *  Usage: Header file for mobile prototype functions and structures
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef MOBILE_H
# error "Do not include mob-proto.h directely."
#endif

#ifndef MOB_PROTO_H
#define MOB_PROTO_H

/* Constants ________________________________________________________________ */
#define NOBODY		  -1	/* nil reference for mobiles		 */


/* Enums ____________________________________________________________________ */
enum {			/* Mobile flags					 */
  MOB_SPEC	    = BIT(0),	/* Mob has a callable spec-proc		 */
  MOB_SENTINEL	    = BIT(1),	/* Mob should not move			 */
  MOB_SCAVENGER	    = BIT(2),	/* Mob picks up stuff on the ground	 */
  MOB__UNUSED0	    = BIT(3),	/* -unused-				 */
  MOB_AWARE	    = BIT(4),	/* Mob can't be backstabbed		 */
  MOB_AGGRESSIVE    = BIT(5),	/* Mob auto-attacks everybody nearby	 */
  MOB_STAY_ZONE	    = BIT(6),	/* Mob shouldn't wander out of zone	 */
  MOB_WIMPY	    = BIT(7),	/* Mob flees if severely injured	 */
  MOB_AGGR_EVIL	    = BIT(8),	/* Auto-attack any evil PC's		 */
  MOB_AGGR_GOOD	    = BIT(9),	/* Auto-attack any good PC's		 */
  MOB_AGGR_NEUTRAL  = BIT(10),	/* Auto-attack any neutral PC's		 */
  MOB_MEMORY	    = BIT(11),	/* remember attackers if attacked	 */
  MOB_HELPER	    = BIT(12),	/* attack PCs fighting other NPCs	 */
  MOB_NOCHARM	    = BIT(13),	/* Mob can't be charmed			 */
  MOB_NOSUMMON	    = BIT(14),	/* Mob can't be summoned		 */
  MOB_NOSLEEP	    = BIT(15),	/* Mob can't be slept			 */
  MOB_NOBASH	    = BIT(16),	/* Mob can't be bashed (e.g. trees)	 */
  MOB_NOBLIND	    = BIT(17),	/* Mob can't be blinded			 */
  MOB_MOUNTABLE	    = BIT(18),	/* Mob can be mounted - NEW		 */
  MOB_CANFLY	    = BIT(19),	/* Mob can fly				 */
  MOB_INTELLIGENT   = BIT(20),	/* Mob is intelligent			 */
  MOB_NOKILL	    = BIT(21)	/* Mob can not be killed		 */
};


typedef enum {
  MOB_SIMPLE,
  MOB_ENHANCED
} mob_type_t;


/* Structures _______________________________________________________________ */
struct MobProto {
  LIST_LINK(MobProto) in_zone;	/* Linked list: zone mobile list	 */

  Zone * zone;			/* Parent zone				 */
  mob_vnum vnum;		/* Virtual number			 */
  mob_type_t type :2;		/* Mobile type (simple or enhanced)	 */

  char *keyword;		/* Used by commands (look xxx)		 */
  char *name;			/* Mobile name				 */
  char *room_descr;		/* Room description			 */
  char *long_descr;		/* Long description			 */

  bitvector_t flags;		/* MOB flags				 */
  affect_bit_t affect_bits;	/* Affection bits			 */
  point_t align;		/* Alignment (good, neutral or evil)	 */

  /* S mob specials */
  level_t level;		/* Mobile level				 */
  point_t thaco;		/* To hit armor class zero		 */
  point_t armor;		/* AC (-20 ... +10)			 */
  dice_t hp;			/* Max hit points for Mobile		 */
  dice_t bhd;			/* Bare hand damage			 */
  gold_t gold;			/* How much money mobile carries	 */
  exp_t exp;			/* Mobile experience			 */
  pos_t pos_load;		/* Loading position			 */
  pos_t pos_default;		/* Default position			 */
  sex_t sex;			/* Mobile sex				 */

  /* E mob specials */
  short attack_type;		/* Attack type when no weapon wielded	 */
  ChAbilities abils;		/* Abilities				 */

#if SERVER
  /* Other data */
  SpecProc *special;		/* Special procedure			 */
  int load_count;		/* Load count				 */
#endif
};


/* Global constants _________________________________________________________ */
#ifndef MOB_PROTO_C
extern const char *action_bits[];
#endif


/* Global variables _________________________________________________________ */
#ifndef MOB_PROTO_C
extern int mobproto_load_count;
extern size_t mobproto_byte_count;
#endif


/* MobProto function prototypes _____________________________________________ */
/* General mobproto utility */
MobProto * create_mobproto(mob_vnum);
void destroy_mobproto(MobProto *);
MobProto * get_mob_by_vnum(mob_vnum);

/* MobProto loading functions */
vmReturn load_mobiles(const char *);


#endif	/* MOB_PROTO_H */
