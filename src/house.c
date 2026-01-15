/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: house.c
 *  Usage: Handling of houses
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define HOUSE_C

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "object.h"
#include "room.h"
#include "house.h"
#include "clan.h"

#include "db.h"
#include "interpreter.h"
#include "handler.h"
#include "constants.h"


/* Command definitions ______________________________________________________ */
game_command_func do_hcontrol;
game_command_func do_house;

Command cmd_hcontrol	= { LVL_GRGOD, POS_DEAD, do_hcontrol };
Command cmd_house	= { 0, POS_RESTING, do_house };


/* Defines __________________________________________________________________ */
#define MAX_BAG_ROWS	5

/* Global variables _________________________________________________________ */
LIST_HEADER(House) houses;		/* List of Houses		 */

/* Local variables __________________________________________________________ */
const char *house_bits[] = {
  "NOSAVE",
  NULL
};

const char *ownership_types[] = {
  "private",
  "public",
  "clan",
  NULL
};

const char *ownership_t_nice[] = {
  "&rPRIV&n",
  "&gPUBL&n",
  "&bCLAN&n"
};

static int max_clan_house_objs = 100;
static int max_priv_house_objs = 30;
static int max_priv_house_guests = 10;
static int rental_period = 30;
static gold_t rental_value = 1000000;

/* External function prototypes _____________________________________________ */
Object *Obj_from_store(ObjStore object, int *);
int Obj_to_store(Object *, FILE *, int);

/* Functions ________________________________________________________________ */
/*
 * Utilitary functions
 */
static void corpse_description(Object *obj)
{
  const char *player_name;

  if (GET_OBJ_TYPE(obj) != ITEM_CORPSE)
    return;
  if (GET_OBJ_VAL(obj, 0) == 0)
    return;

  if ((player_name = get_name_by_id(GET_OBJ_VAL(obj, 0))) != NULL) {
    strcpy(buf1, player_name);
    CAP(buf1);
  } else {
    strcpy(buf1, "um jogador desconhecido");
    GET_OBJ_VAL(obj, 0) = -1;
  }

  sprintf(buf2, "O corpo de %s está aqui.", buf1);
  GET_OBJ_ROOM_DESCR(obj) = strdup(buf2);

  sprintf(buf2, "o corpo de %s", buf1);
  GET_OBJ_NAME(obj) = strdup(buf2);
}


/*
 * Basic house system handling functions
 */

/* Return a filename given a house vnum */
static int houseFilename(room_vnum vnum, char *filename)
{
  if (vnum == NOWHERE)
    return (0);

  sprintf(filename, "%s%d.%s", DIR_HOUSE, vnum, SUF_HOUSE);
  return (1);
}


/* Delete a house save file */
static void houseDeleteFile(House *house)
{
  char fname[MAX_INPUT_LENGTH];

  if (!houseFilename(house->room->vnum, fname))
    return;
  if (remove(fname) < 0 && errno != ENOENT)
    log(logError, 0, "couldn't delete house file '%s': %s", fname, strerror(errno));
}


/* Finds the house linked to a given room vnum. */
House *find_house_by_vnum(room_vnum vnum)
{
  House *house;

  SLIST_FOR(houses, house)
    if (house->room->vnum == vnum)
      return (house);

  return (NULL);
}

House *find_house_by_room(Room *room)
{
  House *house;

  SLIST_FOR(houses, house)
    if (house->room == room)
      return (house);

  return (NULL);
}

/* Frees all the space used by the given house */
static void free_house(House *house)
{
  HouseGuest *guest, *next_guest;

  SLIST_FOR_SECURE(house->guests, guest, next_guest) {
    SLIST_REMOVE(house->guests, guest);
    free(guest);
  }

  free(house);
}

void destroy_house(House *house)
{
  SLIST_REMOVE(houses, house);
  REMOVE_BIT(ROOM_FLAGS(house->room), ROOM_HOUSE | ROOM_HOUSE_SAVE);
  houseDeleteFile(house);
  free_house(house);
}

