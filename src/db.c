/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: db.c
 *  Usage: Loading/saving chars, booting/resetting world, internal funcs
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#define DB_C

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "zone.h"
#include "room.h"
#include "mobile.h"
#include "object.h"
#include "db.h"
#include "house.h"
#include "clan.h"
#include "boards.h"

#include "special.h"
#include "handler.h"
#include "spells.h"
#include "mail.h"
#include "interpreter.h"
#include "constants.h"
#include "fight.h"
#include "class.h"
#include "email.h"
#include "alias.h"


/* Local global variables ___________________________________________________ */
int mini_mud = 0;		/* mini-mud mode?		 */
struct help_index_element *help_table = 0;	/* the help table	 */
int top_of_helpt = 0;		/* top of help index table	 */


/* Local function prototypes ________________________________________________ */
int check_object_spell_number(Object *obj, int val);
int check_object_level(Object *obj, int val);
void index_boot(int mode);
void index_boot_new(int mode);
void load_spec(const char *filename);
void load_help(FILE *fl);
void build_player_index(void);
int file_to_string(const char *name, vmString *buf);
int file_to_string_alloc(const char *name, char **buf);
void boot_world(void);
int count_alias_records(FILE *fl);
int count_hash_records(FILE * fl);
bitvector_t asciiflag_conv(char *flag);
void get_one_line(FILE *fl, char *buf);
void reset_time(void);


/* External function prototypes _____________________________________________ */
vmReturn txtBoot(void);
vmReturn txtUnLoadAll(void);
vmReturn load_socials(void);
vmReturn unload_socials(void);
vmReturn awBoot(void);
vmReturn banBoot(void);
void local_spec_reg(void);
void assign_death_traps(void);
void assign_the_shopkeepers(void);
struct time_info_data *mud_time_passed(time_t t2, time_t t1);
void free_alias(Alias *a);
void load_messages(void);
void weather_and_time(int mode);
void mag_assign_spells(void);
void sort_spells(void);
void Read_Invalid_List(void);
void boot_the_shops(FILE * shop_f, char *filename, int rec_count);
int hsort(const void *a, const void *b);
void destroy_shops(void);


/* External variables _______________________________________________________ */
extern int no_specials;
extern int scheck;
extern struct spell_info_type spell_info[];
extern const char *unused_spellname;

#define READ_SIZE 256

/* Functions ________________________________________________________________ */
/* ***********************************************************************
 *  routines for booting the system                                      *
 *********************************************************************** */

void boot_world(void)
{
  slog("Loading zones...");
  zone_load_count = 0;
  zone_byte_count = 0;
  index_boot_new(DB_BOOT_ZON);
  slog("   %d zones loaded, %d bytes used.", zone_load_count, zone_byte_count);

  slog("Loading rooms...");
  room_load_count = 0;
  room_byte_count = 0;
  index_boot_new(DB_BOOT_WLD);
  slog("   %d rooms loaded, %d bytes used.", room_load_count, room_byte_count);

  slog("Connecting rooms...");
  connect_rooms();

  slog("Loading mobiles...");
  mobproto_load_count = 0;
  mobproto_byte_count = 0;
  index_boot_new(DB_BOOT_MOB);
  slog("   %d mobiles loaded, %d bytes used.", mobproto_load_count, mobproto_byte_count);

  slog("Loading objects...");
  objproto_load_count = 0;
  objproto_byte_count = 0;
  index_boot_new(DB_BOOT_OBJ);
  slog("   %d objects loaded, %d bytes used.", objproto_load_count, objproto_byte_count);

  slog("Defining hometowns...");
  hometown_load_count = 0;
  hometown_byte_count = 0;
  index_boot_new(DB_BOOT_HOME);
  if (LIST_EMPTY(hometowns)) {
    log(logError, 0, "No hometowns defined.");
    exit(EXIT_FAILURE);
  }
  if (!get_home_by_vnum(1)) {
    log(logError, 0, "No default (ID = 1) hometown defined.");
    exit(EXIT_FAILURE);
  }
  slog("   %d hometowns loaded, %d bytes used.", hometown_load_count, hometown_byte_count);

  slog("Checking system rooms.");
  check_system_rooms();

  slog("Translating zone table.");
  translate_zone_table();

  if (!no_specials) {
    slog("Loading shops.");
    index_boot(DB_BOOT_SHP);
  }
}


