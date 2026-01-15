/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: object.c
 *  Usage: Functions for object manipulation
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define OBJECT_C
#include "common.h"
#include "player.h"
#include "object.h"
#include "zone.h"
#include "room.h"

#include "db.h"
#include "handler.h"
#include "informative.h"
#include "special.h"
#include "constants.h"
#include "class.h"

/* Global constants _________________________________________________________ */
const int where_order[] = {
  WEAR_LIGHT,
  WEAR_HEAD,
  WEAR_EAR_R,
  WEAR_EAR_L,
  WEAR_FACE,
  WEAR_NOSE,
  WEAR_NECK_1,
  WEAR_NECK_2,
  WEAR_BODY,
  WEAR_ARMS,
  WEAR_HANDS,
  WEAR_WRIST_R,
  WEAR_WRIST_L,
  WEAR_FINGER_R,
  WEAR_FINGER_L,
  WEAR_WAIST,
  WEAR_LEGS,
  WEAR_FEET,
  WEAR_ABOUT,
  WEAR_SHIELD,
  WEAR_WIELD,
  WEAR_HOLD,
  WEAR_WINGS,
  -1
};


/* Local global variables ___________________________________________________ */
lh_Object_t object_list		/* global linked list of objs	 */
	= LIST_CONSTR;


/* Functions ________________________________________________________________ */

/* ************************************************************************** *
 * GENERAL OBJECT UTILITY
 * ************************************************************************** */

Object * create_object(ObjProto *proto) {
  Object *obj;

  obj = (Object *) calloc(1, sizeof(Object));

  if (!obj) {
    log(logError, 0, "Couldn't allocate memory for object creation: %s",
	strerror(errno));
    abort();
  }

  INIT_LIST_LINK(obj, l_global);
  INIT_LIST_LINK(obj, l_content);

  if (proto) {
    GET_OBJ_PROTO(obj) = proto;
    obj->data = proto->data;

    if (GET_OBJ_TYPE(obj) == ITEM_DRINKCON || GET_OBJ_TYPE(obj) == ITEM_FOUNTAIN)
      if (GET_OBJ_VAL(obj, 1))
	name_to_drinkcon(obj, GET_OBJ_VAL(obj, 2));

    proto->load_count++;
    proto->soft_count++;
  }

  LIST_INSERT(object_list, obj, l_global);

  return (obj);
}


void destroy_object(Object *obj) {
  ObjProto *proto = (ObjProto *) GET_OBJ_PROTO(obj);
  ExDesc *descr;

  if (obj->in_room)
    obj_from_room(obj);
  else if (obj->carried_by)
    obj_from_char(obj);
  else if (obj->in_obj)
    obj_from_obj(obj);

  while (LIST_HEAD(obj->contains))
    destroy_object(LIST_HEAD(obj->contains));

  LIST_REMOVE(object_list, obj, l_global);

  if (proto) {
    proto->load_count--;
    proto->soft_count--;

    if (GET_OBJ_KEYWORD(obj) && GET_OBJ_KEYWORD(obj) != proto->data.keyword)
      free(GET_OBJ_KEYWORD(obj));
    if (GET_OBJ_NAME(obj) && GET_OBJ_NAME(obj) != proto->data.name)
      free(GET_OBJ_NAME(obj));
    if (GET_OBJ_ROOM_DESCR(obj) && GET_OBJ_ROOM_DESCR(obj) != proto->data.room_descr)
      free(GET_OBJ_ROOM_DESCR(obj));
    if (GET_OBJ_ACT_DESCR(obj) && GET_OBJ_ACT_DESCR(obj) != proto->data.act_descr)
      free(GET_OBJ_ACT_DESCR(obj));
    while ((descr = GET_OBJ_EX_DESCR(obj))) {
      if (descr == proto->data.extra_descr)
	break;

      if (descr->keyword)
	free(descr->keyword);
      if (descr->description)
	free(descr->description);
      GET_OBJ_EX_DESCR(obj) = descr->next;
      free(descr);
    }
  } else {
    if (GET_OBJ_KEYWORD(obj))
      free(GET_OBJ_KEYWORD(obj));
    if (GET_OBJ_NAME(obj))
      free(GET_OBJ_NAME(obj));
    if (GET_OBJ_ROOM_DESCR(obj))
      free(GET_OBJ_ROOM_DESCR(obj));
    if (GET_OBJ_ACT_DESCR(obj))
      free(GET_OBJ_ACT_DESCR(obj));
    while ((descr = GET_OBJ_EX_DESCR(obj))) {
      if (descr->keyword)
	free(descr->keyword);
      if (descr->description)
	free(descr->description);
      GET_OBJ_EX_DESCR(obj) = descr->next;
      free(descr);
    }
  }

  free(obj);
}