/* Load all objects for a house */
static int houseLoad(House *house)
{
  FILE *fl;
  char fname[MAX_INPUT_LENGTH];
  ObjStore object;

  /* AutoEQ addition. */
  lh_Object_t cont_row[MAX_BAG_ROWS];
  Object *obj, *obj2, *next_obj;
  int location, j;

  /* Empty all of the container lists (you never know ...) */
  for (j = 0; j < MAX_BAG_ROWS; j++)
    INIT_LIST_HEADER(cont_row[j]);

  if (!houseFilename(house->room->vnum, fname))
    return (FALSE);
  if (!(fl = fopen(fname, "r+b")))	/* no file found */
    return (FALSE);

  while (!feof(fl)) {
    fread(&object, sizeof(ObjStore), 1, fl);
    if (ferror(fl)) {
      log(logError, 0, "reading house file '%s': %s", fname, strerror(errno));
      fclose(fl);
      return (FALSE);
    }

    if (feof(fl))
      break;
    if ((obj = Obj_from_store(object, &location)) == NULL)
      continue;

    corpse_description(obj);
    obj_to_room(obj, house->room);

    /*
     * Restore all container's contents and drop it on the floor.
     */
    if (location <= 0) {
      for (j = MAX_BAG_ROWS - 1; j > -location; j--) {
	if (!LIST_EMPTY(cont_row[j]))	/* No container, back to floor. */
	  LIST_FOR_SECURE(cont_row[j], obj2, next_obj, l_content) {
	    LIST_REMOVE(cont_row[j], obj2, l_content);
	    obj_to_room(obj2, house->room);
	  }
      }
      if (j == -location && !LIST_EMPTY(cont_row[j])) {	/* Content list exists. */
	if (IS_CONTAINER(obj)) {
	  LIST_FOR_SECURE(cont_row[j], obj2, next_obj, l_content) {
	    LIST_REMOVE(cont_row[j], obj2, l_content);
	    obj_to_obj(obj2, obj);
	  }
	} else {
	  /* Object isn't container, empty content list. */
	  LIST_FOR_SECURE(cont_row[j], obj2, next_obj, l_content) {
	    LIST_REMOVE(cont_row[j], obj2, l_content);
	    obj_to_room(obj2, house->room);
	  }
	}
      }
      if (location < 0 && location >= -MAX_BAG_ROWS) {
	/*
	 * Let the object be part of the content list but put it at the
	 * list's end.  Thus having the items in the same order as before
	 * the house saved.
	 */
	obj_from_room(obj);
	LIST_APPEND(cont_row[-location - 1], obj, l_content);
      }
    }
  }

  fclose(fl);
  return (TRUE);
}

/*
 * Save all objects for a house (recursive; initial call must be followed
 * by a call to House_restore_weight)  Assumes file is open already.
 */
static int houseSave(Object *obj, FILE *fp, int location)
{
  Object *tmp;
  int result;

  if (obj) {
    houseSave(ITEM_NEXT(obj, l_content), fp, location);
    houseSave(LIST_HEAD(obj->contains), fp, MIN(0, location) - 1);
    result = Obj_to_store(obj, fp, location);
    if (!result)
      return (FALSE);

    for (tmp = obj->in_obj; tmp; tmp = tmp->in_obj)
      GET_OBJ_WEIGHT(tmp) -= GET_OBJ_WEIGHT(obj);
  }
  return (TRUE);
}

/*
 * restore weight of containers after House_save has changed them for saving
 */
static void houseRestoreWeight(Object *obj)
{
  if (obj) {
    houseRestoreWeight(LIST_HEAD(obj->contains));
    houseRestoreWeight(ITEM_NEXT(obj, l_content));
    if (obj->in_obj)
      GET_OBJ_WEIGHT(obj->in_obj) += GET_OBJ_WEIGHT(obj);
  }
}


/* Save all objects in a house */
void houseCrashsave(House *house)
{
  char fname[MAX_INPUT_LENGTH];
  FILE *fp;

  if (HOUSE_FLAGGED(house, houseNoSave))
    return;
  if (!houseFilename(house->room->vnum, fname))
    return;
  if (!(fp = fopen(fname, "wb"))) {
    log(logError, 0, "saving house file '%s': %s", fname, strerror(errno));
    return;
  }
  if (!houseSave(LIST_HEAD(house->room->contents), fp, 0)) {
    fclose(fp);
    return;
  }
  fclose(fp);
  houseRestoreWeight(LIST_HEAD(house->room->contents));
}


/* List all houses */
vmReturn show_houses(SHOWPRT) {
  char built[128], pay[128], owner[128];
  const char *temp;
  House *house;
  HouseGuest *guest;
  Clan *clan;
  int count = 0, filter = false, guestnum;
  house_owner_t ownt = housePrivate;

  one_argument(argument, arg);

  if (*arg) {
    filter = true;
    if (is_abbrev(arg, "private"))
      ownt = housePrivate;
    else if (is_abbrev(arg, "public"))
      ownt = housePublic;
    else if (is_abbrev(arg, "clan"))
      ownt = houseClan;
    else {
      if (ch)
	ch_printf(ch, "Uso: hcontrol list [public|private|clan]\r\n");
      return (vmError);
    }
  }

  SLIST_FOR(houses, house) {
    if (filter && house->ownership != ownt)
      continue;

    if (house->built)
      strftime(built, 128, "%b %d, %Y", localtime(&house->built));
    else
      strcpy(built, " - ");

    if (house->payment)
      strftime(pay, 128, "%b %d, %Y", localtime(&house->payment));
    else
      strcpy(pay, " - ");

    sprintf(buf, "&g%5d&n: %-12s  <%s>",
	    house->room->vnum, built, ownership_t_nice[house->ownership]);

    switch (house->ownership) {
      case housePrivate:
	if ((temp = get_name_by_id(house->owner)) == NULL)
	  strcpy(owner, "desconhecido");
	else {
	  strcpy(owner, temp);
	  CAP(owner);
	}

	guestnum = 0;
	SLIST_FOR(house->guests, guest)
	  guestnum++;

	sprintf(END_OF(buf), " &%c%-12s&n  &%c%-12s&n  Hosp: %d",
		temp == NULL ? 'R' : 'c', owner,
		house->payment + rental_period * SECS_PER_REAL_DAY < time(0)
		? 'R' : 'w', pay, guestnum);
	break;
      case housePublic:
	break;
      case houseClan:
	if ((clan = find_clan_number(house->owner)) == NULL)
	  strcpy(owner, "desconhecido");
	else
	  strcpy(owner, clan->name);

	sprintf(END_OF(buf), " &%c%-12s&n  %-12s  MinRank: %ld",
		clan == NULL ? 'R' : 'c', owner, pay, house->level);
	break;
    }

    if (house->flags) {
      sprintbit(house->flags, house_bits, buf1);
      sprintf(END_OF(buf), "  [ %s]", buf1);
    }

    strcat(buf, "\r\n");

    vmStrCat(str, buf);
    count++;
  }

  if (count == 0) {
    vmStrCat(str, "Não há casas definidas.\r\n");
  } else {
    sprintf(buf, "\nTotal: %d casas.\r\n", count);
    vmStrCat(str, buf);
    sprintf(buf2, "&W%-6.6s %-12.12s  %-6.6s %-12.12s  %-12.12s&n\r\n",
	    "Sala", "Construção", "Tipo", "Proprietário", "Pagamento");
    *header = buf2;
  }

  return (vmOK);
}

