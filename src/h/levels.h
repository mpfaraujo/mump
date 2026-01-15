/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: levels.h
 *  Usage: Level list
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef LEVELS_H
#define LEVELS_H

/*
 * **DO**NOT** blindly change the number of levels in your MUD merely by
 * changing these numbers and without changing the rest of the code to match.
 * Other changes throughout the code are required.  See coding.doc for
 * details.
 *
 * LVL_IMPL should always be the HIGHEST possible immortal level, and
 * LVL_IMMORT should always be the LOWEST immortal level.  The number of
 * mortal levels will always be LVL_IMMORT - 1.
 */
enum {			/* Levels */
  LVL_IMPL		= 110,
  LVL_CREATOR		= 109,
  LVL_GRGOD		= 108,
  LVL_GOD		= 107,
  LVL_DEMIGOD		= 106,
  LVL_GRIMM		= 105,
  LVL_ANCIENT		= 104,
  LVL_IMM3		= 103,
  LVL_IMM2		= 102,
  LVL_IMMORT		= 101
};

enum {			/* God sublevels */
  LVL_DEMI_NEWBIE	= 0,
  LVL_DEMI_QUEST	= 1,
  LVL_DEMI_REINC	= 2
};

#endif	/* LEVELS_H */
