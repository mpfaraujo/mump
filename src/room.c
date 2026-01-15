/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: room.c
 *  Usage: Functions for room manipulation
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define ROOM_C
#include "common.h"
#include "descriptor.h"
#include "character.h"
#include "zone.h"
#include "room.h"
#include "object.h"
#include "house.h"
#include "clan.h"

#include "interpreter.h"
#include "informative.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
#include "fight.h"

/* Global constants _________________________________________________________ */
const char *dirs[] = {
  "north", "east", "south", "west", "up", "down",
  "northwest", "northeast", "southeast", "southwest",
  NULL
};

const char *dirs_pt[] = {
  "norte", "leste", "sul", "oeste", "cima", "baixo",
  "noroeste", "nordeste", "sudeste", "sudoeste",
  NULL
};

const char *abbr_dirs[] =
  { "n", "e", "s", "w", "u", "d", "nw", "ne", "se", "sw", NULL };

const char *abbr_dirs_pt[] =
  { "n", "l", "s", "o", "c", "b", "no", "ne", "se", "so", NULL };


const char *room_bits[] = {
  "DARK",
  "DEATH",
  "NOMOB",
  "INDOORS",
  "PEACEFUL",
  "SOUNDPROOF",
  "NOTRACK",
  "NOMAGIC",
  "TUNNEL",
  "PRIVATE",
  "JAIL",
  "HOUSE",
  "HSAVE",
  "ARENA",
  "MAGIK",
  "*",
  "HIGH",
  "NOMOUNT",
  "NOFLY",
  "HEAL",
  "FROZEN",
  "BCAST",
  NULL
};


const char *exit_bits[] = {
  "DOOR",
  "PICKPROOF",
  "GHOSTPROOF",
  "HIDDEN",
  "CLIMBUP",
  "CLIMBDOWN",
  "KNOCK",
  "DN_OPEN",
  "DN_CLOSE",
  "(unused)",	/* bit '9' */
  "(unused)",	/* bit '10' */
  "(unused)",	/* bit '11' */
  "(unused)",	/* bit '12' */
  "(unused)",	/* bit '13' */
  "CLOSED",
  "LOCKED",
  NULL
};


const char *sector_types[] = {
  "INSIDE",
  "CITY",
  "FIELD",
  "FOREST",
  "HILLS",
  "MOUNTAIN",
  "WATER_SWIM",
  "WATER_NO_SWIM",
  "UNDERWATER",
  "FLYING",
  "CLIMBING",
  NULL
};


/* Local global variables ___________________________________________________ */
LIST_HEADER(RoomAlias) room_aliases	/* Room alias list		 */
	= LIST_CONSTR;
LIST_HEADER(Jail) jails			/* Jail list			 */
	= LIST_CONSTR;
Room * r_void = NULL;			/* The Void (room #0)		 */
Room * r_limbo = NULL;			/* The Limbo (room #1)		 */
Room * r_store_room = NULL;		/* Store Room (room #2)		 */
Room * r_start = NULL;			/* Virtual Start Room		 */
Room * r_donation = NULL;		/* Virtual Donation Room	 */
Room * r_ressurect = NULL;		/* Virtual Ressurect Room	 */
Room * r_mortal_start_room = NULL;	/* mortal start room		 */
Room * r_newbie_start_room = NULL;	/* newbie start room		 */
Room * r_immort_start_room = NULL;	/* immort start room		 */
Room * r_frozen_start_room = NULL;	/* frozen start room		 */
Room * r_dead_start_room = NULL;	/* dead start room		 */
Room * r_jail_exit_room = NULL;		/* jail exit room		 */
int room_load_count = 0;		/* room load count		 */
size_t room_byte_count = 0;		/* room byte count		 */

/* Local static variables ___________________________________________________ */
static const struct {
  const char *name;
  Room **room;
  room_vnum vnum;
} system_rooms[] = {
  { "The Void",			&r_void,	R_VOID      },
  { "The Limbo",		&r_limbo,	R_LIMBO     },
  { "Store Room",		&r_store_room,	R_STORE     },
  { "Virtual Start Room",	&r_start,	R_START     },
  { "Virtual Donation Room",	&r_donation,	R_DONATION  },
  { "Virtual Ressurect Room",	&r_ressurect,	R_RESSURECT },
  { NULL, NULL, NOWHERE }
};

static const struct {
  const char *name;
  bool required;
  Room **room;
  room_vnum *vnum;
} start_rooms[] = {
  { "Mortal start", true,  &r_mortal_start_room, &mud.virt_room.mortal    },
  { "Newbie start", false, &r_newbie_start_room, &mud.virt_room.newbie    },
  { "Immort start", false, &r_immort_start_room, &mud.virt_room.immort    },
  { "Frozen start", false, &r_frozen_start_room, &mud.virt_room.frozen    },
  { "Dead start",   false, &r_dead_start_room,   &mud.virt_room.dead      },
  { "Jail exit",    false, &r_jail_exit_room,    &mud.virt_room.jail_exit },
  { NULL, false, NULL, NULL }
};