/* body of the booting system */
void boot_db(void)
{
  Zone *z;

  slog("Resetting the game time:");
  reset_time();

  if (!SUCCESS(txtBoot()))
    exit(EXIT_FAILURE);

  slog("Loading spell definitions.");
  mag_assign_spells();

  boot_world();

  slog("Loading help entries.");
  index_boot(DB_BOOT_HLP);

  slog("Generating player index.");
  build_player_index();

  if (!SUCCESS(clanBoot()))
    exit(EXIT_FAILURE);

  if (!SUCCESS(awBoot()))
    exit(EXIT_FAILURE);

  slog("Loading boards.");
  init_boards();

  slog("Loading fight messages.");
  load_messages();

  slog("Loading social messages.");
  load_socials();

  slog("Assigning function pointers.");
  local_spec_reg();
  index_boot(DB_BOOT_SPC);

  if (!no_specials) {
    slog("   Shopkeepers.");
    assign_the_shopkeepers();
    slog("   Death traps.");
    assign_death_traps();
  }

  slog("Assigning spell and skill levels.");
  init_spell_levels();

  slog("Sorting spells.");
  sort_spells();

  if (!SUCCESS(banBoot()))
    exit(EXIT_FAILURE);

  slog("Reading invalid lists.");
  Read_Invalid_List();
  EMail_ReadInvalid();

  /* Moved here so the object limit code works. -gg 6/24/98 */
  if (!mini_mud) {
    slog("Booting houses.");
    houseBootDB();
  }

  slog("Resetting zones...");
  LIST_FOR(zones, z, zone_list)
    reset_zone(z);

  slog("DONE!");

  boot_time = time(0);
}


void free_extra_descriptions(ExDesc *edesc)
{
  ExDesc *enext;

  for (; edesc; edesc = enext) {
    enext = edesc->next;

    free(edesc->keyword);
    free(edesc->description);
    free(edesc);
  }
}


/* Free the world, in a memory allocation sense. */
void destroy_world(void)
{
  Character *chtmp;
  Object *objtmp;
  Hometown *home, *next_home;
  Zone *zone, *next_zone;

  /* Active Mobiles & Players */
  while ((chtmp = LIST_HEAD(character_list))) {
    LIST_REMOVE(character_list, chtmp, l_global);
    if (IN_ROOM(chtmp))
      LIST_REMOVE(IN_ROOM(chtmp)->people, chtmp, l_room);
    if (FIGHTING(chtmp))
      LIST_REMOVE(combat_list, chtmp, l_combat);

    destroy_character(chtmp);
  }

  /* Active Objects */
  while ((objtmp = LIST_HEAD(object_list)))
    destroy_object(objtmp);

  /* Hometowns */
  SLIST_FOR_SECURE(hometowns, home, next_home)
    destroy_hometown(home);

  /* Shops */
  destroy_shops();

  /* Zones, Rooms and MobProtos */
  clear_system_rooms();
  LIST_FOR_SECURE(zones, zone, next_zone, zone_list)
    destroy_zone(zone);
}


void destroy_db(void)
{
  int i;

  txtUnLoadAll();
  unload_socials();
  destroy_world();

  /* help system */
  if (help_table) {
    for (i = 0; i <= top_of_helpt; i++) {
      if (help_table[i].keyword)
	free(help_table[i].keyword);
      if (help_table[i].entry && !help_table[i].duplicate)
	free(help_table[i].entry);
    }
    free(help_table);
  }

  clanClear();
  destroy_boards();
  destroy_messages();
  /*
   * - xnames, xhosts, xusers
   * - houses
   * - playertable
   * - room aliases
   * - jails
   * - socials
   */
}


