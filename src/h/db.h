/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: db.h
 *  Usage: header file for database handling
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#ifndef DB_H
#define DB_H

#include "filepath.h"

/* Constants ________________________________________________________________ */
/* arbitrary constants used by index_boot() */
enum {
  DB_BOOT_WLD,
  DB_BOOT_MOB,
  DB_BOOT_OBJ,
  DB_BOOT_ZON,
  DB_BOOT_SHP,
  DB_BOOT_SPC,
  DB_BOOT_HOME,
  DB_BOOT_HLP
};


/* global variables */
extern int mini_mud;
extern int no_rent_check;
extern struct help_index_element *help_table;
extern int top_of_helpt;


/* functions */
void boot_world(void);
void boot_db(void);
void free_extra_descriptions(ExDesc *edesc);
void destroy_world(void);
void destroy_db(void);
void reset_time(void);
void build_player_index(void);
int count_alias_records(FILE *);
int count_hash_records(FILE *);
void index_boot(int);
void discrete_load(FILE *, int, char *);
bitvector_t asciiflag_conv(char *);
int bitv_conv(char *, unsigned char *, size_t);
char *parse_object(FILE *, int);
void get_one_line(FILE *, char *);
void load_help(FILE *);
int hsort(const void *, const void *);
void update_soft_obj_counters(void);
char *fread_string(FILE *, const char *);
void free_obj(Object *);
int file_to_string_alloc(const char *, char **);


struct help_index_element {
   char	*keyword;
   char *entry;
   int duplicate;
   int min_level;	/* -- jr - 27/06/99 */
};


#ifndef CONFIG_C
extern char	*OK;
extern char	*NOPERSON;
extern char	*NOEFFECT;
#endif

#endif /* DB_H */
