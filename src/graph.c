/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: graph.c
 *  Usage: various graph algorithms
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "character.h"
#include "zone.h"
#include "room.h"

#include "interpreter.h"
#include "handler.h"
#include "fight.h"
#include "db.h"
#include "spells.h"
#include "constants.h"


/* Command definitions ______________________________________________________ */
game_command_func do_track;

Command cmd_track	= { 1, POS_STANDING, do_track };


/* Local constants __________________________________________________________ */
#define BFS_ERROR		-1
#define BFS_ALREADY_THERE	-2
#define BFS_NO_PATH		-3


/* External variables _______________________________________________________ */
extern Command cmd_say;


/* Local structures _________________________________________________________ */
struct bfs_queue_struct {
  Room *room;
  char dir;
  struct bfs_queue_struct *next;
};


/* Local variables __________________________________________________________ */
static struct bfs_queue_struct *queue_head = 0, *queue_tail = 0;


/* Local function prototypes ________________________________________________ */
void bfs_enqueue(Room *room, int dir);
void bfs_dequeue(void);
void bfs_clear_queue(void);
int find_first_step(Room *src, Room *target);
void hunt_victim(Character * ch);


/* Utility macros ___________________________________________________________ */
#define MARK(room)	(SET_BIT(ROOM_FLAGS(room), ROOM_MARK))
#define UNMARK(room)	(REMOVE_BIT(ROOM_FLAGS(room), ROOM_MARK))
#define IS_MARKED(room)	(ROOM_FLAGGED(room, ROOM_MARK))
#define TOROOM(x, y)	((x)->exit[(y)]->room)
#define IS_CLOSED(x, y)	(EXIT_FLAGGED((x)->exit[(y)], EX_CLOSED))


/* Functions ________________________________________________________________ */
int VALID_EDGE(Room *x, int y)
{
  if (x->exit[y] == NULL || TOROOM(x, y) == NULL)
    return 0;
  if (mud.opt.track_doors == FALSE && IS_CLOSED(x, y))
    return 0;
  if (ROOM_FLAGGED(TOROOM(x, y), ROOM_NOTRACK) || IS_MARKED(TOROOM(x, y)))
    return 0;

  return 1;
}

/* Functions ________________________________________________________________ */
void bfs_enqueue(Room *room, int dir)
{
  struct bfs_queue_struct *curr;

  CREATE(curr, struct bfs_queue_struct, 1);
  curr->room = room;
  curr->dir = dir;
  curr->next = 0;

  if (queue_tail) {
    queue_tail->next = curr;
    queue_tail = curr;
  } else
    queue_head = queue_tail = curr;
}


void bfs_dequeue(void)
{
  struct bfs_queue_struct *curr;

  curr = queue_head;

  if (!(queue_head = queue_head->next))
    queue_tail = 0;
  free(curr);
}


void bfs_clear_queue(void)
{
  while (queue_head)
    bfs_dequeue();
}


/* find_first_step: given a source room and a target room, find the first
 * step on the shortest path from the source to the target.
 *
 * Intended usage: in mobile_activity, give a mob a dir to go if they're
 * tracking another mob or a PC.  Or, a 'track' skill for PCs.
 */
