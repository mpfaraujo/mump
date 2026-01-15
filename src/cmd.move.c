/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmd.move.c
 *  Usage: movement commands, door handling, & sleep/rest/etc state
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "room.h"
#include "mobile.h"
#include "object.h"

#include "interpreter.h"
#include "special.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
#include "house.h"
#include "constants.h"
#include "informative.h"

/* Command definitions ______________________________________________________ */
game_command_func do_move;
game_command_func do_gen_door;
game_command_func do_knock;
game_command_func do_enter;
game_command_func do_leave;
game_command_func do_stand;
game_command_func do_sit;
game_command_func do_rest;
game_command_func do_meditate;
game_command_func do_sleep;
game_command_func do_wake;
game_command_func do_follow;
game_command_func do_fly;

Command cmd_north	= { 0, POS_STANDING, do_move };
Command cmd_east	= { 0, POS_STANDING, do_move };
Command cmd_south	= { 0, POS_STANDING, do_move };
Command cmd_west	= { 0, POS_STANDING, do_move };
Command cmd_up		= { 0, POS_STANDING, do_move };
Command cmd_down	= { 0, POS_STANDING, do_move };
Command cmd_northwest	= { 0, POS_STANDING, do_move };
Command cmd_northeast	= { 0, POS_STANDING, do_move };
Command cmd_southeast	= { 0, POS_STANDING, do_move };
Command cmd_southwest	= { 0, POS_STANDING, do_move };
Command cmd_open	= { 0, POS_SITTING, do_gen_door };
Command cmd_close	= { 0, POS_SITTING, do_gen_door };
Command cmd_lock	= { 0, POS_SITTING, do_gen_door };
Command cmd_unlock	= { 0, POS_SITTING, do_gen_door };
Command cmd_pick	= { 0, POS_SITTING, do_gen_door };
Command cmd_knock	= { 0, POS_STANDING, do_knock };
Command cmd_enter	= { 0, POS_STANDING, do_enter };
Command cmd_leave	= { 0, POS_STANDING, do_leave };
Command cmd_stand	= { 0, POS_RESTING, do_stand };
Command cmd_sit		= { 0, POS_RESTING, do_sit };
Command cmd_rest	= { 0, POS_RESTING, do_rest };
Command cmd_meditate	= { 0, POS_MEDITATING, do_meditate };
Command cmd_sleep	= { 0, POS_MEDITATING, do_sleep };
Command cmd_wake	= { 0, POS_MEDITATING, do_wake };
Command cmd_follow	= { 0, POS_RESTING, do_follow };
Command cmd_fly		= { 0, POS_STANDING, do_fly };
Command cmd_land	= { 0, POS_STANDING, do_fly };


/* External function prototypes _____________________________________________ */
void death_cry(Character *ch);

/* Functions ________________________________________________________________ */

void hit_death_trap(Character *ch)
{
  Room * room = IN_ROOM(ch);
  Object * obj;

  if (IS_PC(ch)) {
    GET_LOADROOM(ch) = NOWHERE;		/* -- jr - 10/07/99 */
    GET_NUM_TRAPS(ch)++;
    if (ch->desc)
      SET_BIT(DSC_FLAGS(ch->desc), DSC_PAUSE);
  }
  log(logBrf | logFile, LVL_IMMORT, "%s hit death trap #%d (%s)",
      GET_NAME(ch), room->vnum, room->name);
  death_cry(ch);
  extract_char(ch);

  /* purge death trap contents */
  if (room) {
    if (mud.opt.dump_dts)
      while ((obj = LIST_HEAD(room->contents)))
	destroy_object(obj);
    else
      while ((obj = LIST_HEAD(room->contents))) {
	obj_from_room(obj);
	obj_to_room(obj, r_store_room);
      }
  }
}


/* do_simple_move assumes
 *    1. That there is no master and no followers.
 *    2. That the direction exists.
 *
 *   Returns :
 *   1 : If succes.
 *   0 : If fail
 */
