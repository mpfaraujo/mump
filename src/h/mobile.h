/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: mobile.h
 *  Usage: Header file for the mobile functions and structures
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef MOBILE_H
#define MOBILE_H

#include "character.h"
#include "mob-proto.h"


/* Structures _______________________________________________________________ */
typedef struct MobMemory MobMemory;

struct MobMemory {
  idnum_t id;
  MobMemory *next;
};


struct Mobile {
  Character ch_data;		/* Character class inheritance		 */

  const MobProto *proto;	/* Mobile prototype data		 */

  char *room_descr;		/* Room description			 */
  bitvector_t flags;		/* Mobile flags	(MOB_*)			 */

  short attack_type;		/* Attack type when no weapon wielded	 */
  dice_t bhd;			/* Damage dice				 */
  pos_t pos_default;		/* Default position			 */

  int val[1];
  MobMemory *memory;
};


/* Macros ___________________________________________________________________ */
#define MOBILE(ch)		((Mobile *)(ch))
#define GET_MOB_PROTO(ch)	(MOBILE(ch)->proto)

#define MOB_FLAGS(ch)		(MOBILE(ch)->flags)
#define MOB_FLAGGED(ch, flg)	(IS_NPC(ch) && IS_SET(MOB_FLAGS(ch), (flg)))

#define IS_MOB(ch)		(IS_NPC(ch) && GET_MOB_PROTO(ch))

#define GET_MOB_SPEC(ch)	(IS_MOB(ch) ? GET_MOB_PROTO(ch)->special : NULL)
#define GET_MOB_VNUM(ch)	(IS_MOB(ch) ? GET_MOB_PROTO(ch)->vnum : NOBODY)

#define GET_DEFAULT_POS(ch)	(MOBILE(ch)->pos_default)
#define MEMORY(ch)		(MOBILE(ch)->memory)
#define GET_MOB_VAL(ch, v)	(MOBILE(ch)->val[(v)])


/* Mobile function prototypes _______________________________________________ */
Character * create_mobile(MobProto *);
void clear_mob_memory(Character *);



#endif  /* MOBILE_H */
