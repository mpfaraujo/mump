/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: obj-proto.h
 *  Usage: Header file for object prototype functions and structures
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef OBJECT_H
# error "Do not include obj-proto.h directely."
#endif

#ifndef OBJ_PROTO_H
#define OBJ_PROTO_H

/* Constants ________________________________________________________________ */
#define NOTHING		  -1	/* nil reference for objects		 */
#define OBJ_VALS	   6	/* Number of custom values on an object	 */
#define MAX_OBJ_AFFECT	   6	/* Maximum number of object affections	 */


/* Type definitions _________________________________________________________ */
typedef unsigned short		item_type_t;

/* Enums ____________________________________________________________________ */
enum {			/* Item types */
  ITEM_NOTHING		= 0,	/* -reserved-				 */
  ITEM_LIGHT,			/* Item is a light source		 */
  ITEM_SCROLL,			/* Item is a scroll			 */
  ITEM_WAND,			/* Item is a wand			 */
  ITEM_STAFF,			/* Item is a staff			 */
  ITEM_WEAPON,			/* Item is a weapon			 */
  ITEM_FIREWEAPON,		/* Unimplemented			 */
  ITEM_MISSILE,			/* Unimplemented			 */
  ITEM_TREASURE,		/* Item is a treasure, not gold		 */
  ITEM_ARMOR,			/* Item is armor			 */
  ITEM_POTION,			/* Item is a potion			 */
  ITEM_WORN,			/* Item is a worn			 */
  ITEM_OTHER,			/* Misc object				 */
  ITEM_TRASH,			/* Trash - shopkeeps won't buy		 */
  ITEM_TRAP,			/* Item is a trap			 */
  ITEM_CONTAINER,		/* Item is a container			 */
  ITEM_NOTE,			/* Item is note				 */
  ITEM_DRINKCON,		/* Item is a drink container		 */
  ITEM_KEY,			/* Item is a key			 */
  ITEM_FOOD,			/* Item is food				 */
  ITEM_MONEY,			/* Item is money (gold)			 */
  ITEM_PEN,			/* Item is a pen			 */
  ITEM_BOAT,			/* Item is a boat			 */
  ITEM_FOUNTAIN,		/* Item is a fountain			 */
  ITEM_WINGS,			/* Item is a wing			 */
  ITEM_CORPSE,			/* Corpse -- jr - 26/06/99		 */
  ITEM_PORTAL,			/* Portal -- jr - 24/09/99		 */
  ITEM_MAGIC_BOOK,		/* Magic book -- jr - 24/09/99		 */

  NUM_ITEM_TYPES
};

enum {			/* Object flags */
  ITEM_GLOW		= BIT(0),	/* Item is glowing		 */
  ITEM_HUM		= BIT(1),	/* Item is humming		 */
  ITEM_NORENT		= BIT(2),	/* Item cannot be rented	 */
  ITEM_NODONATE		= BIT(3),	/* Item cannot be donated	 */
  ITEM_NOINVIS		= BIT(4),	/* Item cannot be made invis	 */
  ITEM_INVISIBLE	= BIT(5),	/* Item is invisible		 */
  ITEM_MAGIC		= BIT(6),	/* Item is magical		 */
  ITEM_NODROP		= BIT(7),	/* Item is cursed: can't drop	 */
  ITEM_BLESS		= BIT(8),	/* Item is blessed		 */
  ITEM_ANTI_GOOD	= BIT(9),	/* Not usable by good people	 */
  ITEM_ANTI_EVIL	= BIT(10),	/* Not usable by evil people	 */
  ITEM_ANTI_NEUTRAL	= BIT(11),	/* Not usable by neutral people	 */
  ITEM_ANTI_MAGIC_USER	= BIT(12),	/* Not usable by mages		 */
  ITEM_ANTI_CLERIC	= BIT(13),	/* Not usable by clerics	 */
  ITEM_ANTI_THIEF	= BIT(14),	/* Not usable by thieves	 */
  ITEM_ANTI_WARRIOR	= BIT(15),	/* Not usable by warriors	 */
  ITEM_NOSELL		= BIT(16),	/* Shopkeepers won't touch it	 */
  ITEM_TWO_HANDS	= BIT(17),	/* Needs 2 hands when wielding	 */
  ITEM_POISONED		= BIT(18),	/* Weapon is poisoned		 */
  ITEM_ANTI_DRUID	= BIT(19)	/* Not usable by druids		 */
};