int do_simple_move(Character *ch, int dir, int need_specials_check)
{
  Character *tch;
  int need_movement;

  Room * was_in = IN_ROOM(ch);
  Room * to_room = EXIT(ch, dir)->room;

  /*
   * Trigger event-driven special procedures.
   */
  if (need_specials_check && event_special(ch, spEvDepart, dir))
    return (0);

  /* charmed? */
  if (AFF_FLAGGED(ch, AFF_CHARM)
      && ch->master
      && IN_ROOM(ch) == IN_ROOM(ch->master)
      && !(IS_MOUNTED(ch) && ch->master != MOUNTED(ch))) {
    send_to_char("A idéia de deixar seu mestre faz você chorar.\r\n", ch);
    act("$n desata a chorar.", FALSE, ch, 0, 0, TO_ROOM);
    return (0);
  }

  /* if this room or the one we're going to needs a boat, check for one */
  if ((SECT(was_in) == SECT_WATER_NOSWIM) ||
      (SECT(to_room) == SECT_WATER_NOSWIM)) {
    if (!can_walk_on_water(ch)) {
      send_to_char("Você precisa de um bote para ir para lá.\r\n", ch);
      return (0);
    }
  }

  /* move points needed is avg. move loss for src and destination sect type */
  need_movement = (movement_loss[SECT(was_in)] +
		   movement_loss[SECT(to_room)]) / 2;

  if (IS_DEAD(ch) || AFF_FLAGGED(ch, AFF_LIGHT))
    need_movement = 0;
  else if (AFF_FLAGGED(ch, AFF_FLYING))
    need_movement = 1;

  if (GET_MOVE(ch) < need_movement && IS_PC(ch)) {
    if (need_specials_check && ch->master)
      act("Você está muito cansad$r para seguir.", FALSE, ch, NULL, NULL, TO_CHAR);
    else {
      act("Você está muito cansad$r.", FALSE, ch, NULL, NULL, TO_CHAR);
      if (IS_MOUNTED(ch))
        send_to_char("Sua montaria parece cansada demais...\r\n", MOUNTED(ch));
    }

    return (0);
  }

  if (roomCanEnter(ch, NULL, to_room) != RCE_OK)
    return (0);

  if (GET_LEVEL(ch) < LVL_IMMORT && IS_PC(ch) && !IS_MOUNTING(ch))
    GET_MOVE(ch) -= need_movement;

  if (EXIT_FLAGGED(EXIT(ch, dir), EX_CLOSED)) {
    if (door_name(EXIT(ch, dir))) {
      ch_printf(ch, "Você atravessa %s com facilidade.\r\n\n",
		door_name(EXIT(ch, dir)));
    } else
      ch_printf(ch, "Você atravessa o caminho com facilidade.\r\n\n");
  }

  sprintf(buf2, "%s segue para %s", GET_NAME(ch), dirs_pt[dir]);
  if (EXIT_FLAGGED(EXIT(ch, dir), EX_CLOSED)) {
    if (door_name(EXIT(ch, dir)))
      sprintf(END_OF(buf2), ", atravessando %s fechad%c!!",
	      door_name(EXIT(ch, dir)), EXIT(ch, dir)->genre == SEX_FEMALE ?
	      'a' : 'o');
    else
      sprintf(END_OF(buf2), ", atravessando o caminho fechado!!");
  } else
    strcat(buf2, ".");
  CAP(buf2);

  LIST_FOR(IN_ROOM(ch)->people, tch, l_room) {
    if (tch->desc == NULL || !AWAKE(tch))
      continue;
    if (tch == ch || !CAN_SEE(tch, ch))
      continue;
    if (IS_DEAD(ch) && ALIVE(tch) && !AFF_FLAGGED(tch, AFF_TALKDEAD) &&
	GET_LEVEL(tch) < LVL_DEMIGOD)
      continue;

    if (AFF_FLAGGED(ch, AFF_SNEAK)) {
      if (GET_LEVEL(tch) < LVL_DEMIGOD)
	continue;
      else
	ch_printf(tch, "(sneak) %s\r\n", buf2);
    } else
      ch_printf(tch, "%s\r\n", buf2);
  }

  char_from_room(ch);
  char_to_room(ch, to_room);

  sprintf(buf2, "%s chegou.", GET_NAME(ch));
  CAP(buf2);

  LIST_FOR(IN_ROOM(ch)->people, tch, l_room) {
    if (tch->desc == NULL || !AWAKE(tch))
      continue;
    if (tch == ch || !CAN_SEE(tch, ch))
      continue;
    if (IS_DEAD(ch) && ALIVE(tch) && !AFF_FLAGGED(tch, AFF_TALKDEAD) &&
	GET_LEVEL(tch) < LVL_DEMIGOD)
      continue;

    if (AFF_FLAGGED(ch, AFF_SNEAK)) {
      if (GET_LEVEL(tch) < LVL_DEMIGOD)
	continue;
      else
	ch_printf(tch, "(sneak) %s\r\n", buf2);
    } else
      ch_printf(tch, "%s\r\n", buf2);
  }

  if (ch->desc != NULL)
    look_at_room(ch, false);

  /*
   * Trigger event-driven special procedures.
   */
  event_special(ch, spEvArrive);

  if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_DEATH) && GET_LEVEL(ch) < LVL_IMMORT) {
    hit_death_trap(ch);
    return (0);
  }

  return (1);
}