/* External functions _______________________________________________________ */
void hit_death_trap(Character *);
int start_flying(Character *);

/* Functions ________________________________________________________________ */

/* ************************************************************************** *
 * GENERAL ROOM UTILITY
 * ************************************************************************** */

Room * create_room(room_vnum vnum) {
  Room *room, *curr;
  Zone *zone;

  LIST_FOR_REVERSE(zones, zone, zone_list)
    if (vnum >= zone->bot && vnum <= zone->top)
      break;

  if (!zone) {
    log(logError, 0, "Couldn't create room #%d: no zone domain.", vnum);
    vmerr = vmErrNotFound;
    return (NULL);
  }

  LIST_FOR_REVERSE(zone->rooms, curr, in_zone) {
    if (curr->vnum == vnum) {
      log(logError, 0, "Couldn't create room #%d: already exists.", vnum);
      vmerr = vmErrAlreadySet;
      return (NULL);
    }
    if (curr->vnum < vnum)
      break;
  }

  CREATE(room, Room, 1);
  room_byte_count += sizeof(Room);

  INIT_LIST_LINK(room, in_zone);
  INIT_LIST_HEADER(room->people);
  room->zone = zone;
  room->vnum = vnum;
  room->objlimit = -1;

  if (curr)
    LIST_APP_AFTER(zone->rooms, room, curr, in_zone);
  else
    LIST_INSERT(zone->rooms, room, in_zone);

  vmerr = vmOK;
  return (room);
}


Exit * create_exit(void) {
  Exit *ex;

  CREATE(ex, Exit, 1);
  room_byte_count += sizeof(Exit);

  ex->key = NOTHING;
  ex->to_room = NOWHERE;

  vmerr = vmOK;
  return (ex);
}


void destroy_room(Room *room) {
  Character *ch;
  Object *obj;
  Zone *z1;
  Room *r1;
  Hometown *home;
  Clan *clan;
  Jail *jail, *next_jail;
  RoomAlias *al, *next_al;
  House *house, *next_house;
  ZoneCmd *zcmd;
  ExDesc *desc;
  ExField *field;
  int i;

  /* check system and start rooms */
  for (i = 0; system_rooms[i].name; i++)
    if (*system_rooms[i].room == room) {
      flog(logBrf | logFile | logError, LVL_IMPL,
	   "Unknown attempt to destroy system room (%s) #%d: %s",
	   system_rooms[i].name, room->vnum, room->name);
      core_dump();
      vmerr = vmError;
      return;
    }

  for (i = 0; start_rooms[i].name; i++)
    if (*start_rooms[i].room == room) {
      if (start_rooms[i].required) {
	flog(logBrf | logFile | logError, LVL_IMPL,
	     "Unknown attempt to destroy start room (%s) #%d: %s",
	     start_rooms[i].name, room->vnum, room->name);
	core_dump();
	vmerr = vmError;
	return;
      } else
	*start_rooms[i].room = r_mortal_start_room;
    }


  /* Remove people and objects from room */
  while ((ch = LIST_HEAD(room->people))) {
    ch_printf(ch, "A sala repentinamente se desmancha, e você cai em um imenso vazio.\r\n");
    char_from_room(ch);
    if (r_void)
      char_to_room(ch, r_void);
  }
  while ((obj = LIST_HEAD(room->contents))) {
    obj_from_room(obj);
    if (r_store_room)
      obj_to_room(obj, r_store_room);
    else
      destroy_object(obj);
  }

  /* find and clear references to this room */
  LIST_FOR(zones, z1, zone_list) {
    LIST_FOR(z1->rooms, r1, in_zone)
      for (i = 0; i < NUM_OF_DIRS; i++)
	if (r1->exit[i] && r1->exit[i]->room == room)
	  r1->exit[i]->room = NULL;
    SLIST_FOR(z1->cmds, zcmd) {
      if (((zcmd->command == ZCMD_LOAD_MOB || zcmd->command == ZCMD_LOAD_OBJ)
	   && zcmd->arg[2].room == room)
	  || ((zcmd->command == ZCMD_SET_DOOR || zcmd->command == ZCMD_REMOVE_OBJ)
	      && zcmd->arg[0].room == room))
	untranslate_zcmd(zcmd);
    }
  }

  SLIST_FOR(hometowns, home) {
    if (home->start == room)
      home->start = NULL;
    if (home->donation == room)
      home->donation = home->start;
    if (home->ressurect == room)
      home->ressurect = home->start;
  }

  SLIST_FOR(clans, clan) {
    if (clan->room == room)
      clan->room = NULL;
    if (clan->donate == room)
      clan->donate = NULL;
  }

  SLIST_FOR_SECURE(jails, jail, next_jail)
    if (jail->room == room) {
      SLIST_REMOVE(jails, jail);
      free(jail);
    }

  SLIST_FOR_SECURE(room_aliases, al, next_al)
    if (al->room == room) {
      SLIST_REMOVE(room_aliases, al);
      free(al->name);
      free(al);
    }

  SLIST_FOR_SECURE(houses, house, next_house)
    if (house->room == room)
      destroy_house(house);


  /* remove it from zone rooms list */
  LIST_REMOVE(room->zone->rooms, room, in_zone);

  /* erase room data */
  if (room->name)
    free(room->name);
  if (room->description)
    free(room->description);

  while ((desc = room->extra_desc)) {
    room->extra_desc = desc->next;
    if (desc->keyword)
      free(desc->keyword);
    if (desc->description)
      free(desc->description);
    free(desc);
  }

  while ((field = room->extra_fields)) {
    room->extra_fields = field->next;
    if (field->name)
      free(field->name);
    if (field->value)
      free(field->value);
    free(field);
  }

  /* erase exits */
  for (i = 0; i < NUM_OF_DIRS; i++)
    if (room->exit[i])
      destroy_exit(room->exit[i]);

  /* erase room itself */
  free(room);
  vmerr = vmOK;
}


