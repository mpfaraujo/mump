/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: mob-proto.c
 *  Usage: Functions for mobile prototype manipulation
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define MOB_PROTO_C

#include "common.h"
#include "zone.h"
#include "mobile.h"
#include "handler.h"
#include "db.h"


/* Global constants _________________________________________________________ */
const char *action_bits[] = {
  "SPEC",
  "SENTINEL",
  "SCAVENGER",
  "(unused)",
  "AWARE",
  "AGGR",
  "STAY-ZONE",
  "WIMPY",
  "AGGR_EVIL",
  "AGGR_GOOD",
  "AGGR_NEUTRAL",
  "MEMORY",
  "HELPER",
  "NOCHARM",
  "NOSUMMN",
  "NOSLEEP",
  "NOBASH",
  "NOBLIND",
  "MOUNTABLE",
  "CAN-FLY",
  "INTELLIG",
  "NOKILL",
  NULL
};


/* Local global variables ___________________________________________________ */
int mobproto_load_count = 0;		/* mobile prototype load count	 */
size_t mobproto_byte_count = 0;		/* number of bytes used		 */


/* Functions ________________________________________________________________ */

/* ************************************************************************** *
 * GENERAL MOBPROTO UTILITY
 * ************************************************************************** */

MobProto * create_mobproto(mob_vnum vnum) {
  MobProto *proto, *curr;
  Zone *zone;

  LIST_FOR_REVERSE(zones, zone, zone_list)
    if (vnum >= zone->bot && vnum <= zone->top)
      break;

  if (!zone) {
    log(logError, 0, "Couldn't create mobproto #%d: no zone domain.", vnum);
    vmerr = vmErrNotFound;
    return (NULL);
  }

  LIST_FOR_REVERSE(zone->mobs, curr, in_zone) {
    if (curr->vnum == vnum) {
      log(logError, 0, "Couldn't create mobproto #%d: already exists.", vnum);
      vmerr = vmErrAlreadySet;
      return (NULL);
    }
    if (curr->vnum < vnum)
      break;
  }

  CREATE(proto, MobProto, 1);
  mobproto_byte_count += sizeof(MobProto);

  INIT_LIST_LINK(proto, in_zone);
  proto->zone = zone;
  proto->vnum = vnum;
  proto->load_count = 0;

  if (curr)
    LIST_APP_AFTER(zone->mobs, proto, curr, in_zone);
  else
    LIST_INSERT(zone->mobs, proto, in_zone);

  vmerr = vmOK;
  return (proto);
}


void destroy_mobproto(MobProto *proto) {
  Zone *zone;
  ZoneCmd *zcmd;
  Character *tch;

  /* find and clear references to this prototype */
  LIST_FOR(zones, zone, zone_list)
    SLIST_FOR(zone->cmds, zcmd)
      if (zcmd->command == ZCMD_LOAD_MOB && zcmd->arg[0].mob == proto)
	untranslate_zcmd(zcmd);

  LIST_FOR(character_list, tch, l_global)
    if (IS_MOB(tch) && GET_MOB_PROTO(tch) == proto) {
      if (GET_KEYWORD(tch) && GET_KEYWORD(tch) == proto->keyword)
	GET_KEYWORD(tch) = strdup(proto->keyword);
      if (GET_NAME(tch) && GET_NAME(tch) == proto->name)
	GET_NAME(tch) = strdup(proto->name);
      if (GET_DESCR(tch) && GET_DESCR(tch) == proto->long_descr)
	GET_DESCR(tch) = strdup(proto->long_descr);
      if (MOBILE(tch)->room_descr && MOBILE(tch)->room_descr == proto->room_descr)
	MOBILE(tch)->room_descr = strdup(proto->room_descr);

      GET_MOB_PROTO(tch) = NULL;
    }

  /* remove it from zone mobproto list */
  LIST_REMOVE(proto->zone->mobs, proto, in_zone);

  /* erase prototype data */
  if (proto->keyword)
    free(proto->keyword);
  if (proto->name)
    free(proto->name);
  if (proto->room_descr)
    free(proto->room_descr);
  if (proto->long_descr)
    free(proto->long_descr);

  free(proto);
  vmerr = vmOK;
}


