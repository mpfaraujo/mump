/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: objsave.c
 *  Usage: loading/saving player objects for rent and crash-save
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

/* -- jr - 04/07/99
 * AutoEQ by Burkhard Knopf <burkhard.knopf@informatik.tu-clausthal.de>
 */

#include "common.h"
#include "descriptor.h"
#include "character.h"
#include "object.h"
#include "room.h"

#include "handler.h"
#include "db.h"
#include "interpreter.h"
#include "special.h"
#include "spells.h"
#include "class.h"

/* these factors should be unique integers */
#define LOC_INVENTORY	0
#define MAX_BAG_ROWS	5

/* External variables _______________________________________________________ */
extern int free_rent;
extern int min_rent_cost;
extern int max_obj_save;        /* -- jr - 01/06/99 */

/* External function prototypes _____________________________________________ */
ACMD(do_action);
ACMD(do_tell);

/* Local function prototypes ________________________________________________ */
void Crash_extract_norent_eq(Character *ch);
void auto_equip(Character *ch, Object *obj, int location);
Object *Obj_from_store(ObjStore object, int *location);
int Obj_to_store(Object * obj, FILE * fl, int location);
int Crash_write_rentcode(Character * ch, FILE * fl, ObjStoreHeader * rent);
int Crash_save(Object * obj, FILE * fp, int location);
void Crash_restore_weight(Object * obj);
void Crash_extract_objs(Object * obj);
int Crash_is_unrentable(Object * obj);
void Crash_extract_norents(Object * obj);
void Crash_rentsave(Character * ch, gold_t cost);
void Crash_quitsave(Character * ch, gold_t cost);
void Crash_crashsave(Character * ch);


/* Functions ________________________________________________________________ */
Object *Obj_from_store(ObjStore object, int *location)
{
  Object *obj;
  ObjProto *opr;
  int j;

  *location = 0;

  if (!(opr = get_obj_by_vnum(object.vnum)))
    return (NULL);

  obj = create_object(opr);

  *location = object.location;
  OBJ_FLAGS(obj) = object.flags;
  GET_OBJ_WEIGHT(obj) = object.weight;
  GET_OBJ_TIMER(obj) = object.timer;
  GET_OBJ_LEVEL(obj) = object.level;
  memcpy(OBJ_AFFECT(obj), object.affect_bits, AFF_BITVECTOR_SZ);

  /* Special check for liquid containers */
  if (GET_OBJ_TYPE(obj) == ITEM_DRINKCON || GET_OBJ_TYPE(obj) == ITEM_FOUNTAIN) {
    if (GET_OBJ_VAL(obj, 1) > 0 &&
	(GET_OBJ_VAL(obj, 2) != object.value[2] || object.value[1] == 0))
      name_from_drinkcon(obj);
    if (object.value[1] > 0)
      name_to_drinkcon(obj, object.value[2]);
  }

  for (j = 0; j < OBJ_VALS; j++)
    GET_OBJ_VAL(obj, j) = object.value[j];

  for (j = 0; j < MAX_OBJ_AFFECT; j++)
    OBJ_APPLY(obj, j) = object.affect_fields[j];

  return (obj);
}



int Obj_to_store(Object * obj, FILE * fl, int location)
{
  int j;
  ObjStore object;

  object.vnum = GET_OBJ_VNUM(obj);
  object.extended = 0;
  object.location = location;
  object.flags = OBJ_FLAGS(obj);
  object.weight = GET_OBJ_WEIGHT(obj);
  object.timer = GET_OBJ_TIMER(obj);
  object.level = GET_OBJ_LEVEL(obj);
  memcpy(object.affect_bits, OBJ_AFFECT(obj), AFF_BITVECTOR_SZ);

  for (j = 0; j < OBJ_VALS; j++)
    object.value[j] = GET_OBJ_VAL(obj, j);

  for (j = 0; j < MAX_OBJ_AFFECT; j++)
    object.affect_fields[j] = OBJ_APPLY(obj, j);

  if (fwrite(&object, sizeof(ObjStore), 1, fl) < 1) {
    flog(logError, 0, "Error writing object: %s", strerror(errno));
    return (0);
  }

  return (1);
}


