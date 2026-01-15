/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: special.c
 *  Usage: Special procedures handling (spec-procs)
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define SPECIAL_C

#include "common.h"
#include "descriptor.h"
#include "zone.h"
#include "room.h"
#include "mobile.h"
#include "object.h"
#include "special.h"

#include "interpreter.h"
#include "handler.h"
#include "db.h"

/* Global constants _________________________________________________________ */
const char *sp_bits[] = {
  "AUTO",
  "ROOM",
  "MOBILE",
  "OBJECT",
  "CMD-DRV",
  "PLS-DRV",
  "EVN-DRV",
  NULL
};

/* Global variables _________________________________________________________ */
LIST_HEADER(SpecProc) special_list;	/* Master special list	 */

/* Functions ________________________________________________________________ */
vmReturn register_special(const char *name, bitvector_t flags, specproc_func *func)
{
  SpecProc *spec;

  SLIST_FOR(special_list, spec)
    if (!strcasecmp(spec->id, name)) {
      log(logError, 0, "Couldn't register '%s' special: Name already exists.",
	  name);
      return (vmErrNameExists);
    }

  CREATE(spec, SpecProc, 1);
  INIT_SLIST_LINK(spec);
  spec->id = strdup(name);
  spec->flags = flags;
  spec->func = func;

  SLIST_APPEND(special_list, spec);
  return (vmOK);
}


vmReturn unregister_special(const char *name)
{
  Zone *zone;
  Room *room;
  MobProto *mob;
  ObjProto *obj;
  SpecProc *spec;

  SLIST_FOR(special_list, spec)
    if (!strcasecmp(spec->id, name))
      break;

  if (spec == NULL)
    return (vmErrUnknownName);

  LIST_FOR(zones, zone, zone_list) {
    if (IS_SET(spec->flags, spRoom))
      LIST_FOR(zone->rooms, room, in_zone)
	if (room->special == spec)
	  room->special = NULL;

    if (IS_SET(spec->flags, spMobile))
      LIST_FOR(zone->mobs, mob, in_zone)
	if (mob->special == spec)
	  mob->special = NULL;

    if (IS_SET(spec->flags, spObject))
      LIST_FOR(zone->objs, obj, in_zone)
	if (obj->special == spec)
	  obj->special = NULL;
  }

  SLIST_REMOVE(special_list, spec);
  free(spec->id);
  free(spec);
  return (vmOK);
}


SpecProc *find_special(const char *name, bitvector_t target)
{
  SpecProc *spec;

  SLIST_FOR(special_list, spec)
    if (!strcasecmp(spec->id, name) && IS_SET(spec->flags, target) == target)
      return (spec);

  return (NULL);
}


void raw_assign_room_special(Room *room, SpecProc *spec)
{
  room->special = spec;
}


void raw_assign_mob_special(MobProto *mob, SpecProc *spec)
{
  mob->special = spec;
}


void raw_assign_obj_special(ObjProto *obj, SpecProc *spec)
{
  obj->special = spec;
}


vmReturn assign_room_special(room_vnum vnum, const char *specname)
{
  Room *room = get_room_by_vnum(vnum);
  SpecProc *spec = find_special(specname, spRoom);

  if (!room) {
    log(logError, 0, "Coudn't find room #%d to assign special procedure.", vnum);
    return (vmErrNotFound);
  }

  if (spec == NULL) {
    log(logError, 0, "Couldn't find special '%s' to assign to room #%d.", specname, vnum);
    log(logError, 0, "Maybe the special type does not match (room).");
    return (vmErrUnknownName);
  }

  if (IS_SET(spec->flags, spAuto)) {
    log(logError, 0, "Special '%s' is intended for automatic setting.", specname);
    return (vmError);
  }

  room->special = spec;
  return (vmOK);
}


vmReturn assign_mob_special(mob_vnum vnum, const char *specname)
{
  MobProto *mob = get_mob_by_vnum(vnum);
  SpecProc *spec = find_special(specname, spMobile);

  if (!mob) {
    log(logError, 0, "Couldn't find mobile #%d to assign special procedure.", vnum);
    return (vmErrNotFound);
  }

  if (spec == NULL) {
    log(logError, 0, "Couldn't find special '%s' to assign to mobile #%d.", specname, vnum);
    log(logError, 0, "Maybe the special type does not match (mobile).");
    return (vmErrUnknownName);
  }

  if (IS_SET(spec->flags, spAuto)) {
    log(logError, 0, "Special '%s' is intended for automatic setting.", specname);
    return (vmError);
  }

  mob->flags |= MOB_SPEC;
  mob->special = spec;
  return (vmOK);
}