MobProto * get_mob_by_vnum(mob_vnum vnum) {
  Zone *zone;
  MobProto *proto;

  LIST_FOR(zones, zone, zone_list)
    if (vnum >= zone->bot && vnum <= zone->top)
      LIST_FOR(zone->mobs, proto, in_zone)
	if (proto->vnum == vnum)
	  return (proto);

  return (NULL);
}


/* ************************************************************************** *
 * MOBILE PROTOTYPE LOADING FUNCTIONS
 * ************************************************************************** */

vmReturn load_mobiles(const char *fname) {
  char line[READ_SIZ], flags[READ_SIZ], affs[READ_SIZ];
  char *ptr, *ptr1, letter;
  int errors = 0, val[10], r, ln = 0;
  FILE *db;

  MobProto *proto = NULL;


  int parse_simple(void) {
    proto->type = MOB_SIMPLE;

    proto->abils.str = 11;
    proto->abils.intel = 11;
    proto->abils.wis = 11;
    proto->abils.dex = 11;
    proto->abils.con = 11;
    proto->abils.cha = 11;

    if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
      goto err_eof;

    if (sscanf(line, " %d %d %d %dd%d+%d %dd%d+%d ", &val[0], &val[1], &val[2],
	       &val[3], &val[4], &val[5], &val[6], &val[7], &val[8]) != 9)
      goto err_format;

    proto->level = val[0];
    proto->thaco = val[1];
    proto->armor = 10 * val[2];
    proto->hp = DICE(val[3], val[4], val[5]);
    proto->bhd = DICE(val[6], val[7], val[8]);

    if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
      goto err_eof;

    if (sscanf(line, " %d %d ", &val[0], &val[1]) != 2)
      goto err_format;

    proto->gold = val[0];
    proto->exp = val[1];

    if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
      goto err_eof;

    if (sscanf(line, " %d %d %d ", &val[0], &val[1], &val[2]) != 3)
      goto err_format;

    proto->pos_load = val[0] + 1;		/* +1 for compatibility */
    proto->pos_default = val[1] + 1;		/* +1 for compatibility */
    proto->sex = val[2];

    return (true);

  err_eof:
    log(logError, 0, "%s:%d: Premature end-of-file.", fname, ln);
    fclose(db);
    db = NULL;
    goto err;

  err_format:
    log(logError, 0, "%s:%d: Mob #%d: Format error.", fname, ln, proto->vnum);
    goto err;

  err:
    return (false);
  }


  int parse_enhanced(void) {
    proto->type = MOB_ENHANCED;

    while (true) {
      if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
	goto err_eof;

      if (!strcmp(line, "E"))
	break;

      if ((ptr = strchr(line, ':')) == NULL)
	goto err_format;

      *(ptr++) = '\0';
      while (isspace(*ptr))
	ptr++;

      if (!*ptr)
	goto err_format;

      val[0] = atoi(ptr);

      if (!strcasecmp(line, "BareHandAttack"))
	proto->attack_type = RANGE(val[0], 0, 14);
      else if (!strcasecmp(line, "Str"))
	proto->abils.str = RANGE(val[0], 3, 25);
      else if (!strcasecmp(line, "StrAdd"))
	proto->abils.str_add = RANGE(val[0], 0, 100);
      else if (!strcasecmp(line, "Int"))
	proto->abils.intel = RANGE(val[0], 3, 25);
      else if (!strcasecmp(line, "Wis"))
	proto->abils.wis = RANGE(val[0], 3, 25);
      else if (!strcasecmp(line, "Dex"))
	proto->abils.dex = RANGE(val[0], 3, 25);
      else if (!strcasecmp(line, "Con"))
	proto->abils.con = RANGE(val[0], 3, 25);
      else if (!strcasecmp(line, "Cha"))
	proto->abils.cha = RANGE(val[0], 3, 25);
      else
	log(logWarn, 0, "%s:%d: Mob #%d: Unsupported espec '%s'.",
	    fname, ln, proto->vnum, line);
    }

    return (true);

  err_eof:
    log(logError, 0, "%s:%d: Premature end-of-file.", fname, ln);
    fclose(db);
    db = NULL;
    goto err;

  err_format:
    log(logError, 0, "%s:%d: Mob #%d: Format error.", fname, ln, proto->vnum);
    goto err;

  err:
    return (false);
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

  /* read mobiles */
  while (true) {

    /* read mob vnum and create mobile */
    if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
      goto err_eof;

    if (*line == '$')
      break;

    if (*line != '#')
      continue;

    if (sscanf(line, "#%d", &val[0]) != 1)
      goto err_format;

    if (!(proto = create_mobproto(val[0])))
      goto err_create;

    /* read text data */
    if (!getstring_l(db, &ln, &proto->keyword, &mobproto_byte_count))
      goto err_eof;

    transl_name(proto->keyword);

    /* check for redundant keywords if syntax checking */
    if (scheck && check_dbl_names(proto->keyword))
      log(logWarn, 0, "%s:%d: Mob #%d: redundant keywords.",
	  fname, ln, proto->vnum);

    if (!getstring_l(db, &ln, &proto->name, &mobproto_byte_count))
      goto err_eof;
    if (!getstring_l(db, &ln, &proto->room_descr, &mobproto_byte_count))
      goto err_eof;
    if (!getstring_l(db, &ln, &proto->long_descr, &mobproto_byte_count))
      goto err_eof;

    /* lowercase articles */
    if ((ptr = proto->name) && *ptr) {
      ptr1 = firstname(ptr);
      if (!strcasecmp(ptr1, "a") || !strcasecmp(ptr1, "o"))
	*ptr = LOWER(*ptr);
    }

    /* read numeric data */
    if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
      goto err_eof;

    if ((r = sscanf(line, " %s %s %d %c ", flags, affs, &val[0], &letter)) < 4)
      goto err_format;

    proto->flags = asciiflag_conv(flags);
    if (!bitv_conv(affs, proto->affect_bits, AFF_BITVECTOR_SZ)) {
      log(logError, 0, "%s:%d: Mob #%d: Invalid affect bitvector.",
	  fname, ln, proto->vnum);
      goto err;
    }

    proto->align = val[0];

#if 0
    /* AGGR_TO_ALIGN is ignored if the mob is AGGRESSIVE. */
    if (IS_SET(proto->flags, MOB_AGGRESSIVE) &&
	IS_SET(proto->flags, MOB_AGGR_GOOD | MOB_AGGR_EVIL | MOB_AGGR_NEUTRAL))
      log(logWarn, 0, "%s:%d: Mob #%d: Both aggressive and Aggressive_to_Alignment.",
	  fname, ln, proto->vnum);
#endif

    switch (UPPER(letter)) {
      case 'S':
	if (!parse_simple())
	  goto err;
	break;

      case 'E':
	if (!parse_simple())
	  goto err;
	if (!parse_enhanced())
	  goto err;
	break;

      default:
	log(logError, 0, "%s:%d: Mob #%d: Unsupported mob type '%c'.",
	    fname, ln, proto->vnum, letter);
	goto err;
    }

    mobproto_load_count++;
    proto = NULL;
  }

  fclose(db);
  return (errors ? vmError : vmOK);

err_eof:
  log(logError, 0, "%s:%d: Premature end-of-file.", fname, ln);
  fclose(db);
  db = NULL;
  goto err;

err_create:
  log(logError, 0, "%s:%d: Error creating mobile prototype.", fname, ln);
  goto err;

err_format:
  if (proto)
    log(logError, 0, "%s:%d: Mob #%d: Format error.", fname, ln, proto->vnum);
  else
    log(logError, 0, "%s:%d: Format error.", fname, ln);
  goto err;

err:
  errors++;

  if (proto)
    destroy_mobproto(proto);

  if (db && scheck)		/* Keep going!! */
    goto read_next_entry;

  if (db)
    fclose(db);

  return (vmError);
}
