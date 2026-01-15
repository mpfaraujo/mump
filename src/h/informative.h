/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: informative.h
 *  Usage: Header file for informative functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef INFORMATIVE_H
#define INFORMATIVE_H

/* Function prototypes ______________________________________________________ */
void show_obj_to_char(Object *, Character *, int);
void list_obj_to_char(lh_Object_t *, Character *, int, int);
void diag_char_to_char(Character *, Character *);
void look_at_char(Character *, Character *);
void list_one_char(Character *, Character *);
void list_char_to_char(Room *, Character *);
void look_at_room(Character *, int);
void look_in_direction(Character *, int);
void do_auto_exits(Character *);
void look_in_obj(Character *, char *);
char *find_exdesc(char *, ExDesc *);
void look_at_target(Character *, char *);
char *who_tag(Character *, char *);
int who_flags(Character *, Character *, Descriptor *, char *, int);

#endif	/* INFORMATIVE_H */
