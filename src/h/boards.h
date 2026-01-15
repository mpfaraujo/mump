/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: boards.h
 *  Usage: Header file for bulletin boards
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef BOARDS_H
#define BOARDS_H

/* Defines __________________________________________________________________ */
#define MAX_MESSAGE_LENGTH	4096	/* arbitrary -- change if needed */

/* Enums ____________________________________________________________________ */

/* Structures _______________________________________________________________ */
struct BoardMsg {
  SLIST_LINK(BoardMsg);	/* for the doubly-linked list			 */
  int type;		/* 1 for notice messages			 */
  long author;		/* author idnum					 */
  char *author_name;	/* author name					 */
  int level;		/* author level or rank (used in remove)	 */
  time_t time;		/* date/time of post				 */
  char *subject;	/* message subject				 */
  char *body;		/* message body					 */
};

struct Board {
  SLIST_LINK(Board);	/* for the doubly-linked list			 */
  ObjProto *obj;	/* object prototype for this board		 */
  short int clan;	/* id number of clan (0 = public board)		 */
  int read_lvl;		/* min level to read messages on this board	 */
  int write_lvl;	/* min level to write messages on this board	 */
  int remove_lvl;	/* min level to remove messages from this board	 */
  LIST_HEADER(BoardMsg) msgs;	/* list of messages			 */
};


/* Function prototypes ______________________________________________________ */
int init_boards(void);
int load_boards(void);
int save_boards(void);
int save_board_msgs(Board *);
void destroy_boards(void);


#endif /* BOARDS_H */