/* give an object to a char */
void obj_to_char(Object * object, Character * ch) {
  LIST_INSERT(ch->carrying, object, l_content);
  object->carried_by = ch;
  object->worn_on = INVENTORY;
  object->in_room = NULL;
  object->in_obj = NULL;

  IS_CARRYING_W(ch) += GET_OBJ_WEIGHT(object);
  IS_CARRYING_N(ch)++;

  /* set flag for crash-save system, but not on mobs! */
  if (IS_PC(ch))
    SET_BIT(PLR_FLAGS(ch), PLR_CRASH);
}


/* take an object from a char */
void obj_from_char(Object * object) {
  /* set flag for crash-save system, but not on mobs! */
  if (IS_PC(object->carried_by))
    SET_BIT(PLR_FLAGS(object->carried_by), PLR_CRASH);

  if (object->worn_on != INVENTORY) {
    unequip_char(object->carried_by, object->worn_on);
    return;
  }

  LIST_REMOVE(object->carried_by->carrying, object, l_content);

  IS_CARRYING_W(object->carried_by) -= GET_OBJ_WEIGHT(object);
  IS_CARRYING_N(object->carried_by)--;

  object->carried_by = NULL;
}


void equip_char(Character *ch, Object *obj, int pos, int force) {
  int j;

  if (pos < 0 || pos >= NUM_WEARS) {
    core_dump();
    return;
  }

  if (GET_EQ(ch, pos)) {
    log(logError, 0, "Char is already equipped: %s, %s",
	GET_NAME(ch), GET_OBJ_NAME(obj));
    return;
  }
  if (obj->carried_by) {
    log(logError, 0, "Object carried by %s when equipping %s.",
	GET_NAME(obj->carried_by), GET_NAME(ch));
    return;
  }
  if (obj->in_room != NULL) {
    log(logError, 0, "Object is in room when equipping %s.", GET_NAME(ch));
    return;
  }
  if (!force) {
    if (invalid_align(ch, obj) || invalid_class(ch, obj)) {
      act("$p repentinamente pula para fora de seu corpo.", FALSE, ch, obj, 0, TO_CHAR);
      act("$p repentinamente pula para fora do corpo de $n.", FALSE, ch, obj, 0, TO_ROOM);
      obj_to_char(obj, ch);
      return;
    }
    if (IS_PC(ch) && (GET_OBJ_LEVEL(obj) > GET_LEVEL(ch))) {
      if (OBJ_FLAGGED(obj, ITEM_NODROP)) {
	act("Você parece não estar apt$r a usar $p, que pula para fora de seu corpo.", FALSE, ch, obj, 0, TO_CHAR);
	act("$n parece não estar apt$r a usar $p, que pula para fora de seu corpo.", FALSE, ch, obj, 0, TO_ROOM);
	obj_to_char(obj, ch);
      } else {
	act("Você parece não estar apt$r a usar $p, que cai das suas mãos.", FALSE, ch, obj, 0, TO_CHAR);
	act("$n parece não estar apt$r a usar $p, que cai de suas mãos.", FALSE, ch, obj, 0, TO_ROOM);
	obj_to_room(obj, IN_ROOM(ch));
      }
      return;
    }
  }

  GET_EQ(ch, pos) = obj;
  obj->carried_by = ch;
  obj->worn_on = pos;

  if (GET_OBJ_TYPE(obj) == ITEM_ARMOR)
    GET_AC(ch) -= apply_ac(ch, pos);

  if (IN_ROOM(ch))
    if (pos == WEAR_LIGHT && GET_OBJ_TYPE(obj) == ITEM_LIGHT)
      if (GET_OBJ_VAL(obj, 2))	/* if light is ON */
	IN_ROOM(ch)->light++;

  for (j = 0; j < MAX_OBJ_AFFECT; j++)
    affect_modify(ch, OBJ_APPLY(obj, j).location, OBJ_APPLY(obj, j).modifier,
		  OBJ_AFFECT(obj), TRUE);

  affect_total(ch);
}


