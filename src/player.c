/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: player.c
 *  Usage: Player-related functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define PLAYER_C

#include "common.h"
#include "zone.h"
#include "room.h"
#include "descriptor.h"
#include "player.h"
#include "handler.h"
#include "house.h"
#include "clan.h"


/* Constants ________________________________________________________________ */
/* PC classes */
const char *class_abbrevs[] =
  { "Mag", "Cle", "Lad", "Gue", "Dru", NULL };

const char *pc_class_types[] =
  { "Mago", "Clerigo", "Ladrao", "Guerreiro", "Druida", NULL };

const char *pc_class_names[][NUM_GENRES] = {
  { "Mago",      "Mago",      "Maga"      },
  { "Clérigo",   "Clérigo",   "Clériga"   },
  { "Ladrão",    "Ladrão",    "Ladra"     },
  { "Guerreiro", "Guerreiro", "Guerreira" },
  { "Druida",    "Druida",    "Druida"    }
};

/* God classes */
const char *godclass_abbrevs[] =
  { "Ini", "Des", "Ren", NULL };

const char *god_class_types[] =
  { "Iniciantes", "Desafios", "Renascidos", NULL };

/* Positions */
const char *position_types[] = {
  "Morto",
  "Mortalmente ferido",
  "Incapacitado",
  "Atordoado",
  "Meditando",
  "Dormindo",
  "Repousando",
  "Sentado",
  "Lutando",
  "Em pé",
  NULL
};

const char *sp_position_types[] = {
  "Morto",
  "Mrt Ferido",
  "Incapacitad",
  "Atordoado",
  "Meditando",
  "Dormindo",
  "Repousando",
  "Sentado",
  "Lutando com",
  "Em pé",
  NULL
};

/* PLR flags */
const char *player_bits[] = {
  "KILLER",
  "THIEF",
  "FROZEN",
  "(unused)",
  "INGAME",
  "QUESTOP",
  "CSH",
  "SITEOK",
  "MUTE",
  "NOTITLE",
  "DELETED",
  "LOADRM",
  "NOWIZL",
  "NODEL",
  "INVST",
  "CRYO",
  "DEAD",
  "HTHIEF",
  "JAILED",
  "TRNS",
  "HERETIC",
  NULL
};

/* PRF flags */
const char *preference_bits[] = {
  "BRIEF",
  "COMPACT",
  "APPEAR",
  "PT",
  "D_HP",
  "D_MANA",
  "D_MOVE",
  "AUTOEX",
  "NOHASS",
  "QUEST",
  "SUMN",
  "NOREP",
  "LIGHT",
  "C1",
  "C2",
  "NOUSRCLR",
  "(unused)",
  "(unused)",
  "(unused)",
  "(unused)",
  "PWR",
  "RMFLG",
  "HITBAR",
  "ASCII",
  NULL
};

/* CHN flags */
const char *channel_bits[] = {
  "TELL",
  "GOSSIP",
  "SHOUT",
  "AUCTION",
  "GRATS",
  "WIZNET",
  "CLAN",
  "LOG1",
  "LOG2",
  NULL
};

/* SKL flags */
const char *skill_bits[] = {
  "RETAIN",
  "BLOCK",
  NULL
};


/* Global variables _________________________________________________________ */
FILE *player_fl = NULL;			/* file desc of player file	 */
PlayerIndex *player_table = NULL;	/* index to plr file		 */
int top_of_p_table = 0;			/* ref to top of table		 */
idnum_t top_idnum = 0;			/* highest idnum in use		 */


/* Functions ________________________________________________________________ */

/* ************************************************************************** *
 * PLAYER HANDLING FUNCTIONS
 * ************************************************************************** */

/*
 * Creates a new playing character structure on the memory.
 */
Character * create_player(void) {
  Character *ch;

  ch = create_character(CHAR_PLAYER);

  GET_PFILEPOS(ch) = -1;
  GET_POS(ch) = POS_STANDING;
  GET_AC(ch) = 100;

  return (ch);
}


/*
 * After gathering all information about the new player, set the basic
 * information about it on both Character and Player structures.
 */
