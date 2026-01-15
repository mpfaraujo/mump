/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: ban.h
 *  Usage: Header file for banlist structures/functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef BAN_H
#define BAN_H


/* Constants ________________________________________________________________ */
#define MAX_BAN_NOTE_LENGTH	1024		/* Arbitrary */


/* Macros ___________________________________________________________________ */
#define BAN_FLAGS(ban)		((ban)->flags)
#define BAN_FLAGGED(ban, flag)	(IS_SET(BAN_FLAGS(ban), (flag)))


/* Enums ____________________________________________________________________ */
enum {
  ban_disabled	= BIT_16(0),	// Disabled ban
  ban_fake	= BIT_16(1),	// Fake ban
  ban_select	= BIT_16(2),	// Only select-players may enter
  ban_warn	= BIT_16(3)	// Will warn online gods when this ban is hit
};


/* Structures _______________________________________________________________ */
typedef struct ban_data Ban;

struct ban_data {
  SLIST_LINK(Ban);	// Doubly linked list support
  time_t created;	// Time the ban was created
  time_t expire;	// Time the ban will expire (0 = no expire)
  char *author;		// Ban's author
  level_t level;	// Ban level (LVL_IMPL = all, 0 = new)
  bitvector16_t flags;	// Ban flags
  in_addr_t addr;	// Address
  in_addr_t mask;	// Mask
  char shmask;		// Short mask (e.g.: 0xFFFFFF00 -> 24)
  char *site;		// Hostmask (e.g.: *.badsite.com)
  char *note;		// Ban description
};


/* Global variables _________________________________________________________ */
#ifndef BAN_C
extern LIST_HEADER(Ban) ban_list;
extern lh_Txt_t invalid_names;
#endif


/* Function prototypes ______________________________________________________ */
int allow_connect(in_addr_t, const char *);
int allow_new(Descriptor *);
int allow_login(Descriptor *, Character *);
void write_ban_list(void);
int Valid_Name(char *newname);
void Read_Invalid_List(void);
void Write_Invalid_List(void);

#endif /* BAN_H */