/* -- jr - 04/07/99 * New function for AutoEQ */
void auto_equip(Character *ch, Object *obj, int location)
{
  int j;

  /* Lots of checks... */
  if (location > 0) {	/* Was wearing it. */
    switch (j = (location - 1)) {
      case WEAR_LIGHT:
	break;
      case WEAR_FINGER_R:
      case WEAR_FINGER_L:
	if (!CAN_WEAR(obj, ITEM_WEAR_FINGER)) /* not fitting :( */
	  location = LOC_INVENTORY;
	break;
      case WEAR_NECK_1:
      case WEAR_NECK_2:
	if (!CAN_WEAR(obj, ITEM_WEAR_NECK))
	  location = LOC_INVENTORY;
	break;
      case WEAR_BODY:
	if (!CAN_WEAR(obj, ITEM_WEAR_BODY))
	  location = LOC_INVENTORY;
	break;
      case WEAR_HEAD:
	if (!CAN_WEAR(obj, ITEM_WEAR_HEAD))
	  location = LOC_INVENTORY;
	break;
      case WEAR_LEGS:
	if (!CAN_WEAR(obj, ITEM_WEAR_LEGS))
	  location = LOC_INVENTORY;
	break;
      case WEAR_FEET:
	if (!CAN_WEAR(obj, ITEM_WEAR_FEET))
	  location = LOC_INVENTORY;
	break;
      case WEAR_HANDS:
	if (!CAN_WEAR(obj, ITEM_WEAR_HANDS))
	  location = LOC_INVENTORY;
	break;
      case WEAR_ARMS:
	if (!CAN_WEAR(obj, ITEM_WEAR_ARMS))
	  location = LOC_INVENTORY;
	break;
      case WEAR_SHIELD:
	if (!CAN_WEAR(obj, ITEM_WEAR_SHIELD))
	  location = LOC_INVENTORY;
	break;
      case WEAR_ABOUT:
	if (!CAN_WEAR(obj, ITEM_WEAR_ABOUT))
	  location = LOC_INVENTORY;
	break;
      case WEAR_WAIST:
	if (!CAN_WEAR(obj, ITEM_WEAR_WAIST))
	  location = LOC_INVENTORY;
	break;
      case WEAR_WRIST_R:
      case WEAR_WRIST_L:
	if (!CAN_WEAR(obj, ITEM_WEAR_WRIST))
	  location = LOC_INVENTORY;
	break;
      case WEAR_WIELD:
	if (!CAN_WEAR(obj, ITEM_WEAR_WIELD))
	  location = LOC_INVENTORY;
	break;
      case WEAR_HOLD:
	if (CAN_WEAR(obj, ITEM_WEAR_HOLD))
	  break;
	if (IS_WARRIOR(ch) && CAN_WEAR(obj, ITEM_WEAR_WIELD) && GET_OBJ_TYPE(obj) == ITEM_WEAPON)
	  break;
	location = LOC_INVENTORY;
	break;
      case WEAR_WINGS:
	if (!CAN_WEAR(obj, ITEM_WEAR_WINGS))
	  location = LOC_INVENTORY;
	break;
      case WEAR_EAR_R:
      case WEAR_EAR_L:
	if (!CAN_WEAR(obj, ITEM_WEAR_EAR))
	  location = LOC_INVENTORY;
	break;
      case WEAR_FACE:
	if (!CAN_WEAR(obj, ITEM_WEAR_FACE))
	  location = LOC_INVENTORY;
	break;
      case WEAR_NOSE:
	if (!CAN_WEAR(obj, ITEM_WEAR_NOSE))
	  location = LOC_INVENTORY;
	break;
      default:
	location = LOC_INVENTORY;
    }

    if (location > 0) {	    /* Wearable. */
      if (!GET_EQ(ch, j)) {
        if (j < NUM_WEARS)
	  equip_char(ch, obj, j, TRUE);
	else
	  log(logBrf | logError | logFile, LVL_GRGOD,
	      "AutoEQ: '%s' has a object with invalid position %d.", GET_NAME(ch), location);
      } else {	/* Oops, saved a player with double equipment? */
	log(logBrf | logError | logFile, LVL_GRGOD,
	    "AutoEQ: '%s' already equipped in position %d.", GET_NAME(ch), location);
        location = LOC_INVENTORY;
      }
    }
  }
  if (location <= 0)	/* Inventory */
    obj_to_char(obj, ch);
}