/* reset the time in the game from file */
void reset_time(void)
{
  long beginning_of_time = 650336715;

  mud.time = *mud_time_passed(time(0), beginning_of_time);

  if (mud.time.hours <= 4)
    mud.weather.sunlight = SUN_DARK;
  else if (mud.time.hours == 5)
    mud.weather.sunlight = SUN_RISE;
  else if (mud.time.hours <= 20)
    mud.weather.sunlight = SUN_LIGHT;
  else if (mud.time.hours == 21)
    mud.weather.sunlight = SUN_SET;
  else
    mud.weather.sunlight = SUN_DARK;

  slog("   Current Gametime: %dH %dD %dM %dY.", mud.time.hours,
      mud.time.day, mud.time.month, mud.time.year);

  mud.weather.pressure = 960;
  if ((mud.time.month >= 7) && (mud.time.month <= 12))
    mud.weather.pressure += dice(1, 50);
  else
    mud.weather.pressure += dice(1, 80);

  mud.weather.change = 0;

  if (mud.weather.pressure <= 980)
    mud.weather.sky = SKY_LIGHTNING;
  else if (mud.weather.pressure <= 1000)
    mud.weather.sky = SKY_RAINING;
  else if (mud.weather.pressure <= 1020)
    mud.weather.sky = SKY_CLOUDY;
  else
    mud.weather.sky = SKY_CLOUDLESS;
}



/* generate index table for the player file */
void build_player_index(void)
{
  int nr = -1, i;
  long size, recs;
  PlayerStore dummy;

  if (!(player_fl = fopen(FILE_PLAYER, "r+b"))) {
    if (errno != ENOENT) {
      perror("SYSERR: fatal error opening playerfile");
      exit(1);
    } else {
      slog("No playerfile.  Creating a new one.");
      touch(FILE_PLAYER);
      if (!(player_fl = fopen(FILE_PLAYER, "r+b"))) {
	perror("SYSERR: fatal error opening playerfile");
	exit(1);
      }
    }
  }

  fseek(player_fl, 0L, SEEK_END);
  size = ftell(player_fl);
  rewind(player_fl);
  if (size % sizeof(PlayerStore))
    slog("\aWARNING:  PLAYERFILE IS PROBABLY CORRUPT!");
  recs = size / sizeof(PlayerStore);
  if (recs) {
    slog("   %ld players in database.", recs);
    CREATE(player_table, PlayerIndex, (int) recs);
  } else {
    player_table = NULL;
    top_of_p_table = -1;
    return;
  }

  for (;;) {
    fread(&dummy, sizeof(PlayerStore), 1, player_fl);
    if (feof(player_fl))
      break;

    /* new record */
    nr++;
    CREATE(player_table[nr].name, char, strlen(dummy.name) + 1);
    for (i = 0;
	 (*(player_table[nr].name + i) = LOWER(*(dummy.name + i))); i++);
    player_table[nr].id = dummy.idnum;
    player_table[nr].clan = dummy.clan_num;
    player_table[nr].clan_rank = dummy.clan_rank;
    top_idnum = MAX(top_idnum, dummy.idnum);
  }

  top_of_p_table = nr;
}


/*
 * Thanks to Andrey (andrey@alex-ua.com) for this bit of code, although I
 * did add the 'goto' and changed some "while()" into "do { } while()".
 *	-gg 6/24/98 (technically 6/25/98, but I care not.)
 */
