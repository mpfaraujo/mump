/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: zone.c
 *  Usage: Functions for zone handling
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define ZONE_C
#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "zone.h"
#include "mobile.h"
#include "room.h"
#include "object.h"
#include "handler.h"
#include "db.h"

#define ZO_DEAD  999


/* Global constants _________________________________________________________ */
const char *zone_bits[] = {
  "CLOSED",
  "ISOLATED",
  "NORECALL",
  "NOSUMMON",
  "NOLOAD",
  NULL
};


const char *zreset_types[] = {
  "NEVER",
  "EMPTY",
  "ALWAYS",
  NULL
};


const char valid_zone_cmds[] = "*MOGEPDRS";


/* Local global variables ___________________________________________________ */
LIST_HEADER(Zone) zones			/* master zone list		 */
	= LIST_CONSTR;
LIST_HEADER(Hometown) hometowns		/* master hometown list		 */
	= LIST_CONSTR;
#if SERVER
LIST_HEADER(Zone) reset_queue		/* reset queue			 */
	= LIST_CONSTR;
#endif
int zone_load_count = 0;		/* number of zones loaded	 */
size_t zone_byte_count = 0;		/* number of bytes used		 */
int hometown_load_count = 0;		/* number of hometowns loaded	 */
size_t hometown_byte_count = 0;		/* number of bytes used		 */


/* Functions ________________________________________________________________ */

/* ************************************************************************** *
 * INTERNAL UTILITARY FUNCTIONS
 * ************************************************************************** */

static
void log_zone_error(Zone *zone, ZoneCmd *cmd, const char *message) {
  log(logBrf | logError | logFile, LVL_CREATOR,
      "zone file: %s", message);
  log(logBrf | logError | logFile, LVL_CREATOR,
      "...offending cmd: '%c' cmd in zone #%d, line %d",
      cmd->command, zone->vnum, cmd->line);
}


/* ************************************************************************** *
 * GENERAL ZONE & HOMETOWN UTILITY
 * ************************************************************************** */

Zone * create_zone(zone_vnum vnum, gen_vnum bot, gen_vnum top) {
  Zone *zone, *curr;

  if (vnum < 0) {
    log(logError, 0, "Couldn't create zone: invalid number (%d).", vnum);
    vmerr = vmErrInvalidData;
    return (NULL);
  }
  if (bot < 0 || top < bot) {
    log(logError, 0, "Couldn't create zone #%d: invalid vnum range (%d-%d).",
	vnum, bot, top);
    vmerr = vmErrInvalidData;
    return (NULL);
  }

  LIST_FOR_REVERSE(zones, curr, zone_list) {
    if (bot <= curr->top && top >= curr->bot) {
      log(logError, 0, "Couldn't create zone #%d (%d-%d): overlapping with zone #%d (%d-%d).",
	  vnum, bot, top, curr->vnum, curr->bot, curr->top);
      vmerr = vmErrBusy;
      return (NULL);
    }
    if (curr->vnum == vnum) {
      log(logError, 0, "Couldn't create zone #%d: already exists.", vnum);
      vmerr = vmErrAlreadySet;
      return (NULL);
    }
    if (curr->vnum < vnum)
      break;
  }

  CREATE(zone, Zone, 1);
  zone_byte_count += sizeof(Zone);

  INIT_LIST_LINK(zone, zone_list);
  INIT_LIST_LINK(zone, reset_list);
  INIT_LIST_HEADER(zone->cmds);
  INIT_LIST_HEADER(zone->rooms);
  INIT_LIST_HEADER(zone->mobs);
  INIT_LIST_HEADER(zone->objs);
  /*
  INIT_LIST_HEADER(zone->shps);
  */
  zone->vnum = vnum;
  zone->bot = bot;
  zone->top = top;
  zone->reset_mode = ZRESET_NONE;
  zone->lifespan = 0;
#if SERVER
  zone->age = 0;
#endif

  if (curr)
    LIST_APP_AFTER(zones, zone, curr, zone_list);
  else
    LIST_INSERT(zones, zone, zone_list);

  return (zone);
}