void destroy_exit(Exit *exit) {
  if (exit->description)
    free(exit->description);
  if (exit->keyword)
    free(exit->keyword);
  if (exit->name)
    free(exit->name);
  free(exit);
  vmerr = vmOK;
}


Room * get_room_by_vnum(room_vnum vnum) {
  Zone *zone;
  Room *room;

  LIST_FOR(zones, zone, zone_list)
    if (vnum >= zone->bot && vnum <= zone->top)
      LIST_FOR(zone->rooms, room, in_zone)
	if (room->vnum == vnum)
	  return (room);

  return (NULL);
}


Room * get_room_by_alias(const char *name) {
  RoomAlias * al;

  SLIST_FOR(room_aliases, al)
    if (!strcasecmp(name, al->name))
      break;

  if (al)
    return (al->room);
  else
    return (NULL);
}


Room * get_room(Character *ch, Room *room) {
  if (room == r_start)
    room = IS_PC(ch) ? GET_HOME(ch)->start : r_mortal_start_room;
  else if (room == r_donation)
    room = IS_PC(ch) ? GET_HOME(ch)->donation : r_store_room;
  else if (room == r_ressurect)
    room = IS_PC(ch) ? GET_HOME(ch)->ressurect : r_mortal_start_room;

  return (room);
}


/* -- jr - Apr 10, 2000
 * char *door_name(Exit *)
 * Returns door's name if existent, or the first exit keyword preceeded by
 * the article.
 */
char *door_name(Exit *dir) {
  static char r[MAX_INPUT_LENGTH];

  if (dir->name)
    return (dir->name);
  else if (dir->keyword) {
    strcpy(r, (dir->genre == SEX_FEMALE) ? "a " : "o ");
    strcat(r, firstname(dir->keyword));
    return (r);
  } else
    return (NULL);
}


/* ************************************************************************** *
 * ROOM LOADING FUNCTIONS
 * ************************************************************************** */