int perform_move(Character *ch, int dir, int need_specials_check)
{
  Room *was_in;
  Follower *k, *next;

  if (ch == NULL || dir < 0 || dir >= NUM_OF_DIRS || FIGHTING(ch))
    return (0);
  else if (AFF_FLAGGED(ch, AFF_PARALYSE))
    send_to_char("Você não pode se mover!\r\n", ch);
  else if (IS_MOUNTING(ch))
    send_to_char("Ordene sua montaria para isso.\r\n", ch);
  else if (!EXIT(ch, dir) || !EXIT(ch, dir)->room)
    send_to_char("Ah, você não pode ir para esta direção...\r\n", ch);
  else if (EXIT_FLAGGED(EXIT(ch, dir), EX_CLOSED) &&
	   (EXIT_FLAGGED(EXIT(ch, dir), EX_GHOSTPROOF) || ALIVE(ch)) &&
	   !HAS_HOLYPOWER(ch, LVL_DEMIGOD)) {
    if (door_name(EXIT(ch, dir))) {
      sprintf(buf2, "%s parece estar fechad%s.\r\n", door_name(EXIT(ch, dir)),
	      (EXIT(ch, dir)->genre == SEX_FEMALE) ? "a" : "o");
      CAP(buf2);
      send_to_char(buf2, ch);
    } else
      send_to_char("Este caminho parece estar fechado.\r\n", ch);
  } else {
    if (!ch->followers && !IS_MOUNTED(ch)) /* CHANGED */
      return (do_simple_move(ch, dir, need_specials_check));

    was_in = IN_ROOM(ch);
    if (!do_simple_move(ch, dir, need_specials_check))
      return (0);

    if (IS_MOUNTED(ch)) { /* IMPLEMENTED */
      act("Você segue com $N.\r\n", FALSE, MOUNTED(ch), 0, ch, TO_CHAR);
      do_simple_move(MOUNTED(ch), dir, need_specials_check);
    }

    for (k = ch->followers; k; k = next) {
      next = k->next;
      if ((IN_ROOM(k->follower) == was_in) &&
	  (GET_POS(k->follower) >= POS_STANDING)) {
	act("Você segue $N.\r\n", FALSE, k->follower, 0, ch, TO_CHAR);
	perform_move(k->follower, dir, 1);
      }
    }
    return (1);
  }
  return (0);
}


ACMD(do_move)
{
  const Command *command_array[] = {
    &cmd_north, &cmd_east, &cmd_south, &cmd_west, &cmd_up, &cmd_down,
    &cmd_northwest, &cmd_northeast, &cmd_southeast, &cmd_southwest,
    NULL
  };
  int subcmd;

  for (subcmd = 0; command_array[subcmd]; subcmd++)
    if (cmd == command_array[subcmd])
      break;

  if (!command_array[subcmd])
    return;

  perform_move(ch, subcmd, 1);
}


int find_door(Character *ch, char *type, char *dir, const char *cmdname)
{
  int door, r;
  const char **array_abbr = abbr_dirs;
  const char **array_full = dirs;

  if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_PT)) {
    array_abbr = abbr_dirs_pt;
    array_full = dirs_pt;
  }

  /* (TODO isname) */
  transl_name(type);

  if (*dir) {			/* a direction was specified */
    if ((door = search_block(dir, array_abbr, FALSE)) == -1)	/* Partial Match */
      if ((door = search_block(dir, array_full, FALSE)) == -1) {
	ch_printf(ch, "Isso não é uma direção.\r\n");
	return (-1);
      }
    if (EXIT(ch, door)) {
      if (EXIT(ch, door)->keyword) {
	if (isname(type, EXIT(ch, door)->keyword))
	  return (door);
	else {
	  ch_printf(ch, "Você não vê %s aqui.\r\n", type);
	  return (-1);
	}
      } else
	return (door);
    } else {
      ch_printf(ch, "Você não vê nada que possa %s aqui.\r\n", cmdname);
      return (-1);
    }
  } else {			/* try to locate the keyword */
    if (!*type) {
      ch_printf(ch, "O que você deseja %s?\r\n", cmdname);
      return (-1);
    }

    for (r = 2; r >= (mud.opt.use_abbrevs ? 1 : 2); r--)
      for (door = 0; door < NUM_OF_DIRS; door++) {
	if (!EXIT(ch, door) || !EXIT(ch, door)->keyword)
	  continue;
	if (isname(type, EXIT(ch, door)->keyword) != r)
	  continue;

	return (door);
      }

    /* -- jr - Mar06/2000
     * This enables you to open or close a door typing only the direction
     */
    if ((door = search_block(type, array_abbr, FALSE)) < 0)
      if ((door = search_block(type, array_full, FALSE)) < 0) {
	ch_printf(ch, "Não parece ter um(a) %s aqui.\r\n", type);
	return (-1);
      }

    if (EXIT(ch, door))
      return (door);

    ch_printf(ch, "Não há nada nesta direção.\r\n");
    return (-1);
  }
}


Object *has_key(Character *ch, obj_vnum key)
{
  Object *o;

  LIST_FOR(ch->carrying, o, l_content)
    if (CAN_SEE_OBJ(ch, o) && GET_OBJ_VNUM(o) == key)
      return (o);

  if ((o = GET_EQ(ch, WEAR_HOLD)))
    if (CAN_SEE_OBJ(ch, o) && GET_OBJ_VNUM(o) == key)
      return (o);

  return (NULL);
}



#define NEED_OPEN	(1 << 0)
#define NEED_CLOSED	(1 << 1)
#define NEED_UNLOCKED	(1 << 2)
#define NEED_LOCKED	(1 << 3)

const char *cmd_door[][3] =
{
  { "abrir",      "abre",      "abert"      },
  { "fechar",     "fecha",     "fechad"     },
  { "destrancar", "destranca", "destrancad" },
  { "trancar",    "tranca",    "trancad"    },
  { "destrancar", "destranca", "destrancad" }
};

const int flags_door[] =
{
  NEED_CLOSED | NEED_UNLOCKED,
  NEED_OPEN,
  NEED_CLOSED | NEED_LOCKED,
  NEED_CLOSED | NEED_UNLOCKED,
  NEED_CLOSED | NEED_LOCKED
};


#define EXITN(room, door)		((room)->exit[door])
#define OPEN_DOOR(room, door)	\
		(TOGGLE_BIT(EXITN(room, door)->flags, EX_CLOSED))
