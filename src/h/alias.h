/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: alias.h
 *  Usage: Alias functions and structures
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef ALIAS_H
#define ALIAS_H

#include "player.h"

/* Enums ____________________________________________________________________ */
enum {
  alActive = BIT_16(0),		/* Active alias, to prevent recursivity	 */
};

/* Constants ________________________________________________________________ */
#define ALIAS_SEP_CHAR	';'
#define ALIAS_VAR_CHAR	'$'
#define ALIAS_GLOB_CHAR	'*'

/* Structures _______________________________________________________________ */
/* Function prototypes ______________________________________________________ */
vmReturn read_aliases(Character *);
vmReturn write_aliases(Character *);
void free_alias(Alias *);
void remove_alias(Character *, Alias *);
void clear_aliases(Character *);
Alias *find_alias(Character *, const char *);
int perform_alias(Descriptor *, char *);
void delete_aliases(Character *);

#endif	/* ALIAS_H */