Object * unequip_char(Character *ch, int pos) {
  int j;
  Object *obj;

  if (pos < 0 || pos >= NUM_WEARS || GET_EQ(ch, pos) == NULL) {
    core_dump();
    return (NULL);
  }

  obj = GET_EQ(ch, pos);
  obj->carried_by = NULL;
  obj->worn_on = INVENTORY;

  if (GET_OBJ_TYPE(obj) == ITEM_ARMOR)
    GET_AC(ch) += apply_ac(ch, pos);

  if (IN_ROOM(ch))
    if (pos == WEAR_LIGHT && GET_OBJ_TYPE(obj) == ITEM_LIGHT)
      if (GET_OBJ_VAL(obj, 2))	/* if light is ON */
	IN_ROOM(ch)->light--;

  GET_EQ(ch, pos) = NULL;

  for (j = 0; j < MAX_OBJ_AFFECT; j++)
    affect_modify(ch, OBJ_APPLY(obj, j).location, OBJ_APPLY(obj, j).modifier,
		  OBJ_AFFECT(obj), FALSE);

  affect_total(ch);

  return (obj);
}


/* put an object in a room */
void obj_to_room(Object *object, Room *room) {
  LIST_INSERT(room->contents, object, l_content);
  object->in_room = room;
  object->carried_by = NULL;
  object->in_obj = NULL;
}


/* Take an object from a room */
void obj_from_room(Object *object) {
  LIST_REMOVE(object->in_room->contents, object, l_content);
  object->in_room = NULL;
}


/* put an object in an object (quaint)  */
void obj_to_obj(Object *object, Object *container) {
  Object *tmp;

  if (!object || !container || object == container) {
    flog(logError, 0, "NULL object or same source (%p) and target (%p) obj.", object, container);
    return;
  }

  LIST_INSERT(container->contains, object, l_content);
  object->in_obj = container;
  object->carried_by = NULL;
  object->in_room = NULL;

  for (tmp = object->in_obj; tmp->in_obj; tmp = tmp->in_obj)
    GET_OBJ_WEIGHT(tmp) += GET_OBJ_WEIGHT(object);

  /* Top level object.  Add weight to inventory if necessary. */
  GET_OBJ_WEIGHT(tmp) += GET_OBJ_WEIGHT(object);

  if (tmp->carried_by)
    IS_CARRYING_W(tmp->carried_by) += GET_OBJ_WEIGHT(object);
}


/* remove an object from an object */
void obj_from_obj(Object *object) {
  Object *tmp;

  /* Subtract weight from containers container */
  for (tmp = object->in_obj; tmp->in_obj; tmp = tmp->in_obj)
    GET_OBJ_WEIGHT(tmp) -= GET_OBJ_WEIGHT(object);

  /* Subtract weight from char that carries the object */
  GET_OBJ_WEIGHT(tmp) -= GET_OBJ_WEIGHT(object);
  if (tmp->carried_by)
    IS_CARRYING_W(tmp->carried_by) -= GET_OBJ_WEIGHT(object);

  LIST_REMOVE(object->in_obj->contains, object, l_content);
  object->in_obj = NULL;
}


/*
 * Performs object activity (special procedures)
 */
void object_activity(void)
{
  Object *obj, *next_obj;

  LIST_FOR_SECURE(object_list, obj, next_obj, l_global) {
    if (GET_OBJ_SPEC(obj))
      if (obj_event_special(NULL, obj, spEvPulse))
	continue;
  }
}


