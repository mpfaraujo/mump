/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: quest.h
 *  Usage: Header file for quest control
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

/* Enums ____________________________________________________________________ */
enum qst_states {
  qst_none,	// There is no quest
  qst_open,	// Quest is open for new players
  qst_closed	// Quest in progress, no new players
};

/* Structures _______________________________________________________________ */
struct quest_data {
  enum qst_states state;
  Character *owner;
  level_t min, max;
};

/* Global variables prototypes ______________________________________________ */
extern struct quest_data quest;