#define LOCK_DOOR(room, door)	\
		(TOGGLE_BIT(EXITN(room, door)->flags, EX_LOCKED))

#define OPEN_CONT(obj)	\
		(TOGGLE_BIT(GET_OBJ_VAL(obj, 1), CONT_CLOSED))
#define LOCK_CONT(obj)	\
		(TOGGLE_BIT(GET_OBJ_VAL(obj, 1), CONT_LOCKED))

void do_doorcmd_door(Character *ch, int door, int scmd)
{
  Room *other_room = NULL;
  Exit *back = NULL;
  char *dn;

  sprintf(buf, "$n %s ", cmd_door[scmd][1]);
  if ((other_room = EXIT(ch, door)->room))
    if ((back = other_room->exit[rev_dir[door]]) != NULL)
      if (back->room != IN_ROOM(ch) || !EXIT_FLAGGED(back, EX_ISDOOR))
	back = NULL;

  switch (scmd) {
    case SCMD_OPEN:
    case SCMD_CLOSE:
      OPEN_DOOR(IN_ROOM(ch), door);
      if (back)
	OPEN_DOOR(other_room, rev_dir[door]);
      ch_print(ch, OK);
      break;
    case SCMD_UNLOCK:
    case SCMD_LOCK:
      LOCK_DOOR(IN_ROOM(ch), door);
      if (back)
	LOCK_DOOR(other_room, rev_dir[door]);
      ch_print(ch, "*Click*\r\n");
      break;
    case SCMD_PICK:
      LOCK_DOOR(IN_ROOM(ch), door);
      if (back)
	LOCK_DOOR(other_room, rev_dir[door]);
      ch_printf(ch, "A fechadura facilmente rende-se às suas habilidades.\r\n");
      strcpy(buf, "$n habilmente arromba a fechadura d");
      break;
  }

  /* Notify the room */
  dn = door_name(EXIT(ch, door));
  sprintf(END_OF(buf), "%s.", dn ? dn : "a porta");
  act(buf, FALSE, ch, NULL, NULL, TO_ROOM);

  /* Notify the other room */
  if ((scmd == SCMD_OPEN || scmd == SCMD_CLOSE) && back) {
    dn = door_name(back);
    sprintf(buf, "%s é %s%s pelo outro lado.\r\n",
	 (dn ? dn : "a porta"), cmd_door[scmd][2],
	 (back->genre == SEX_FEMALE) ? "a" : "o");
    send_to_room(buf, other_room);
  }
}


void do_doorcmd_cont(Character *ch, Object *obj, int scmd)
{
  sprintf(buf, "$n %s $p.", cmd_door[scmd][1]);

  switch (scmd) {
    case SCMD_OPEN:
    case SCMD_CLOSE:
      OPEN_CONT(obj);
      ch_print(ch, OK);
      break;
    case SCMD_UNLOCK:
    case SCMD_LOCK:
      LOCK_CONT(obj);
      ch_print(ch, "*Click*\r\n");
      break;
    case SCMD_PICK:
      LOCK_CONT(obj);
      ch_printf(ch, "A fechadura facilmente rende-se a suas habilidades.\r\n");
      break;
  }

  /* Notify the room */
  if (obj->in_room != NULL)
    act(buf, FALSE, ch, obj, NULL, TO_ROOM);
}


int ok_pick(Character *ch, obj_vnum keynum, int pickproof, int scmd)
{
  int percent;

  percent = number(1, 101);

  if (scmd == SCMD_PICK) {
    if (keynum == NOTHING)
      ch_printf(ch, "Estranho - você não parece encontrar o buraco da fechadura.\r\n");
    else if (pickproof)
      ch_printf(ch, "A fechadura parece resistir às suas tentativas de destravá-la.\r\n");
    else if (IS_NPC(ch) || percent > GET_SKILL_PRAC(ch, SKILL_PICK_LOCK)
	     || PLR_FLAGGED(ch, PLR_TRNS))
      ch_printf(ch, "Você falhou em destravar a fechadura.\r\n");
    else
      return (1);
    return (0);
  }
  return (1);
}


#define DOOR_IS_OPENABLE(ch, obj, door)					\
  ((obj) ?								\
   (GET_OBJ_TYPE(obj) == ITEM_CONTAINER &&				\
    OBJVAL_FLAGGED(obj, CONT_CLOSEABLE)) :				\
   (EXIT_FLAGGED(EXIT(ch, door), EX_ISDOOR)))

#define DOOR_IS_OPEN(ch, obj, door)					\
  ((obj) ?								\
   (!OBJVAL_FLAGGED(obj, CONT_CLOSED)) :				\
   (!EXIT_FLAGGED(EXIT(ch, door), EX_CLOSED)))

#define DOOR_IS_UNLOCKED(ch, obj, door)					\
  ((obj) ?								\
   (!OBJVAL_FLAGGED(obj, CONT_LOCKED)) :				\
   (!EXIT_FLAGGED(EXIT(ch, door), EX_LOCKED)))

#define DOOR_IS_PICKPROOF(ch, obj, door)				\
  ((obj) ?								\
   (OBJVAL_FLAGGED(obj, CONT_PICKPROOF)) :				\
   (EXIT_FLAGGED(EXIT(ch, door), EX_PICKPROOF)))