void init_new_player(Character *ch) {
  int i;

  if (IS_NPC(ch))
    abort();

  if (GET_PFILEPOS(ch) < 0)
    GET_PFILEPOS(ch) = create_entry(GET_NAME(ch));

  /* Skip the 10 first idnums, unless this is our first player */
  if ((top_idnum < 11) && (top_of_p_table != 0))
    top_idnum = 10;

  player_table[GET_PFILEPOS(ch)].id = GET_IDNUM(ch) = ++top_idnum;

  if (top_of_p_table == 0) {
    /* this is our first player */
    log(logFile, 0, "%s is our first player. Giving %s full privileges.",
	GET_NAME(ch), HMHR(ch));

    GET_LEVEL(ch) = LVL_IMPL;
    GET_EXP(ch) = 1000000000;

    GET_MAX_HIT(ch) = 8000;
    GET_MAX_MANA(ch) = 8000;
    GET_MAX_MOVE(ch) = 8000;

    SET_BIT(PLR_FLAGS(ch), PLR_SITEOK);
    SET_BIT(PRF_FLAGS(ch), PRF_AUTOEXIT | PRF_NOHASSLE | PRF_HOLYLIGHT | PRF_ROOMFLAGS);
    SET_BIT(CHN_FLAGS(ch), CHN_TELL | CHN_GOSSIP | CHN_SHOUT | CHN_AUCTION | CHN_GRATS);
    SET_BIT(CHN_FLAGS(ch), CHN_WIZNET | CHN_LOG2);
  } else {
    GET_LEVEL(ch) = 0;
    GET_EXP(ch) = 0;

    GET_MAX_HIT(ch) = 0;
    GET_MAX_MANA(ch) = 100;
    GET_MAX_MOVE(ch) = 82;

    SET_BIT(PRF_FLAGS(ch), PRF_AUTOEXIT);
    SET_BIT(CHN_FLAGS(ch), CHN_TELL | CHN_GOSSIP | CHN_SHOUT | CHN_GRATS);
  }

  set_title(ch, NULL);
  GET_HOME_ID(ch) = 1;
  GET_HOME(ch) = find_hometown(GET_HOME_ID(ch));

  PLAYER(ch)->time.birth = time(0);
  PLAYER(ch)->time.creation = time(0);
  PLAYER(ch)->time.access = time(0);
  PLAYER(ch)->time.modify = time(0);
  PLAYER(ch)->time.played = 0;

  if (GET_SEX(ch) == SEX_MALE) {
    GET_WEIGHT(ch) = number(120, 180);
    GET_HEIGHT(ch) = number(160, 200);
  } else {
    GET_WEIGHT(ch) = number(100, 160);
    GET_HEIGHT(ch) = number(150, 180);
  }

  GET_REAL_STR(ch) = 25;
  GET_REAL_ADD(ch) = 100;
  GET_REAL_INT(ch) = 25;
  GET_REAL_WIS(ch) = 25;
  GET_REAL_DEX(ch) = 25;
  GET_REAL_CON(ch) = 25;
  GET_REAL_CHA(ch) = 25;
  ch->aff_abils = ch->real_abils;

  GET_HIT(ch) = GET_MAX_HIT(ch);
  GET_MANA(ch) = GET_MAX_MANA(ch);
  GET_MOVE(ch) = GET_MAX_MOVE(ch);
  GET_BREA(ch) = GET_MAX_BREA(ch);
  GET_POS(ch) = POS_STANDING;
  GET_AC(ch) = 100;

  for (i = 0; i < 5; i++)
    GET_SAVE(ch, i) = 0;

  for (i = 1; i <= MAX_SKILLS; i++) {
    GET_SKILL_PRAC(ch, i) = (GET_LEVEL(ch) == LVL_IMPL) ? 100 : 0;
    SKL_FLAGS(ch, i) = 0;
  }

  for (i = 0; i < 3; i++)
    GET_COND(ch, i) = (GET_LEVEL(ch) == LVL_IMPL) ? -1 : 24;

  GET_LOADROOM(ch) = NOWHERE;
  GET_INCARNATIONS(ch) = 1;
  GET_WAS_CLASS(ch) = (1 << GET_CLASS(ch));

}


/* ************************************************************************** *
 * PLAYER INDEX HANDLING FUNCTIONS
 * ************************************************************************** */

/*
 * Functions to retrieve a playertable entry by its player name or player
 * id number.
 */
int get_ptable_by_name(const char *name) {
  int i;

  for (i = 0; i <= top_of_p_table; i++)
    if (!strcasecmp(player_table[i].name, name))
      return (i);

  return (-1);
}

int get_ptable_by_id(idnum_t id) {
  int i;

  for (i = 0; i <= top_of_p_table; i++)
    if (player_table[i].id == id)
      return (i);

  return (-1);
}

/*
 * Functions to convert data (idnum <-> name) according to the playertable.
 */