vmReturn assign_obj_special(obj_vnum vnum, const char *specname)
{
  ObjProto *obj = get_obj_by_vnum(vnum);
  SpecProc *spec = find_special(specname, spObject);

  if (!obj) {
    log(logError, 0, "Couldn't find object #%d to assign special procedure.", vnum);
    return (vmErrNotFound);
  }

  if (spec == NULL) {
    log(logError, 0, "Couldn't find special '%s' to assign to object #%d.", specname, vnum);
    log(logError, 0, "Maybe the special type does not match (object).");
    return (vmErrUnknownName);
  }

  if (IS_SET(spec->flags, spAuto)) {
    log(logError, 0, "Special '%s' is intended for automatic setting.", specname);
    return (vmError);
  }

  obj->special = spec;
  return (vmOK);
}


int event_special(Character *ch, int event, ...) {
  Room *room;
  Object *obj;
  Character *tch;
  SpecProc *spec;
  int i, r, needed_flag;
  va_list ap;

  needed_flag = (event == spEvCommand ? spCmdDrv : spEventDrv);

  va_start(ap, event);

  /* check for special in equipment list */
  for (i = 0; i < NUM_WEARS; i++)
    if ((obj = GET_EQ(ch, i)) && (spec = GET_OBJ_SPEC(obj)) && IS_SET(spec->flags, needed_flag))
      if ((r = spec->func(EVNT(event, spTargObj), obj, ch, ap)))
	goto after_exec;

  /* check for special in inventory */
  LIST_FOR(ch->carrying, obj, l_content)
    if ((spec = GET_OBJ_SPEC(obj)) && IS_SET(spec->flags, needed_flag))
      if ((r = spec->func(EVNT(event, spTargObj), obj, ch, ap)))
	goto after_exec;

  if ((room = IN_ROOM(ch))) {
    /* check for special in room */
    if ((spec = GET_ROOM_SPEC(room)) && IS_SET(spec->flags, needed_flag))
      if ((r = spec->func(EVNT(event, spTargRoom), room, ch, ap)))
	goto after_exec;

    /* special in mobile present? */
    LIST_FOR(room->people, tch, l_room)
      if (!tch->extract && (spec = GET_MOB_SPEC(tch)) &&
	  IS_SET(spec->flags, needed_flag))
	if ((r = spec->func(EVNT(event, spTargMob), tch, ch, ap)))
	  goto after_exec;

    /* special in object present? */
    LIST_FOR(room->contents, obj, l_content)
      if ((spec = GET_OBJ_SPEC(obj)) && IS_SET(spec->flags, needed_flag))
	if ((r = spec->func(EVNT(event, spTargObj), obj, ch, ap)))
	  goto after_exec;
  }

  va_end(ap);
  return (0);

after_exec:
  va_end(ap);
  return (r);
}


int cmd_special(Character *ch, Command *cmd, char *arg) {
  return (event_special(ch, spEvCommand, cmd, arg));
}


int mob_event_special(Character *ch, Character *mob, int event, ...) {
  SpecProc *spec;
  int r = 0, needed_flag;
  va_list ap;

  needed_flag = (event == spEvPulse ? spPulseDrv :
		 event == spEvCommand ? spCmdDrv : spEventDrv);

  va_start(ap, event);

  if (!mob->extract && (spec = GET_MOB_SPEC(mob)) &&
      IS_SET(spec->flags, needed_flag))
    r = spec->func(EVNT(event, spTargMob), mob, ch, ap);

  va_end(ap);
  return (r);
}


int obj_event_special(Character *ch, Object *obj, int event, ...) {
  SpecProc *spec;
  int r = 0, needed_flag;
  va_list ap;

  needed_flag = (event == spEvPulse ? spPulseDrv :
		 event == spEvCommand ? spCmdDrv : spEventDrv);

  va_start(ap, event);

  if ((spec = GET_OBJ_SPEC(obj)) && IS_SET(spec->flags, needed_flag))
    r = spec->func(EVNT(event, spTargObj), obj, ch, ap);

  va_end(ap);
  return (r);
}


int room_event_special(Character *ch, int event, ...) {
  SpecProc *spec;
  int r = 0, needed_flag;
  va_list ap;

  needed_flag = (event == spEvCommand ? spCmdDrv : spEventDrv);

  va_start(ap, event);

  if ((spec = GET_ROOM_SPEC(IN_ROOM(ch))) && IS_SET(spec->flags, needed_flag))
    r = spec->func(EVNT(event, spTargRoom), IN_ROOM(ch), ch, ap);

  va_end(ap);
  return (r);
}
