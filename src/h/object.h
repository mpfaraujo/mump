/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: object.h
 *  Usage: Header file for object manipulation funcions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef OBJECT_H
#define OBJECT_H

#include "common-structs.h"
#include "obj-proto.h"

/* Constants ________________________________________________________________ */
/* XXX */
#define MAGIC_PORTAL 31
#define HOLY_PORTAL  32
#define EXIT_PORTAL  33


/* Enums ____________________________________________________________________ */
enum {			/* Rent codes */
  RENT_UNDEF		= 0,
  RENT_CRASH		= 1,
  RENT_RENTED		= 2,
  RENT_CRYO		= 3,
  RENT_FORCED		= 4,
  RENT_TIMEDOUT		= 5,
  RENT_QUIT		= 6
};


/* Structures _______________________________________________________________ */
struct Object {
  /* Linked lists */
  LIST_LINK(Object) l_global;		/* Global object list		 */
  LIST_LINK(Object) l_content;		/* Content object list		 */

  /* Prototype link */
  const ObjProto *proto;	/* Object prototype data		 */
  ObjData data;			/* Object data (inherited from proto)	 */

  /* Object location and content information */
  Room *in_room;		/* In what room is it			 */
  Object *in_obj;		/* In what object is was put		 */
  Character *carried_by;	/* Carried or worn by who		 */
  short worn_on;		/* Worn where (INVENTORY if carried)	 */

  lh_Object_t contains;		/* Contains objects			 */

  /* Temporary information */
  int timer;			/* Timer for extraction			 */
};


struct ObjStore {
   obj_vnum vnum;		/* Object vnum, to find the prototype	 */
   short extended;		/* Object contains extended data	 */

   short location;		/* Where the equipment is		 */

   bitvector_t flags;		/* Object flags				 */
   int value[OBJ_VALS];		/* Values of the item			 */
   int weight;			/* Weight of the item			 */
   int timer;			/* Timer for extraction			 */
   level_t level;		/* Min level to wear/use		 */

   affect_bit_t affect_bits;			/* Affect bits		 */
   ObjAffect affect_fields[MAX_OBJ_AFFECT];	/* Affect fields	 */
};


struct ObjStoreEx {
  short type;			/* Type of data				 */
  short next;			/* Size of next extended data		 */
  /* TODO */
};


struct ObjStoreHeader {
  int version;			/* Version of the store file		 */

  int code;			/* Store code (crash, quit, etc...)	 */
  time_t time;			/* Time of rent				 */
};


/* Macros ___________________________________________________________________ */
#define GET_OBJ_PROTO(obj)	((obj)->proto)
#define GET_OBJ_VNUM(obj)	(GET_OBJ_PROTO(obj) ? \
				 GET_OBJ_PROTO(obj)->vnum : NOTHING)
#define GET_OBJ_SPEC(obj)	(GET_OBJ_PROTO(obj) ? \
				 GET_OBJ_PROTO(obj)->special : NULL)

#define GET_OBJ_TYPE(obj)	((obj)->data.type)
#define GET_OBJ_KEYWORD(obj)	((obj)->data.keyword)
#define GET_OBJ_NAME(obj)	((obj)->data.name)
#define GET_OBJ_ROOM_DESCR(obj)	((obj)->data.room_descr)
#define GET_OBJ_ACT_DESCR(obj)	((obj)->data.act_descr)
#define GET_OBJ_EX_DESCR(obj)	((obj)->data.extra_descr)
#define OBJ_FLAGS(obj)		((obj)->data.flags)
#define OBJ_WEAR(obj)		((obj)->data.wear_flags)
#define OBJ_AFFECT(obj)		((obj)->data.affect_bits)
#define OBJ_APPLY(obj, i)	((obj)->data.affect_fields[i])

#define GET_OBJ_VAL(obj, val)	((obj)->data.value[(val)])
#define GET_OBJ_WEIGHT(obj)	((obj)->data.weight)
#define GET_OBJ_COST(obj)	((obj)->data.cost)
#define GET_OBJ_LEVEL(obj)	((obj)->data.level)
#define GET_OBJ_TIMER(obj)	((obj)->timer)