vmReturn load_rooms(const char *fname) {
  char line[READ_SIZ], znum[READ_SIZ], flags[READ_SIZ], *ptr;
  int errors = 0, val[5], r, ln = 0;
  FILE *db;

  Room *room = NULL;
  int dir;

  int parse_option(char *argument) {
    char opt;
    int val;
    RoomAlias *al;
    ExField *ef;

    skip_spaces(&argument);
    opt = *argument++;
    skip_spaces(&argument);

    switch (opt) {
      case 'L':
	val = atoi(argument);
	room->level = val;
	break;

      case 'N':
	one_argument(argument, arg);
	transl_name(arg);
	if (!isalpha(arg[0])) {
	  log(logError, 0, "%s:%d: Room #%d: room alias should begin with an alpha character.",
	      fname, ln, room->vnum);
	  return (false);
	}
	SLIST_FOR(room_aliases, al)
	  if (!strcasecmp(arg, al->name))
	    break;
	if (al) {
	  log(logWarn, 0, "%s:%d: Room #%d: alias '%s' already defined for room #%d.",
	      fname, ln, room->vnum, arg, al->room->vnum);
	  break;
	}
	CREATE(al, RoomAlias, 1);
	al->name = strdup(arg);
	al->room = room;
	SLIST_APPEND(room_aliases, al);
	break;

      case 'O':
	val = atoi(argument);
	room->objlimit = val;
	break;

      case 'X':
	argument = one_argument(argument, arg);
	skip_spaces(&argument);

	if (!*arg) {
	  log(logError, 0, "%s:%d: Room #%d: missing name for extra field.",
	      fname, ln, room->vnum);
	  return (false);
	}

	for (ef = room->extra_fields; ef && ef->next; ef = ef->next);
	if (ef) {
	  CREATE(ef->next, ExField, 1);
	  ef = ef->next;
	} else {
	  CREATE(ef, ExField, 1);
	  room->extra_fields = ef;
	}

	ef->name = strdup(arg);
	room_byte_count += strlen(ef->name) + 1;

	if (*argument) {
	  ef->value = strdup(argument);
	  room_byte_count += strlen(ef->value) + 1;
	}

	break;

      default:
	log(logError, 0, "%s:%d: Room #%d: unknown room option: '%c'.",
	    fname, ln, room->vnum, opt);
	return (false);
    }

    return (true);
  }

  int parse_exit_option(char *argument) {
    char opt;
    int val;

    skip_spaces(&argument);
    opt = *argument++;

    switch (opt) {
      case 'n':
	half_chop(argument, arg, buf1);
	val = atoi(arg);
	if (val < SEX_NEUTRAL || val > SEX_FEMALE) {
	  log(logError, 0, "%s:%d: Room #%d, dir %s: invalid gramatical genre.",
	      fname, ln, room->vnum, dirs[dir]);
	  return (false);
	}
	room->exit[dir]->genre = val;

	if (*buf1 && !room->exit[dir]->name) {
	  room->exit[dir]->name = strdup(buf1);
	  room_byte_count += strlen(buf1) + 1;
	}
	break;
    }
    return (true);
  }

  int parse_exit(char *argument) {
    skip_spaces(&argument);

    if (!*argument)
      return (false);

    if (isdigit(*argument))
      dir = atoi(argument);
    else
      dir = search_block(argument, abbr_dirs, true);

    if (dir < 0 || dir >= NUM_OF_DIRS)
      return (false);

    room->exit[dir] = create_exit();

    if (!getstring_l(db, &ln, &room->exit[dir]->description, &room_byte_count))
      goto err_eof;
    if (!getstring_l(db, &ln, &room->exit[dir]->keyword, &room_byte_count))
      goto err_eof;

    transl_name(room->exit[dir]->keyword);

    if (scheck && check_dbl_names(room->exit[dir]->keyword))
      log(logWarn, 0, "%s:%d: Room #%d, dir %s: redundant keywords.",
	  fname, ln, room->vnum, dirs[dir]);

    while (true) {
      if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
	goto err_eof;
      if (*line == ':') {
	if (!parse_exit_option(line + 1))
	  return (false);
	continue;
      }

      if ((r = sscanf(line, " %s %d %d ", flags, &val[0], &val[1])) < 3)
	goto err_format;

      room->exit[dir]->flags = asciiflag_conv(flags);
      if (EXIT_FLAGGED(room->exit[dir], EX_PICKPROOF | EX_GHOSTPROOF | EX_HIDDEN))
	SET_BIT(room->exit[dir]->flags, EX_ISDOOR);

      room->exit[dir]->key = val[0];
      room->exit[dir]->to_room = val[1];
      return (true);
    }

  err_eof:
    log(logError, 0, "%s:%d: Premature end-of-file.", fname, ln);
    fclose(db);
    db = NULL;
    return (false);

  err_format:
    log(logError, 0, "%s:%d: Room #%d, dir %s: Format error.",
	fname, ln, room->vnum, dirs[dir]);
    return (false);
  }

  int parse_exdesc(void) {
    ExDesc *desc;

    CREATE(desc, ExDesc, 1);
    if (!getstring_l(db, &ln, &desc->keyword, &room_byte_count))
      goto err_eof;

    transl_name(desc->keyword);

    if (scheck && check_dbl_names(desc->keyword))
      log(logWarn, 0, "%s:%d: Room #%d: redundant keywords.", fname, ln, room->vnum);

    if (!getstring_l(db, &ln, &desc->description, &room_byte_count))
      goto err_eof;

    desc->next = room->extra_desc;
    room->extra_desc = desc;
    return (true);

  err_eof:
    log(logError, 0, "%s:%d: Premature end-of-file.", fname, ln);
    fclose(db);
    db = NULL;
    return (false);
  }

  void add_jail(void) {
    Jail *jail;

    CREATE(jail, Jail, 1);
    jail->room = room;
    SLIST_APPEND(jails, jail);
  }


  /* open file and find filename */
  if ((db = fopen(fname, "r")) == NULL) {
    log(logError, 0, "Couldn't open '%s': %s.", fname, strerror(errno));
    goto err;
  }

  if (scheck == 2) {
    sprintf(buf2, "%s/%s", mud.libdir, fname);
    fname = buf2;
  } else
    if ((ptr = strrchr(fname, '/')))
      fname = ptr+1;


read_next_entry:

  /* read rooms */
  while (true) {

    /* read room vnum and create room */
    if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
      goto err_eof;

    if (*line == '$')
      break;

    if (*line != '#')
      continue;

    if (sscanf(line, "#%d", &val[0]) != 1)
      goto err_format;

    if (!(room = create_room(val[0])))
      goto err_create;

    if (!getstring_l(db, &ln, &room->name, &room_byte_count))
      goto err_eof;

    if (!getstring_l(db, &ln, &room->description, &room_byte_count))
      goto err_eof;

    if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
      goto err_eof;

    if (sscanf(line, " %s %s %d ", znum, flags, &val[0]) != 3)
      goto err_format;

    if ((ptr = strchr(znum, '.')))
      *ptr++ = '\0';
    if ((val[1] = atoi(znum)) != room->zone->vnum)
      log(logWarn, 0, "%s:%d: Room #%d: Zone number (%d) doesn't match real zone (%d).",
	  fname, ln, room->vnum, val[1], room->zone->vnum);
    if (ptr)
      room->subzone = atoi(ptr);

    room->flags = asciiflag_conv(flags);
    room->sector = val[0];

    if (!checktype(room->sector, sector_types)) {
      log(logError, 0, "%s:%d: Room #%d: Invalid sector type %d.", fname, ln, room->vnum, room->sector);
      goto err;
    }

    if (ROOM_FLAGGED(room, ROOM_JAIL))
      add_jail();

    while (room) {
      if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
	goto err_eof;

      switch (*line) {
	case 'O':
	  if (!parse_option(line + 1))
	    goto err;
	  break;

	case 'D':
	  if (!parse_exit(line + 1))
	    goto err;
	  break;

	case 'E':
	  if (!parse_exdesc())
	    goto err;
	  break;

	case 'S':
	  room_load_count++;
	  room = NULL;
	  break;

	default:
	  goto err_format;
      }
    }
  }

  fclose(db);
  return (errors ? vmError : vmOK);

err_eof:
  log(logError, 0, "%s:%d: Premature end-of-file.", fname, ln);
  fclose(db);
  db = NULL;
  goto err;

err_create:
  log(logError, 0, "%s:%d: Error creating room.", fname, ln);
  goto err;

err_format:
  if (room)
    log(logError, 0, "%s:%d: Room #%d: Format error.", fname, ln, room->vnum);
  else
    log(logError, 0, "%s:%d: Format error.", fname, ln);
  goto err;

err:
  errors++;

  if (room)
    destroy_room(room);

  if (db && scheck)		/* Keep going!! */
    goto read_next_entry;

  if (db)
    fclose(db);

  return (vmError);
}