#define DOOR_IS_CLOSED(ch, obj, door)	(!(DOOR_IS_OPEN(ch, obj, door)))
#define DOOR_IS_LOCKED(ch, obj, door)	(!(DOOR_IS_UNLOCKED(ch, obj, door)))
#define DOOR_KEY(ch, obj, door)		((obj) ? (GET_OBJ_VAL(obj, 2)) : \
					(EXIT(ch, door)->key))

void set_key_timer(Character *ch, Object *obj)
{
  if (IS_NPC(ch) && !AFF_FLAGGED(ch, AFF_CHARM))
    return;
  if (GET_OBJ_TIMER(obj) > 0 && GET_OBJ_TIMER(obj) <= 12)
    return;
  GET_OBJ_TIMER(obj) = 12;
}

ACMD(do_gen_door)
{
  const Command *command_array[] = {
    &cmd_open, &cmd_close, &cmd_unlock, &cmd_lock, &cmd_pick, NULL
  };

  int subcmd, door = -1;
  obj_vnum keynum;
  char type[MAX_INPUT_LENGTH], dir[MAX_INPUT_LENGTH];
  Object *obj = NULL, *key = NULL;
  Character *victim = NULL;

  for (subcmd = 0; command_array[subcmd]; subcmd++)
    if (command_array[subcmd] == cmd)
      break;
  if (!command_array[subcmd])
    return;

  if (!ALIVE(ch)) {
    act("Como??? Você está mort$r!!", FALSE, ch, NULL, NULL, TO_CHAR);
    return;
  }

  skip_spaces(&argument);
  if (!*argument) {
    sprintf(buf, "%s o quê?\r\n", cmd_door[subcmd][0]);
    ch_print(ch, CAP(buf));
    return;
  }

  two_arguments(argument, type, dir);
  if (!generic_find(type, FIND_OBJ_INV | FIND_OBJ_ROOM, ch, &victim, &obj))
    door = find_door(ch, type, dir, cmd_door[subcmd][0]);

  if (obj == NULL && door == -1)
    return;

  keynum = DOOR_KEY(ch, obj, door);

  if (!(DOOR_IS_OPENABLE(ch, obj, door)))
    act("Você não pode $F isso!", FALSE, ch, 0, cmd_door[subcmd][0], TO_CHAR);
  else if (!DOOR_IS_OPEN(ch, obj, door) &&
	   IS_SET(flags_door[subcmd], NEED_OPEN))
    send_to_char("Mas já está fechado!\r\n", ch);
  else if (!DOOR_IS_CLOSED(ch, obj, door) &&
	   IS_SET(flags_door[subcmd], NEED_CLOSED))
    send_to_char("Mas já está aberto!\r\n", ch);
  else if (!(DOOR_IS_LOCKED(ch, obj, door)) &&
	   IS_SET(flags_door[subcmd], NEED_LOCKED))
    send_to_char("Oh.. não estava trancada, depois de tudo..\r\n", ch);
  else if (!(DOOR_IS_UNLOCKED(ch, obj, door)) &&
	   IS_SET(flags_door[subcmd], NEED_UNLOCKED))
    send_to_char("Parece estar trancado.\r\n", ch);
  else {
    if ((subcmd == SCMD_LOCK || subcmd == SCMD_UNLOCK) &&
	!HAS_HOLYPOWER(ch, LVL_GOD)) {
      if ((key = has_key(ch, keynum)) == NULL) {
	send_to_char("Você não parece ter a chave apropriada.\r\n", ch);
	return;
      } else
	set_key_timer(ch, key);
    }

    if (!obj && !HAS_HOLYPOWER(ch, LVL_DEMIGOD))
      if ((subcmd == SCMD_OPEN && EXIT_FLAGGED(EXIT(ch, door), EX_DENY_OPEN)) ||
	  (subcmd == SCMD_CLOSE && EXIT_FLAGGED(EXIT(ch, door), EX_DENY_CLOSE))) {
	ch_printf(ch, "Você não faz idéia de como %s %s.\r\n",
		  cmd_door[subcmd][0], door_name(EXIT(ch, door)));
	return;
      }

    if (ok_pick(ch, keynum, DOOR_IS_PICKPROOF(ch, obj, door), subcmd)) {
      if (obj)
	do_doorcmd_cont(ch, obj, subcmd);
      else
	do_doorcmd_door(ch, door, subcmd);
    }
  }
}