idnum_t get_id_by_name(const char *name) {
  int i;

  for (i = 0; i <= top_of_p_table; i++)
    if (!strcasecmp(player_table[i].name, name))
      return (player_table[i].id);

  return (-1);
}

const char *get_name_by_id(idnum_t id) {
  int i;

  for (i = 0; i <= top_of_p_table; i++)
    if (player_table[i].id == id)
      return (player_table[i].name);

  return (NULL);
}

/*
 * Create a new entry in the in-memory index table for the player file.
 * If the name already exists, by overwriting a deleted character, then
 * we re-use the old position.
 */
int create_entry(const char *name) {
  int i, pos;

  if (top_of_p_table == -1) {
    /* no playertable */
    CREATE(player_table, PlayerIndex, 1);
    pos = top_of_p_table = 0;
  } else if ((pos = get_ptable_by_name(name)) == -1) {
    /* no player by that name found on playertable, create new */
    i = ++top_of_p_table + 1;
    RECREATE(player_table, PlayerIndex, i);
    pos = top_of_p_table;
  } else {
    /* player found on playertable, reuse same entry */
    free(player_table[pos].name);
  }

  player_table[pos].id = 0;
  player_table[pos].clan = 0;
  player_table[pos].clan_rank = 0;

  CREATE(player_table[pos].name, char, strlen(name) + 1);

  /* copy lowercase equivalent of name to table field */
  for (i = 0; (player_table[pos].name[i] = LOWER(name[i])); i++);

  return (pos);
}


/* ************************************************************************** *
 * PLAYER LOADING/STORING FUNCTIONS
 * ************************************************************************** */

/*
 * Reads a character from the playerfile and writes it to the given PlayerStore
 * structure.
 */
int load_char_raw(int player_i, PlayerStore * char_element) {
  if (fseek(player_fl, (long) (player_i * sizeof(PlayerStore)), SEEK_SET) == -1)
    return (-1);
  fread(char_element, sizeof(PlayerStore), 1, player_fl);
  return (player_i);
}

int load_char(const char *name, PlayerStore * char_element) {
  int player_i;

  if ((player_i = get_ptable_by_name(name)) >= 0) {
    return (load_char_raw(player_i, char_element));
  } else
    return (-1);
}

int load_char_by_id(idnum_t id, PlayerStore * char_element) {
  int player_i;

  if ((player_i = get_ptable_by_id(id)) >= 0) {
    return (load_char_raw(player_i, char_element));
  } else
    return (-1);
}

/*
 * Retrieves a player from the playerfile, returning a Character pointer or
 * NULL if not found.
 */
Character * load_offline_char(const char *name) {
  Character *ch;
  PlayerStore tmp_store;
  int plrpos;

  if ((plrpos = load_char(name, &tmp_store)) < 0)
    return (NULL);

  ch = create_player();
  GET_PFILEPOS(ch) = plrpos;
  store_to_char(&tmp_store, ch);
  return (ch);
}

Character * load_offline_char_by_id(idnum_t id) {
  Character *ch;
  PlayerStore tmp_store;
  int plrpos;

  if ((plrpos = load_char_by_id(id, &tmp_store)) < 0)
    return (NULL);

  ch = create_player();
  GET_PFILEPOS(ch) = plrpos;
  store_to_char(&tmp_store, ch);
  return (ch);
}


/*
 * Write the vital data of a player to the player file.
 */
void save_char(Character *ch) {
  PlayerStore st;

  if (IS_NPC(ch) || GET_PFILEPOS(ch) < 0)
    return;

  /* read old contents */
  fseek(player_fl, (long) (GET_PFILEPOS(ch) * sizeof(PlayerStore)), SEEK_SET);
  if (!fread(&st, sizeof(PlayerStore), 1, player_fl))
    memset(&st, 0, sizeof(PlayerStore));

  /* update */
  char_to_store(ch, &st);

  if (PLR_FLAGGED(ch, PLR_INGAME))
    etext_save_char(ch);

  /* update host, only if it is online */
  if (ch->desc) {
    strncpy(st.host, ch->desc->host, HOST_LENGTH);
    st.host[HOST_LENGTH] = '\0';
    st.rawip = ch->desc->addr;
  }

  /* save contents to file */
  fseek(player_fl, (long) (GET_PFILEPOS(ch) * sizeof(PlayerStore)), SEEK_SET);
  fwrite(&st, sizeof(PlayerStore), 1, player_fl);
}