/* resolve all vnums into rnums in the world */
void connect_rooms(void) {
  Zone *zone;
  Room *room;
  int connections = 0, errors = 0;
  int dir;

  LIST_FOR(zones, zone, zone_list)
    LIST_FOR(zone->rooms, room, in_zone)
      for (dir = 0; dir < NUM_OF_DIRS; dir++)
	if (room->exit[dir] && room->exit[dir]->to_room != NOWHERE) {
	  if ((room->exit[dir]->room = get_room_by_vnum(room->exit[dir]->to_room)))
	    connections++;
	  else {
	    errors++;
	    if (scheck)
	      log(logWarn, 0, "Room #%d connects to nonexistent room #%d.",
		  room->vnum, room->exit[dir]->to_room);
	  }
	}

  slog("   %d connections, %d errors.", connections, errors);
}


/* make sure the start rooms exist & resolve their vnums to rnums */
void check_system_rooms(void) {
  int i;

  for (i = 0; system_rooms[i].name; i++)
    if ((*system_rooms[i].room = get_room_by_vnum(system_rooms[i].vnum)) == NULL) {
      log(logError, 0, "%s (#%d) does not exist, unable to continue.", system_rooms[i].name, system_rooms[i].vnum);
      log(logError, 0, "Check room file for zone 0 (Limbo)");
      exit(EXIT_FAILURE);
    }

  for (i = 0; start_rooms[i].name; i++)
    if ((*start_rooms[i].room = get_room_by_vnum(*start_rooms[i].vnum)) == NULL) {
      if (start_rooms[i].required) {
	log(logError, 0, "%s room does not exist. Check configuration.", start_rooms[i].name);
	exit(EXIT_FAILURE);
      }
      if (!mini_mud)
	log(logWarn, 0, "%s room does not exist. Check configuration.", start_rooms[i].name);
      *start_rooms[i].room = r_mortal_start_room;
    }
}


/* clear system and start rooms, used when destroying EVERYTHING only */
void clear_system_rooms(void) {
  int i;

  for (i = 0; system_rooms[i].name; i++)
    *system_rooms[i].room = NULL;

  for (i = 0; start_rooms[i].name; i++)
    *start_rooms[i].room = NULL;
}


