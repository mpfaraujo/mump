/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: obj-proto.c
 *  Usage: Functions for object prototype manipulation
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define OBJ_PROTO_C

#include "common.h"
#include "character.h"
#include "player.h"
#include "zone.h"
#include "object.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
#include "constants.h"


/* Global constants _________________________________________________________ */
const char *item_types[] = {
  "UNDEFINED",
  "LIGHT",
  "SCROLL",
  "WAND",
  "STAFF",
  "WEAPON",
  "FIREWEAPON",
  "MISSILE",
  "TREASURE",
  "ARMOR",
  "POTION",
  "WORN",
  "OTHER",
  "TRASH",
  "TRAP",
  "CONTAINER",
  "NOTE",
  "LIQCONTAINER",
  "KEY",
  "FOOD",
  "MONEY",
  "PEN",
  "BOAT",
  "FOUNTAIN",
  "WINGS",
  "CORPSE",
  "PORTAL",
  "MAGICBOOK",
  NULL
};

const char *wear_bits[] = {
  "TAKE",
  "FINGER",
  "NECK",
  "BODY",
  "HEAD",
  "LEGS",
  "FEET",
  "HANDS",
  "ARMS",
  "SHIELD",
  "ABOUT",
  "WAIST",
  "WRIST",
  "WIELD",
  "HOLD",
  "WINGS",
  "EAR",
  "FACE",
  "NOSE",
  NULL
};

const char *extra_bits[] = {
  "GLOW",
  "HUM",
  "NORENT",
  "NODONATE",
  "NOINVIS",
  "INVISIBLE",
  "MAGIC",
  "NODROP",
  "BLESS",
  "ANTI-GOOD",
  "ANTI-EVIL",
  "ANTI-NEUTRAL",
  "ANTI-MAGE",
  "ANTI-CLERIC",
  "ANTI-THIEF",
  "ANTI-WARRIOR",
  "NOSELL",
  "TWOHANDS",
  "POISONED",
  "ANTI-DRUID",
  NULL
};

const char *container_bits[] = {
  "CLOSEABLE",
  "PICKPROOF",
  "CLOSED",
  "LOCKED",
  NULL
};


/* Local global variables ___________________________________________________ */
int objproto_load_count = 0;		/* object prototype load count	 */
size_t objproto_byte_count = 0;		/* number of bytes used		 */


/* Local function prototypes ________________________________________________ */
static int check_object(ObjProto *, const char *, int);


/* Functions ________________________________________________________________ */

/* ************************************************************************** *
 * GENERAL OBJPROTO UTILITY
 * ************************************************************************** */

ObjProto * create_objproto(obj_vnum vnum) {
  ObjProto *proto, *curr;
  Zone *zone;

  LIST_FOR_REVERSE(zones, zone, zone_list)
    if (vnum >= zone->bot && vnum <= zone->top)
      break;

  if (!zone) {
    log(logError, 0, "Couldn't create objproto #%d: no zone domain.", vnum);
    vmerr = vmErrNotFound;
    return (NULL);
  }

  LIST_FOR_REVERSE(zone->objs, curr, in_zone) {
    if (curr->vnum == vnum) {
      log(logError, 0, "Couldn't create objproto #%d: already exists.", vnum);
      vmerr = vmErrAlreadySet;
      return (NULL);
    }
    if (curr->vnum < vnum)
      break;
  }

  CREATE(proto, ObjProto, 1);
  objproto_byte_count += sizeof(ObjProto);

  INIT_LIST_LINK(proto, in_zone);
  proto->zone = zone;
  proto->vnum = vnum;
  proto->load_count = 0;
  proto->soft_count = 0;

  if (curr)
    LIST_APP_AFTER(zone->objs, proto, curr, in_zone);
  else
    LIST_INSERT(zone->objs, proto, in_zone);

  vmerr = vmOK;
  return (proto);
}