int Crash_delete_file(char *name)
{
  char filename[MAX_INPUT_LENGTH];
  FILE *fl;

  if (!get_filename(name, filename, CRASH_FILE))
    return (0);
  if (!(fl = fopen(filename, "rb"))) {
    if (errno != ENOENT)	/* if it fails but NOT because of no file */
      log(logError, 0, "deleting crash file %s (1): %s", filename, strerror(errno));
    return (0);
  }
  fclose(fl);

  /* if it fails, NOT because of no file */
  if (remove(filename) < 0 && errno != ENOENT)
    log(logError, 0, "deleting crash file %s (2): %s", filename, strerror(errno));

  return (1);
}


int Crash_delete_crashfile(Character * ch)
{
  char fname[MAX_INPUT_LENGTH];
  ObjStoreHeader rent;
  FILE *fl;

  if (!get_filename(GET_NAME(ch), fname, CRASH_FILE))
    return (0);
  if (!(fl = fopen(fname, "rb"))) {
    if (errno != ENOENT)	/* if it fails, NOT because of no file */
      log(logError, 0, "checking for crash file %s (3): %s", fname, strerror(errno));
    return (0);
  }
  if (!feof(fl))
    fread(&rent, sizeof(ObjStoreHeader), 1, fl);
  fclose(fl);

  if (rent.code == RENT_CRASH)
    Crash_delete_file(GET_NAME(ch));

  return (1);
}



int Crash_write_rentcode(Character * ch, FILE * fl, ObjStoreHeader * rent)
{
  if (fwrite(rent, sizeof(ObjStoreHeader), 1, fl) < 1) {
    flog(logError, 0, "Error writing rent code: %s", strerror(errno));
    return (0);
  }
  return (1);
}



/*
 * Return values:
 *  0 - successful load, keep char in rent room.
 *  1 - load failure or load of crash items -- put char in temple.
 *  2 - rented equipment lost (no $)
 */