ACMD(do_knock) {
  int door = -1;
  char type[MAX_INPUT_LENGTH], dir[MAX_INPUT_LENGTH];
  const char *my_door_name;
  Room *dest;
  Character *tch;

  if (!ch->desc)
    return;
  if (!ALIVE(ch)) {
    act("Como??? Você está mort$r!!", FALSE, ch, NULL, NULL, TO_CHAR);
    return;
  }

  argument = two_arguments(argument, type, dir);
  if ((door = find_door(ch, type, dir, "bater")) < 0)
    return;

  if (!EXIT_FLAGGED(EXIT(ch, door), EX_ISDOOR))
    ch_printf(ch, "Não há porta para se bater nessa direção.\r\n");
  else if (!EXIT_FLAGGED(EXIT(ch, door), EX_CLOSED))
    ch_printf(ch, "Mas a passagem já está aberta!\r\n");
  else {
    if ((my_door_name = door_name(EXIT(ch, door))) == NULL)
      my_door_name = "a porta";

    if (!EXIT_FLAGGED(EXIT(ch, door), EX_KNOCKABLE)) {
      ch_printf(ch, "Não dá para bater n%s.!\r\n", my_door_name);
      return;
    }

    sprintf(buf, "$n bate n%s.", my_door_name);
    act(buf, TRUE, ch, NULL, NULL, TO_CHAR);
    act(buf, TRUE, ch, NULL, NULL, TO_ROOM);

    if ((dest = get_room(ch, EXIT(ch, door)->room)) == NULL)
      return;

    sprintf(buf, "Você ouve alguém batendo n%s.", my_door_name);
    LIST_FOR(dest->people, tch, l_room)
      act(buf, FALSE, tch, NULL, NULL, TO_CHAR);
  }
}



/* -- jr - 24/09/99 * Entering in portals with ENTER command */
ACMD(do_enter)
{
  int door;
  Object *obj;

  one_argument(argument, buf);

  if (*buf) {

    /* an argument was supplied, search for door keyword */
    for (door = 0; door < NUM_OF_DIRS; door++)
      if (EXIT(ch, door))
	if (EXIT(ch, door)->keyword)
	  if (!str_cmp(EXIT(ch, door)->keyword, buf)) {
	    perform_move(ch, door, 1);
	    return;
	  }

    /* no door found, search for portals -- jr */
    if ((obj = get_obj_in_list_vis(ch, buf, NULL, &IN_ROOM(ch)->contents))) {
      if (GET_OBJ_TYPE(obj) != ITEM_PORTAL)
	ch_printf(ch, "Entrar ai?? Acho que você não cabe...\r\n");
      else if (GET_OBJ_VAL(obj, 1))
	ch_printf(ch, "Use LEAVE para deixar o portal.\r\n");
      else
	enter_portal(ch, obj);
      return;
    }

    ch_printf(ch, "Não há %s aqui.\r\n", buf);
  } else if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_INDOORS))
    ch_printf(ch, "Você já está em um lugar fechado.\r\n");
  else {
    /* try to locate an entrance */
    for (door = 0; door < NUM_OF_DIRS; door++)
      if (EXIT(ch, door) && EXIT(ch, door)->room)
	if (!EXIT_FLAGGED(EXIT(ch, door), EX_CLOSED) &&
	    ROOM_FLAGGED(EXIT(ch, door)->room, ROOM_INDOORS)) {
	  perform_move(ch, door, 1);
	  return;
	}
    ch_printf(ch, "Você não parece encontrar algo para entrar.\r\n");
  }
}


ACMD(do_leave)
{
  int door;
  Object *obj;

  LIST_FOR(IN_ROOM(ch)->contents, obj, l_content)
    if (GET_OBJ_TYPE(obj) == ITEM_PORTAL && GET_OBJ_VAL(obj, 1)) {
      enter_portal(ch, obj);
      return;
    }

  if (OUTSIDE(ch)) {
    ch_printf(ch, "Você já está do lado de fora.. para onde deseja ir?\r\n");
    return;
  }

  for (door = 0; door < NUM_OF_DIRS; door++)
    if (EXIT(ch, door))
      if (EXIT(ch, door)->room)
	if (!EXIT_FLAGGED(EXIT(ch, door), EX_CLOSED) &&
	  !ROOM_FLAGGED(EXIT(ch, door)->room, ROOM_INDOORS)) {
	  perform_move(ch, door, 1);
	  return;
	}

  ch_printf(ch, "Não há saídas óbvias para fora daqui.\r\n");
}