void destroy_zone(Zone *zone) {
  ZoneCmd *cmd;
  Room *room, *next_room;
  MobProto *mob, *next_mob;
  ObjProto *obj, *next_obj;

  if (zone->name)
    free(zone->name);

  while ((cmd = LIST_HEAD(zone->cmds))) {
    SLIST_REMOVE(zone->cmds, cmd);
#if BUILDER
    if (cmd->comment)
      free(cmd->comment);
#endif
    free(cmd);
  }

  LIST_FOR_SECURE(zone->rooms, room, next_room, in_zone) {
    destroy_room(room);
    if (!SUCCESS(vmerr))
      return;
  }

  LIST_FOR_SECURE(zone->mobs, mob, next_mob, in_zone) {
    destroy_mobproto(mob);
    if (!SUCCESS(vmerr))
      return;
  }

  LIST_FOR_SECURE(zone->objs, obj, next_obj, in_zone) {
    destroy_objproto(obj);
    if (!SUCCESS(vmerr))
      return;
  }

  LIST_REMOVE(zones, zone, zone_list);

  if (ITEM_IN_LIST(zone, reset_queue, reset_list))
    LIST_REMOVE(reset_queue, zone, reset_list);

  free(zone);
  vmerr = vmOK;
}


Hometown * create_hometown(home_vnum vnum) {
  Hometown *home, *curr;

  if (vnum < 1) {
    log(logError, 0, "Couldn't create hometown: invalid number (%d).", vnum);
    vmerr = vmErrInvalidData;
    return (NULL);
  }

  SLIST_FOR_REVERSE(hometowns, curr) {
    if (curr->vnum == vnum) {
      log(logError, 0, "Couldn't create hometown #%d: already exists.", vnum);
      vmerr = vmErrAlreadySet;
      return (NULL);
    }
    if (curr->vnum < vnum)
      break;
  }

  CREATE(home, Hometown, 1);
  hometown_byte_count += sizeof(Hometown);

  INIT_SLIST_LINK(home);
  home->vnum = vnum;

  if (curr)
    SLIST_APP_AFTER(hometowns, home, curr);
  else
    SLIST_INSERT(hometowns, home);

  return (home);
}


void destroy_hometown(Hometown *home) {
  if (home->name)
    free(home->name);
  if (home->desc)
    free(home->desc);

  SLIST_REMOVE(hometowns, home);

  free(home);
  vmerr = vmOK;
}


Zone * get_zone_by_vnum(zone_vnum vnum) {
  Zone *zone;

  LIST_FOR(zones, zone, zone_list)
    if (zone->vnum == vnum)
      break;

  return (zone);
}


Hometown * get_home_by_vnum(home_vnum vnum) {
  Hometown *home;

  SLIST_FOR(hometowns, home)
    if (home->vnum == vnum)
      break;

  return (home);
}


Hometown * find_hometown(home_vnum vnum) {
  Hometown *home, *def_home = NULL;

  SLIST_FOR(hometowns, home) {
    if (home->vnum == vnum)
      break;
    else if (home->vnum == 1 || def_home == NULL)
      def_home = home;
  }

  return (home ? home : def_home);
}


int zone_is_empty(Zone *zone) {
  Descriptor *i;

  SLIST_FOR(descriptor_list, i) {
    if (STATE(i) != CON_PLAYING)
      continue;
    if (GET_LEVEL(i->character) >= LVL_IMMORT)
      continue;
    if (IN_ROOM(i->character) == NULL)
      continue;
    if (IN_ROOM(i->character)->zone != zone)
      continue;

    return (false);
  }

  return (true);
}


/* ************************************************************************** *
 * ZONE LOADING
 * ************************************************************************** */