int Crash_load(Character * ch)
{
  FILE *fl;
  char fname[256];
  ObjStore object;
  ObjStoreHeader rent;
  int orig_rent_code, num_objs = 0, j;

  /* AutoEQ addition. */
  lh_Object_t cont_row[MAX_BAG_ROWS];
  Object *obj, *obj2, *next_obj;
  int location;

  /* Empty all of the container lists (you never know ...) */
  for (j = 0; j < MAX_BAG_ROWS; j++)
    INIT_LIST_HEADER(cont_row[j]);

  if (!get_filename(GET_NAME(ch), fname, CRASH_FILE))
    return (1);
  if (!(fl = fopen(fname, "r+b"))) {
    if (errno != ENOENT) {	/* if it fails, NOT because of no file */
      log(logError, 0, "READING OBJECT FILE %s: %s", fname, strerror(errno));
      send_to_char("\r\n"
		   "&+R**********************&+W  NOTA  &+R*********************\r\n"
		   "Houve um problema ao carregar seus objetos.\r\n"
		   "Contate um Deus para assistência.&+n\r\n", ch);
    }
    log(logNrm | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(ch)),
	"%s (level %d) entering game with no equipment.",
	GET_NAME(ch), GET_LEVEL(ch));
    return (1);
  }

  if (!feof(fl))
    fread(&rent, sizeof(ObjStoreHeader), 1, fl);
  else {
    log(logError, 0, "Crash_load: %s's rent file was empty!", GET_NAME(ch));
    return (1);
  }

  switch (orig_rent_code = rent.code) {
    case RENT_QUIT:
      log(logNrm | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(ch)),
	  "%s (level %d) getting equipment (quit) and entering game.",
	  GET_NAME(ch), GET_LEVEL(ch));
      break;
    case RENT_RENTED:
      log(logNrm | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(ch)),
	  "%s (level %d) un-renting and entering game.",
	  GET_NAME(ch), GET_LEVEL(ch));
      break;
    case RENT_CRASH:
      log(logNrm | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(ch)),
	  "%s (level %d) retrieving crash-saved items and entering game.",
	  GET_NAME(ch), GET_LEVEL(ch));
      break;
    case RENT_CRYO:
      log(logNrm | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(ch)),
	  "%s (level %d) un-cryo'ing and entering game.",
	  GET_NAME(ch), GET_LEVEL(ch));
      break;
    case RENT_FORCED:
    case RENT_TIMEDOUT:
      log(logNrm | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(ch)),
	  "%s (level %d) retrieving force-saved items and entering game.",
	  GET_NAME(ch), GET_LEVEL(ch));
      break;
    default:
      log(logNrm | logError | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	  "%s (level %d) entering game with undefined rent code.",
	  GET_NAME(ch), GET_LEVEL(ch));
      break;
  }

  while (!feof(fl)) {
    fread(&object, sizeof(ObjStore), 1, fl);
    if (ferror(fl)) {
      flog(logError, 0, "Error reading crash file: %s", strerror(errno));
      fclose(fl);
      return (1);
    }
    if (feof(fl))
      break;

    ++num_objs;	/* -- jr - 01/06/99 */

    if ((obj = Obj_from_store(object, &location)) == NULL)
      continue;

    auto_equip(ch, obj, location);	/* -- jr - 04/07/99 */
    /*
     * What to do with a new loaded item:
     *
     * If there's a list with location less than 1 below this, then its
     * container has disappeared from the file so we put the list back into
     * the character's inventory. (Equipped items are 0 here.)
     *
     * If there's a list of contents with location of 1 below this, then we
     * check if it is a container:
     *   - Yes: Get it from the character, fill it, and give it back so we
     *          have the correct weight.
     *   -  No: The container is missing so we put everything back into the
     *          character's inventory.
     *
     * For items with negative location, we check if there is already a list
     * of contents with the same location.  If so, we put it there and if not,
     * we start a new list.
     *
     * Since location for contents is < 0, the list indices are switched to
     * non-negative.
     *
     * This looks ugly, but it works.
     */
    if (location > 0) {		/* Equipped */
      for (j = MAX_BAG_ROWS - 1; j > 0; j--) {
	if (!LIST_EMPTY(cont_row[j]))	/* No container, back to inventory. */
	  LIST_FOR_SECURE(cont_row[j], obj2, next_obj, l_content) {
	    LIST_REMOVE(cont_row[j], obj2, l_content);
	    obj_to_char(obj2, ch);
	  }
      }
      if (!LIST_EMPTY(cont_row[0])) {	/* Content list existing. */
	if (IS_CONTAINER(obj)) {
	  /* Remove object, fill it, equip again. */
	  /* XXX: Why remove and equip again??? -- jr */
	  obj = unequip_char(ch, location - 1);
	  LIST_FOR_SECURE(cont_row[0], obj2, next_obj, l_content) {
	    LIST_REMOVE(cont_row[0], obj2, l_content);
	    obj_to_obj(obj2, obj);
	  }
	  equip_char(ch, obj, location - 1, TRUE);
	} else {
	  /* Object isn't container, empty the list. */
	  LIST_FOR_SECURE(cont_row[0], obj2, next_obj, l_content) {
	    LIST_REMOVE(cont_row[0], obj2, l_content);
	    obj_to_char(obj2, ch);
	  }
	}
      }
    } else {	/* location <= 0 */
      for (j = MAX_BAG_ROWS - 1; j > -location; j--) {
	if (!LIST_EMPTY(cont_row[j]))	/* No container, back to inventory. */
	  LIST_FOR_SECURE(cont_row[j], obj2, next_obj, l_content) {
	    LIST_REMOVE(cont_row[j], obj2, l_content);
	    obj_to_char(obj2, ch);
	  }
      }
      if (j == -location && !LIST_EMPTY(cont_row[j])) {	/* Content list exists. */
	if (IS_CONTAINER(obj)) {
	  /* Take the item, fill it, and give it back. */
	  /* XXX: Why take and give back again??? -- jr */
	  obj_from_char(obj);
	  LIST_FOR_SECURE(cont_row[j], obj2, next_obj, l_content) {
	    LIST_REMOVE(cont_row[j], obj2, l_content);
	    obj_to_obj(obj2, obj);
	  }
	  obj_to_char(obj, ch);
	} else {
	  /* Object isn't container, empty content list. */
	  LIST_FOR_SECURE(cont_row[j], obj2, next_obj, l_content) {
	    LIST_REMOVE(cont_row[j], obj2, l_content);
	    obj_to_char(obj2, ch);
	  }
	}
      }
      if (location < 0 && location >= -MAX_BAG_ROWS) {
	/*
	 * Let the object be part of the content list but put it at the
	 * list's end.  Thus having the items in the same order as before
	 * the character rented.
	 */
	obj_from_char(obj);
	LIST_APPEND(cont_row[-location - 1], obj, l_content);
      }
    }
  }

  log(logNrm | logFile, MAX(LVL_DEMIGOD, GET_INVIS_LEV(ch)),
      "%s (level %d) has %d object%s (max %d).",
      GET_NAME(ch), GET_LEVEL(ch), num_objs,
      num_objs != 1 ? "s" : "", max_obj_save);

  /* turn this into a crash file by re-writing the control block */
  rent.code = RENT_CRASH;
  rent.time = time(0);
  rewind(fl);
  Crash_write_rentcode(ch, fl, &rent);

  fclose(fl);

  if ((orig_rent_code == RENT_QUIT) || /* NEW */
      (orig_rent_code == RENT_RENTED) ||
      (orig_rent_code == RENT_CRYO))
    return (0);
  else
    return (1);
}