/*
 * Copy data from the file structure to a Player struct.
 */
void store_to_char(PlayerStore * st, Character * ch) {
  int i;

  int need_restore(void) {
    if (PLR_FLAGGED(ch, PLR_DEAD | PLR_JAILED | PLR_FROZEN))
      return (false);
    if (AFF_FLAGGED(ch, AFF_POISON))
      return (false);
    if (time(NULL) - st->time.access < SECS_PER_REAL_HOUR)
      return (false);

    return (true);
  }

  int need_recall(void) {
    Room *ldroom;
    House *house;

    if (PLR_FLAGGED(ch, PLR_LOADROOM))
      return (false);
    if (GET_LOADROOM(ch) == NOWHERE)
      return (false);
    if ((ldroom = get_room_by_vnum(GET_LOADROOM(ch))) == NULL)
      return (true);
    if (GET_LEVEL(ch) >= LVL_IMMORT)
      return (false);
    if (ROOM_FLAGGED(ldroom, ROOM_FROZEN))
      return (false);
    if (ROOM_FLAGGED(ldroom, ROOM_HOUSE))
      if ((house = find_house_by_room(ldroom)) != NULL &&
	  house->ownership != housePublic)
	return (false);

    return (true);
  }

  if (!IS_PC(ch)) {
    flog(logError, 0, "Trying to load player data on something that is not a Player.");
    core_dump();
    return;
  }

  GET_IDNUM(ch) = st->idnum;
  GET_KEYWORD(ch) = GET_NAME(ch) = strdup(st->name);
  GET_PASSWD(ch) = strdup(st->passwd);
  GET_TITLE(ch) = strdup(st->title);
  GET_DESCR(ch) = NULL;

  GET_SEX(ch) = st->sex;
  GET_CLASS(ch) = st->chclass;
  GET_RACE(ch) = st->chrace;
  GET_LEVEL(ch) = st->level;
  GET_SUBLEV(ch) = st->sublevel;
  GET_INVIS_LEV(ch) = st->invis_level;
  GET_FREEZE_LEV(ch) = st->freeze_level;
  PLR_FLAGS(ch) = st->flags;
  PRF_FLAGS(ch) = st->pref;
  CHN_FLAGS(ch) = st->chan;
  memcpy(AFF_FLAGS(ch), st->affected_by, AFF_BITVECTOR_SZ);
  GET_WAS_CLASS(ch) = st->was_class;
  GET_KARMA(ch) = st->karma;
  GET_WIMP_LEV(ch) = st->wimp;
  GET_WEIGHT(ch) = st->weight;
  GET_HEIGHT(ch) = st->height;
  GET_PRACTICES(ch) = st->practices;
  GET_LOADROOM(ch) = st->load_room;

  GET_HOME_ID(ch) = st->hometown;
  GET_CLAN_NUM(ch) = st->clan_num;
  GET_CLAN_RANK(ch) = st->clan_rank;
  GET_NUM_DEATH(ch) = st->num_death;
  GET_NUM_TRAPS(ch) = st->num_traps;
  GET_INCARNATIONS(ch) = st->num_incarnations;

  GET_TERM_TYPE(ch) = st->term_type;
  GET_CREDITS(ch) = st->credits;
  GET_BAD_PWS(ch) = st->bad_pws;

  ch->real_abils = st->abilities;
  ch->aff_abils = st->abilities;
  ch->points = st->points;
  memcpy(PLAYER(ch)->skills, st->skills, sizeof(st->skills));
  memcpy(PLAYER(ch)->conditions, st->conditions, sizeof(st->conditions));
  PLAYER(ch)->time = st->time;

  /* Add all spell effects */
  for (i = 0; i < MAX_AFFECT; i++)
    if (st->affected[i].type)
      affect_to_char(ch, &st->affected[i]);

  POOFIN(ch) = NULL;
  POOFOUT(ch) = NULL;
  EMAIL(ch) = NULL;
  GET_CLAN(ch) = NULL;

  /*
   * Find player clan and set pointer.
   */
  if (GET_CLAN_NUM(ch)) {
    GET_CLAN(ch) = find_clan_number(GET_CLAN_NUM(ch));

    if (!GET_CLAN(ch)) {
      /* clan not found */
      GET_CLAN_NUM(ch) = 0;
      GET_CLAN_RANK(ch) = 0;
    }
  }

  /*
   * Find player hometown
   */
  GET_HOME(ch) = find_hometown(GET_HOME_ID(ch));

  /*
   * Reset some internal variables.
   */
  GET_LAST_TELL(ch) = 0;
  IS_CARRYING_N(ch) = 0;
  IS_CARRYING_W(ch) = 0;

  GET_AC(ch) = 100;
  GET_HITROLL(ch) = 0;
  GET_DAMROLL(ch) = 0;

  for (i = 0; i < 5; i++)
    GET_SAVE(ch, i) = 0;

  /*
   * If you're not poisioned and you've been away for more than an hour of
   * real time, we'll set your HMV back to full
   */
  if (need_restore()) {
    GET_HIT(ch) = GET_MAX_HIT(ch);
    GET_MOVE(ch) = GET_MAX_MOVE(ch);
    GET_MANA(ch) = GET_MAX_MANA(ch);

    if (need_recall())
      GET_LOADROOM(ch) = NOWHERE;
  }

  /*
   * If character is affected by sleep spell, it must be loaded sleeping.
   */
  if (AFF_FLAGGED(ch, AFF_SLEEP))
    GET_POS(ch) = POS_SLEEPING;

  REMOVE_BIT(PLR_FLAGS(ch), PLR_INGAME);
}