void destroy_objproto(ObjProto *proto) {
  ExDesc *descr;
  Zone *zone;
  ZoneCmd *zcmd;
  Object *obj;

  /* find and clear references to this prototype */
  LIST_FOR(zones, zone, zone_list)
    SLIST_FOR(zone->cmds, zcmd)
      if (((zcmd->command == ZCMD_LOAD_OBJ || zcmd->command == ZCMD_GIVE_OBJ
	    || zcmd->command == ZCMD_EQUIP_OBJ || zcmd->command == ZCMD_PUT_OBJ)
	   && zcmd->arg[0].obj == proto)
	  || (zcmd->command == ZCMD_REMOVE_OBJ && zcmd->arg[1].obj == proto))
	untranslate_zcmd(zcmd);

  LIST_FOR(object_list, obj, l_global)
    if (GET_OBJ_PROTO(obj) && GET_OBJ_PROTO(obj) == proto) {
      if (GET_OBJ_KEYWORD(obj) && GET_OBJ_KEYWORD(obj) == proto->data.keyword)
	GET_OBJ_KEYWORD(obj) = strdup(proto->data.keyword);
      if (GET_OBJ_NAME(obj) && GET_OBJ_NAME(obj) == proto->data.name)
	GET_OBJ_NAME(obj) = strdup(proto->data.name);
      if (GET_OBJ_ROOM_DESCR(obj) && GET_OBJ_ROOM_DESCR(obj) == proto->data.room_descr)
	GET_OBJ_ROOM_DESCR(obj) = strdup(proto->data.room_descr);
      if (GET_OBJ_ACT_DESCR(obj) && GET_OBJ_ACT_DESCR(obj) == proto->data.act_descr)
	GET_OBJ_ACT_DESCR(obj) = strdup(proto->data.act_descr);

      /*
       * Extra descriptions from the prototype are lost.
       */
      if (GET_OBJ_EX_DESCR(obj)) {
	if (GET_OBJ_EX_DESCR(obj) == proto->data.extra_descr)
	  GET_OBJ_EX_DESCR(obj) = NULL;
	else
	  for (descr = GET_OBJ_EX_DESCR(obj); descr && descr->next; descr = descr->next)
	    if (descr->next == proto->data.extra_descr)
	      descr->next = NULL;
      }

      GET_OBJ_PROTO(obj) = NULL;
    }

  /* remove it from zone mobproto list */
  LIST_REMOVE(proto->zone->objs, proto, in_zone);

  /* erase prototype data */
  if (proto->data.keyword)
    free(proto->data.keyword);
  if (proto->data.name)
    free(proto->data.name);
  if (proto->data.room_descr)
    free(proto->data.room_descr);
  if (proto->data.act_descr)
    free(proto->data.act_descr);
  while ((descr = proto->data.extra_descr)) {
    if (descr->keyword)
      free(descr->keyword);
    if (descr->description)
      free(descr->description);
    proto->data.extra_descr = descr->next;
    free(descr);
  }

  free(proto);
  vmerr = vmOK;
}


ObjProto * get_obj_by_vnum(obj_vnum vnum) {
  Zone *zone;
  ObjProto *proto;

  LIST_FOR(zones, zone, zone_list)
    if (vnum >= zone->bot && vnum <= zone->top)
      LIST_FOR(zone->objs, proto, in_zone)
	if (proto->vnum == vnum)
	  return (proto);

  return (NULL);
}


/* ************************************************************************** *
 * OBJECT PROTOTYPE LOADING FUNCTIONS
 * ************************************************************************** */