vmReturn load_zone(const char *fname) {
  char line[READ_SIZ], *ptr;
  int errors = 0, val[5], r, ln = 0;
  FILE *db = NULL;
  Zone *zone = NULL;
  ZoneCmd *zcmd;

  /* open file and find filename */
  if ((db = fopen(fname, "r")) == NULL) {
    log(logError, 0, "Couldn't open '%s': %s", fname, strerror(errno));
    goto err;
  }

  if ((ptr = strrchr(fname, '/')))
    fname = ptr+1;

  /* read zone vnum */
  if (getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl) == 0)
    goto err_noheader;

  if (sscanf(line, "#%d", &val[0]) != 1)
    goto err_format;

  /* read zone name */
  if (getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl) == 0)
    goto err_noheader;

  if ((ptr = strchr(line, '~')) != NULL)
    *ptr = '\0';

  ptr = strdup(line);

  /* read zone parameters */
  if (getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl) == 0)
    goto err_noheader;

  if ((r = sscanf(line, " %d %d %d %s ", &val[1], &val[2], &val[3], buf)) < 3)
    goto err_format;

  /* create zone */
  if ((zone = create_zone(val[0], val[0] * 100, val[1])) == NULL)
    goto err_create;

  zone_byte_count += strlen(ptr) + 1;
  zone->name = ptr;
  zone->lifespan = val[2];
  zone->reset_mode = val[3];
  if (r == 4)
    zone->flags = asciiflag_conv(buf);
  else
    zone->flags = 0;

  /* some sanity checking */
  if (zone->reset_mode < ZRESET_NONE || zone->reset_mode > ZRESET_ALWAYS) {
    log(logError, 0, "%s: Invalid reset mode (%d).",
	fname, zone->reset_mode);
    goto err;
  }


read_next_command:

  /* read zone commands */
  while (getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl)) {
    ptr = line;
    skip_spaces(&ptr);

    if (*ptr == '\0')
      continue;

    if (*ptr == '$')
      break;

    if (!strchr(valid_zone_cmds, *ptr)) {
      log(logError, 0, "%s:%d: unsupported command '%c'", fname, ln, *ptr);
      continue;
    }

#if SERVER
    if (*ptr == ZCMD_COMMENT)
      continue;
#endif

    CREATE(zcmd, ZoneCmd, 1);
    zone_byte_count += sizeof(ZoneCmd);

    INIT_SLIST_LINK(zcmd);
    SLIST_APPEND(zone->cmds, zcmd);

    zcmd->line = ln;
    zcmd->command = *ptr;
    next_word(&ptr);

    switch (zcmd->command) {
      case ZCMD_LOAD_MOB:
      case ZCMD_LOAD_OBJ:
      case ZCMD_GIVE_OBJ:
      case ZCMD_EQUIP_OBJ:
      case ZCMD_PUT_OBJ:
      case ZCMD_SET_DOOR:
      case ZCMD_REMOVE_OBJ:
	/* indent (formally if_flag) */
	if (*ptr == '\0')
	  goto err_missing_arg;
	zcmd->indent = atoi(ptr) ? 1 : 0;
	next_word(&ptr);

	/* first argument */
	if (*ptr == '\0')
	  goto err_missing_arg;
	zcmd->arg[0].num = atoi(ptr);
	next_word(&ptr);

	/* second argument */
	if (*ptr == '\0')
	  goto err_missing_arg;
	zcmd->arg[1].num = atoi(ptr);
	next_word(&ptr);

      default:
	break;
    }

    switch (zcmd->command) {
      case ZCMD_LOAD_MOB:
      case ZCMD_LOAD_OBJ:
      case ZCMD_EQUIP_OBJ:
      case ZCMD_PUT_OBJ:
      case ZCMD_SET_DOOR:
	/* third argument */
	if (*ptr == '\0')
	  goto err_missing_arg;
	zcmd->arg[2].num = atoi(ptr);
	next_word(&ptr);

      default:
	break;
    }

#if BUILDER
    if (*ptr != '\0') {
      zcmd->comment = strdup(ptr);
      zone_byte_count += strlen(ptr) + 1;
    }
#endif

    if (zcmd->command == ZCMD_END)
      break;
  }

  zone_load_count++;
  fclose(db);
  return (errors ? vmError : vmOK);

err_noheader:
  log(logError, 0, "%s:%d: Missing zone header.", fname, ln);
  goto err;

err_create:
  log(logError, 0, "%s:%d: Error creationg zone.", fname, ln);
  goto err;

err_format:
  log(logError, 0, "%s:%d: Format error.", fname, ln);
  goto err;

err_missing_arg:
  errors++;
  log(logError, 0, "%s:%d: Missing argument.", fname, ln);

  if (scheck)
    goto read_next_command;	/* Keep going!! */

  goto err;