int Crash_save(Object * obj, FILE * fp, int location)
{
  Object *tmp;
  int result;

  if (obj) {
    Crash_save(ITEM_NEXT(obj, l_content), fp, location);
    Crash_save(LIST_HEAD(obj->contains), fp, MIN(0, location) - 1);
    result = Obj_to_store(obj, fp, location);

    for (tmp = obj->in_obj; tmp; tmp = tmp->in_obj)
      GET_OBJ_WEIGHT(tmp) -= GET_OBJ_WEIGHT(obj);

    if (!result)
      return (0);
  }
  return (TRUE);
}


void Crash_restore_weight(Object * obj)
{
  if (obj) {
    Crash_restore_weight(LIST_HEAD(obj->contains));
    Crash_restore_weight(ITEM_NEXT(obj, l_content));
    if (obj->in_obj)
      GET_OBJ_WEIGHT(obj->in_obj) += GET_OBJ_WEIGHT(obj);
  }
}

/*
 * Get !RENT items from equipment to inventory and
 * extract !RENT out of worn containers.
 */
void Crash_extract_norent_eq(Character *ch)
{
  int j;

  for (j = 0; j < NUM_WEARS; j++) {
    if (GET_EQ(ch, j) == NULL)
      continue;

    if (Crash_is_unrentable(GET_EQ(ch, j)))
      obj_to_char(unequip_char(ch, j), ch);
    else
      Crash_extract_norents(GET_EQ(ch, j));
  }
}

void Crash_extract_objs(Object * obj)
{
  if (obj) {
    Crash_extract_objs(LIST_HEAD(obj->contains));
    Crash_extract_objs(ITEM_NEXT(obj, l_content));
    destroy_object(obj);
  }
}


int Crash_is_unrentable(Object * obj)
{
  if (!obj)
    return (0);

  if (OBJ_FLAGGED(obj, ITEM_NORENT) || !GET_OBJ_PROTO(obj) ||
      GET_OBJ_TYPE(obj) == ITEM_KEY)
    return (1);

  return (0);
}


void Crash_extract_norents(Object * obj)
{
  if (obj) {
    Crash_extract_norents(LIST_HEAD(obj->contains));
    Crash_extract_norents(ITEM_NEXT(obj, l_content));
    if (Crash_is_unrentable(obj))
      destroy_object(obj);
  }
}


void Crash_crashsave(Character * ch)
{
  char buf[MAX_INPUT_LENGTH];
  ObjStoreHeader rent;
  int j;
  FILE *fp;

  if (IS_NPC(ch))
    return;

  if (!get_filename(GET_NAME(ch), buf, CRASH_FILE))
    return;
  if (!(fp = fopen(buf, "wb")))
    return;

  rent.version = 0;
  rent.code = RENT_CRASH;
  rent.time = time(0);

  if (!Crash_write_rentcode(ch, fp, &rent)) {
    fclose(fp);
    return;
  }

  for (j = 0; j < NUM_WEARS; j++)
    if (GET_EQ(ch, j)) {
      if (!Crash_save(GET_EQ(ch, j), fp, j + 1)) {
	fclose(fp);
	return;
      }
      Crash_restore_weight(GET_EQ(ch, j));
    }

  if (!Crash_save(LIST_HEAD(ch->carrying), fp, 0)) {
    fclose(fp);
    return;
  }

  Crash_restore_weight(LIST_HEAD(ch->carrying));

  fclose(fp);
  REMOVE_BIT(PLR_FLAGS(ch), PLR_CRASH);
}