int count_alias_records(FILE *fl)
{
  char key[READ_SIZE], next_key[READ_SIZE];
  char line[READ_SIZE], *scan;
  int total_keywords = 0;

  /* get the first keyword line */
  get_one_line(fl, key);

  while (*key != '$') {
    /* skip the text */
    do {
      get_one_line(fl, line);
      if (feof(fl))
	goto ackeof;
    } while (*line != '#');

    /* now count keywords */
    scan = key;
    do {
      scan = one_word(scan, next_key);
      if (*next_key)
	++total_keywords;
    } while (*next_key);

    /* get next keyword line (or $) */
    get_one_line(fl, key);

    if (feof(fl))
      goto ackeof;
  }

  return (total_keywords);

  /* No, they are not evil. -gg 6/24/98 */
ackeof:
  slog("SYSERR: Unexpected end of help file.");
  exit(1);	/* Some day we hope to handle these things better... */
}


/* function to count how many hash-mark delimited records exist in a file */
int count_hash_records(FILE * fl)
{
  char buf[128];
  int count = 0;

  while (fgets(buf, 128, fl))
    if (*buf == '#')
      count++;

  return (count);
}


void index_boot(int mode)
{
  char filename[MAX_LINE_LENGTH];
  const char *index_filename, *prefix;
  FILE *index, *db_file;
  int rec_count = 0, size[2];

  switch (mode) {
    case DB_BOOT_SHP:
      prefix = SHP_PREFIX;
      break;
    case DB_BOOT_SPC:
      prefix = SPC_PREFIX;
      break;
    case DB_BOOT_HLP:
      prefix = DIR_HELP;
      break;
    default:
      abort();
  }

  if (mini_mud && mode != DB_BOOT_SPC)
    index_filename = FILE_MINI_INDEX;
  else
    index_filename = FILE_INDEX;

  sprintf(filename, "%s%s", prefix, index_filename);

  /* Spec files have bx format */
  if (mode == DB_BOOT_SPC) {
    load_spec(filename);
    return;
  }

  if (!(index = fopen(filename, "r"))) {
    log(logError, 0, "Couldn't open index file '%s': %s", filename, strerror(errno));
    exit(EXIT_FAILURE);
  }

  /* first, count the number of records in the file so we can malloc */
  fscanf(index, "%s\n", buf1);
  while (*buf1 != '$') {
    sprintf(filename, "%s%s", prefix, buf1);
    if (!(db_file = fopen(filename, "r"))) {
      log(logError, 0, "File '%s' listed in '%s/%s': %s", filename, prefix,
	  index_filename, strerror(errno));
      fscanf(index, "%s\n", buf1);
      continue;
    } else {
      if (mode == DB_BOOT_HLP)
	rec_count += count_alias_records(db_file);
      else
	rec_count += count_hash_records(db_file);
    }

    fclose(db_file);
    fscanf(index, "%s\n", buf1);
  }

  /* Exit if 0 records, unless this is shops */
  if (!rec_count) {
    if (mode == DB_BOOT_SHP)
      return;
    log(logError, 0, "boot error - 0 records counted in %s/%s.", prefix,
	index_filename);
    exit(EXIT_FAILURE);
  }

  /* Any idea why you put this here Jeremy? */
  rec_count++;

  /*
   * NOTE: "bytes" does _not_ include strings or other later malloc'd things.
   */
  if (mode == DB_BOOT_HLP) {
    CREATE(help_table, struct help_index_element, rec_count);
    size[0] = sizeof(struct help_index_element) * rec_count;
    slog("   %d entries, %d bytes.", rec_count, size[0]);
  }

  rewind(index);

  fscanf(index, "%s\n", buf1);
  while (*buf1 != '$') {
    sprintf(filename, "%s%s", prefix, buf1);

    if (!(db_file = fopen(filename, "r"))) {
      log(logError, 0, "%s: %s", filename, strerror(errno));
      exit(1);
    }

    switch (mode) {
      case DB_BOOT_HLP:
	/*
	 * If you think about it, we have a race here.  Although,
	 * this is the "point-the-gun-at-your-own-foot" type of race.
	 */
	load_help(db_file);
	break;

      case DB_BOOT_SHP:
	boot_the_shops(db_file, filename, rec_count);
	break;
    }

    fclose(db_file);
    fscanf(index, "%s\n", buf1);
  }
  fclose(index);

  /* sort the help index */
  if (mode == DB_BOOT_HLP) {
    qsort(help_table, top_of_helpt, sizeof(struct help_index_element), hsort);
    top_of_helpt--;
  }
}


