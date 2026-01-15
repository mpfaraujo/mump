/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: house.h
 *  Usage: Header file for house control structures and functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef HOUSE_H
#define HOUSE_H

/* Macros ___________________________________________________________________ */
#define HOUSE_FLAGS(house)		((house)->flags)
#define HOUSE_FLAGGED(house, flag)	(IS_SET(HOUSE_FLAGS(house), (flag)))

/* Enums ____________________________________________________________________ */
enum {
  houseNoSave =		BIT_16(0)	/* No content saving		 */
};

typedef enum {
  housePrivate,				/* Private ownership		 */
  housePublic,				/* No owner, public house	 */
  houseClan				/* Clan house			 */
} house_owner_t;

/* Structures _______________________________________________________________ */
struct house_guest {
  SLIST_LINK(HouseGuest);
  idnum_t idnum;
};

struct house_data {
  SLIST_LINK(House);
  Room *room;			/* room of this house			 */
  house_owner_t ownership;	/* mode of house ownership		 */
  bitvector16_t flags;		/* house flags				 */
  time_t built;			/* date this house was built		 */
  time_t payment;		/* date of last house payment		 */
  long owner;			/* house owner idnum or clan number	 */
  long level;			/* min level or rank to enter house	 */
  LIST_HEADER(HouseGuest)
    guests;			/* list of house guests			 */
};


/* Global variable prototypes _______________________________________________ */
#ifndef HOUSE_C
extern LIST_HEADER(House) houses;	/* List of Houses		 */
extern const char *house_bits[];
extern const char *ownership_types[];
extern const char *ownership_t_nice[];
#endif


/* Function prototypes ______________________________________________________ */
House *find_house_by_vnum(room_vnum);
House *find_house_by_room(Room *);
void destroy_house(House *);
void houseCrashsave(House *);
void houseList(vmString *, char **);
void houseListGuests(Character *, House *);
void houseListrent(Character *, room_vnum);
void houseSaveDB(void);
void houseBootDB(void);
void houseSaveAll(void);
int houseCanEnter(Character *, Room *);
int houseCanDropObj(Room *, Object *);

#endif	/* HOUSE_H */