/* copy vital data from a players char-structure to the file structure */
void char_to_store(Character * ch, PlayerStore * st) {
  int i;
  ChAffection *af;
  Object *char_eq[NUM_WEARS];

  if (!IS_PC(ch)) {
    flog(logError, 0, "Trying to save player data from something that is not a Player.");
    core_dump();
    return;
  }

  /* Unaffect everything a character can be affected by */

  for (i = 0; i < NUM_WEARS; i++)
    char_eq[i] = GET_EQ(ch, i) ? unequip_char(ch, i) : NULL;

  for (af = ch->affected, i = 0; i < MAX_AFFECT; i++) {
    if (af) {
      st->affected[i] = *af;
      st->affected[i].next = 0;
      af = af->next;
    } else {
      st->affected[i].type = 0;	/* Zero signifies not used */
      st->affected[i].duration = 0;
      st->affected[i].modifier = 0;
      st->affected[i].location = 0;
      CLRALL(st->affected[i].bitvector);
      st->affected[i].next = 0;
    }
  }

  /*
   * remove the affections so that the raw values are stored; otherwise the
   * effects are doubled when the char logs back in.
   */

  while (ch->affected)
    affect_remove(ch, ch->affected);

  if (i >= MAX_AFFECT && af && af->next)
    log(logError, 0, "OUT OF STORE ROOM FOR AFFECTED TYPES!!!");

  PLAYER(ch)->time.modify = time(NULL);
  ch->aff_abils = ch->real_abils;

  st->idnum = GET_IDNUM(ch);
  strcpy(st->name, GET_NAME(ch));

  if (GET_PASSWD(ch))
    strcpy(st->passwd, GET_PASSWD(ch));
  else
    st->passwd[0] = '\0';

  if (GET_TITLE(ch))
    strcpy(st->title, GET_TITLE(ch));
  else
    st->title[0] = '\0';

  st->sex = GET_SEX(ch);
  st->chclass = GET_CLASS(ch);
  st->chrace = GET_RACE(ch);
  st->level = GET_LEVEL(ch);
  st->sublevel = GET_SUBLEV(ch);
  st->invis_level = GET_INVIS_LEV(ch);
  st->freeze_level = GET_FREEZE_LEV(ch);
  st->flags = PLR_FLAGS(ch) & ~(PLR_INGAME);
  st->pref = PRF_FLAGS(ch);
  st->chan = CHN_FLAGS(ch);

  memcpy(st->affected_by, AFF_FLAGS(ch), AFF_BITVECTOR_SZ);
  CLR(st->affected_by, AFF_GROUP);
  CLR(st->affected_by, AFF_CHARM);

  st->was_class = GET_WAS_CLASS(ch);
  st->karma = GET_KARMA(ch);
  st->wimp = GET_WIMP_LEV(ch);
  st->weight = GET_WEIGHT(ch);
  st->height = GET_HEIGHT(ch);
  st->practices = GET_PRACTICES(ch);
  st->load_room = GET_LOADROOM(ch);

  st->hometown = GET_HOME_ID(ch);
  st->clan_num = GET_CLAN_NUM(ch);
  st->clan_rank = GET_CLAN_RANK(ch);
  st->num_death = GET_NUM_DEATH(ch);
  st->num_traps = GET_NUM_TRAPS(ch);
  st->num_incarnations = GET_INCARNATIONS(ch);

  st->term_type = GET_TERM_TYPE(ch);
  st->credits = GET_CREDITS(ch);
  st->bad_pws = GET_BAD_PWS(ch);

  st->abilities = ch->real_abils;
  st->points = ch->points;
  memcpy(st->skills, PLAYER(ch)->skills, sizeof(PLAYER(ch)->skills));
  memcpy(st->conditions, PLAYER(ch)->conditions, sizeof(PLAYER(ch)->conditions));
  memset(st->spare, 0, sizeof(st->spare));	/* Clear the spares */

  if (PLR_FLAGGED(ch, PLR_INGAME) && ch->desc) {
    PLAYER(ch)->time.played += (time(NULL) - PLAYER(ch)->time.access);
    PLAYER(ch)->time.access = time(NULL);
  }

  st->time = PLAYER(ch)->time;

  /* add spell and eq affections back in now */
  for (i = 0; i < MAX_AFFECT; i++)
    if (st->affected[i].type)
      affect_to_char(ch, &st->affected[i]);

  for (i = 0; i < NUM_WEARS; i++)
    if (char_eq[i])
      equip_char(ch, char_eq[i], i, FALSE);

  /* affect_total(ch); unnecessary, I think !?! */
}