err:
  if (zone)
    destroy_zone(zone);

  if (db)
    fclose(db);

  return (vmError);
}


#define TRANSL_ROOM(argn) \
  errors += err[argn] = \
  (cmd->arg[argn].room = get_room_by_vnum(cmd->arg[argn].num)) == NULL
#define TRANSL_MOB(argn) \
  errors += err[argn] = \
  (cmd->arg[argn].mob = get_mob_by_vnum(cmd->arg[argn].num)) == NULL
#define TRANSL_OBJ(argn) \
  errors += err[argn] = \
  (cmd->arg[argn].obj = get_obj_by_vnum(cmd->arg[argn].num)) == NULL

void translate_zone_table(void) {
  int i, errors, err[ZCMD_ARGS], old[ZCMD_ARGS];
  Zone *zone;
  ZoneCmd *cmd;
  char buf[128];

  LIST_FOR(zones, zone, zone_list)
    SLIST_FOR(zone->cmds, cmd) {
      if (cmd->resolved)
	continue;

      errors = 0;

      for (i = 0; i < ZCMD_ARGS; i++) {
	old[i] = cmd->arg[i].num;
	err[i] = 0;
      }

      switch (cmd->command) {
	case ZCMD_LOAD_MOB:
	  TRANSL_MOB(0);
	  TRANSL_ROOM(2);
	  break;
	case ZCMD_LOAD_OBJ:
	  TRANSL_OBJ(0);
	  TRANSL_ROOM(2);
	  break;
	case ZCMD_GIVE_OBJ:
	  TRANSL_OBJ(0);
	  break;
	case ZCMD_EQUIP_OBJ:
	  if (cmd->arg[2].num < 0 || cmd->arg[2].num >= NUM_WEARS) {
	    sprintf(buf, "Invalid equipment pos number %d.", old[i]);
	    log_zone_error(zone, cmd, buf);
	    cmd->disabled = true;
	    continue;
	  }
	  TRANSL_OBJ(0);
	  break;
	case ZCMD_PUT_OBJ:
	  TRANSL_OBJ(0);
	  TRANSL_OBJ(2);
	  break;
	case ZCMD_SET_DOOR:
	  TRANSL_ROOM(0);
	  break;
	case ZCMD_REMOVE_OBJ:
	  TRANSL_ROOM(0);
	  TRANSL_OBJ(1);
	  break;
	default:
	  break;
      }

      if (errors) {
	for (i = 0; i < ZCMD_ARGS; i++) {
	  cmd->arg[i].num = old[i];
	  if (!mini_mud && err[i]) {
	    sprintf(buf, "Invalid vnum %d, on argument %d.", old[i], i);
	    log_zone_error(zone, cmd, buf);
	  }
	}
	cmd->disabled = true;
	continue;
      }

      cmd->resolved = true;
    }
}

void untranslate_zcmd(ZoneCmd *cmd) {
  if (!cmd->resolved)
    return;

  switch (cmd->command) {
    case ZCMD_LOAD_MOB:
      cmd->arg[0].num = cmd->arg[0].mob ? cmd->arg[0].mob->vnum : NOBODY;
      cmd->arg[2].num = cmd->arg[2].room ? cmd->arg[2].room->vnum : NOWHERE;
      break;
    case ZCMD_LOAD_OBJ:
      cmd->arg[0].num = cmd->arg[0].obj ? cmd->arg[0].obj->vnum : NOTHING;
      cmd->arg[2].num = cmd->arg[2].room ? cmd->arg[2].room->vnum : NOWHERE;
      break;
    case ZCMD_GIVE_OBJ:
    case ZCMD_EQUIP_OBJ:
      cmd->arg[0].num = cmd->arg[0].obj ? cmd->arg[0].obj->vnum : NOTHING;
      break;
    case ZCMD_PUT_OBJ:
      cmd->arg[0].num = cmd->arg[0].obj ? cmd->arg[0].obj->vnum : NOTHING;
      cmd->arg[2].num = cmd->arg[2].obj ? cmd->arg[2].obj->vnum : NOTHING;
      break;
    case ZCMD_SET_DOOR:
      cmd->arg[0].num = cmd->arg[0].room ? cmd->arg[0].room->vnum : NOWHERE;
      break;
    case ZCMD_REMOVE_OBJ:
      cmd->arg[0].num = cmd->arg[0].room ? cmd->arg[0].room->vnum : NOWHERE;
      cmd->arg[1].num = cmd->arg[1].obj ? cmd->arg[1].obj->vnum : NOTHING;
      break;
    default:
      break;
  }

  cmd->resolved = false;
}