void houseListGuests(Character *ch, House *house)
{
  int count = 0;
  const char *temp;
  HouseGuest *guest;

  if (house->ownership != housePrivate)
    return;

  ch_printf(ch, "Hóspedes:");

  SLIST_FOR(house->guests, guest) {
    if ((temp = get_name_by_id(guest->idnum)) == NULL)
      continue;
    strcpy(buf, temp);
    CAP(buf);
    ch_printf(ch, " %s", buf);
    count++;
  }

  if (count == 0)
    ch_printf(ch, " (nenhum hóspede)\r\n");
  else
    ch_printf(ch, "\r\n");
}


/* List all objects in a house file */
void houseListrent(Character *ch, room_vnum vnum)
{
  FILE *fl;
  char fname[MAX_INPUT_LENGTH];
  ObjStore object;
  ObjProto *opr;
  Object *obj;
  vmString str;

  if (!houseFilename(vnum, fname))
    return;
  if (!(fl = fopen(fname, "rb"))) {
    ch_printf(ch, "A casa #%d não possui arquivo de objetos.\r\n", vnum);
    return;
  }

  vmStrInit(&str);

  sprintf(buf, "Arquivo: %s\r\n", fname);
  vmStrCat(&str, buf);

  while (!feof(fl)) {
    fread(&object, sizeof(ObjStore), 1, fl);
    if (ferror(fl) || feof(fl))
      break;
    if ((opr = get_obj_by_vnum(object.vnum))) {
      obj = create_object(opr);
      sprintf(buf, " [&g%5d&n] <%2d> %s\r\n",
	      object.vnum, object.location, GET_OBJ_NAME(obj));
      destroy_object(obj);
      vmStrCat(&str, buf);
    }
  }
  fclose(fl);

  new_page_string(ch->desc, vmStrGet(&str), ps_dynamic, NULL);
}


/*
 * Functions for house administration (creation, deletion, etc).
 */

/* Save the house control information */
void houseSaveDB(void)
{
  FILE *fl;
  House *house;
  HouseGuest *guest;
  bxBlock *root, *blk;

  if ((fl = fopen(FILE_HOUSELIST, "w")) == NULL) {
    log(logError, 0, "coudn't save house list file '%s': %s", FILE_HOUSELIST, strerror(errno));
    return;
  }

  fprintf(fl, "# VitaliaMUD - Copyright (C) 2000-2001 - Juliano Ravasi Ferraz\n");
  fprintf(fl, "# House definition file\n");
  fprintf(fl, "#\n");
  root = bx_new_block();

  bx_ez_entry(root, "max-objs", "dd", max_priv_house_objs, max_clan_house_objs);
  bx_ez_entry(root, "max-guests", "d", max_priv_house_guests);
  bx_ez_entry(root, "rental-period", "d", rental_period);
  bx_ez_entry(root, "rental-value", "d", (int) rental_value);

  SLIST_FOR(houses, house) {
    blk = bx_new_block();
    bx_ez_entry(blk, "ownership", "c", ownership_types[house->ownership]);
    bx_ez_entry(blk, "flags", "d", house->flags);
    bx_ez_entry(blk, "built", "d", house->built);

    switch (house->ownership) {
      case housePrivate:
	bx_ez_entry(blk, "payment", "d", house->payment);
	bx_ez_entry(blk, "owner", "d", house->owner);
	SLIST_FOR(house->guests, guest)
	  bx_ez_entry(blk, "guest", "d", guest->idnum);
	break;
      case housePublic:
	break;
      case houseClan:
	bx_ez_entry(blk, "payment", "d", house->payment);
	bx_ez_entry(blk, "owner", "d", house->owner);
	bx_ez_entry(blk, "level", "d", house->level);
	break;
    }

    bx_ez_entry(root, "house", "db", house->room->vnum, blk);
  }

  bx_print(fl, root);
  bx_destroy_block(root);
  fclose(fl);
}