int find_first_step(Room *src, Room *target)
{
  Zone *zone;
  Room *curr_room;
  int curr_dir;

  if (!src || !target) {
    flog(logError, 0, "Illegal value %p or %p passed to find_first_step.",
	src, target);
    return (BFS_ERROR);
  }
  if (src == target)
    return (BFS_ALREADY_THERE);

  /* clear marks first, some OLC systems will save the mark. */
  LIST_FOR(zones, zone, zone_list) LIST_FOR(zone->rooms, curr_room, in_zone)
    UNMARK(curr_room);

  MARK(src);

  /* first, enqueue the first steps, saving which direction we're going. */
  for (curr_dir = 0; curr_dir < NUM_OF_DIRS; curr_dir++)
    if (VALID_EDGE(src, curr_dir)) {
      MARK(TOROOM(src, curr_dir));
      bfs_enqueue(TOROOM(src, curr_dir), curr_dir);
    }
  /* now, do the classic BFS. */
  while (queue_head) {
    if (queue_head->room == target) {
      curr_dir = queue_head->dir;
      bfs_clear_queue();
      return (curr_dir);
    } else {
      for (curr_dir = 0; curr_dir < NUM_OF_DIRS; curr_dir++)
	if (VALID_EDGE(queue_head->room, curr_dir)) {
	  MARK(TOROOM(queue_head->room, curr_dir));
	  bfs_enqueue(TOROOM(queue_head->room, curr_dir), queue_head->dir);
	}
      bfs_dequeue();
    }
  }

  return (BFS_NO_PATH);
}


/*********************************************************
 * Functions and Commands which use the above functions. *
 *********************************************************/

ACMD(do_track)
{
  Character *vict;
  int dir;

  /* The character must have the track skill. */
  if (IS_NPC(ch) || !GET_SKILL_PRAC(ch, SKILL_TRACK)) {
    ch_printf(ch, "Você não tem idéia de como fazer isso.\r\n");
    return;
  }
  one_argument(argument, arg);
  if (!*arg) {
    ch_printf(ch, "Quem você está tentando rastrear?\r\n");
    return;
  }
  /* The person can't see the victim. */
  if (!(vict = get_char_vis(ch, arg, NULL, FIND_CHAR_WORLD))) {
    send_to_char(NOPERSON, ch);
    return;
  }
  /* We can't track the victim. */
  if (AFF_FLAGGED(vict, AFF_NOTRACK)) {
    ch_printf(ch, "Você não encontra nenhum caminho.\r\n");
    return;
  }

  /* 101 is a complete failure, no matter what the proficiency. */
  if (number(0, 101) >= GET_SKILL_PRAC(ch, SKILL_TRACK)) {
    int tries = 10;
    /* Find a random direction. :) */
    do {
      dir = number(0, NUM_OF_DIRS - 1);
    } while (!CAN_GO(ch, dir) && --tries);
    ch_printf(ch, "Você encontra um caminho a %s daqui!\r\n", dirs_pt[dir]);
    return;
  }

  /* They passed the skill check. */
  dir = find_first_step(IN_ROOM(ch), IN_ROOM(vict));

  switch (dir) {
    case BFS_ERROR:
      ch_printf(ch, "Hmm.. algo parece ter saído errado.\r\n");
      break;
    case BFS_ALREADY_THERE:
      ch_printf(ch, "Você já está na mesma sala!!\r\n");
      break;
    case BFS_NO_PATH:
      ch_printf(ch, "Você não é capaz de sentir um caminho daqui.\r\n");
      break;
    default:	/* Success! */
      ch_printf(ch, "Você encontra um caminho a %s daqui!\r\n", dirs_pt[dir]);
      break;
  }
}


void hunt_victim(Character * ch)
{
  int dir;
  Character *target;

  if (!ch || !HUNTING(ch) || FIGHTING(ch))
    return;

  /* make sure the char still exists */
  LIST_FOR(character_list, target, l_global)
    if (HUNTING(ch) == target)
      break;

  if (!target) {
    CALL_COMMAND(ch, cmd_say, "Maldição!  Perdi minha presa!!");
    HUNTING(ch) = NULL;
    return;
  }
  if ((dir = find_first_step(IN_ROOM(ch), IN_ROOM(target))) < 0) {
    sprintf(buf, "Maldição!  Eu perdi %s!", ELEA(target));
    CALL_COMMAND(ch, cmd_say, buf);
    HUNTING(ch) = NULL;
  } else {
    perform_move(ch, dir, 1);
    if (IN_ROOM(ch) == IN_ROOM(HUNTING(ch)))
      hit(ch, HUNTING(ch), TYPE_UNDEFINED);
  }
}