/* ************************************************************************** *
 * CHARACTER ROOM FUNCTIONS
 * ************************************************************************** */

/* -- CircleMUD (old find_target_room() function)
 * roomFindTarget(ch, string)
 * Take a string, and return an rnum.. used for goto, at, etc.
 */
Room * roomFindTarget(Character *ch, char *rawroomstr) {
  Room * location;
  Character * target_mob;
  Object * target_obj;
  char roomstr[MAX_INPUT_LENGTH];

  one_argument(rawroomstr, roomstr);

  if (!*roomstr) {
    ch_printf(ch, "Você precisa fornecer um número de sala ou um nome.\r\n");
    return (NULL);
  }

  if (is_number(roomstr)) {
    if ((location = get_room_by_vnum(atoi(roomstr))))
      return (location);

    ch_printf(ch, "Não existe sala com este número.\r\n");
    return (NULL);
  }

  if ((location = get_room_by_alias(roomstr)))
    return (location);
  if ((target_mob = get_char_vis(ch, roomstr, NULL, FIND_CHAR_WORLD)))
    return (IN_ROOM(target_mob));
  if ((target_obj = get_obj_vis(ch, roomstr, NULL))) {
    if (target_obj->in_room)
      return (target_obj->in_room);
    else {
      ch_printf(ch, "Este objeto não está disponível.\r\n");
      return (NULL);
    }
  }

  ch_printf(ch, "Não há tal criatura ou objeto por aqui.\r\n");
  return (NULL);
}


/* -- jr - Jun 12, 2000
 * roomCheckEnter(ch, room)
 * Checks if character 'ch' can enter room 'room'.
 * Returns a member of room_enter_type enum.
 */
int roomCheckEnter(Character *ch, Room *room) {
  Character *k;
  int high = 0, num_found = 0;

  room = get_room(ch, room);

  if (!room)
    return (RCE_ERROR);

  /*
   * Level rooms: Can't enter room if ch's level is below room's level.
   */
  if (room->level > GET_REAL_LEVEL(ch))
    return (RCE_LEVEL);

  /*
   * Restrict-access rooms: Can't enter on jails if not jailed, can't enter
   * on non-jails if jailed.
   */
  if (IS_PC(ch) && GET_LEVEL(ch) < LVL_DEMIGOD) {
    if (ROOM_FLAGGED(room, ROOM_JAIL) && !PLR_FLAGGED(ch, PLR_JAILED))
      return (RCE_ACCESS);
    if (!ROOM_FLAGGED(room, ROOM_JAIL) && PLR_FLAGGED(ch, PLR_JAILED))
      return (RCE_ACCESS);
  }

  /*
   * Private rooms: If there are two people on room, no-one below LVL_GOD
   * will be able to enter. LVL_GOD and higher will only be able to enter
   * the room if they are higher than the greather player on that room.
   *
   * This should not hit mobs without a descriptor.
   */
  if ((IS_PC(ch) || DESC(ch)) && ROOM_FLAGGED(room, ROOM_PRIVATE)) {
    high = LVL_GOD;
    LIST_FOR(room->people, k, l_room) {
      if (ch == k)
	continue;

      if (IS_PC(k) || k->desc) {
	high = MAX(high, GET_REAL_LEVEL(k));
	num_found++;
      }
    }

    if (num_found > 1 && GET_REAL_LEVEL(ch) <= high)
      return (RCE_PRIVATE);
  }

  /*
   * House: Check result from House_can_enter() function.
   */
  if (ROOM_FLAGGED(room, ROOM_HOUSE) &&
      !houseCanEnter(ch, room))
    return (RCE_HOUSE);

  /*
   * Tunnel: Free for Immortals. Mortals will not be able to enter if there
   * are another mortal on it.
   */
  if (ROOM_FLAGGED(room, ROOM_TUNNEL) && GET_LEVEL(ch) < LVL_IMMORT)
    LIST_FOR(room->people, k, l_room)
      if (IS_PC(k) && GET_LEVEL(k) < LVL_IMMORT)
	return (RCE_FULL);

  /*
   * No fly: Rooms that is not possible to enter flying.
   */
  if ((ROOM_FLAGGED(room, ROOM_NOFLY) || SECT(room) == SECT_UNDERWATER)
      && FLYINGM(ch))
    return (RCE_NO_FLY);

  /*
   * No mount: Rooms that is not possible to enter mounting.
   */
  if ((ROOM_FLAGGED(room, ROOM_NOMOUNT) || SECT(room) == SECT_UNDERWATER)
      && IS_MOUNTED(ch))
    return (RCE_NO_MOUNT);

  /*
   * Flying rooms: Rooms that is necessary to be flying in order to enter.
   */
  if (SECT(room) == SECT_FLYING && !FLYINGM(ch))
    return (RCE_NEED_FLY);

  return (RCE_OK);
}