/*
 * Function to transform an object into another.
 */
Object *objChange(Object *obj, ObjProto *newproto)
{
  Object *newobj, *content;
  int i;

  newobj = create_object(newproto);
  for (i = 0; i < OBJ_VALS; i++)
    GET_OBJ_VAL(newobj, i) = GET_OBJ_VAL(obj, i);

  while ((content = LIST_TAIL(obj->contains))) {
    obj_from_obj(content);
    obj_to_obj(content, newobj);
  }

  if (obj->carried_by) {
    Character *carried_by = obj->carried_by;
    int worn_on = obj->worn_on;

    obj_from_char(obj);
    if (worn_on != INVENTORY)
      equip_char(carried_by, newobj, worn_on, TRUE);
    else
      obj_to_char(newobj, carried_by);
  } else if (obj->in_room) {
    Room *room = obj->in_room;

    obj_from_room(obj);
    obj_to_room(newobj, room);
  } else if (obj->in_obj) {
    Object *cont = obj->in_obj;

    obj_from_obj(obj);
    obj_to_obj(newobj, cont);
  }

  destroy_object(obj);
  return (newobj);
}


/*
 * Removes the name of the liquid inside a liquid container from the list
 * of aliases for the object.
 */
void name_from_drinkcon(Object *obj)
{
  char *new_name, *cur_name, *next;
  const char *liqname;
  int liqlen, cpylen;

  if (!obj || (GET_OBJ_TYPE(obj) != ITEM_DRINKCON && GET_OBJ_TYPE(obj) != ITEM_FOUNTAIN))
    return;

  liqname = drinknames[GET_OBJ_VAL(obj, 2)];
  if (!isname(liqname, GET_OBJ_KEYWORD(obj))) {
    log(logError, 0, "Can't remove liquid '%s' from '%s' (%d) item.",
	liqname, GET_OBJ_KEYWORD(obj), GET_OBJ_VNUM(obj));
    return;
  }

  liqlen = strlen(liqname);
  CREATE(new_name, char,
	 strlen(GET_OBJ_KEYWORD(obj)) - strlen(liqname)); /* +1 for NUL, -1 for space */

  for (cur_name = GET_OBJ_KEYWORD(obj); cur_name; cur_name = next) {
    while (*cur_name == ' ')
      cur_name++;

    if ((next = strchr(cur_name, ' ')))
      cpylen = next - cur_name;
    else
      cpylen = strlen(cur_name);

    if (!strncasecmp(cur_name, liqname, liqlen))
      continue;

    if (*new_name)
      strcat(new_name, " ");
    strncat(new_name, cur_name, cpylen);
  }

  if (!GET_OBJ_PROTO(obj) ||
      GET_OBJ_KEYWORD(obj) != GET_OBJ_PROTO(obj)->data.keyword)
    free(GET_OBJ_KEYWORD(obj));

  GET_OBJ_KEYWORD(obj) = new_name;
}


/*
 * Write the drink type on the alias list for the object.
 */
void name_to_drinkcon(Object *obj, int type)
{
  char *new_name;

  if (!obj)
    return;
  if (GET_OBJ_TYPE(obj) != ITEM_DRINKCON && GET_OBJ_TYPE(obj) != ITEM_FOUNTAIN)
    return;

  CREATE(new_name, char,
	 strlen(GET_OBJ_KEYWORD(obj)) + strlen(drinknames[type]) + 2);

  sprintf(new_name, "%s %s", GET_OBJ_KEYWORD(obj), drinknames[type]);

  if (!GET_OBJ_PROTO(obj) ||
      GET_OBJ_KEYWORD(obj) != GET_OBJ_PROTO(obj)->data.keyword)
    free(GET_OBJ_KEYWORD(obj));

  GET_OBJ_KEYWORD(obj) = new_name;
}