ACMD(do_stand)
{
  switch (GET_POS(ch)) {
    case POS_STANDING:
      act("Você já está de pé.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    case POS_SITTING:
      act("Você se levanta.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      act("$n se levanta.", TRUE, ch, NULL, NULL, TO_ROOM);
      /* Will be sitting after a successful bash and may still be fighting. */
      GET_POS(ch) = FIGHTING(ch) ? POS_FIGHTING : POS_STANDING;
      break;
    case POS_RESTING:
      act("Você termina seu descanso e se levanta.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      act("$n termina seu descanso, e se levanta.", TRUE, ch, NULL, NULL, TO_ROOM);
      GET_POS(ch) = POS_STANDING;
      break;
    case POS_MEDITATING:
    case POS_SLEEPING:
      act("Você precisa acordar antes!", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    case POS_FIGHTING:
      act("Você não considera lutar como estando de pé?", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    default:
      act("Você para de flutuar, e coloca seus pés no chão.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      act("$n para de flutuar, e coloca seus pés no chão.", TRUE, ch, NULL, NULL, TO_ROOM);
      GET_POS(ch) = POS_STANDING;
      break;
  }
}


ACMD(do_sit)
{
  switch (GET_POS(ch)) {
    case POS_STANDING:
      act("Você se senta.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      act("$n se senta.", FALSE, ch, NULL, NULL, TO_ROOM);
      GET_POS(ch) = POS_SITTING;
      break;
    case POS_SITTING:
      act("Você já está sentad$r.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    case POS_RESTING:
      act("Você termina seu descanso e senta-se.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      act("$n termina seu descanso.", TRUE, ch, NULL, NULL, TO_ROOM);
      GET_POS(ch) = POS_SITTING;
      break;
    case POS_MEDITATING:
    case POS_SLEEPING:
      act("Você deve acordar antes.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    case POS_FIGHTING:
      act("Sentar-se durante a luta? Você é louc$r?", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    default:
      act("Você para de flutuar e senta-se.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      act("$n para de flutuar e senta-se.", TRUE, ch, NULL, NULL, TO_ROOM);
      GET_POS(ch) = POS_SITTING;
      break;
  }
}


ACMD(do_rest)
{
  switch (GET_POS(ch)) {
    case POS_STANDING:
      act("Você se senta e descansa seus ossos cansados.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      act("$n se senta e descansa.", TRUE, ch, NULL, NULL, TO_ROOM);
      GET_POS(ch) = POS_RESTING;
      break;
    case POS_SITTING:
      act("Você descansa seus ossos cansados.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      act("$n descansa.", TRUE, ch, NULL, NULL, TO_ROOM);
      GET_POS(ch) = POS_RESTING;
      break;
    case POS_RESTING:
      act("Você já está descansando.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    case POS_MEDITATING:
    case POS_SLEEPING:
      act("Você deve acordar antes.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    case POS_FIGHTING:
      act("Descansar durante a luta? Você é louc$r?", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    default:
      act("Você para de flutuar e para para descansar seus ossos cansados.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      act("$n para de flutuar e densansa.", TRUE, ch, NULL, NULL, TO_ROOM);
      GET_POS(ch) = POS_RESTING;
      break;
  }
}

ACMD(do_meditate) /* IMPLEMENTED */
{
  int percent, prob;

  if (IS_PC(ch)) {
    if (!GET_SKILL_PRAC(ch, SKILL_MEDITATE)) {
      ch_printf(ch, "Você não tem idéia de como fazer isso.\r\n");
      return;
    }

    percent = number(1, 101);	/* 101% is a complete failure */
    prob = GET_SKILL_PRAC(ch, SKILL_MEDITATE);
  } else {
    percent = 0;
    prob = 100;
  }

  switch (GET_POS(ch)) {
    case POS_STANDING:
    case POS_SITTING:
    case POS_RESTING:
      if (percent > prob) {
	act("Você tenta meditar, e acaba caindo no sono...", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
	act("$n deita-se e dorme.", TRUE, ch, NULL, NULL, TO_ROOM);
	GET_POS(ch) = POS_SLEEPING;
	GET_WAIT_STATE(ch) += 5 * PULSE_VIOLENCE;
      } else {
	act("Você entra em um transe profundo.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
	act("$n deita-se e entra em um transe profundo.", TRUE, ch, NULL, NULL, TO_ROOM);
	GET_POS(ch) = POS_MEDITATING;
      }
      break;
    case POS_MEDITATING:
      act("Você já está meditando.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    case POS_SLEEPING:
      act("Você sonha estar meditando.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    case POS_FIGHTING:
      act("O que?! Isso só funciona em filmes!", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    default:
      if (percent > prob) {
	act("Você para de flutuar, deita-se e acaba caindo no sono.", FALSE, ch, 0, 0, TO_CHAR | TO_SLEEP);
	act("$n para de flutuar. deita-se e dorme.", TRUE, ch, 0, 0, TO_ROOM);
	GET_POS(ch) = POS_SLEEPING;
	GET_WAIT_STATE(ch) += 5 * PULSE_VIOLENCE;
      } else {
	act("Você para de flutuar, deita-se e medita.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
	act("$n para de flutuar, deita-se e medita.", TRUE, ch, NULL, NULL, TO_ROOM);
	GET_POS(ch) = POS_MEDITATING;
      }
      break;
  }
}

ACMD(do_sleep)
{
  switch (GET_POS(ch)) {
    case POS_STANDING:
    case POS_SITTING:
    case POS_RESTING:
      act("Você dorme.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      act("$n deita-se e dorme.", TRUE, ch, NULL, NULL, TO_ROOM);
      GET_POS(ch) = POS_SLEEPING;
      break;
    case POS_SLEEPING:
      act("Você já está dormindo.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    case POS_MEDITATING:
      act("Por que não acordar antes?", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    case POS_FIGHTING:
      act("Dormir durante a luta?  Você é louc$r?", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    default:
      act("Você para de flutuar, deita-se e dorme.", FALSE, ch, 0, 0, TO_CHAR | TO_SLEEP);
      act("$n para de flutuar. deita-se e dorme.", TRUE, ch, 0, 0, TO_ROOM);
      GET_POS(ch) = POS_SLEEPING;
      break;
  }
}


ACMD(do_wake)
{
  Character *vict;
  int self = 0;

  one_argument(argument, arg);
  if (*arg) {
    if (!AWAKE(ch))
      act("Talvez você deva acordar você mesm$r primeiro.", FALSE, ch, NULL, NULL, TO_CHAR);
    else if ((vict = get_char_vis(ch, arg, NULL, FIND_CHAR_ROOM)) == NULL)
      send_to_char(NOPERSON, ch);
    else if (vict == ch)
      self = 1;
    else if (AWAKE(vict))
      act("$L já está acordad$R.", FALSE, ch, NULL, vict, TO_CHAR);
    else if (AFF_FLAGGED(vict, AFF_SLEEP) ||
	     (GET_POS(vict) == POS_MEDITATING && GET_LEVEL(ch) < LVL_DEMIGOD))
      act("Você não consegue acordá-l$R!", FALSE, ch, NULL, vict, TO_CHAR);
    else if (GET_POS(vict) < POS_MEDITATING)
      act("$L está em uma condição muito ruim!", FALSE, ch, NULL, vict, TO_CHAR);
    else {
      act("Você $R acorda.", FALSE, ch, NULL, vict, TO_CHAR);
      act("Você é acordad$R por $n.", FALSE, ch, NULL, vict, TO_VICT | TO_SLEEP);
      act("$n acorda $N.", FALSE, ch, NULL, vict, TO_NOTVICT);
      GET_POS(vict) = POS_SITTING;
    }

    if (!self)
      return;
  }
  if (AFF_FLAGGED(ch, AFF_SLEEP))
    send_to_char("Você não pode acordar!\r\n", ch);
  else if (AWAKE(ch))
    act("Você já está acordad$r...", FALSE, ch, NULL, NULL, TO_CHAR);
  else {
    send_to_char("Você acorda e senta-se.\r\n", ch);
    act("$n acorda.", TRUE, ch, 0, 0, TO_ROOM);
    GET_POS(ch) = POS_SITTING;
  }
}


ACMD(do_follow)
{
  Character *leader;

  one_argument(argument, buf);

  if (*buf) {
    if (!(leader = get_char_vis(ch, buf, NULL, FIND_CHAR_ROOM))) {
      send_to_char(NOPERSON, ch);
      return;
    }
  } else {
    send_to_char("Quem você deseja seguir?\r\n", ch);
    return;
  }

  if (ch->master == leader) {
    act("Você já está seguindo $N.", FALSE, ch, NULL, leader, TO_CHAR);
    return;
  }
  if (AFF_FLAGGED(ch, AFF_CHARM) && (ch->master)) {
    act("Mas você só se sente bem seguindo $N!", FALSE, ch, NULL, ch->master, TO_CHAR);
  } else {			/* Not Charmed follow person */
    if (leader == ch) {
      if (!ch->master) {
	act("Você já está seguindo você mesm$r.", FALSE, ch, NULL, NULL, TO_CHAR);
	return;
      }
      stop_follower(ch);
    } else {
      if (circle_follow(ch, leader)) {
	send_to_char("Sinto muito, mas seguir em círculos não é permitido.\r\n", ch);
	return;
      }
      if (ch->master)
	stop_follower(ch);
      CLR(AFF_FLAGS(ch), AFF_GROUP);
      add_follower(ch, leader);
    }
  }
}


int start_flying(Character *ch) {
  if (!can_fly(ch) || FLYINGM(ch) || ROOM_FLAGGED(IN_ROOM(ch), ROOM_NOFLY) ||
      IS_MOUNTING(ch))
    return (0);

  SET(AFF_FLAGS(ch), AFF_FLYING);
  act("Você levanta vôo.", FALSE, ch, NULL, NULL, TO_CHAR);
  act("$n levanta vôo.", TRUE, ch, NULL, NULL, TO_ROOM);
  return (1);
}


int stop_flying(Character *ch) {
  if (!FLYING(ch))
    return (0);

  CLR(AFF_FLAGS(ch), AFF_FLYING);
  act("Você aterrissa no chão.", FALSE, ch, NULL, NULL, TO_CHAR);
  act("$n aterrissa no chão.", TRUE, ch, NULL, NULL, TO_ROOM);
  return (1);
}


ACMD(do_fly)
{
  one_argument(argument, buf);

  if (cmd == &cmd_fly)
  {
    if (!can_fly(ch)) {
      send_to_char("Você tenta, mas não consegue.\r\n", ch);
      if (IS_MOUNTED(ch))
        send_to_char("Sua montaria não pode voar.\r\n", MOUNTED(ch));
    } else if (FLYINGM(ch)) {
      send_to_char("Você já está voando!\r\n", ch);
      if (IS_MOUNTED(ch))
	send_to_char("Sua montaria já está voando!\r\n", MOUNTED(ch));
    } else if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_NOFLY)) {
      send_to_char("Você não pode voar aqui.\r\n", ch);
      if (IS_MOUNTED(ch))
	send_to_char("Sua montaria não pode voar aqui.\r\n", MOUNTED(ch));
    } else if (IS_MOUNTING(ch)) {
      send_to_char("Você precisa descer de sua montaria antes.\r\n", ch);
    } else
      start_flying(ch);
  }
  else
  {
    if (SECT(IN_ROOM(ch)) == SECT_FLYING) {
      send_to_char("Você irá morrer se parar de voar tão alto!\r\n", ch);
      if (IS_MOUNTED(ch))
	send_to_char("Sua montaria acha que não é uma boa idéia...\r\n", MOUNTED(ch));
    } else if (!FLYING(ch)) {
      send_to_char("Você não está voando.\r\n", ch);
    } else
      stop_flying(ch);
  }
}