void Crash_idlesave(Character * ch)
{
  char buf[MAX_INPUT_LENGTH];
  ObjStoreHeader rent;
  int j;
  FILE *fp;

  if (IS_NPC(ch))
    return;

  if (!get_filename(GET_NAME(ch), buf, CRASH_FILE))
    return;
  if (!(fp = fopen(buf, "wb")))
    return;

  Crash_extract_norent_eq(ch);
  Crash_extract_norents(LIST_HEAD(ch->carrying));

  if (LIST_EMPTY(ch->carrying)) {
    for (j = 0; j < NUM_WEARS && GET_EQ(ch, j) == NULL; j++) /* Nothing */ ;
    if (j == NUM_WEARS) {	/* No equipment or inventory. */
      fclose(fp);
      Crash_delete_file(GET_NAME(ch));
      return;
    }
  }

  rent.version = 0;
  rent.code = RENT_TIMEDOUT;
  rent.time = time(0);

  if (!Crash_write_rentcode(ch, fp, &rent)) {
    fclose(fp);
    return;
  }

  for (j = 0; j < NUM_WEARS; j++) {
    if (GET_EQ(ch, j)) {
      if (!Crash_save(LIST_HEAD(ch->carrying), fp, j + 1)) {
        fclose(fp);
        return;
      }
      Crash_restore_weight(GET_EQ(ch, j));
      Crash_extract_objs(GET_EQ(ch, j));
    }
  }

  if (!Crash_save(LIST_HEAD(ch->carrying), fp, 0)) {
    fclose(fp);
    return;
  }

  fclose(fp);

  Crash_extract_objs(LIST_HEAD(ch->carrying));
}


void Crash_rentsave(Character * ch, gold_t cost)
{
  char buf[MAX_INPUT_LENGTH];
  ObjStoreHeader rent;
  int j;
  FILE *fp;

  if (IS_NPC(ch))
    return;

  if (!get_filename(GET_NAME(ch), buf, CRASH_FILE))
    return;
  if (!(fp = fopen(buf, "wb")))
    return;

  Crash_extract_norent_eq(ch);
  Crash_extract_norents(LIST_HEAD(ch->carrying));

  rent.version = 0;
  rent.code = RENT_RENTED;
  rent.time = time(0);

  if (!Crash_write_rentcode(ch, fp, &rent)) {
    fclose(fp);
    return;
  }

  for (j = 0; j < NUM_WEARS; j++)
    if (GET_EQ(ch, j)) {
      if (!Crash_save(GET_EQ(ch,j), fp, j + 1)) {
        fclose(fp);
        return;
      }
      Crash_restore_weight(GET_EQ(ch, j));
      Crash_extract_objs(GET_EQ(ch, j));
    }

  if (!Crash_save(LIST_HEAD(ch->carrying), fp, 0)) {
    fclose(fp);
    return;
  }

  fclose(fp);

  Crash_extract_objs(LIST_HEAD(ch->carrying));
}


void Crash_quitsave(Character * ch, gold_t cost)
{
  char buf[MAX_INPUT_LENGTH];
  ObjStoreHeader rent;
  int j;
  FILE *fp;

  if (IS_NPC(ch))
    return;

  if (!get_filename(GET_NAME(ch), buf, CRASH_FILE))
    return;
  if (!(fp = fopen(buf, "wb")))
    return;

  Crash_extract_norent_eq(ch);
  Crash_extract_norents(LIST_HEAD(ch->carrying));

  rent.version = 0;
  rent.code = RENT_QUIT;
  rent.time = time(0);

  if (!Crash_write_rentcode(ch, fp, &rent)) {
    fclose(fp);
    return;
  }

  for (j = 0; j < NUM_WEARS; j++)
    if (GET_EQ(ch, j)) {
      if (!Crash_save(GET_EQ(ch,j), fp, j + 1)) {
        fclose(fp);
        return;
      }
      Crash_restore_weight(GET_EQ(ch, j));
      Crash_extract_objs(GET_EQ(ch, j));
    }

  if (!Crash_save(LIST_HEAD(ch->carrying), fp, 0)) {
    fclose(fp);
    return;
  }

  fclose(fp);

  Crash_extract_objs(LIST_HEAD(ch->carrying));
}


void Crash_save_all(void)
{
  Descriptor *d;

  SLIST_FOR(descriptor_list, d) {
    if ((STATE(d) == CON_PLAYING) && !IS_NPC(d->character)) {
      if (PLR_FLAGGED(d->character, PLR_CRASH)) {
	Crash_crashsave(d->character);
	save_char(d->character);
	REMOVE_BIT(PLR_FLAGS(d->character), PLR_CRASH);
      }
    }
  }
}