/* -- jr - Jun 12, 2000
 * roomCanEnter(ch, tch, room)
 * Checks if character 'ch' can enter room 'room'.
 * Display error message to (tch ? tch : ch).
 */
int roomCanEnter(Character *ch, Character *tch, Room *room) {
  int result = roomCheckEnter(ch, room);

  if (result == RCE_NEED_FLY && GET_LEVEL(ch) >= LVL_IMMORT) {
    start_flying(ch);
    result = roomCheckEnter(ch, room);
  }

  if (tch && tch != ch) {
    switch (result) {
      case RCE_ERROR:
	ch_printf(tch, "Deve haver algum problema com esta sala.\r\n"
		  "Por favor, reporte.\r\n");
	break;
      case RCE_LEVEL:
      case RCE_ACCESS:
	act("$N não tem permissão para usar esta sala!", FALSE, tch, NULL, ch, TO_CHAR | TO_SLEEP);
	break;
      case RCE_PRIVATE:
	ch_printf(tch, "Há uma conversa privada ocorrendo nesta sala.\r\n");
	break;
      case RCE_HOUSE:
	ch_printf(tch, "Propriedade privada!\r\n");
	break;
      case RCE_FULL:
	ch_printf(tch, "Não há espaço suficiente para mais ninguém na sala!\r\n");
	break;
      case RCE_NO_FLY:
	act("$N não pode ir nesta sala voando.", FALSE, tch, NULL, ch, TO_CHAR | TO_SLEEP);
	break;
      case RCE_NO_MOUNT:
	act("$N não pode ir nesta sala montando.", FALSE, tch, NULL, ch, TO_CHAR | TO_SLEEP);
	break;
      case RCE_NEED_FLY:
	act("$N precisa estar voando para ir nesta sala.", FALSE, tch, NULL, ch, TO_CHAR | TO_SLEEP);
	break;
    }
  } else {
    switch (result) {
      case RCE_ERROR:
	ch_printf(ch, "Deve haver algum problema com esta sala.\r\n"
		  "Por favor, reporte.\r\n");
	break;
      case RCE_LEVEL:
      case RCE_ACCESS:
	ch_printf(ch, "Você não tem permissão para usar esta sala!\r\n");
	break;
      case RCE_PRIVATE:
	ch_printf(ch, "Há uma conversa privada ocorrendo nesta sala.\r\n");
	break;
      case RCE_HOUSE:
	ch_printf(ch, "Propriedade privada -- não ultrapasse!\r\n");
	break;
      case RCE_FULL:
	ch_printf(ch, "Não há espaço suficiente para mais ninguém na sala!\r\n");
	break;
      case RCE_NO_FLY:
	ch_printf(ch, "Você não pode ir lá voando.\r\n");
	break;
      case RCE_NO_MOUNT:
	ch_printf(ch, "Você não pode ir lá montando.\r\n");
	break;
      case RCE_NEED_FLY:
	ch_printf(ch, "Você precisa estar voando para ir lá.\r\n");
	break;
    }
  }

  return (result);
}


/*
 * Free fall... Hehe!!
 * Used when someone misses a climbing, or when the fly spell ceases.
 */