/* call from boot_db - will load control recs, load objs, set atrium bits */
/* should do sanity checks on vnums & remove invalid records */
void houseBootDB(void)
{
  bxParser *bx;
  bxBlock *root, *blk;
  bxEntry *ent1, *ent2;
  House *house, *curr;
  HouseGuest *guest;
  Room *real_house;
  long v1, v2;
  int err = 0;
  char *s1;

  INIT_LIST_HEADER(houses);

  bx = bx_init_parser();
  bx_set_error_function(bx, bxlog);

  v1 = bx_parse_file(bx, FILE_HOUSELIST);

  if (v1 != BX_OK) {
    if (v1 != BX_ERRNO || errno != ENOENT)
      log(logError, 0, "Unable to read house list due to bx_parse_file() errors.");
    bx_destroy_parser(bx);
    return;
  }

  root = bx_get_root_block(bx);

  if ((ent1 = bx_get_entry(root, "max-objs", NULL))) {
    if (bx_parse_entry(ent1, "ii", &v1, &v2) < 2)
      log(logError, 0, "Invalid 'max-objs' entry on file '%s'.", FILE_HOUSELIST);
    else {
      max_priv_house_objs = v1;
      max_clan_house_objs = v2;
    }
  }

  if ((ent1 = bx_get_entry(root, "max-guests", NULL))) {
    if (bx_parse_entry(ent1, "i", &v1) < 1)
      log(logError, 0, "Invalid 'max-guests' entry on file '%s'.", FILE_HOUSELIST);
    else
      max_priv_house_guests = v1;
  }

  if ((ent1 = bx_get_entry(root, "rental-period", NULL))) {
    if (bx_parse_entry(ent1, "i", &v1) < 1)
      log(logError, 0, "Invalid 'rental-period' entry on file '%s'.", FILE_HOUSELIST);
    else
      rental_period = v1;
  }

  if ((ent1 = bx_get_entry(root, "rental-value", NULL))) {
    if (bx_parse_entry(ent1, "i", &v1) < 1)
      log(logError, 0, "Invalid 'rental-value' entry on file '%s'.", FILE_HOUSELIST);
    else
      rental_value = v1;
  }

  ent1 = NULL;
  while ((ent1 = bx_get_entry(root, "house", ent1))) {
    if (bx_parse_entry(ent1, "ib*", &v1, &blk) < 2) {
      log(logError, 0, "Invalid 'house' entry on file '%s'.", FILE_HOUSELIST);
      err++; break;
    }

    /* Verify if house room exists */
    if ((real_house = get_room_by_vnum((room_vnum) v1)) == NULL) {
      log(logWarn, 0, "House %ld: room does not exist, skipping.", v1);
      continue;
    }

    /* Verify if we will not redefine a house */
    if (find_house_by_vnum((room_vnum) v1)) {
      log(logError, 0, "House %ld: already defined, skipping.", v1);
      continue;
    }

    if (!(ent2 = bx_get_entry(blk, "ownership", NULL))
	|| bx_parse_entry(ent2, "c*", &s1) < 1) {
      log(logError, 0, "Invalid or unexistent 'ownership' entry for house %ld in file '%s'.", v1, FILE_HOUSELIST);
      err++; break;
    } else if ((v2 = search_block(s1, ownership_types, true)) < 0) {
      log(logError, 0, "Unknown value to 'ownership' entry for house %ld in file '%s'.", v1, FILE_HOUSELIST);
      err++; break;
    }

    CREATE(house, House, 1);
    INIT_SLIST_LINK(house);
    INIT_LIST_HEADER(house->guests);
    house->room = real_house;
    house->ownership = v2;

    if (!(ent2 = bx_get_entry(blk, "flags", NULL))) {
      log(logWarn, 0, "Unexistent 'flags' entry for house %d in file '%s'.", house->room->vnum, FILE_HOUSELIST);
      house->flags = 0;
    } else if (bx_parse_entry(ent2, "i", &v1) < 1) {
      log(logWarn, 0, "Invalid 'flags' entry for house %d in file '%s'.", house->room->vnum, FILE_HOUSELIST);
      house->flags = 0;
    } else
      house->flags = v1;

    if (!(ent2 = bx_get_entry(blk, "built", NULL))) {
      log(logWarn, 0, "Unexistent 'built' entry for house %d in file '%s'.", house->room->vnum, FILE_HOUSELIST);
      house->built = time(0);
    } else if (bx_parse_entry(ent2, "i", &v1) < 1) {
      log(logWarn, 0, "Invalid 'built' entry for house %d in file '%s'.", house->room->vnum, FILE_HOUSELIST);
      house->built = time(0);
    } else
      house->built = (time_t) v1;

    if (house->ownership == housePublic)
      house->payment = (time_t) 0;
    else if (!(ent2 = bx_get_entry(blk, "payment", NULL)))
      house->payment = (time_t) 0;
    else if (bx_parse_entry(ent2, "i", &v1) < 1) {
      log(logWarn, 0, "Invalid 'payment' entry for house %d in file '%s'.", house->room->vnum, FILE_HOUSELIST);
      house->payment = (time_t) 0;
    } else
      house->payment = (time_t) v1;

    if (house->ownership == housePublic)
      house->owner = 0;
    else if (!(ent2 = bx_get_entry(blk, "owner", NULL))) {
      log(logWarn, 0, "Unexistent 'owner' entry for house %d in file '%s'.", house->room->vnum, FILE_HOUSELIST);
      house->owner = 0;
    } else if (bx_parse_entry(ent2, "i", &v1) < 1) {
      log(logWarn, 0, "Invalid 'owner' entry for house %d in file '%s'.", house->room->vnum, FILE_HOUSELIST);
      house->owner = 0;
    } else
      house->owner = v1;

    /*
     * Check for a valid owner
     */
    if (house->ownership == housePrivate) {
      if (get_name_by_id(house->owner) == NULL)
	log(logWarn, 0, "House %d: owner (%ld) no longer exists.",
	    house->room->vnum, house->owner);
    } else if (house->ownership == houseClan) {
      if (find_clan_number(house->owner) == NULL)
	log(logWarn, 0, "House %d: clan (%ld) no longer exists.",
	    house->room->vnum, house->owner);
    }

    if (house->ownership == housePrivate || house->ownership == housePublic)
      house->level = 0;
    else if (!(ent2 = bx_get_entry(blk, "level", NULL)))
      house->level = 0;
    else if (bx_parse_entry(ent2, "i", &v1) < 1) {
      log(logWarn, 0, "Invalid 'level' entry for house %d in file '%s'.", house->room->vnum, FILE_HOUSELIST);
      house->level = 0;
    } else
      house->level = v1;

    if (house->ownership == housePrivate) {
      ent2 = NULL;
      while ((ent2 = bx_get_entry(blk, "guest", ent2))) {
	if (bx_parse_entry(ent2, "i", &v1) < 1)
	  log(logWarn, 0, "Invalid 'guest' entry for house %d in file '%s'.", house->room->vnum, FILE_HOUSELIST);
	else if (get_name_by_id(v1) == NULL)
	  log(logWarn, 0, "Guest #%ld for house %d doesn't exists anymore.", v1, house->room->vnum);
	else {
	  CREATE(guest, HouseGuest, 1);
	  INIT_SLIST_LINK(guest);
	  guest->idnum = (idnum_t) v1;

	  SLIST_APPEND(house->guests, guest);
	}
      }
    }

    SLIST_FOR_REVERSE(houses, curr)
      if (house->room->vnum > curr->room->vnum)
	break;

    if (curr)
      SLIST_APP_AFTER(houses, house, curr);
    else
      SLIST_INSERT(houses, house);

    SET_BIT(ROOM_FLAGS(real_house), ROOM_HOUSE);

    if (!HOUSE_FLAGGED(house, houseNoSave)) {
      SET_BIT(ROOM_FLAGS(real_house), ROOM_HOUSE_SAVE);
      houseLoad(house);
    }
  }

  bx_destroy_parser(bx);
  bx_destroy_block(root);
}