#define OBJ_FLAGGED(obj, flg)	  (IS_SET(OBJ_FLAGS(obj), (flg)))
#define OBJVAL_FLAGGED(obj, flg)  (IS_SET(GET_OBJ_VAL((obj), 1), (flg)))

#define IS_CORPSE(obj)		(GET_OBJ_TYPE(obj) == ITEM_CORPSE)
#define IS_REAL_CONTAINER(obj)	(GET_OBJ_TYPE(obj) == ITEM_CONTAINER)
#define IS_CONTAINER(obj)	(GET_OBJ_TYPE(obj) == ITEM_CORPSE || \
				 GET_OBJ_TYPE(obj) == ITEM_CONTAINER)

#define CAN_WEAR(obj, pos)	(IS_SET(OBJ_WEAR(obj), (pos)))

#define INVIS_OK_OBJ(sub, obj) \
  (!OBJ_FLAGGED((obj), ITEM_INVISIBLE) || AFF_FLAGGED((sub), AFF_DETECT_INVIS))

/* Is anyone carrying this object and if so, are they visible? */
#define CAN_SEE_OBJ_CARRIER(sub, obj) \
  (!(obj)->carried_by || CAN_SEE(sub, (obj)->carried_by))

#define MORT_CAN_SEE_OBJ(sub, obj) \
  (LIGHT_OK(sub) && INVIS_OK_OBJ(sub, obj) && CAN_SEE_OBJ_CARRIER(sub, obj))

#define CAN_SEE_OBJ(sub, obj) \
  (MORT_CAN_SEE_OBJ(sub, obj) || (IS_PC(sub) && PRF_FLAGGED((sub), PRF_HOLYLIGHT)))

#define CAN_CARRY_OBJ(ch,obj)  \
  (((IS_CARRYING_W(ch) + GET_OBJ_WEIGHT(obj)) <= CAN_CARRY_W(ch)) &&   \
   ((IS_CARRYING_N(ch) + 1) <= CAN_CARRY_N(ch)))

#define CAN_GET_OBJ(ch, obj)   \
  (CAN_WEAR((obj), ITEM_WEAR_TAKE) && CAN_CARRY_OBJ((ch), (obj)) && \
   CAN_SEE_OBJ((ch), (obj)))

#define OBJS(obj, vict) \
  (CAN_SEE_OBJ((vict), (obj)) ? GET_OBJ_NAME(obj) : "algo")

#define OBJN(obj, vict) \
  (CAN_SEE_OBJ((vict), (obj)) ? firstname(GET_OBJ_KEYWORD(obj)) : "algo")

#ifndef UTIL		/* No var/func prototypes in utils */
/* Global constants _________________________________________________________ */
#ifndef OBJECT_C
extern const int where_order[];
#endif


/* Global variables _________________________________________________________ */
#ifndef OBJECT_C
extern lh_Object_t object_list;
#endif


/* Object function prototypes _______________________________________________ */
/* General object utility */
Object * create_object(ObjProto *);
void destroy_object(Object *);
void obj_to_char(Object *, Character *);
void obj_from_char(Object *);
void equip_char(Character *, Object *, int, int);
Object * unequip_char(Character *, int);
void obj_to_room(Object *, Room *);
void obj_from_room(Object *);
void obj_to_obj(Object *, Object *);
void obj_from_obj(Object *);

void object_activity(void);
Object *objChange(Object *, ObjProto *);
void name_from_drinkcon(Object *);
void name_to_drinkcon(Object *, int);
int count_objects_list(lh_Object_t *);
int count_objects_obj(Object *);
int is_same_obj(Object *, Object *);
Object *create_portal(obj_vnum, Room *, Room *, int, int);
void enter_portal(Character *, Object *);

#endif	/* UTIL */

#endif /* OBJECT_H */
