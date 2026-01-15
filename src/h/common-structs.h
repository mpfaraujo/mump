/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: common-structs.h
 *  Usage: Common structures for characters, mobiles and rooms
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef COMMON_STRUCTS_H
#define COMMON_STRUCTS_H

/* Extra description: used in objects, mobiles, and rooms */
struct ExDesc {
  char	*keyword;			/* Keyword in look/examine	 */
  char	*description;			/* What to see			 */
  ExDesc *next;				/* Next in list			 */
};

struct ExField {
  char	*name;				/* Name of extra field		 */
  char	*value;				/* Contents			 */
  ExField *next;			/* Next in list			 */
};

struct dice_t {
  point_t num;
  point_t size;
  point_t bonus;
};

#define DICE(num, size, bonus)	((dice_t) { (num), (size), (bonus) })

#endif	/* COMMON_STRUCTS_H */