/*
 * "House Control" functions
 */

const char *HCONTROL_FORMAT =
  "Uso: hcontrol build <sala> public [flags]             (casas públicas)\r\n"
  "     hcontrol build <sala> player <jogador> [flags]   (casas para jogadores)\r\n"
  "     hcontrol build <sala> clan <clã> [rank] [flags]  (casas para clãs)\r\n"
  "     hcontrol destroy <casa>\r\n"
  "     hcontrol pay <casa>\r\n"
  "     hcontrol rental <casa>|<jogador>\r\n"
  "     hcontrol list [public|private|clan]\r\n"
  "     hcontrol stat\r\n"
  "     hcontrol set <campo> <valor>\r\n";

static void hcontrol_build_house(Character *ch, char *argument)
{
  const char *usage =
    "Uso: hcontrol build <sala> public [flags]             (casas públicas)\r\n"
    "     hcontrol build <sala> player <jogador> [flags]   (casas para jogadores)\r\n"
    "     hcontrol build <sala> clan <clã> [rank] [flags]  (casas para clãs)\r\n";

  House *house, *curr;
  Clan *clan;
  char ownername[MAX_INPUT_LENGTH];
  Room *real_house;
  house_owner_t owns;
  bitvector_t flgs = 0;
  long owner, level;
  int i;

  /* Get the room vnum */
  argument = one_argument(argument, arg);

  if (!*arg) {
    send_to_char(usage, ch);
    return;
  }
  if ((real_house = get_room_by_vnum(atoi(arg))) == NULL) {
    ch_printf(ch, "Esta sala não existe.\r\n");
    return;
  }
  if (find_house_by_room(real_house)) {
    ch_printf(ch, "Esta casa já foi definida.\r\n");
    return;
  }

  /* Get the house type */
  argument = one_argument(argument, arg);

  if (!*arg) {
    send_to_char(usage, ch);
    return;
  } else if (is_abbrev(arg, "player")) {
    owns = housePrivate;
    argument = one_argument(argument, arg);
    if ((owner = get_id_by_name(arg)) == -1) {
      ch_printf(ch, "Não existe jogador com este nome.\r\n");
      return;
    }
    level = 0;
    strcpy(ownername, arg);
    CAP(ownername);
  } else if (is_abbrev(arg, "public")) {
    owns = housePublic;
    owner = 0;
    level = 0;
    strcpy(ownername, "public");
  } else if (is_abbrev(arg, "clan")) {
    owns = houseClan;
    argument = one_argument(argument, arg);
    if ((clan = find_clan(ch, arg)) == NULL)
      return;
    owner = clan->number;
    level = 0;
    sprintf(ownername, "%s (%d)", clan->name, clan->number);
  } else {
    send_to_char(usage, ch);
    return;
  }

  while (true) {
    argument = one_argument(argument, arg);
    if (!*arg)
      break;

    if (owns == houseClan && is_number(arg) && level == 0 && flgs == 0)
      level = atoi(arg);
    else if ((i = search_block(arg, house_bits, 0)) != -1)
      flgs |= (1 << i);
    else {
      ch_printf(ch, "Flag '%s' desconhecida.\r\n", arg);
      return;
    }
  }

  CREATE(house, House, 1);
  INIT_SLIST_LINK(house);
  INIT_LIST_HEADER(house->guests);
  house->room = real_house;
  house->ownership = owns;
  house->flags = flgs;
  house->built = time(0);
  house->payment = 0;
  house->owner = owner;
  house->level = level;

  SLIST_FOR_REVERSE(houses, curr)
    if (house->room > curr->room)
      break;

  if (curr)
    SLIST_APP_AFTER(houses, house, curr);
  else
    SLIST_INSERT(houses, house);

  SET_BIT(ROOM_FLAGS(real_house), ROOM_HOUSE);
  if (!HOUSE_FLAGGED(house, houseNoSave)) {
    SET_BIT(ROOM_FLAGS(real_house), ROOM_HOUSE_SAVE);
    houseCrashsave(house);
  }

  switch (house->ownership) {
    case housePrivate:
      log(logFile | logBrf, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	  "(GC) %s built a private house on %d for %s.",
	  GET_NAME(ch), house->room->vnum, ownername);
      ch_printf(ch, "Casa privada para %s construída.  Boa sorte!\r\n",
		ownername);
      break;
    case housePublic:
      log(logFile | logBrf, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	  "(GC) %s built a public house on %d.", GET_NAME(ch), house->room->vnum);
      ch_printf(ch, "Casa pública construída.  Boa sorte!\r\n");
      break;
    case houseClan:
      log(logFile | logBrf, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	  "(GC) %s built a clan house on %d for %s.",
	  GET_NAME(ch), house->room->vnum, ownername);
      ch_printf(ch, "Casa para o clã %s construída.  Boa sorte!\r\n",
		ownername);
      break;
  }

  houseSaveDB();
}