/*
 * Returns the number of objects in some place (including objects inside other
 * objects).
 *
 * 'obj' is the first object in the list or the one that we will count it's
 * contents. Set 'header' if you are pointing to the first object in the list,
 * and want to subsequent objects.
 */
int count_objects_list(lh_Object_t *list) {
  int count = 0;
  Object *obj;

  LIST_FOR(*list, obj, l_content)
    count += count_objects_obj(obj);

  return (count);
}

int count_objects_obj(Object *obj) {
  int count = 1;

  if (!LIST_EMPTY(obj->contains))
    count += count_objects_list(&obj->contains);

  return (count);
}


/* -- jr - Mar28/2000
 * Check if an object is identical to another. Returns 'true' or 'false'.
 */
int is_same_obj(Object *obj1, Object *obj2)
{
  int i;

  if (!obj1 || !obj2 || (obj1 == obj2))
    return (obj1 == obj2);

  if (!GET_OBJ_PROTO(obj1) || !GET_OBJ_PROTO(obj2))
    return (FALSE);

  if (GET_OBJ_PROTO(obj1) != GET_OBJ_PROTO(obj2))
    return (FALSE);

  if (GET_OBJ_TYPE(obj1) != GET_OBJ_TYPE(obj2))
    return (FALSE);

  if (GET_OBJ_COST(obj1) != GET_OBJ_COST(obj2))
    return (FALSE);

  if (OBJ_FLAGS(obj1) != OBJ_FLAGS(obj2))
    return (FALSE);

  switch (GET_OBJ_TYPE(obj1)) {
    case ITEM_SCROLL:
    case ITEM_POTION:
      if (GET_OBJ_VAL(obj1, 1) != GET_OBJ_VAL(obj2, 1)) return (FALSE);
      if (GET_OBJ_VAL(obj1, 2) != GET_OBJ_VAL(obj2, 2)) return (FALSE);
    case ITEM_WAND:
    case ITEM_STAFF:
      if (GET_OBJ_VAL(obj1, 3) != GET_OBJ_VAL(obj2, 3)) return (FALSE);
      break;
    case ITEM_CORPSE:
      if (GET_OBJ_VAL(obj1, 0) <= 0) return (FALSE);
    case ITEM_MONEY:
      if (GET_OBJ_VAL(obj1, 0) != GET_OBJ_VAL(obj2, 0)) return (FALSE);
      break;
  }

  for (i = 0; i < MAX_OBJ_AFFECT; i++)
    if ((OBJ_APPLY(obj1, i).location != OBJ_APPLY(obj2, i).location) ||
	(OBJ_APPLY(obj1, i).modifier != OBJ_APPLY(obj2, i).modifier))
      return (FALSE);

  return (TRUE);
}


/*
 * Create a portal object connecting two rooms.
 * Returns the object created.
 */
#define PORTAL_DESC  "Através das névoas do portal, você pode ver %s.\r\n"
Object *create_portal(obj_vnum portal_obj, Room *sroom,
		      Room *troom, int timer, int level)
{
  ObjProto *opr;
  Object *portal;
  ExDesc *ed;

  if (!(opr = get_obj_by_vnum(portal_obj))) {
    flog(logError, 0, "Unable to create object #%d.", portal_obj);
    return (NULL);
  }
  if (opr->data.type != ITEM_PORTAL) {
    flog(logError, 0, "Object #%d is not a portal!", portal_obj);
    return (NULL);
  }

  portal = create_object(opr);
  sprintf(buf, PORTAL_DESC, troom->name);
  GET_OBJ_TIMER(portal) = timer;
  GET_OBJ_LEVEL(portal) = level;
  GET_OBJ_VAL(portal, 0) = troom->vnum;

  if (portal_obj == EXIT_PORTAL) {
    strcat(buf, "Use LEAVE para sair do portal.\r\n");
    GET_OBJ_VAL(portal, 1) = 1;
  }

  CREATE(ed, ExDesc, 1);
  ed->next = GET_OBJ_EX_DESCR(portal);
  ed->keyword = strdup(GET_OBJ_KEYWORD(portal));
  ed->description = strdup(buf);
  GET_OBJ_EX_DESCR(portal) = ed;

  obj_to_room(portal, sroom);

  return (portal);
}