/* ************************************************************************** *
 * PASSWORD HANDLING FUNCTIONS
 * ************************************************************************** */

int check_passwd(Character *ch, const char *passwd) {
  if (GET_PASSWD(ch) == NULL || *GET_PASSWD(ch) == '\0')
    return (false);

#if defined(HAVE_LIBCRYPT) && !defined(NOCRYPT)
  if (strlen(GET_PASSWD(ch)) < 10)
    return (false);
  if (GET_PASSWD(ch)[0] == '$') {
    if (strcmp(GET_PASSWD(ch), crypt(passwd, GET_PASSWD(ch))))
      return (false);
  } else {
    if (strncmp(GET_PASSWD(ch), crypt(passwd, GET_PASSWD(ch)), strlen(GET_PASSWD(ch))))
      return (false);
  }
#else
  if (strncmp(passwd, GET_PASSWD(ch), strlen(GET_PASSWD(ch))))
    return (false);
#endif

  return (true);
}

void set_passwd(Character *ch, const char *passwd) {
#if defined(HAVE_LIBCRYPT) && !defined(NOCRYPT)
  static const char seed[] =
    "./0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
# if defined(HAVE_MD5_CRYPT)
  char salt[] = "$1$........";
# else
  char salt[] = "..";
# endif
  int i;
#endif

  /* Clear current password */
  if (GET_PASSWD(ch))
    free(GET_PASSWD(ch));

  if (passwd && *passwd) {
#if defined(HAVE_LIBCRYPT) && !defined(NOCRYPT)
# if defined(HAVE_MD5_CRYPT)
    if (mud.opt.crypt_md5)
      for (i = 0; i < 8; i++)
	salt[3+i] = seed[number(0, 63)];
    else
# endif
      for (i = 0; i < 2; i++)
	salt[i] = seed[number(0, 63)];

    GET_PASSWD(ch) = strdup(crypt(passwd, salt));
#else
    if (strlen(passwd) > MAX_PWD_LENGTH)
      passwd[MAX_PWD_LENGTH] = '\0';

    GET_PASSWD(ch) = strdup(passwd);
#endif
  } else
    GET_PASSWD(ch) = NULL;
}


/* ************************************************************************** *
 * ETEXT HANDLING FUNCTIONS
 * ************************************************************************** */

/*
 * Support function used for checking if a etext field name is valid.
 */
int etext_valid_name(const char *name) {
  const char *idchars = "@abcdefghijklmnopqrstuvwxyz0123456789._-";
  const char *p;

  if (!name || !*name)
    return (FALSE);

  if (strlen(name) > ETEXT_FIELD_LENGTH)
    return (FALSE);

  for (p = name; *p; p++)
    if (!strchr(idchars, *p))
      return (FALSE);

  return (TRUE);
}

/*
 * Loads contents of ch's etext file into memory. Returns a pointer to the
 * header of etext fields chain.
 */