/* ************************************************************************** *
 * ZONE RESETING
 * ************************************************************************** */

#define ZONE_ERROR(message)  { log_zone_error(zone, zcmd, message); last_cmd = 0; }
void reset_zone(Zone *zone) {
  int last_cmd = 0;
  Character *mob = NULL;
  Object *obj, *obj_to;

  ZoneCmd *zcmd;

  update_soft_obj_counters();

  SLIST_FOR(zone->cmds, zcmd) {
    if (zcmd->command == ZCMD_END)
      break;

    if (zcmd->disabled || !zcmd->resolved)
      continue;

    if (zcmd->indent && !last_cmd)
      continue;

    last_cmd = 0;

    switch (zcmd->command) {
      case ZCMD_LOAD_MOB:
	if (zcmd->arg[0].mob->load_count >= zcmd->arg[1].num)
	  break;

	mob = create_mobile(zcmd->arg[0].mob);
	char_to_room(mob, zcmd->arg[2].room);
	last_cmd = 1;
	break;

      case ZCMD_LOAD_OBJ:
	if (zcmd->arg[0].obj->soft_count >= zcmd->arg[1].num)
	  break;

	obj = create_object(zcmd->arg[0].obj);
	obj_to_room(obj, zcmd->arg[2].room);
	last_cmd = 1;
	break;

      case ZCMD_PUT_OBJ:
	if (!(obj_to = get_obj_proto(zcmd->arg[2].obj))) {
	  ZONE_ERROR("target obj not found, command disabled");
	  zcmd->disabled = true;
	  break;
	}
	if (zcmd->arg[0].obj->soft_count >= zcmd->arg[1].num)
	  break;

	obj = create_object(zcmd->arg[0].obj);
	obj_to_obj(obj, obj_to);
	last_cmd = 1;
	break;

      case ZCMD_GIVE_OBJ:
	if (!mob) {
	  ZONE_ERROR("attempt to give obj to non-existant mob, command disabled");
	  zcmd->disabled = true;
	  break;
	}
	if (zcmd->arg[0].obj->soft_count >= zcmd->arg[1].num)
	  break;

	obj = create_object(zcmd->arg[0].obj);
	obj_to_char(obj, mob);
	last_cmd = 1;
	break;

      case ZCMD_EQUIP_OBJ:
	if (!mob) {
	  ZONE_ERROR("trying to equip non-existant mob, command disabled");
	  zcmd->disabled = true;
	  break;
	}
	if (zcmd->arg[0].obj->soft_count >= zcmd->arg[1].num)
	  break;

	obj = create_object(zcmd->arg[0].obj);
	equip_char(mob, obj, zcmd->arg[2].num, FALSE);
	last_cmd = 1;
	break;

      case ZCMD_REMOVE_OBJ:
	if ((obj = get_obj_in_list_proto(zcmd->arg[1].obj, &zcmd->arg[0].room->contents)) != NULL)
	  destroy_object(obj);
	last_cmd = 1;
	break;

      case ZCMD_SET_DOOR:
	if (zcmd->arg[1].num < 0 || zcmd->arg[1].num >= NUM_OF_DIRS ||
	    (zcmd->arg[0].room->exit[zcmd->arg[1].num] == NULL)) {
	  ZONE_ERROR("door does not exist, command disabled");
	  zcmd->disabled = true;
	  break;
	}

	switch (zcmd->arg[2].num) {
	  case 0:
	    REMOVE_BIT(zcmd->arg[0].room->exit[zcmd->arg[1].num]->flags, EX_LOCKED);
	    REMOVE_BIT(zcmd->arg[0].room->exit[zcmd->arg[1].num]->flags, EX_CLOSED);
	    break;
	  case 1:
	    SET_BIT(zcmd->arg[0].room->exit[zcmd->arg[1].num]->flags, EX_CLOSED);
	    REMOVE_BIT(zcmd->arg[0].room->exit[zcmd->arg[1].num]->flags, EX_LOCKED);
	    break;
	  case 2:
	    SET_BIT(zcmd->arg[0].room->exit[zcmd->arg[1].num]->flags, EX_LOCKED);
	    SET_BIT(zcmd->arg[0].room->exit[zcmd->arg[1].num]->flags, EX_CLOSED);
	    break;
	}
	last_cmd = 1;
	break;

      default:
	ZONE_ERROR("unknown cmd in reset table; cmd disabled");
	zcmd->disabled = true;
	break;
    }
  }

  zone->age = 0;
}