void index_boot_new(int mode)
{
  char filename[MAX_LINE_LENGTH];
  const char *index_filename, *prefix;
  FILE *index;
  int delayed_shutdown = false;
  vmReturn r = vmOK;
  vmReturn (*func)(const char *);

  switch (mode) {
    case DB_BOOT_ZON:
      prefix = ZON_PREFIX;
      func = load_zone;
      break;
    case DB_BOOT_WLD:
      prefix = WLD_PREFIX;
      func = load_rooms;
      break;
    case DB_BOOT_MOB:
      prefix = MOB_PREFIX;
      func = load_mobiles;
      break;
    case DB_BOOT_OBJ:
      prefix = OBJ_PREFIX;
      func = load_objects;
      break;
    case DB_BOOT_HOME:
      prefix = HOME_PREFIX;
      func = load_hometown;
      break;
    default:
      abort();
  }

  if (mini_mud)
    index_filename = FILE_MINI_INDEX;
  else
    index_filename = FILE_INDEX;

  sprintf(filename, "%s%s", prefix, index_filename);

  if (!(index = fopen(filename, "r"))) {
    log(logError, 0, "Coudn't open index file '%s': %s", filename, strerror(errno));
    exit(EXIT_FAILURE);
  }

  while (getline(index, buf1, 256, ig_empty | strip_nl)) {
    if (buf1[0] == '$')
      break;
    sprintf(filename, "%s%s", prefix, buf1);
    r = (*func)(filename);

    if (!SUCCESS(r)) {
      if (scheck)
	delayed_shutdown = true;
      else
	exit(EXIT_FAILURE);
    }
  }

  fclose(index);
  if (delayed_shutdown)
    exit(EXIT_FAILURE);
}


bitvector_t asciiflag_conv(char *flag)
{
  bitvector_t flags = 0;
  int is_number = 1;
  register char *p;

  for (p = flag; *p; p++) {
    if (islower(*p))
      flags |= 1 << (*p - 'a');
    else if (isupper(*p))
      flags |= 1 << (26 + (*p - 'A'));

    if (!isdigit(*p))
      is_number = 0;
  }

  if (is_number)
    flags = atol(flag);

  return (flags);
}


int bitv_conv(char *input, unsigned char *bitv, size_t sz)
{
  int val, mx;

  mx = sz * 8;
  memset(bitv, 0, sz);

  if (*input == ':') {
    char *s, *n;

    /* :3:6:11:12:13: */
    for (s = input+1; s && *s; s = n) {
      if ((n = strchr(s, ':')))
	*(n++) = '\0';
      if (isdigit(*s) && (val = atoi(s)) < mx)
	SET(bitv, val);
    }
  } else if (isdigit(*input)) {
    bitvector_t rv = atol(input);

    /* 2151711 */
    mx = MIN(sizeof(long) * 8, mx);
    for (val = 0; val < mx; val++)
      if (IS_SET(rv, BIT(val)))
	SET(bitv, val);
  } else if (isalpha(*input)) {
    char *s;

    /* acgklmqB */
    for (s = input; *s; s++) {
      if (islower(*s))
	val = (*s - 'a');
      else if (isupper(*s))
	val = 26 + (*s - 'A');
      else
	continue;

      if (val < mx)
	SET(bitv, val);
    }
  } else
    return (false);

  return (true);
}