static void hcontrol_destroy_house(Character *ch, char *argument)
{
  House *house;

  argument = one_argument(argument, arg);

  if (!*arg) {
    send_to_char(HCONTROL_FORMAT, ch);
    return;
  }

  if ((house = find_house_by_vnum(atoi(arg))) == NULL) {
    ch_printf(ch, "Esta casa não foi definida.\r\n");
    return;
  }

  destroy_house(house);
  ch_printf(ch, "Casa destruída!\r\n");

  switch (house->ownership) {
    case housePrivate:
      log(logFile | logBrf, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	  "(GC) %s destroyed private house %d.", GET_NAME(ch), house->room->vnum);
      break;
    case housePublic:
      log(logFile | logBrf, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	  "(GC) %s destroyed public house %d.", GET_NAME(ch), house->room->vnum);
      break;
    case houseClan:
      log(logFile | logBrf, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	  "(GC) %s destroyed clan house %d.", GET_NAME(ch), house->room->vnum);
      break;
  }

  houseSaveDB();
}


static void hcontrol_pay_house(Character *ch, char *argument)
{
  House *house;

  argument = one_argument(argument, arg);

  if (!*arg)
    send_to_char(HCONTROL_FORMAT, ch);
  else if ((house = find_house_by_vnum(atoi(arg))) == NULL)
    ch_printf(ch, "Esta casa não foi definida.\r\n");
  else {
    log(logFile | logNrm, MAX(LVL_DEMIGOD, GET_INVIS_LEV(ch)),
	"Payment for house %d collected by %s.", house->room->vnum, GET_NAME(ch));

    house->payment = time(0);
    houseSaveDB();
    ch_printf(ch, "Pagamento para a casa %d registrado.\r\n", house->room->vnum);
  }
}


/*
 * Return values:
 *   0 success
 *   1 owner not found
 *   2 error loading character
 *   3 no balance
 */
static int do_rental(House *house)
{
  Character *vict = NULL, *tch;
  Descriptor *d;
  bool modified = false;
  int status = 0;

  if (house->ownership != housePrivate)
    return (1);

  LIST_FOR(character_list, vict, l_global) {
    if (IS_NPC(vict))
      continue;
    if (GET_IDNUM(vict) == house->owner)
      break;
  }

  if (!vict)
    vict = load_offline_char_by_id(house->owner);

  if (!vict)
    goto err_owner;

  if (!PLR_FLAGGED(vict, PLR_INGAME)) {
    SLIST_FOR(descriptor_list, d) {
      if ((tch = d->character) && GET_IDNUM(tch) == GET_IDNUM(vict))
	goto err_loaded;
      else if ((tch = d->original) && GET_IDNUM(tch) == GET_IDNUM(vict))
	goto err_loaded;
    }

    LIST_FOR(character_list, tch, l_global)
      if (IS_PC(tch) && GET_IDNUM(tch) == GET_IDNUM(vict))
	goto err_loaded;
  }

  if (GET_BANK_GOLD(vict) < rental_value)
    goto err_balance;

  GET_BANK_GOLD(vict) -= rental_value;
  house->payment = time(0);
  modified = true;
  goto end;

err_owner:
  status = 1;
  goto end;

err_loaded:
  status = 2;
  goto end;

err_balance:
  status = 3;
  goto end;

end:
  if (modified)
    save_char(vict);

  if (vict && !PLR_FLAGGED(vict, PLR_INGAME))
    destroy_character(vict);

  return (status);
}