/*
 * Make the character walk through the portal, and arrive on the room
 * connected to the other end of the portal.
 */
#define PORTAL_MIST	110
#define MISTS_BEG	111
#define MISTS_END	119
void enter_portal(Character *ch, Object *portal)
{
  Room *loc, *loc2, *origloc;
  Object *exit_portal;

  if (GET_OBJ_TYPE(portal) != ITEM_PORTAL)
    ch_printf(ch, "Entrar ai?? Acho que você não cabe...\r\n");
  else if ((loc = get_room_by_vnum(GET_OBJ_VAL(portal, 0))) == NULL)
    ch_printf(ch, "Este portal não leva a lugar algum.\r\n");
  else if (GET_LEVEL(ch) < GET_OBJ_LEVEL(portal) ||
	   roomCheckEnter(ch, loc) != RCE_OK)
    ch_printf(ch, "Uma estranha força impede você de entrar neste portal.\r\n");
  else {
    origloc = loc;
    if (GET_OBJ_VNUM(portal) == MAGIC_PORTAL && IS_PC(ch)) {
      switch (number(0, 15)) {
	case 0:				/* Send to the mists */
	  if ((loc = get_room_by_vnum(PORTAL_MIST)) == NULL) {
	    flog(logError, 0, "Invalid PORTAL_MIST defined.");
	    ch_printf(ch, "Não é possível entrar nesse portal.\r\n");
	    return;
	  } else if ((loc2 = get_room_by_vnum(number(MISTS_BEG, MISTS_END))) == NULL) {
	    flog(logError, 0, "Invalid MISTS_BEG or MISTS_END defined.");
	    ch_printf(ch, "Não é possível entrar nesse portal.\r\n");
	    return;
	  }
	  exit_portal = create_portal(EXIT_PORTAL, loc2, origloc, 2,
				      GET_OBJ_LEVEL(portal));
	  if (exit_portal == NULL) {
	    ch_printf(ch, "Não é possível entrar nesse portal.\r\n");
	    return;
	  }
	  log(logCmp | logFile, MAX(LVL_DEMIGOD, GET_INVIS_LEV(ch)),
	      "%s sent to the mists of the portal (room %d).",
	      GET_NAME(ch), PORTAL_MIST);
	  break;
	case 1:				// Send back to the same room
	  loc = IN_ROOM(ch);
	  break;
	case 2:				// Send to random room inside zone
	case 3:
	case 4:
	{
	  Zone *zone = loc->zone;
	  int tries = 5, nrooms = 0, rn;

	  LIST_FOR(zone->rooms, loc, in_zone)
	    nrooms++;

	  while (tries-- > 0) {
	    rn = number(1, nrooms);

	    LIST_FOR(zone->rooms, loc, in_zone)
	      if (--rn <= 0)
		break;

	    if (!loc)
	      break;

	    if (roomCheckEnter(ch, loc) != RCE_OK || loc->level)
	      continue;
	    if (ROOM_FLAGGED(loc, ROOM_DEATH | ROOM_TUNNEL | ROOM_PRIVATE | ROOM_HOUSE))
	      continue;

	    break;
	  }

	  if (!loc || tries <= 0)
	    loc = origloc;

	  break;
	}
      }
    }

    if (GET_OBJ_VNUM(portal) == EXIT_PORTAL) {
      act("$n deixou o portal!", TRUE, ch, portal, NULL, TO_ROOM);
      act("Você deixa o portal...", FALSE, ch, portal, NULL, TO_CHAR);
    } else {
      act("$n entra em $p, e desaparece!", TRUE, ch, portal, NULL, TO_ROOM);
      act("Você entra em $p, e é transportad$r...", FALSE, ch, portal, NULL, TO_CHAR);
    }
    char_from_room(ch);
    char_to_room(ch, loc);
    look_at_room(ch, FALSE);
    act("$n aparece do nada!", TRUE, ch, portal, NULL, TO_ROOM);
  }
}