void load_spec(const char *filename)
{
  int r;
  bxParser *bx;
  bxBlock *blk;
  bxEntry *ent = NULL;
  long v1;
  const char *entname;
  char *s1;

  bx = bx_init_parser();
  bx_set_error_function(bx, bxlog);
  bx_define_name(bx, "VER_MAJOR", VERSION_MAJOR);
  bx_define_name(bx, "VER_MINOR", VERSION_MINOR);
  if (mini_mud)
    bx_define_name(bx, "MINI", 1);

  r = bx_parse_file(bx, filename);
  if (r != BX_OK) {
    log(logError, 0, "%s loading failed.", filename);
    exit(EXIT_FAILURE);
  }
  blk = bx_get_root_block(bx);

  while ((ent = bx_get_entry(blk, NULL, ent))) {
    if ((r = bx_parse_entry(ent, "is*", &v1, &s1)) < 2) {
      log(logError, 0, "%s:%d: Incorrect arguments passed to %s entry.",
	  bx_entry_filename(bx, ent, 0),
	  bx_entry_fileline(bx, ent), ent->name);
      continue;
    }
    entname = bx_entry_get_name(ent);
    if (!strcasecmp(entname, "room"))
      assign_room_special((room_vnum) v1, s1);
    else if (!strcasecmp(entname, "obj"))
      assign_obj_special((obj_vnum) v1, s1);
    else if (!strcasecmp(entname, "mob"))
      assign_mob_special((mob_vnum) v1, s1);
    else
      log(logError, 0, "%s:%d: Invalid SpecProc file entry: %s",
	  bx_entry_filename(bx, ent, 0),
	  bx_entry_fileline(bx, ent), entname);
  }

  bx_destroy_block(blk);
  bx_destroy_parser(bx);
}


void get_one_line(FILE *fl, char *buf)
{
  if (fgets(buf, READ_SIZE, fl) == NULL) {
    slog("SYSERR: error reading help file: not terminated with $?");
    exit(1);
  }

  buf[strlen(buf) - 1] = '\0'; /* take off the trailing \n */
}


void load_help(FILE *fl)
{
  char key[READ_SIZE+1], next_key[READ_SIZE+1], entry[32384];
  char line[READ_SIZE+1], *scan;
  struct help_index_element el;

  /* get the first keyword line */
  get_one_line(fl, key);
  while (*key != '$') {
    /* read in the corresponding help entry */
    strcpy(entry, strcat(key, "\r\n"));
    get_one_line(fl, line);
    while (*line != '#') {
      strcat(entry, strcat(line, "\r\n"));
      get_one_line(fl, line);
    }
    /* -- jr - 27/06/99 */
    el.min_level = 0;
    if ((*line == '#') && (*(line + 1) != 0))
      el.min_level = atoi(line + 1);

    el.min_level = MAX(0, MIN(el.min_level, LVL_IMPL));

    /* now, add the entry to the index with each keyword on the keyword line */
    el.duplicate = 0;
    el.entry = strdup(entry);
    scan = one_word(key, next_key);
    while (*next_key) {
      el.keyword = transl_name(strdup(next_key));
      help_table[top_of_helpt++] = el;
      el.duplicate++;
      scan = one_word(scan, next_key);
    }

    /* get next keyword line (or $) */
    get_one_line(fl, key);
  }
}


int hsort(const void *a, const void *b)
{
  const struct help_index_element *a1, *b1;

  a1 = (const struct help_index_element *) a;
  b1 = (const struct help_index_element *) b;

  return (str_cmp(a1->keyword, b1->keyword));
}


/* function to update soft object counters */
void update_soft_obj_counters(void) {
  Zone *zone;
  House *house;
  Object *obj;
  ObjProto *objp;

  void decrease(Object *obj) {
    Object *n;

    if (GET_OBJ_PROTO(obj))
      ((ObjProto *) GET_OBJ_PROTO(obj))->soft_count--;

    LIST_FOR(obj->contains, n, l_content)
      decrease(n);
  }

  LIST_FOR(zones, zone, zone_list)
    LIST_FOR(zone->objs, objp, in_zone)
      objp->soft_count = objp->load_count;

  SLIST_FOR(houses, house)
    if (!HOUSE_FLAGGED(house, houseNoSave) && house->room)
      LIST_FOR(house->room->contents, obj, l_content)
	decrease(obj);
}