EText *etext_load(Character *ch) {
  char filename[256];
  char line[READ_SIZ];
  EText *chain = NULL;
  FILE *fl;

  if (ch == NULL || IS_NPC(ch))
    return (NULL);

  if (!get_filename(GET_NAME(ch), filename, ETEXT_FILE))
    return (NULL);

  if (!(fl = fopen(filename, "r"))) {
    if (errno != ENOENT)
      log(logError, 0, "Couldn't open %s's etext file '%s' for reading: %s",
	  GET_NAME(ch), filename, strerror(errno));
    return (NULL);
  }

  while (getline(fl, line, READ_SIZ, strip_nl | ig_empty)) {
    EText *node = NULL;
    char *bp;
    int r;

    CREATE(node, EText, 1);
    node->type = etext_multiline;

    for (bp = line + 1; *bp; bp++)
      if (*bp == '\t' || *bp == ' ') {
	*bp++ = '\0';
	node->type = etext_oneline;
	break;
      }

    if (!etext_valid_name(line))
      node->type = etext_unknown;

    if (node->type == etext_oneline) {
      node->name = strdup(line);
      node->value = strdup(bp);
      node->length = strlen(node->value);
    } else if (node->type == etext_multiline) {
      node->name = strdup(line);
      node->value = strdup("");
      node->length = 0;
      while ((r = getline(fl, line, MAX_STRING_LENGTH, strip_nl))) {
	int buflen;

	if (*line == '~')	// end-of-text
	  break;

	strcat(line, "\r\n");
	buflen = strlen(line);
	RECREATE(node->value, char, (node->length += buflen) + 1);
	strcat(node->value, line);
      }
      if (!r)
	log(logError, 0, "Premature EOF reading %s's etext file '%s', field '%s'.",
	    GET_NAME(ch), filename, node->name);
    } else {
      log(logError, 0, "Unknown field type in %s's etext file '%s': %s",
	  GET_NAME(ch), filename, line);
      etext_free(node);
      break;
    }

    node->next = chain;
    chain = node;
  }

  fclose(fl);
  return (chain);
}

/*
 * Saves etext chain to ch's etext file. Removes existing file if chain is
 * NULL. Returns TRUE if successful or FALSE on error.
 */
int etext_save(Character *ch, EText *chain) {
  char filename[256], chbuf[MAX_STRING_LENGTH];
  FILE *fl;

  void write_node(EText *node) {
    const char *p;
    char *bp;
    int st;

    if (node->next)
      write_node(node->next);

    if (node->type == etext_oneline)
      fprintf(fl, "%s\t%s\n", node->name, node->value);
    else if (node->type == etext_multiline)  {
      if (strlen(node->value) > ETEXT_VALUE_LENGTH)
	return;

      for (p = node->value, bp = chbuf, st = TRUE; *p; p++) {
	if (*p == '\r')
	  continue;
	if (st && *p == '~')
	  continue;

	*bp++ = *p;
	st = ISNEWL(*p);
      }

      if (!st)
	*bp++ = '\n';
      *bp = '\0';

      fprintf(fl, "%s\n", node->name);
      fputs(chbuf, fl);
      fprintf(fl, "~\n");
    }
  }

  if (ch == NULL || IS_NPC(ch))
    return (FALSE);

  if (!get_filename(GET_NAME(ch), filename, ETEXT_FILE))
    return (FALSE);

  if (!chain) {
    if (remove(filename) < 0 && errno != ENOENT) {
      log(logError, 0, "Couldn't remove %s's etext file '%s': %s",
	  GET_NAME(ch), filename, strerror(errno));
      return(FALSE);
    }
    return (TRUE);
  }

  if (!(fl = fopen(filename, "w"))) {
    log(logError, 0, "Couldn't open %s's etext file '%s' for writing: %s",
	GET_NAME(ch), filename, strerror(errno));
    return (FALSE);
  }

  write_node(chain);
  fclose(fl);

  return (TRUE);
}

/*
 * Frees memory used by an etext node (or the entire chain).
 */
void etext_free(EText *node) {
  if (!node)
    return;

  if (node->next)
    etext_free(node->next);
  if (node->name)
    free(node->name);
  if (node->value)
    free(node->value);

  free(node);
}

/*
 * Loads ch's text fields from its etext file to memory.
 * This MUST be called AFTER store_to_char().
 */
void etext_load_char(Character *ch) {
  EText *et;

  et = etext_load(ch);

  if (POOFIN(ch))
    free(POOFIN(ch));
  if (POOFOUT(ch))
    free(POOFOUT(ch));
  if (EMAIL(ch))
    free(EMAIL(ch));
  if (GET_DESCR(ch))
    free(GET_DESCR(ch));

  POOFIN(ch) = etext_get(et, "poofin", etext_oneline);
  POOFOUT(ch) = etext_get(et, "poofout", etext_oneline);
  EMAIL(ch) = etext_get(et, "email", etext_oneline);
  GET_DESCR(ch) = etext_get(et, "descr", etext_multiline);
  /* Add new etext fields here */

  etext_free(et);
}