enum {			/* Take/Wear flags */
  ITEM_WEAR_TAKE	= BIT(0),	/* Item can be takes		 */
  ITEM_WEAR_FINGER	= BIT(1),	/* Can be worn on finger	 */
  ITEM_WEAR_NECK	= BIT(2),	/* Can be worn around neck	 */
  ITEM_WEAR_BODY	= BIT(3),	/* Can be worn on body		 */
  ITEM_WEAR_HEAD	= BIT(4),	/* Can be worn on head		 */
  ITEM_WEAR_LEGS	= BIT(5),	/* Can be worn on legs		 */
  ITEM_WEAR_FEET	= BIT(6),	/* Can be worn on feet		 */
  ITEM_WEAR_HANDS	= BIT(7),	/* Can be worn on hands		 */
  ITEM_WEAR_ARMS	= BIT(8),	/* Can be worn on arms		 */
  ITEM_WEAR_SHIELD	= BIT(9),	/* Can be used as a shield	 */
  ITEM_WEAR_ABOUT	= BIT(10),	/* Can be worn about body	 */
  ITEM_WEAR_WAIST	= BIT(11),	/* Can be worn around waist	 */
  ITEM_WEAR_WRIST	= BIT(12),	/* Can be worn on wrist		 */
  ITEM_WEAR_WIELD	= BIT(13),	/* Can be wielded		 */
  ITEM_WEAR_HOLD	= BIT(14),	/* Can be held			 */
  ITEM_WEAR_WINGS	= BIT(15),	/* Can be worn as a wing	 */
  ITEM_WEAR_EAR		= BIT(16),	/* Can be worn on ear		 */
  ITEM_WEAR_FACE	= BIT(17),	/* Can be worn on face		 */
  ITEM_WEAR_NOSE	= BIT(18)	/* Can be worn on nose		 */
};

enum {			/* Container flags - value[1] */
  CONT_CLOSEABLE	= BIT(0),	/* Container can be closed	 */
  CONT_PICKPROOF	= BIT(1),	/* Container is pickproof	 */
  CONT_CLOSED		= BIT(2),	/* Container is closed		 */
  CONT_LOCKED		= BIT(3),	/* Container is locked		 */
};

enum {			/* Liquids */
  LIQ_WATER		= 0,
  LIQ_BEER,
  LIQ_WINE,
  LIQ_ALE,
  LIQ_DARKALE,
  LIQ_WHISKY,
  LIQ_LEMONADE,
  LIQ_FIREBRT,
  LIQ_LOCALSPC,
  LIQ_SLIME,
  LIQ_MILK,
  LIQ_TEA,
  LIQ_COFFE,
  LIQ_BLOOD,
  LIQ_SALTWATER,
  LIQ_CLEARWATER,
  LIQ_NECTAR,

  NUM_LIQUIDS
};


/* Structures _______________________________________________________________ */
typedef struct ObjAffect	ObjAffect;
typedef struct ObjData		ObjData;

struct ObjAffect {
  affect_loc_t location;	/* Which ability to change (APPLY_)	 */
  affect_mod_t modifier;	/* How much it is modified		 */
};

struct ObjData {
  item_type_t type;		/* Item type				 */
  char *keyword;		/* Used by commands (look xxx)		 */
  char *name;			/* Object name				 */
  char *room_descr;		/* Room description			 */
  char *act_descr;		/* Print when used, note contents	 */
  ExDesc *extra_descr;		/* Extra descriptions			 */

  bitvector_t flags;		/* Object flags				 */
  bitvector_t wear_flags;	/* Where you wear it			 */
  int value[OBJ_VALS];		/* Values of the item			 */

  int weight;			/* Weight of the object			 */
  int cost;			/* Value when sold			 */
  level_t level;		/* Min level to wear/use		 */

  affect_bit_t affect_bits;			/* Affect bits		 */
  ObjAffect affect_fields[MAX_OBJ_AFFECT];	/* Affect fields	 */
};

struct ObjProto {
  LIST_LINK(ObjProto) in_zone;	/* Linked list: zone object list	 */

  Zone * zone;			/* Parent zone				 */
  obj_vnum vnum;		/* Virtual number			 */
  ObjData data;			/* Object data				 */

#if SERVER
  SpecProc *special;		/* Special procedure			 */
  int load_count;		/* Load count				 */
  int soft_count;		/* Soft load count (without houses)	 */
#endif
};


/* Global constants _________________________________________________________ */
#ifndef OBJ_PROTO_C
extern const char *item_types[];
extern const char *wear_bits[];
extern const char *extra_bits[];
extern const char *container_bits[];
#endif


/* Global variables _________________________________________________________ */
#ifndef OBJ_PROTO_C
extern int objproto_load_count;
extern size_t objproto_byte_count;
#endif


/* ObjProto function prototypes _____________________________________________ */
/* General objproto utility */
ObjProto * create_objproto(obj_vnum);
void destroy_objproto(ObjProto *);
ObjProto * get_obj_by_vnum(obj_vnum);

/* Object prototype loading functions */
vmReturn load_objects(const char *);


#endif	/* OBJ_PROTO_H */
