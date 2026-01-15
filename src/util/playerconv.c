/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: playerconv.c
 *  Usage: Playerfile conversion
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "player.h"

const char *classes[] = { "Mag", "Cle", "Lad", "Gue", "Dru" };

typedef u_int64_t	bitvector64_t;


/* VitaliaMUD 0.11 Playerfile Structure _____________________________________ */
#define OLD_MAX_NAME_LENGTH	12
#define OLD_MAX_PWD_LENGTH	16
#define OLD_MAX_MD5_LENGTH	32
#define OLD_MAX_TITLE_LENGTH	80
#define OLD_HOST_LENGTH		50
#define OLD_MAX_SKILLS		200
#define OLD_MAX_AFFECT		32

struct OLD_char_point_data {
   point_t hit, max_hit;
   point_t mana, max_mana;
   point_t move, max_move;

   point_t armor;
   point_t breath;

   gold_t gold;
   gold_t bank_gold;
   exp_t exp;

   point_t hitroll;
   point_t damroll;
};

struct OLD_char_special_data_saved {
   point_t alignment;
   idnum_t idnum;
   bitvector64_t act;

   bitvector64_t affected_by;
   point_t apply_saving_throw[5];
};

struct OLD_player_special_data_saved {
   PlayerSkill skills[OLD_MAX_SKILLS+1];
   int practices;
   point_t karma;
   point_t wimp_level;
   level_t freeze_level;
   level_t invis_level;
   room_vnum load_room;
   bitvector64_t pref;
   bitvector64_t chan;
   unsigned char bad_pws;
   signed char conditions[3];
   signed short clan;
   signed short clan_rank;

   short num_death;
   short num_traps;
   short num_incarnations;
   bitvector16_t was_class;

   char term_type;
   char credits;

   char spare2;
   char spare3;
   int spare4;
   int spare5;
   int spare6;
   int spare7;
};

struct OLD_affected_type {
   signed short type;
   signed short duration;
   signed char modifier;
   char location;
   bitvector64_t bitvector;

   struct OLD_affected_type *next;
};

typedef struct PlayerStore_0 {
   char name[OLD_MAX_NAME_LENGTH+1];
   char title[OLD_MAX_TITLE_LENGTH+1];
   char sex;
   char chclass;
   char chrace;
   level_t level;
   level_t trust;
   char sublevel;
   signed short hometown;
   int played;
   short weight;
   short height;

   char pwd[OLD_MAX_PWD_LENGTH+1];
   char md5pwd[OLD_MAX_MD5_LENGTH+1];
   char host[OLD_HOST_LENGTH+1];
   in_addr_t rawip;

   struct OLD_char_special_data_saved char_specials_saved;
   struct OLD_player_special_data_saved player_specials_saved;
   ChAbilities abilities;
   struct OLD_char_point_data points;
   struct OLD_affected_type affected[OLD_MAX_AFFECT];

   time_t time_birth;
   time_t time_creation;
   time_t time_access;
   time_t time_modify;
} PlayerStore_0;


/* Functions ________________________________________________________________ */
__attribute__((noreturn))
void error(const char *format, ...) {
  va_list args;

  va_start(args, format);
  vfprintf(stderr, format, args);
  va_end(args);

  fprintf(stderr, "\n");
  fflush(stderr);

  exit(1);
}