static void hcontrol_rental(Character *ch, char *argument)
{
  const char *usage =
    "Uso: hcontrol rental <casa>\r\n"
    "     hcontrol rental <jogador>\r\n";
  const char *rental_errors[] = {
    "Sucesso.",
    "Proprietário não encontrado.",
    "Erro ao carregar o proprietário.",
    "Saldo bancário insuficiente.",
    NULL
  };

  House *house;
  int r;
  long owner;

  argument = one_argument(argument, arg);

  if (!*arg) {
    ch_print(ch, usage);
    return;
  }

  if (is_number(arg)) {
    house = find_house_by_vnum(atoi(arg));
    if (!house) {
      ch_printf(ch, "Esta casa não foi definida.\r\n");
      return;
    } else if (house->ownership != housePrivate) {
      ch_printf(ch, "Tipo de casa inválido.\r\n");
      return;
    }

    if ((r = do_rental(house))) {
      ch_printf(ch, "Não foi possível cobrar o aluguel da casa #%d.\r\n", house->room->vnum);
      ch_printf(ch, "%s\r\n", rental_errors[r]);
    } else {
      ch_printf(ch, "Aluguel da casa #%d cobrado com sucesso.\r\n", house->room->vnum);
      log(logNrm | logFile, MAX(GET_INVIS_LEV(ch), LVL_GRGOD),
	  "(GC) Payment for house %d debited by %s.", house->room->vnum, GET_NAME(ch));
    }
  } else {
    if ((owner = get_id_by_name(arg)) == -1) {
      ch_printf(ch, "Não existe jogador com este nome.\r\n");
      return;
    }

    SLIST_FOR(houses, house) {
      if (house->ownership != housePrivate || house->owner != owner)
	continue;

      if ((r = do_rental(house))) {
	ch_printf(ch, "Não foi possível cobrar o aluguel da casa #%d (%s).\r\n",
		  house->room->vnum, rental_errors[r]);
      } else {
	ch_printf(ch, "Aluguel da casa #%d cobrado com sucesso.\r\n", house->room->vnum);
	log(logNrm | logFile, MAX(GET_INVIS_LEV(ch), LVL_GRGOD),
	    "(GC) Payment for house %d debited by %s.", house->room->vnum, GET_NAME(ch));
      }
    }
  }
  houseSaveDB();
}


static void hcontrol_list(Character *ch, char *argument)
{
  vmString str;
  const char *header = NULL;

  vmStrInit(&str);
  show_houses(&str, &header, ch, argument);
  new_page_string(ch->desc, vmStrGet(&str), ps_dynamic, header);
}


static void hcontrol_stat(Character *ch, char *argument)
{
  ch_printf(ch, "Limite de objetos\r\n");
  ch_printf(ch, "   Casas privadas.....: %3d objetos\r\n", max_priv_house_objs);
  ch_printf(ch, "   Casas de clãs......: %3d objetos\r\n", max_clan_house_objs);
  ch_printf(ch, "Limite de hóspedes\r\n");
  ch_printf(ch, "   Casas privadas.....: %3d hóspedes\r\n", max_priv_house_guests);
  ch_printf(ch, "Aluguel\r\n");
  ch_printf(ch, "   Período............: %3d dias\r\n", rental_period);
  ch_printf(ch, "   Valor..............: %8lu moedas\r\n", rental_value);
}


static void hcontrol_set(Character *ch, char *argument)
{
  int val;

  if (GET_LEVEL(ch) < LVL_CREATOR) {
    ch_printf(ch, "Você não tem permissão para usar este comando.\r\n");
    return;
  }

  argument = one_argument(argument, arg);

  if (is_abbrev(arg, "max-obj-priv")) {
    argument = one_argument(argument, arg);
    val = atoi(arg);
    val = RANGE(val, 0, 255);
    max_priv_house_objs = val;
  } else if (is_abbrev(arg, "max-obj-clan")) {
    argument = one_argument(argument, arg);
    val = atoi(arg);
    val = RANGE(val, 0, 255);
    max_clan_house_objs = val;
  } else if (is_abbrev(arg, "max-guests")) {
    argument = one_argument(argument, arg);
    val = atoi(arg);
    val = RANGE(val, 0, 32);
    max_priv_house_guests = val;
  } else if (is_abbrev(arg, "rental-period")) {
    argument = one_argument(argument, arg);
    val = atoi(arg);
    val = RANGE(val, 1, 365);
    rental_period = val;
  } else if (is_abbrev(arg, "rental-value")) {
    argument = one_argument(argument, arg);
    val = atol(arg);
    val = RANGE(val, 1, 100000000);
    rental_value = val;
  } else {
    ch_printf(ch, "Campos disponíveis:\r\n"
	      "max-obj-priv, max-obj-clan, max-guests, rental-period, rental-value.\r\n");
    return;
  }
  ch_print(ch, OK);
  houseSaveDB();
}


