/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: spirits.h
 *  Usage: Header file for functions handling spirits of dead players
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

/* Enums ____________________________________________________________________ */
enum ar_return {
  ar_skip,		// Leave corpse at place, ignore
  ar_dropobjs,		// Extract corpse, leave objs in room
  ar_extract		// Extract corpse and all its contents
};

/* Function prototypes ______________________________________________________ */
enum ar_return AutoRaise_corpse(Object *);
void Raise_offline(Character *, Object *);
void Raise_online(Character *, Character *, Object *, Room *, int);