/*
 * Saves ch's text fields to its etext file.
 */
void etext_save_char(Character *ch) {
  EText *et;

  et = etext_load(ch);

  etext_set(&et, "poofin", POOFIN(ch), etext_oneline);
  etext_set(&et, "poofout", POOFOUT(ch), etext_oneline);
  etext_set(&et, "email", EMAIL(ch), etext_oneline);
  etext_set(&et, "descr", GET_DESCR(ch), etext_multiline);
  /* Add new etext fields here */

  etext_save(ch, et);
  etext_free(et);
}

/*
 * Reads field on chain, and returns it's value.
 */
char *etext_get(EText *chain, const char *field, et_type_t type) {
  EText *node;

  for (node = chain; node; node = node->next) {
    if (strcasecmp(field, node->name))
      continue;
    if (type != etext_unknown && type != node->type)
      break;
    return (strdup(node->value));
  }

  return (NULL);
}

/*
 * Sets field's value on chain to value. Unset field if value is NULL.
 * Returns TRUE on success, FALSE on error.
 */
int etext_set(EText **chain, const char *field, const char *value,
	      et_type_t type) {
  EText *node, *temp;
  const char *p;
  char chbuf[MAX_STRING_LENGTH], *bp;
  int st;

  for (node = *chain; node; node = node->next) {
    if (strcasecmp(field, node->name))
      continue;

    REMOVE_FROM_LIST(node, *chain, next);
    node->next = NULL;
    etext_free(node);
    break;
  }

  if (!value || !*value)	// Unseting a field
    return (TRUE);

  if (!etext_valid_name(field))
    return (FALSE);

  if (strlen(value) > ETEXT_VALUE_LENGTH)
    return (FALSE);

  for (p = value, bp = chbuf, st = TRUE; *p; p++) {
    if (type == etext_multiline && st && *p == '~')
      continue;
    if (type == etext_oneline && ISNEWL(*p))
      continue;

    *bp++ = *p;
    st = ISNEWL(*p);
  }
  *bp = '\0';

  CREATE(node, EText, 1);
  node->type = type;
  node->name = strdup(field);
  node->value = strdup(chbuf);
  node->length = strlen(node->value);

  node->next = *chain;
  *chain = node;

  return (TRUE);
}

/*
 * Show all etext chain et to character ch.
 */
void etext_show(Character *ch, EText *chain, const char *field) {
  EText *et;
  int found_oneline, found_multiline;

  if (ch == NULL || ch->desc == NULL || IS_NPC(ch))
    return;

  if (field) {
    for (et = chain; et; et = et->next) {
      if (strcasecmp(et->name, field))
	continue;

      if (et->type == etext_oneline) {
	ch_printf(ch, "&g%-12s&n %s&+n\r\n", et->name, et->value);
      } else if (et->type == etext_multiline) {
	sprintf(buf1, "&W[&g%s&W]&n\r\n", et->name);
	new_page_string(ch->desc, et->value, TRUE, buf1);
      }
      break;
    }
    if (!et)
      ch_printf(ch, "Campo etext não encontrado.\r\n");
  } else {
    *buf = *buf1 = '\0';
    for (et = chain, found_oneline = 0; et; et = et->next) {
      if (et->type != etext_oneline)
	continue;
      sprintf(END_OF(buf1), "&g%-12s&n %s&+n\r\n", et->name, et->value);
      ++found_oneline;
    }
    if (found_oneline) {
      strcat(buf, "&+WCampos etext de uma linha:&+n\r\n");
      strcat(buf, buf1);
    }

    *buf1 = '\0';
    for (et = chain, found_multiline = 0; et; et = et->next) {
      if (et->type != etext_multiline)
	continue;
      sprintf(END_OF(buf1), "%-12s ", et->name);
      if (++found_multiline % 6 == 0)
	strcat(buf1, "\r\n");
    }
    if (found_multiline) {
      if (found_oneline)
	strcat(buf, "\r\n");
      strcat(buf, "&+WCampos etext de várias linhas:&+n\r\n&g");
      strcat(buf, buf1);
      if (found_multiline % 6)
	strcat(buf, "&+n\r\n");
      else
	strcat(buf, "&+n");
    }

    page_string(ch->desc, buf, TRUE);
  }
}