void zone_update(void) {
  static int timer = 0;

  Zone *zone;

  if (((++timer * PULSE_ZONE) / PASSES_PER_SEC) >= 60) {
    /*
     * NOT accurate unless PULSE_ZONE is a multiple of PASSES_PER_SEC or a
     * factor of 60
     */

    timer = 0;

    /* since one minute has passed, increment zone ages */
    LIST_FOR(zones, zone, zone_list) {
      if (zone->reset_mode == ZRESET_NONE)
	continue;

      if (zone->age < zone->lifespan)
	zone->age++;

      if (zone->age >= zone->lifespan && zone->age < ZO_DEAD) {
	LIST_APPEND(reset_queue, zone, reset_list);
	zone->age = ZO_DEAD;
      }
    }
  }

  /* dequeue zones (if possible) and reset */
  /* this code is executed every 10 seconds (i.e. PULSE_ZONE) */
  LIST_FOR(reset_queue, zone, reset_list) {
    if (zone->reset_mode == 2 || zone_is_empty(zone)) {
      reset_zone(zone);
      log(logCmp, LVL_DEMIGOD, "Auto zone reset: #%d: %s", zone->vnum, zone->name);
      LIST_REMOVE(reset_queue, zone, reset_list);
      break;
    }
  }
}


/* ************************************************************************** *
 * HOMETOWN LOADING
 * ************************************************************************** */

vmReturn load_hometown(const char *fname) {
  char line[READ_SIZ], *ptr;
  int val[5], ln = 0;
  FILE *db;
  Hometown *home = NULL;

  /* open file and find filename */
  if ((db = fopen(fname, "r")) == NULL) {
    log(logError, 0, "Couldn't open '%s': %s", fname, strerror(errno));
    goto err;
  }

  if ((ptr = strrchr(fname, '/')))
    fname = ptr+1;

  /* read hometown vnum */
  if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
    goto err_eof;

  if (sscanf(line, "#%d", &val[0]) != 1)
    goto err_format;

  /* create hometown */
  if ((home = create_hometown(val[0])) == NULL)
    goto err_create;

  /* read name and description */
  if (!getstring_l(db, &ln, &home->name, &hometown_byte_count))
    goto err_eof;

  if (!getstring_l(db, &ln, &home->desc, &hometown_byte_count))
    goto err_eof;

  /* read room data */
  if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
    goto err_eof;

  if (sscanf(line, " %d %d %d ", &val[0], &val[1], &val[2]) != 3)
    goto err;

  if ((home->start = get_room_by_vnum(val[0])) == NULL) {
    log(logError, 0, "%s: start room #%d does not exist.", fname, val[0]);
    goto err;
  }
  if ((home->donation = get_room_by_vnum(val[1])) == NULL) {
    log(logWarn, 0, "%s: donation room #%d does not exist.", fname, val[1]);
    home->donation = home->start;
  }
  if ((home->ressurect = get_room_by_vnum(val[2])) == NULL) {
    log(logWarn, 0, "%s: ressurect room #%d does not exist.", fname, val[2]);
    home->ressurect = home->start;
  }

  hometown_load_count++;
  fclose(db);
  return (vmOK);

err_eof:
  log(logError, 0, "%s:%d: Premature end-of-file.", fname, ln);
  goto err;

err_create:
  log(logError, 0, "%s:%d: Error creating hometown.", fname, ln);
  goto err;

err_format:
  log(logError, 0, "%s:%d: Format error.", fname, ln);
  goto err;

err:
  if (home)
    destroy_hometown(home);

  fclose(db);
  return (vmError);
}