/* The hcontrol command itself, used by imms to create/destroy houses */
ACMD(do_hcontrol)
{
  char arg1[MAX_INPUT_LENGTH], arg2[MAX_INPUT_LENGTH];

  half_chop(argument, arg1, arg2);

  if (is_abbrev(arg1, "build"))
    hcontrol_build_house(ch, arg2);
  else if (is_abbrev(arg1, "destroy"))
    hcontrol_destroy_house(ch, arg2);
  else if (is_abbrev(arg1, "pay"))
    hcontrol_pay_house(ch, arg2);
  else if (is_abbrev(arg1, "rental"))
    hcontrol_rental(ch, arg2);
  else if (is_abbrev(arg1, "list"))
    hcontrol_list(ch, arg2);
  else if (is_abbrev(arg1, "stat"))
    hcontrol_stat(ch, arg2);
  else if (is_abbrev(arg1, "set"))
    hcontrol_set(ch, arg2);
  else
    send_to_char(HCONTROL_FORMAT, ch);
}


/* The house command, used by mortal house owners to assign guests */
ACMD(do_house)
{
  House *house;
  HouseGuest *guest, *next_guest;
  int id, deleted = FALSE, numguests = 0;

  one_argument(argument, arg);

  if (!ROOM_FLAGGED(IN_ROOM(ch), ROOM_HOUSE))
    ch_printf(ch, "Você precisa estar em sua casa para definir seus hóspedes.\r\n");
  else if ((house = find_house_by_room(IN_ROOM(ch))) == NULL)
    ch_printf(ch, "Hum.. esta casa parece ter fracassado.\r\n");
  else if (house->ownership != housePrivate)
    ch_printf(ch, "Esta não é uma casa privada.\r\n");
  else if (GET_IDNUM(ch) != house->owner && !HAS_HOLYPOWER(ch, LVL_GRGOD))
    ch_printf(ch, "Somente o dono da casa pode definir seus hóspedes.\r\n");
  else if (!*arg)
    houseListGuests(ch, house);
  else if ((id = get_id_by_name(arg)) == -1)
    ch_print(ch, NOPERSON);
  else if (id == GET_IDNUM(ch))
    ch_printf(ch, "Mas é a sua própria casa!\r\n");
  else {
    /* Delete existing guest */
    SLIST_FOR_SECURE(house->guests, guest, next_guest)
      if (guest->idnum == id) {
	SLIST_REMOVE(house->guests, guest);
	free(guest);
	deleted = TRUE;
      }

    if (deleted) {
      houseSaveDB();
      ch_printf(ch, "Hóspede excluído.\r\n");
      return;
    }

    /* Add new guest */
    SLIST_FOR(house->guests, guest)
      numguests++;

    if (numguests >= max_priv_house_guests) {
      ch_printf(ch, "Esta casa já tem muitos hóspedes.\r\n");
      return;
    }

    CREATE(guest, HouseGuest, 1);
    INIT_SLIST_LINK(guest);
    guest->idnum = id;
    SLIST_APPEND(house->guests, guest);
    houseSaveDB();
    ch_printf(ch, "Hóspede adicionado.\r\n");
  }
}



/*
 * Misc. administrative functions
 */


/* crash-save all the houses */
void houseSaveAll(void)
{
  House *house;

  SLIST_FOR(houses, house)
    houseCrashsave(house);

  houseSaveDB();
}


/* note: arg passed must be house vnum, so there. */
int houseCanEnter(Character *ch, Room *room)
{
  House *house;
  HouseGuest *guest;

  if ((house = find_house_by_room(room)) == NULL)
    return (TRUE);

  switch (house->ownership) {
    case housePrivate:
      if (IS_NPC(ch))
	return (FALSE);
      if (HAS_HOLYPOWER(ch, LVL_GRGOD))
	return (TRUE);
      if (GET_IDNUM(ch) == house->owner)
	return (TRUE);
      SLIST_FOR(house->guests, guest)
	if (GET_IDNUM(ch) == guest->idnum)
	  return (TRUE);
      break;
    case housePublic:
      return (TRUE);
    case houseClan:
      if (IS_NPC(ch))
	return (TRUE);
      if (HAS_HOLYPOWER(ch, LVL_DEMIGOD))
	return (TRUE);
      if (GET_CLAN(ch) != NULL &&
	  GET_CLAN(ch)->number == house->owner &&
	  GET_CLAN_POS(ch) >= cl_novice &&
	  GET_CLAN_RANK(ch) >= house->level)
	return (TRUE);
      break;
  }

  return (FALSE);
}


int houseCanDropObj(Room *room, Object *obj)
{
  House *house;
  int max_house_objs = 0;

  if ((house = find_house_by_room(room)) == NULL)
    return (TRUE);

  if (HOUSE_FLAGGED(house, houseNoSave))
    return (TRUE);

  switch (house->ownership) {
    case housePublic:
      return (TRUE);
    case housePrivate:
      max_house_objs = max_priv_house_objs;
      break;
    case houseClan:
      max_house_objs = max_clan_house_objs;
      break;
  }

  if (count_objects_obj(obj) > max_house_objs -
      count_objects_list(&room->contents))
    return (FALSE);

  return (TRUE);
}