int free_fall(Character *ch) {
  Zone *zone;
  Room *orig, *room;
  int i, dam, dirs_available, can_enter;
  int rooms = 0, finaldam = 1;

  LIST_FOR(zones, zone, zone_list)
    LIST_FOR(zone->rooms, room, in_zone)
      REMOVE_BIT(ROOM_FLAGS(room), ROOM_MARK);

  orig = IN_ROOM(ch);

  while (!HAS_FLOOR(IN_ROOM(ch))) {
    SET_BIT(ROOM_FLAGS(IN_ROOM(ch)), ROOM_MARK);
    rooms++;

    if (SECT(IN_ROOM(ch)) == SECT_CLIMBING) {
      act("&-rVocê desce o morro rolando... se rebatendo.&n", false, ch, 0, 0, TO_CHAR);
      act("Você vê $n descendo o morro rolando... que dor!&n", false, ch, 0, 0, TO_ROOM);
      dam = damage(ch, ch, 3, TYPE_FALLING);
      finaldam += 1;
    } else {	/* FLYING */
      act("Você cai...", false, ch, 0, 0, TO_CHAR);
      act("Você vê $n cair em queda livre...", false, ch, 0, 0, TO_ROOM);
      dam = damage(ch, ch, 0, TYPE_FALLING);
      finaldam += rooms;
    }

    if (dam < 0)	/* Oops... victim died! */
      return (1);

    if (SECT(IN_ROOM(ch)) == SECT_CLIMBING) {
      dirs_available = 0;
      for (i = 0; i < NUM_OF_DIRS; i++) {
	if (!EXIT(ch, i))
	  continue;
	if (!EXIT(ch, i)->room)
	  continue;
	if (!EXIT_FLAGGED(EXIT(ch, i), EX_CLIMBDOWN))
	  continue;

	dirs_available++;
      }

      if (dirs_available) {
	dirs_available = number(0, dirs_available);	/* Random dir */

	for (i = 0; i < NUM_OF_DIRS; i++) {
	  if (!EXIT(ch, i))
	    continue;
	  if (!EXIT(ch, i)->room)
	    continue;
	  if (!EXIT_FLAGGED(EXIT(ch, i), EX_CLIMBDOWN))
	    continue;

	  if (--dirs_available <= 0)
	    break;
	}

	if (i < NUM_OF_DIRS && EXIT(ch, i))
	  room = EXIT(ch, i)->room;
	else
	  room = r_void;
      } else {
	log(logError, 0, "Room #%d has type CLIMBING, but no CLIMB_DOWN exits.",
	    IN_ROOM(ch)->vnum);
	room = r_void;
      }
    } else {	/* FLYING */
      if (EXIT(ch, DOWN) && EXIT(ch, DOWN)->room)
	room = EXIT(ch, DOWN)->room;
      else {
	act("Você um grande vazio vindo contra a sua face e... !!PLOFT!!", false, ch, 0, 0, TO_CHAR);
	log(logBrf | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(ch)),
	    "(RIP) %s died at %s (falling to the void).",
	    GET_NAME(ch), IN_ROOM(ch)->name);
	die(ch, TRUE);
	return (1);
      }
    }

    can_enter = roomCheckEnter(ch, room);
    if (can_enter != RCE_OK && can_enter != RCE_NEED_FLY)
      room = r_void;
    if (ROOM_FLAGGED(room, ROOM_MARK)) {
      log(logError, 0, "Falling in loops detected on room #%d.", IN_ROOM(ch)->vnum);
      room = r_void;
    }

    char_from_room(ch);
    char_to_room(ch, room);

    if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_DEATH) && GET_LEVEL(ch) < LVL_IMMORT) {
      hit_death_trap(ch);
      return (1);
    }

    if (room == r_void)
      break;
  }

  /* Inflict the final damage */
  if (SECT(IN_ROOM(ch)) == SECT_WATER_SWIM)
    finaldam *= 4;	/* when hitting the water */
  else
    finaldam *= 6;	/* when hitting a very solid ground */

  if (AFF_FLAGGED(ch, AFF_LIGHT))
    finaldam /= 3;

  if (SECT(IN_ROOM(ch)) == SECT_WATER_SWIM ||
      SECT(IN_ROOM(ch)) == SECT_WATER_NOSWIM ||
      SECT(IN_ROOM(ch)) == SECT_UNDERWATER) {
    act("Você vê a água se aproximando rápido demais!", false, ch, 0, 0, TO_CHAR);
    act("&-rVocê dá um grande mergulho na água!&n", false, ch, 0, 0, TO_CHAR);
    act("Você vê $n cair do céu, e fazer um doloroso mergulho.", false, ch, 0, 0, TO_ROOM);
  } else {
    act("Você vê o chão se aproximando rápido demais!", false, ch, 0, 0, TO_CHAR);
    act("&-rVocê dá de cara no chão!!&n", false, ch, 0, 0, TO_CHAR);
    act("Você vê $n cair do céu, e ir de encontro com o chão.", false, ch, 0, 0, TO_ROOM);
  }
  dam = damage(ch, ch, finaldam, TYPE_FALLING);

  if (dam < 0)	/* Oops... victim died! */
    return (1);

  GET_POS(ch) = POS_SITTING;

  if (orig != IN_ROOM(ch))
    look_at_room(ch, false);

  return (0);
}


/*
 * Sends a message to all awake people on outside rooms.
 */
void send_to_outdoor(const char *messg) {
  Descriptor *i;

  if (!messg || !*messg)
    return;

  SLIST_FOR(descriptor_list, i) {
    if (STATE(i) != CON_PLAYING || i->character == NULL)
      continue;
    if (!AWAKE(i->character) || !OUTSIDE(i->character))
      continue;

    if (i->editor || i->mailer)
      send_to_cache(messg, i);
    else
      SEND_TO_Q(messg, i);
  }
}


/*
 * Sends a message to all people on a given room.
 */
void send_to_room(const char *messg, Room *room) {
  Character *i;

  if (messg == NULL)
    return;

  LIST_FOR(room->people, i, l_room)
    if (DESC(i) && AWAKE(i)) {
      if (DESC(i)->editor || DESC(i)->mailer)
	send_to_cache(messg, DESC(i));
      else
	SEND_TO_Q(messg, DESC(i));
    }
}
