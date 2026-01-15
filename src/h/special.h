/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: special.h
 *  Usage: Header file for mob/obj/room special procedures (spec-procs)
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef SPECIAL_H
#define SPECIAL_H

/*
 * Command-driven specials:
 *
 *    The special is called with:
 *    event = spEvCommand
 *    me    = the room, object or mobile that owns the special
 *    ch    = the character who typed the command
 *    ap    = (Command *) the command typed
 *            (char *) the argument
 *
 *    If the specproc handles the command, it should return 1, which tells the
 * MUD to skip the real command.  If the specproc doesn't handle the command,
 * it should return 0, and the system will process the command.
 *
 *
 * Pulse-driven specials:
 *
 *    Pulse-driven specprocs are for mobs and objects.  It is called
 * periodically or, for mobs only, on each combat round also.  This second
 * case is deprecated, and the spEvRound should be used instead.
 *
 *    The special is called with:
 *    event = spEvPulse
 *    me    = the object or mobile that owns the special
 *    ch    = (nothing)
 *    ap    = (nothing)
 *
 *    The return value is irrelevant, but the special should return 1 if
 * something was done, or 0 if not.
 *
 *
 * Event-driven specials:
 *
 *    The special is called with:
 *    event = the triggered event number
 *    me    = the room, mobile or object that owns the special
 *    ch    = the character who triggered the event
 *    ap    = (depends on the event)
 *
 *    For spEvDepart, ap contains:
 *	(int) the direction ch is trying to go
 *
 *    For spEvTalk, ap contains:
 *      (char *) what the character said
 *
 *    For spEvUse, ap contains:
 *	(char *) the argument to the USE command
 *
 *    For spEvLookRoom, ap contains:
 *	(int) 0, 1 or 2, depending on the look state
 *
 *    For other events, ap contains nothing, and SHOULD NOT be handled by the
 * special.
 *
 *    The special should return 1 if it is desired to prevent the action to
 * be done, or 0 if not.  Not all events can be intercepted.
 */

/* Function types ___________________________________________________________ */
typedef int specproc_func(long, void *, Character *, va_list);

#define SPECIAL(name) \
  int (name)(long event, void *me, Character *ch, va_list ap)


/* Enums ____________________________________________________________________ */
enum {
  spAuto	= BIT(0),	/* Automatic setting			 */
  spRoom	= BIT(1),	/* Special for rooms			 */
  spMobile	= BIT(2),	/* Special for mobiles			 */
  spObject	= BIT(3),	/* Special for objects			 */
  spCmdDrv	= BIT(4),	/* Command-driven special		 */
  spPulseDrv	= BIT(5),	/* Pulse-driven special			 */
  spEventDrv	= BIT(6),	/* Event-driven special			 */

  spAny = spRoom | spMobile | spObject
};

enum {
  spEvPulse,			/* Timed game pulse (mobs, objs)	 */
  spEvCommand,			/* Command typed by ch			 */

  /* Common events */
  spEvArrive,			/* Character arrival			 */
  spEvDepart,			/* Character departure			 */
  spEvTalk,			/* Character said something (say)	 */

  /* Events for mobiles only */
  spEvRound,			/* Combat round				 */
  spEvFight,			/* Character starting to fight the mob	 */
  spEvHit,			/* Character hit the mob		 */
  spEvDeath,			/* Character killed the mob		 */
  spEvKill,			/* Character killed by the mob		 */

  /* Events for objects only */
  spEvTake,			/* Character took the object		 */
  spEvDrop,			/* Character drop the object		 */
  spEvDonate,			/* Character donate the object		 */
  spEvJunk,			/* Character junked the object		 */
  spEvRead,			/* Character read the object		 */
  spEvWear,			/* Character wear the object		 */
  spEvRemove,			/* Character removed the object		 */
  spEvUse,			/* Character is using the object	 */

  /* Events for rooms only */
  spEvLookRoom,			/* Character looking at the room	 */
};

enum {
  spTargRoom,			/* Target is room			 */
  spTargMob,			/* Target is mobile			 */
  spTargObj			/* Target is object			 */
};


/* Structures _______________________________________________________________ */
struct SpecProc {
  SLIST_LINK(SpecProc);		/* Doubly linked-list link		 */
  char *id;			/* Special name				 */
  bitvector_t flags;		/* Flags				 */
  specproc_func *func;		/* The special procedure itself		 */
};


/* Macros ___________________________________________________________________ */
#define SPEC_EVENT	(event & 0xFFFF)
#define SPEC_ROOM	((event >> 16 & 0xF) == spTargRoom)
#define SPEC_MOB	((event >> 16 & 0xF) == spTargMob)
#define SPEC_OBJ	((event >> 16 & 0xF) == spTargObj)

#define EVNT(event, target)	(event | (target << 16))


/* Variable prototypes ______________________________________________________ */
#ifndef SPECIAL_C
extern LIST_HEADER(SpecProc) special_list;
extern const char *sp_bits[];
#endif


/* Function prototypes ______________________________________________________ */
vmReturn register_special(const char *, bitvector_t, specproc_func *func);
vmReturn unregister_special(const char *);
SpecProc *find_special(const char *, bitvector_t);
void raw_assign_room_special(Room *, SpecProc *);
void raw_assign_mob_special(MobProto *, SpecProc *);
void raw_assign_obj_special(ObjProto *, SpecProc *);
vmReturn assign_room_special(room_vnum, const char *);
vmReturn assign_mob_special(mob_vnum, const char *);
vmReturn assign_obj_special(obj_vnum, const char *);
int event_special(Character *, int, ...);
int cmd_special(Character *, Command *, char *);
int mob_event_special(Character *, Character *, int, ...);
int obj_event_special(Character *, Object *, int, ...);
int room_event_special(Character *, int, ...);

#endif /* SPECIAL_H */