void transf_char(PlayerStore *dst, PlayerStore_0 *src) {
  int i, j;

  /* Player information */
  dst->idnum		= src->char_specials_saved.idnum;

  strncpy(dst->name, src->name, MAX_NAME_LENGTH);
  dst->name[MAX_NAME_LENGTH] = '\0';

  strncpy(dst->passwd, src->pwd, MAX_PWD_LENGTH);
  dst->passwd[MAX_PWD_LENGTH] = '\0';

  strncpy(dst->title, src->title, MAX_TITLE_LENGTH);
  dst->title[MAX_TITLE_LENGTH] = '\0';

  dst->sex		= src->sex;
  dst->chclass		= src->chclass;
  dst->chrace		= src->chrace;
  dst->level		= src->level;
  dst->sublevel		= src->sublevel;
  dst->invis_level	= src->player_specials_saved.invis_level;
  dst->freeze_level	= src->player_specials_saved.freeze_level;
  dst->flags		= src->char_specials_saved.act;
  dst->pref		= src->player_specials_saved.pref;
  dst->chan		=
    (src->player_specials_saved.chan & 0xFFFF) |
    ((src->player_specials_saved.chan & BIT(16)) ? CHN_LOG1 : 0) |
    ((src->player_specials_saved.chan & BIT(17)) ? CHN_LOG2 : 0);

  dst->was_class	= src->player_specials_saved.was_class;

  for (i = 0; i < AFF_BITVECTOR_SZ; i++)
    dst->affected_by[i]	=
      ((unsigned char *) &src->char_specials_saved.affected_by)[i];

  dst->karma		= src->player_specials_saved.karma;
  dst->wimp		= src->player_specials_saved.wimp_level;

  for (i = 0; i < NUM_CONDS; i++)
    dst->conditions[i]	= src->player_specials_saved.conditions[i];

  dst->weight		= src->weight;
  dst->height		= src->height;
  dst->practices	= src->player_specials_saved.practices;
  dst->load_room	= src->player_specials_saved.load_room;
  dst->hometown		= src->hometown;
  dst->clan_num		= src->player_specials_saved.clan;
  dst->clan_rank	= src->player_specials_saved.clan_rank;
  dst->num_death	= src->player_specials_saved.num_death;
  dst->num_traps	= src->player_specials_saved.num_traps;
  dst->num_incarnations	= src->player_specials_saved.num_incarnations;

  dst->term_type	= src->player_specials_saved.term_type;
  dst->credits		= src->player_specials_saved.credits;
  dst->bad_pws		= src->player_specials_saved.bad_pws;

  /* Abilities */
  dst->abilities	= src->abilities;

  /* Points */
  dst->points.hit	= src->points.hit;
  dst->points.max_hit	= src->points.max_hit;
  dst->points.mana	= src->points.mana;
  dst->points.max_mana	= src->points.max_mana;
  dst->points.move	= src->points.move;
  dst->points.max_move	= src->points.max_move;
  dst->points.align	= src->char_specials_saved.alignment;
  dst->points.armor	= src->points.armor;
  dst->points.breath	= src->points.breath;
  dst->points.hitroll	= src->points.hitroll;
  dst->points.damroll	= src->points.damroll;

  for (i = 0; i < 5; i++)
    dst->points.saving_throw[i] =
      src->char_specials_saved.apply_saving_throw[i];

  dst->points.gold	= src->points.gold;
  dst->points.bank_gold	= src->points.bank_gold;
  dst->points.exp	= src->points.exp;

  /* Affections */
  for (i = 0; i < MAX_AFFECT; i++) {
    dst->affected[i].type	= src->affected[i].type;
    dst->affected[i].duration	= src->affected[i].duration;
    dst->affected[i].location	= src->affected[i].location;
    dst->affected[i].modifier	= src->affected[i].modifier;
    for (j = 0; j < AFF_BITVECTOR_SZ; j++)
      dst->affected[i].bitvector[j] =
	((unsigned char *) &src->affected[i].bitvector)[j];
  }

  /* Skills */
  for (i = 0; i <= MAX_SKILLS; i++)
    dst->skills[i]		= src->player_specials_saved.skills[i];

  /* Time */
  dst->time.birth	= src->time_birth;
  dst->time.creation	= src->time_creation;
  dst->time.access	= src->time_access;
  dst->time.modify	= src->time_modify;
  dst->time.played	= src->played;

  /* Host */
  dst->rawip		= src->rawip;

  strncpy(dst->host, src->host, HOST_LENGTH);
  dst->host[HOST_LENGTH] = '\0';
}


int main(int argc, char **argv) {
  FILE *flOld, *flNew;
  PlayerStore_0 stOld;
  PlayerStore stNew;
  long size;
  int count = 0;

  if (argc < 3)
    error("usage: %s <old playerfile> <new playerfile>", argv[0]);

  if ((flOld = fopen(argv[1], "rb")) == NULL)
    error("unable to open source file '%s'", argv[1]);

  if ((flNew = fopen(argv[2], "wb")) == NULL)
    error("unable to open destination file '%s'", argv[2]);

  fprintf(stderr, "Old structure size: %5d\n", sizeof(PlayerStore_0));
  fprintf(stderr, "New structure size: %5d\n", sizeof(PlayerStore));

  fseek(flOld, 0L, SEEK_END);
  size = ftell(flOld);
  rewind(flOld);

  if (size % sizeof(PlayerStore_0)) {
    fclose(flOld);
    fclose(flNew);
    error("Original playerfile size does not match old structure size!!");
  }

  while (!feof(flOld)) {
    fread(&stOld, sizeof(PlayerStore_0), 1, flOld);

    if (feof(flOld))
      break;

    memset(&stNew, 0, sizeof(PlayerStore));
    transf_char(&stNew, &stOld);

    printf("[%3d %3s] %s\n",  stNew.level, classes[(int) stNew.chclass],
	   stNew.name);

    fwrite(&stNew, sizeof(PlayerStore), 1, flNew);
    count++;
  }

  fclose(flNew);
  fclose(flOld);
  printf("Done.  %d records converted.\n", count);

  return (EXIT_SUCCESS);
}