vmReturn load_objects(const char *fname) {
  char line[READ_SIZ], flags[READ_SIZ], wears[READ_SIZ], affs[READ_SIZ];
  char errors = 0, *ptr, *ptr1;
  int val[10], i, r, naffs;

  FILE *db;
  int objln, ln = 0;

  ObjProto *proto = NULL;


  int parse_exdesc(void) {
    ExDesc *desc;

    CREATE(desc, ExDesc, 1);
    if (!getstring_l(db, &ln, &desc->keyword, &objproto_byte_count))
      goto err_eof;

    transl_name(desc->keyword);
    if (scheck && check_dbl_names(desc->keyword))
      log(logWarn, 0, "%s:%d: Obj #%d: redundant keywords.", fname, ln, proto->vnum);

    if (!getstring_l(db, &ln, &desc->description, &objproto_byte_count))
      goto err_eof;

    desc->next = proto->data.extra_descr;
    proto->data.extra_descr = desc;
    return (true);

  err_eof:
    log(logError, 0, "%s:%d: Premature end-of-file.", fname, ln);
    fclose(db);
    db = NULL;
    return (false);
  }

  int parse_affect(void) {
    if (naffs >= MAX_OBJ_AFFECT) {
      log(logError, 0, "%s:%d: Obj #%d: Too many A fields (%d max).",
	  fname, ln, proto->vnum, MAX_OBJ_AFFECT);
      return (false);
    }

    if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl)) {
      log(logError, 0, "%s:%d: Premature end-of-file.", fname, ln);
      fclose(db);
      db = NULL;
      return (false);
    }

    if ((r = sscanf(line, " %d %d ", &val[0], &val[1])) < 2) {
      log(logError, 0, "%s:%d: Obj #%d: Format error.",
	  fname, ln, proto->vnum);
      return (false);
    }

    if (val[0] >= TOP_APPLY_NUM) {
      log(logError, 0, "%s:%d: Obj #%d: Invalid apply location %d.",
	  fname, ln, proto->vnum, val[0]);
      return (false);
    }

    proto->data.affect_fields[naffs].location = val[0];
    proto->data.affect_fields[naffs].modifier = val[1];
    naffs++;
    return (true);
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

  /* read objects */
  while (true) {

    /* read obj vnum and create object */
    if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
      goto err_eof;

    if (*line == '$')
      break;

    if (*line != '#')
      continue;

    objln = ln;

    if (sscanf(line, "#%d", &val[0]) != 1)
      goto err_format;

    if (!(proto = create_objproto(val[0])))
      goto err_create;

    /* read text data */
    if (!getstring_l(db, &ln, &proto->data.keyword, &objproto_byte_count))
      goto err_eof;

    transl_name(proto->data.keyword);

    /* check for redundant keywords if syntax checking */
    if (scheck && check_dbl_names(proto->data.keyword))
      log(logWarn, 0, "%s:%d: Obj #%d: redundant keywords.",
	  fname, ln, proto->vnum);

    /* read more text data */
    if (!getstring_l(db, &ln, &proto->data.name, &objproto_byte_count))
      goto err_eof;
    if (!getstring_l(db, &ln, &proto->data.room_descr, &objproto_byte_count))
      goto err_eof;
    if (!getstring_l(db, &ln, &proto->data.act_descr, &objproto_byte_count))
      goto err_eof;

    /* lowercase articles */
    if ((ptr = proto->data.name) && *ptr) {
      ptr1 = firstname(ptr);
      if (!strcasecmp(ptr1, "a") || !strcasecmp(ptr1, "o") ||
	  !strcasecmp(ptr1, "um") || !strcasecmp(ptr1, "uma"))
	*ptr = LOWER(*ptr);
    }

    /* read numeric data */
    if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
      goto err_eof;

    if ((r = sscanf(line, " %d %s %s %s ", &val[0], flags, wears, affs)) < 3)
      goto err_format;

    proto->data.type = val[0];
    proto->data.flags = asciiflag_conv(flags);
    proto->data.wear_flags = asciiflag_conv(wears);

    if (r >= 4)
      if (!bitv_conv(affs, proto->data.affect_bits, AFF_BITVECTOR_SZ)) {
	log(logError, 0, "%s:%d: Obj #%d: Invalid affect bitivector.",
	    fname, ln, proto->vnum);
	goto err;
      }

    if (proto->data.type >= NUM_ITEM_TYPES) {
      log(logError, 0, "%s:%d: Obj #%d: Invalid object type %d.",
	  fname, ln, proto->vnum, proto->data.type);
      goto err;
    }

    if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
      goto err_eof;

    if ((r = sscanf(line, " %d %d %d %d %d %d ",
		    &val[0], &val[1], &val[2], &val[3], &val[4], &val[5])) < 4)
      goto err_format;

    for (i = 0; i < r && i < OBJ_VALS; i++)
      proto->data.value[i] = val[i];

    if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
      goto err_eof;

    if ((r = sscanf(line, " %d %d %d %d ",
		    &val[0], &val[1], &val[2], &val[3])) < 3)
      goto err_format;

    proto->data.weight = val[0];
    proto->data.cost = val[1];
//  proto->data.rent = val[2];   /* deprecated */

    if (r >= 4)
      proto->data.level = val[3];


    /* check to make sure that weight of containers exceeds curr. quantity */
    if (proto->data.type == ITEM_DRINKCON || proto->data.type == ITEM_FOUNTAIN)
      if (proto->data.weight < proto->data.value[1])
	proto->data.weight = proto->data.value[1] + 5;

    /* extra descriptions and affect fields */
    for (i = 0; i < MAX_OBJ_AFFECT; i++) {
      proto->data.affect_fields[i].location = APPLY_NONE;
      proto->data.affect_fields[i].modifier = 0;
    }

    naffs = 0;

    while (proto) {
      fpos_t oldpos;
      int oldline;

      if (fgetpos(db, &oldpos))
	goto err_errno;

      oldline = ln;

      if (!getline_l(db, &ln, line, READ_SIZ, ig_empty | strip_nl))
	goto err_eof;

      switch (*line) {
	case 'E':
	  if (!parse_exdesc())
	    goto err;
	  break;

	case 'A':
	  if (!parse_affect())
	    goto err;
	  break;

	case '$':
	case '#':
	  if (fsetpos(db, &oldpos))
	    goto err_errno;
	  ln = oldline;
	  check_object(proto, fname, objln);
	  objproto_load_count++;
	  proto = NULL;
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
  log(logError, 0, "%s:%d: Error creating object prototype.", fname, ln);
  goto err;

err_format:
  if (proto)
    log(logError, 0, "%s:%d: Obj #%d: Format error.", fname, ln, proto->vnum);
  else
    log(logError, 0, "%s:%d: Format error.", fname, ln);
  goto err;

err_errno:
  log(logError, 0, "%s:%d: %s", fname, ln, strerror(errno));
  fclose(db);
  db = NULL;
  goto err;

err:
  errors++;

  if (proto)
    destroy_objproto(proto);

  if (db && scheck)		/* Keep going!! */
    goto read_next_entry;

  if (db)
    fclose(db);

  return (vmError);
}


static
int check_object(ObjProto *obj, const char *fname, int ln) {
  int errors = 0;

  __attribute__((format(printf, 1, 2)))
  void reg_error(const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);

    if (scheck == 2) {
      errors++;
      log(logError, 0, "%s:%d: Obj #%d: %s.", fname, ln, obj->vnum, buf);
    } else {
      if (!errors++)
        log(logError, 0, "%s:%d: Obj #%d:", fname, ln, obj->vnum);
      log(logError, 0, "   %s.", buf);
    }
  }

  void check_spell(int val) {
    int value = obj->data.value[val];
    const char *spellname;

    if (value == -1)		/* i.e.: no spell */
      return;

    /*
     * Check for negative spells, spells beyond the top define, and any
     * spell which is actually a skill.
     */
    if (value < 0 || value > TOP_SPELL_DEFINE ||
	(value > MAX_SPELLS && value <= MAX_SKILLS))
      reg_error("out of range spell #%d.", value);

    /* Now check for unnamed spells. */
    spellname = skill_name(value);

    if (spellname == unused_spellname || !strcasecmp("UNDEFINED", spellname))
      reg_error("undefined spell #%d", value);
  }

  void check_level(int val) {
    int value = obj->data.value[val];

    if (value < 0 || value > LVL_IMPL)
      reg_error("invalid spell level (%d)", value);
  }


  if (obj->data.level < 0 || obj->data.level > LVL_IMPL)
    reg_error("invalid level (%d)", obj->data.level);

  if (obj->data.cost < 0)
    reg_error("negative cost (%d)", obj->data.cost);

  if (obj->data.weight < 0)
    reg_error("negative weight (%d)", obj->data.weight);

  if (!checkbits(obj->data.flags, extra_bits))
    reg_error("unknown object flags");

  if (!checkbits(obj->data.wear_flags, wear_bits))
    reg_error("unknown wear flags");

  if (!checkbits_x(obj->data.affect_bits, AFF_BITVECTOR_SZ, affected_bits))
    reg_error("unknown affection flags");

  switch (obj->data.type) {
    case ITEM_DRINKCON:
    case ITEM_FOUNTAIN:
      if (checktype(obj->data.value[2], drinknames)) {
	const char *liqname = drinknames[obj->data.value[2]];

	if (isexactname(liqname, obj->data.keyword))
	  reg_error("drink type (%s) already set", liqname);
      } else
	reg_error("invalid drink type %d", obj->data.value[2]);

      if (obj->data.value[1] > obj->data.value[0])
	reg_error("liqcon contains (%d) more than maximum (%d)",
		  obj->data.value[1], obj->data.value[0]);
      break;

    case ITEM_SCROLL:
    case ITEM_POTION:
      check_level(0);
      check_spell(1);
      check_spell(2);
      check_spell(3);
      break;

    case ITEM_WAND:
    case ITEM_STAFF:
      check_level(0);
      check_spell(3);
      if (obj->data.value[2] > obj->data.value[1])
	reg_error("more charges (%d) than maximum (%d)",
		  obj->data.value[2], obj->data.value[1]);
      break;

    case ITEM_WEAPON:
      if (!checktype(obj->data.value[3], hit_types))
	reg_error("invalid hit type (%d)", obj->data.value[3]);
      break;
  }

  return (errors);
}