/* **********************************************************************
 *  funcs of a (more or less) general utility nature			*
 ********************************************************************** */

/* read and allocate space for a '~'-terminated string from a given file */
char *fread_string(FILE * fl, const char *error)
{
  char buf[MAX_STRING_LENGTH], tmp[512], *rslt;
  register char *point;
  int done = 0, length = 0, templength;

  *buf = '\0';

  do {
    if (!fgets(tmp, 512, fl)) {
      slog("SYSERR: fread_string: format error at or near %s", error);
      exit(1);
    }
    /* If there is a '~', end the string; else put an "\r\n" over the '\n'. */
    if ((point = strchr(tmp, '~')) != NULL) {
      *point = '\0';
      done = 1;
    } else {
      point = tmp + strlen(tmp) - 1;
      *(point++) = '\r';
      *(point++) = '\n';
      *point = '\0';
    }

    templength = strlen(tmp);

    if (length + templength >= MAX_STRING_LENGTH) {
      slog("SYSERR: fread_string: string too large (db.c)");
      slog("%s", error);
      exit(1);
    } else {
      strcat(buf + length, tmp);
      length += templength;
    }
  } while (!done);

  /* allocate space for the new string and copy it */
  if (strlen(buf) > 0) {
    CREATE(rslt, char, length + 1);
    strcpy(rslt, buf);
  } else
    rslt = NULL;

  return (rslt);
}


char *fread_action(FILE * fl, int nr)
{
  char buf[MAX_STRING_LENGTH];

  fgets(buf, MAX_STRING_LENGTH, fl);
  if (feof(fl)) {
    log(logError, 0, "fread_action - unexpected EOF near action #%d", nr);
    exit(EXIT_FAILURE);
  }

  if (*buf == '#')
    return (NULL);

  buf[strlen(buf) - 1] = '\0';
  return (strdup(buf));
}


/*
 * Steps:
 *   1: Make sure no one is using the pointer in paging.
 *   2: Read contents of a text file.
 *   3: Allocate space.
 *   4: Point 'buf' to it.
 *
 * We don't want to free() the string that someone may be
 * viewing in the pager.  page_string() keeps the internal
 * str_dup()'d copy on ->showstr_head and it won't care
 * if we delete the original.  Otherwise, strings are kept
 * on ->showstr_vector but we'll only match if the pointer
 * is to the string we're interested in and not a copy.
 */
int file_to_string_alloc(const char *name, char **buf)
{
  Descriptor *in_use;
  vmString temp;

  vmStrInit(&temp);

  SLIST_FOR(descriptor_list, in_use)
    if (in_use->showstr_vector && *in_use->showstr_vector == *buf)
      return (-1);

  /* Lets not free() what used to be there unless we succeeded. */
  if (file_to_string(name, &temp) < 0)
    return (-1);

  if (*buf)
    free(*buf);

  *buf = vmStrGet(&temp);
  return (0);
}


/* read contents of a text file, and place in buf */
int file_to_string(const char *name, vmString *buf)
{
  FILE *fl;
  char tmp[READ_SIZE + 3];
  int len;

  if (!(fl = fopen(name, "r"))) {
    log(logError, 0, "reading %s: %s", name, strerror(errno));
    return (-1);
  }

  for (;;) {
    if (!fgets(tmp, READ_SIZE, fl))
      break;

    if ((len = strlen(tmp)) > 0)
      tmp[len - 1] = '\0'; /* take off the trailing \n */

    strcat(tmp, "\r\n");
    vmStrCat(buf, tmp);
  }

  fclose(fl);

  return (0);
}



