/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmd.item.c
 *  Usage: object handling routines -- get/drop and container handling
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "character.h"
#include "object.h"
#include "zone.h"
#include "room.h"

#include "interpreter.h"
#include "handler.h"
#include "fight.h"
#include "db.h"
#include "spells.h"
#include "constants.h"
#include "house.h"
#include "special.h"


/* Command definitions ______________________________________________________ */
game_command_func do_put;
game_command_func do_get;
game_command_func do_drop;
game_command_func do_give;
game_command_func do_drink;
game_command_func do_eat;
game_command_func do_pour;
game_command_func do_wear;
game_command_func do_wield;
game_command_func do_grab;
game_command_func do_remove;

Command cmd_donate	= { 0, POS_RESTING, do_drop };
Command cmd_drink	= { 0, POS_RESTING, do_drink };
Command cmd_drop	= { 0, POS_RESTING, do_drop };
Command cmd_eat		= { 0, POS_RESTING, do_eat };
Command cmd_fill	= { 0, POS_STANDING, do_pour };
Command cmd_get		= { 0, POS_RESTING, do_get };
Command cmd_give	= { 0, POS_RESTING, do_give };
Command cmd_hold	= { 0, POS_RESTING, do_grab };
Command cmd_junk	= { 0, POS_RESTING, do_drop };
Command cmd_put		= { 0, POS_RESTING, do_put };
Command cmd_pour	= { 0, POS_STANDING, do_pour };
Command cmd_remove	= { 0, POS_RESTING, do_remove };
Command cmd_sip		= { 0, POS_RESTING, do_drink };
Command cmd_taste	= { 0, POS_RESTING, do_eat };
Command cmd_wear	= { 0, POS_RESTING, do_wear };
Command cmd_wield	= { 0, POS_RESTING, do_wield };


/* External variables _______________________________________________________ */
extern SpecProc *dump_special;


/* Local function prototypes ________________________________________________ */
int can_take_obj(Character *, Object *);
int can_drop_obj(Character *, Object *, Room *);
int can_drop_gold(Character *, gold_t, Room *);
int can_junk_obj(Character *, Object *);
int can_junk_gold(Character *, gold_t);
int can_give_obj(Character *, Character *, Object *);
int can_give_gold(Character *, Character *, gold_t);
void perform_put(Character *, Object *, Object *);
int get_check_trap(Character *, Object *);
void get_check_money(Character *, Object *);
int perform_get_from_container(Character *, Object *, Object *, int);
void get_from_container(Character *, Object *, char *, int, int);
int perform_get_from_room(Character *, Object *);
void get_from_room(Character *, char *, int);
void perform_drop_gold(Character *, gold_t, int, Room *);
int perform_drop(Character *, Object *, int, Room *);
void perform_give(Character *, Character *, Object *);
Character *give_find_vict(Character *, char *);
void perform_give_gold(Character *, Character *, gold_t);
void weight_change_object(Object *, int);
void wear_message(Character *, Object *, int);
void perform_wear(Character *, Object *, int);
int find_eq_pos(Character *, Object *, char *);
void perform_remove(Character *, int);


/* Functions ________________________________________________________________ */
int can_take_obj(Character * ch, Object * obj)
{
  if (IS_DEAD(ch) || GET_POS(ch) <= POS_DEAD) {
    act("$p: você não pode carregar nada nestas condições!", FALSE, ch, obj, 0, TO_CHAR);
    return (0);
  } else if (PLR_FLAGGED(ch, PLR_TRNS)) {
    act("$p: você não pode pegar nada!", FALSE, ch, obj, 0, TO_CHAR);
    return (0);
  } else if (IS_CARRYING_N(ch) >= CAN_CARRY_N(ch)) {
    act("$p: você não pode carregar mais coisas.", FALSE, ch, obj, 0, TO_CHAR);
    return (0);
  } else if ((IS_CARRYING_W(ch) + GET_OBJ_WEIGHT(obj)) > CAN_CARRY_W(ch)) {
    act("$p: você não pode carregar tanto peso.", FALSE, ch, obj, 0, TO_CHAR);
    return (0);
  } else if (!(CAN_WEAR(obj, ITEM_WEAR_TAKE))) {
    act("$p: você não pode pegar isso!", FALSE, ch, obj, 0, TO_CHAR);
    return (0);
  }
  return (1);
}


int can_drop_obj(Character *ch, Object *obj, Room *room)
{
  if (PLR_FLAGGED(ch, PLR_TRNS)) {
    act("$p: você não pode soltar nada!", FALSE, ch, obj, 0, TO_CHAR);
    return (0);
  } else if (OBJ_FLAGGED(obj, ITEM_NODROP) && !HAS_HOLYPOWER(ch, LVL_GOD)) {
    act("Você não pode se livrar de $p, parece ser uma MALDIÇÃO!", FALSE, ch, obj, 0, TO_CHAR);
    return (0);
  } else if (ROOM_FLAGGED(room, ROOM_HOUSE) && !houseCanDropObj(room, obj)) {
    act("$p: não há espaço para mais coisas na sala!", FALSE, ch, obj, 0, TO_CHAR);
    return (0);
  } else if (GET_ROOM_OBJLIMIT(room) != -1 &&
	     count_objects_obj(obj) > GET_ROOM_OBJLIMIT(room) -
	     count_objects_list(&room->contents)) {
    act("$p: não há espaço para mais coisas na sala!", FALSE, ch, obj, 0, TO_CHAR);
    return (0);
  }
  return (1);
}


int can_drop_gold(Character *ch, gold_t amount, Room *room)
{
  if (amount <= 0) {
    act("Heh heh heh... você está bem engracad$r hoje, né?", FALSE, ch, 0, 0, TO_CHAR);
    return (0);
  } else if (amount > GET_GOLD(ch) && !HAS_HOLYPOWER(ch, LVL_GOD)) {
    act("Você não tem tantas moedas!", FALSE, ch, 0, 0, TO_CHAR);
    return (0);
  } else if (GET_LEVEL(ch) < mud.level.drop_gold) {
    act("Não... este ouro pode ser útil para você no futuro.", FALSE, ch, 0, 0, TO_CHAR);
    return (0);
  } else if (PLR_FLAGGED(ch, PLR_TRNS)) {
    act("Você não pode soltar nada!", FALSE, ch, 0, 0, TO_CHAR);
    return (0);
  }

  /* Gods only: set current gold amt to amt desired */
  if (amount > GET_GOLD(ch))
    GET_GOLD(ch) = amount;

  return (1);
}


int can_junk_obj(Character *ch, Object *obj)
{
  if (OBJ_FLAGGED(obj, ITEM_NODROP) && !HAS_HOLYPOWER(ch, LVL_GOD)) {
    act("Você não pode se livrar de $p, parece ser uma MALDIÇÃO!", FALSE, ch, obj, 0, TO_CHAR);
    return (0);
  }
  return (1);
}


int can_junk_gold(Character *ch, gold_t amount)
{
  if (amount <= 0) {
    act("Heh heh heh... você está bem engracad$r hoje, né?", FALSE, ch, 0, 0, TO_CHAR);
    return (0);
  } else if (amount > GET_GOLD(ch) && !HAS_HOLYPOWER(ch, LVL_GOD)) {
    act("Você não tem tantas moedas!", FALSE, ch, 0, 0, TO_CHAR);
    return (0);
  }

  /* Gods only: set current gold amt to amt desired */
  if (amount > GET_GOLD(ch))
    GET_GOLD(ch) = amount;

  return (1);
}


int can_give_obj(Character *ch, Character *target, Object *obj)
{
  if (PLR_FLAGGED(ch, PLR_TRNS) && GET_LEVEL(target) < LVL_DEMIGOD) {
    act("$p: você não pode dar nada!", FALSE, ch, obj, target, TO_CHAR);
    return (0);
  } else if (OBJ_FLAGGED(obj, ITEM_NODROP) && !HAS_HOLYPOWER(ch, LVL_GOD)) {
    act("Você não pode se livrar de $p!!  Eca!", FALSE, ch, obj, 0, TO_CHAR);
    return (0);
  } else if (IS_DEAD(target)) {
    act("$p: $N não pode carregar nada estando mort$R!", FALSE, ch, obj, target, TO_CHAR);
    return (0);
  } else if (GET_POS(target) <= POS_DEAD) {
    act("$p: $N não pode carregar nada nestas condições!", FALSE, ch, obj, target, TO_CHAR);
    return (0);
  } else if (PLR_FLAGGED(target, PLR_TRNS)) {
    act("$p: $N não pode receber nada!", FALSE, ch, obj, target, TO_CHAR);
    return (0);
  } else if (IS_CARRYING_N(target) >= CAN_CARRY_N(target) &&
	     !HAS_HOLYPOWER(ch, LVL_GOD)) {
    act("$p: $N não pode carregar mais coisas.", FALSE, ch, obj, target, TO_CHAR);
    return (0);
  } else if ((IS_CARRYING_W(target) + GET_OBJ_WEIGHT(obj)) > CAN_CARRY_W(target) &&
	     !HAS_HOLYPOWER(ch, LVL_GOD)) {
    act("$p: $N não pode carregar mais peso.", FALSE, ch, obj, target, TO_CHAR);
    return (0);
  }
  return (1);
}


int can_give_gold(Character *ch, Character *target, gold_t amount)
{
  if (amount <= 0) {
    act("Heh heh heh... você está bem engracad$r hoje, né?", FALSE, ch, 0, target, TO_CHAR);
    return (0);
  }

  if (amount > GET_GOLD(ch) && !HAS_HOLYPOWER(ch, LVL_GOD)) {
    ch_printf(ch, "Você não tem tantas moedas!\r\n");
    return (0);
  } else if (GET_LEVEL(ch) < mud.level.drop_gold) {
    ch_printf(ch, "Não... este ouro pode ser útil para você no futuro.\r\n");
    return (0);
  } else if (IS_DEAD(target)) {
    act("$N não pode carregar nada estando mort$R!", FALSE, ch, 0, target, TO_CHAR);
    return (0);
  } else if (GET_POS(target) <= POS_DEAD) {
    act("$N não pode carregar nada nestas condições!", FALSE, ch, 0, target, TO_CHAR);
    return (0);
  } else if (PLR_FLAGGED(ch, PLR_TRNS) && GET_LEVEL(target) < LVL_DEMIGOD) {
    act("Você não pode dar nada!", FALSE, ch, 0, target, TO_CHAR);
    return (0);
  } else if (PLR_FLAGGED(target, PLR_TRNS)) {
    act("$N não pode carregar nada!", FALSE, ch, 0, target, TO_CHAR);
    return (0);
  }

  /* Gods only: set current gold amt to amt desired */
  if (amount > GET_GOLD(ch))
    GET_GOLD(ch) = amount;

  return (1);
}


void perform_put(Character * ch, Object * obj, Object * cont)
{
  if (GET_OBJ_WEIGHT(cont) + GET_OBJ_WEIGHT(obj) > GET_OBJ_VAL(cont, 0))
    act("$p não cabe em $P.", FALSE, ch, obj, cont, TO_CHAR);
  else {
    if (cont->in_room != NULL && !can_drop_obj(ch, obj, cont->in_room))
      return;

    obj_from_char(obj);
    obj_to_obj(obj, cont);

    act("$n coloca $p em $P.", TRUE, ch, obj, cont, TO_ROOM);

    /* -- jr - 03/06/99
     * Puting CURSED itens on containers, will curse container too
     */
    if (OBJ_FLAGGED(obj, ITEM_NODROP) && !OBJ_FLAGGED(cont, ITEM_NODROP)) {
      SET_BIT(OBJ_FLAGS(cont), ITEM_NODROP);
      act("Você sente algo estranho ao colocar $p em $P.", FALSE,
                ch, obj, cont, TO_CHAR);
    } else
      act("Você coloca $p em $P.", FALSE, ch, obj, cont, TO_CHAR);

  }
}


/* The following put modes are supported by the code below:
 *
 *	1) put <object> <container>
 *	2) put all.<object> <container>
 *	3) put all <container>
 *
 *	<container> must be in inventory or on ground.
 *	all objects to be put into container must be in inventory.
 */

ACMD(do_put)
{
  char arg1[MAX_INPUT_LENGTH];
  char arg2[MAX_INPUT_LENGTH];
  char arg3[MAX_INPUT_LENGTH];
  Object *obj, *next_obj, *cont;
  Character *tmp_char;
  int obj_dotmode, cont_dotmode, found = 0, howmany = 1;
  char *theobj, *thecont;

  argument = two_arguments(argument, arg1, arg2);
  one_argument(argument, arg3);

  if (*arg3 && is_number(arg1)) {
    howmany = atoi(arg1);
    theobj = arg2;
    thecont = arg3;
  } else {
    theobj = arg1;
    thecont = arg2;
  }
  obj_dotmode = find_all_dots(theobj);
  cont_dotmode = find_all_dots(thecont);

  if (!*theobj) {
    ch_printf(ch, "Colocar o que aonde?\r\n");
    return;
  } else if (cont_dotmode != FIND_INDIV) {
    ch_printf(ch, "Você pode apenas colocar coisas em um recipiente de cada vez.\r\n");
    return;
  } else if (!*thecont) {
    ch_printf(ch, "Aonde você pretende colocar isso?\r\n");
    return;
  }

  generic_find(thecont, FIND_OBJ_INV | FIND_OBJ_ROOM, ch, &tmp_char, &cont);

  if (!cont) {
    ch_printf(ch, "Você não vê um(a) %s aqui.\r\n", thecont);
    return;
  } else if (GET_OBJ_TYPE(cont) != ITEM_CONTAINER) {
    act("$p não é um recipiente.", FALSE, ch, cont, 0, TO_CHAR);
    return;
  } else if (OBJVAL_FLAGGED(cont, CONT_CLOSED)) {
    ch_printf(ch, "Seria melhor abrir isso primeiro!\r\n");
    return;
  }

  if (obj_dotmode == FIND_INDIV) {	/* put <obj> <container> */

    LIST_FOR_SECURE(ch->carrying, obj, next_obj, l_content) {
      if (!CAN_SEE_OBJ(ch, obj) || !isname(theobj, GET_OBJ_KEYWORD(obj)))
	continue;
      if (obj == cont)
	continue;

      found++;
      perform_put(ch, obj, cont);

      if (--howmany <= 0)
	return;
    }

    if (found)
      ch_printf(ch, "Não há mais %s em seu inventário.\r\n", theobj);
    else
      ch_printf(ch, "Não há %s em seu inventário.\r\n", theobj);

  } else {

    transl_name(theobj);

    LIST_FOR_SECURE(ch->carrying, obj, next_obj, l_content) {
      if (!CAN_SEE_OBJ(ch, obj) || obj == cont)
	continue;
      if (obj_dotmode == FIND_ALLDOT && !isname(theobj, GET_OBJ_KEYWORD(obj)))
	continue;

      found++;
      perform_put(ch, obj, cont);
    }

    if (!found) {
      if (obj_dotmode == FIND_ALL)
	ch_printf(ch, "Não há mais nada em seu inventário.\r\n");
      else
	ch_printf(ch, "Não há %s em seu inventário.\r\n", theobj);
    }
  }
}


int get_check_trap(Character * ch, Object * obj)
{
  int v_dam = GET_OBJ_VAL(obj, 1);
  int v_spl = GET_OBJ_VAL(obj, 2);
  int v_lvl = GET_OBJ_VAL(obj, 3);

  if (GET_OBJ_TYPE(obj) != ITEM_TRAP)
    return 0;

  if (GET_OBJ_ACT_DESCR(obj)) {
    act(GET_OBJ_ACT_DESCR(obj), true, ch, obj, ch, TO_CHAR);
    act(GET_OBJ_ACT_DESCR(obj), true, ch, obj, ch, TO_ROOM);
  }

  if (v_dam > 0)
    if (damage(ch, ch, v_dam, TYPE_UNDEFINED))
      goto end;

  if (v_spl > 0 && v_lvl > 0) {
    GET_WAIT_STATE(ch) += PULSE_VIOLENCE;
    call_magic(ch, ch, NULL, v_spl, v_lvl, CAST_UNDEFINED);
  }

end:
  destroy_object(obj);
  return 1;
}


void get_check_money(Character * ch, Object * obj)
{
  int value = GET_OBJ_VAL(obj, 0);

  if (GET_OBJ_TYPE(obj) != ITEM_MONEY || value <= 0)
    return;

  destroy_object(obj);

  GET_GOLD(ch) += value;

  if (value == 1)
    ch_printf(ch, "Há uma moeda.\r\n");
  else
    ch_printf(ch, "Há %d moedas.\r\n", value);
}


int perform_get_from_container(Character * ch, Object * obj,
				     Object * cont, int mode)
{
  if (mode == FIND_OBJ_INV || can_take_obj(ch, obj)) {
    if (IS_CARRYING_N(ch) >= CAN_CARRY_N(ch))
      act("$p: você não pode carregar mais coisas.", FALSE, ch, obj, 0, TO_CHAR);
    else {
      obj_from_obj(obj);
      obj_to_char(obj, ch);
      act("Você pega $p de dentro de $P.", FALSE, ch, obj, cont, TO_CHAR);
      act("$n pega $p de dentro de $P.", TRUE, ch, obj, cont, TO_ROOM);

      if (get_check_trap(ch, obj))
	return 2;

      get_check_money(ch, obj);
    }
    return 1;
  }
  return 0;
}


void get_from_container(Character * ch, Object * cont, char *arg, int mode,
			int howmany)
{
  Object *obj, *next_obj;
  int obj_dotmode, found = 0;

  obj_dotmode = find_all_dots(arg);

  if (OBJVAL_FLAGGED(cont, CONT_CLOSED)) {
    act("Seria melhor abrir $p antes.", FALSE, ch, cont, 0, TO_CHAR);
    return;
  }

  if (obj_dotmode == FIND_INDIV) {

    LIST_FOR_SECURE(cont->contains, obj, next_obj, l_content) {
      if (!CAN_SEE_OBJ(ch, obj) || !isname(arg, GET_OBJ_KEYWORD(obj)))
	continue;

      found++;
      if (perform_get_from_container(ch, obj, cont, mode) == 2)
	return;		/* trap... boom! */

      if (--howmany <= 0)
	return;
    }

    if (found)
      sprintf(buf, "Não há mais %s em $p.", arg);
    else
      sprintf(buf, "Não há %s em $p.", arg);

    act(buf, FALSE, ch, cont, 0, TO_CHAR);

  } else {

    if (obj_dotmode == FIND_ALLDOT && !*arg) {
      ch_printf(ch, "Pegar tudo do quê?\r\n");
      return;
    }

    transl_name(arg);

    LIST_FOR_SECURE(cont->contains, obj, next_obj, l_content){
      if (!CAN_SEE_OBJ(ch, obj))
	continue;
      if (obj_dotmode == FIND_ALLDOT && !isname(arg, GET_OBJ_KEYWORD(obj)))
	continue;

      found++;
      if (perform_get_from_container(ch, obj, cont, mode) == 2)
	return;	/* trap... boom! */
    }

    if (!found) {
      if (obj_dotmode == FIND_ALL)
	act("Parece não haver nada dentro de $p.", FALSE, ch, cont, 0, TO_CHAR);
      else {
	sprintf(buf, "Não há %s em $p.", arg);
	act(buf, FALSE, ch, cont, 0, TO_CHAR);
      }
    }
  }
}


int perform_get_from_room(Character * ch, Object * obj)
{
  if (can_take_obj(ch, obj)) {
    obj_from_room(obj);
    obj_to_char(obj, ch);
    act("Você pega $p.", FALSE, ch, obj, 0, TO_CHAR);
    act("$n pega $p.", TRUE, ch, obj, 0, TO_ROOM);

    /* Trigger event-driven special procedures. */
    /* XXX: check security, obj being extracted upon take */
    obj_event_special(ch, obj, spEvTake);

    if (get_check_trap(ch, obj))
      return (2);

    get_check_money(ch, obj);
    return (1);
  }

  return (0);
}


void get_from_room(Character * ch, char *arg, int howmany)
{
  Object *obj, *next_obj;
  int dotmode, found = 0;

  dotmode = find_all_dots(arg);

  if (dotmode == FIND_INDIV) {

    LIST_FOR_SECURE(IN_ROOM(ch)->contents, obj, next_obj, l_content) {
      if (!CAN_SEE_OBJ(ch, obj) || !isname(arg, GET_OBJ_KEYWORD(obj)))
	continue;

      found++;
      if (perform_get_from_room(ch, obj) == 2)
	return;		/* trap... boom! */

      if (--howmany <= 0)
	return;
    }

    if (found)
      ch_printf(ch, "Não há mais %s por aqui.\r\n", arg);
    else
      ch_printf(ch, "Não há %s por aqui.\r\n", arg);

  } else {

    if (dotmode == FIND_ALLDOT && !*arg) {
      ch_printf(ch, "Pegar tudo do quê?\r\n");
      return;
    }

    transl_name(arg);

    LIST_FOR_SECURE(IN_ROOM(ch)->contents, obj, next_obj, l_content) {
      if (!CAN_SEE_OBJ(ch, obj))
	continue;
      if (dotmode == FIND_ALLDOT && !isname(arg, GET_OBJ_KEYWORD(obj)))
	continue;

      found++;

      if (perform_get_from_room(ch, obj) == 2)
	return;	/* trap... boom! */
    }

    if (!found) {
      if (dotmode == FIND_ALL)
	ch_printf(ch, "Não parece haver nada aquí.\r\n");
      else
	ch_printf(ch, "Você parece não encontrar %s por aqui.\r\n", arg);
    }
  }
}


ACMD(do_get)
{
  char arg1[MAX_INPUT_LENGTH];
  char arg2[MAX_INPUT_LENGTH];
  char arg3[MAX_INPUT_LENGTH];

  int cont_dotmode, found = 0, mode;
  int amount = 1;
  Object *cont;
  Character *tmp_char;

  argument = two_arguments(argument, arg1, arg2);
  one_argument(argument, arg3);

  if (IS_CARRYING_N(ch) >= CAN_CARRY_N(ch)) {
    ch_printf(ch, "Seus braços já estão cheios!\r\n");
    return;
  } else if (!*arg1) {
    ch_printf(ch, "Pegar o quê?\r\n");
    return;
  } else if (!*arg2) {
    get_from_room(ch, arg1, 1);
    return;
  } else if (is_number(arg1) && !*arg3) {
    get_from_room(ch, arg2, atoi(arg1));
    return;
  }

  if (is_number(arg1)) {
    amount = atoi(arg1);
    strcpy(arg1, arg2);
    strcpy(arg2, arg3);
  }

  cont_dotmode = find_all_dots(arg2);

  if (cont_dotmode == FIND_INDIV) {
    mode = generic_find(arg2, FIND_OBJ_INV | FIND_OBJ_ROOM, ch, &tmp_char, &cont);
    if (!cont)
      ch_printf(ch, "Você não tem um %s.\r\n", arg2);
    else if (!IS_CONTAINER(cont))
      act("$p não é um recipiente.", FALSE, ch, cont, 0, TO_CHAR);
    else if (IS_CORPSE(cont) && GET_OBJ_VAL(cont, 0) != 0 &&
	     !HAS_HOLYPOWER(ch, LVL_GOD))
      act("Você não pode tocar em $p!", FALSE, ch, cont, 0, TO_CHAR);
    else
      get_from_container(ch, cont, arg1, mode, amount);
  } else {
    if (cont_dotmode == FIND_ALLDOT && !*arg2) {
      ch_printf(ch, "Pegar tudo o quê?\r\n");
      return;
    }
    transl_name(arg2);
    LIST_FOR(ch->carrying, cont, l_content) {
      if (!CAN_SEE_OBJ(ch, cont))
	continue;
      if (cont_dotmode == FIND_ALLDOT && !isname(arg2, GET_OBJ_KEYWORD(cont)))
	continue;

      switch (GET_OBJ_TYPE(cont)) {
	case ITEM_CORPSE:
	  if (!HAS_HOLYPOWER(ch, LVL_GOD) && GET_OBJ_VAL(cont, 0) != 0)
	    continue;

	case ITEM_CONTAINER:
	  found = 1;
	  get_from_container(ch, cont, arg1, FIND_OBJ_INV, amount);
	  break;

	default:
	  if (cont_dotmode == FIND_ALLDOT) {
	    found = 1;
	    act("$p não é recipiente.", FALSE, ch, cont, 0, TO_CHAR);
	  }
	  break;
      }
    }

    LIST_FOR(IN_ROOM(ch)->contents, cont, l_content) {
      if (!CAN_SEE_OBJ(ch, cont))
	continue;
      if (cont_dotmode == FIND_ALLDOT && !isname(arg2, GET_OBJ_KEYWORD(cont)))
	continue;

      switch (GET_OBJ_TYPE(cont)) {
	case ITEM_CORPSE:
	  if (!HAS_HOLYPOWER(ch, LVL_GOD) && GET_OBJ_VAL(cont, 0) != 0)
	    continue;

	case ITEM_CONTAINER:
	  found = 1;
	  get_from_container(ch, cont, arg1, FIND_OBJ_INV, amount);
	  break;

	default:
	  if (cont_dotmode == FIND_ALLDOT) {
	    found = 1;
	    act("$p não é recipiente.", FALSE, ch, cont, 0, TO_CHAR);
	  }
	  break;
      }
    }

    if (!found) {
      if (cont_dotmode == FIND_ALL)
	ch_printf(ch, "Não há nenhum recipiente por aqui.\r\n");
      else
	ch_printf(ch, "Não há %s por aqui.\r\n", arg2);
    }
  }
}


void perform_drop_gold(Character * ch, gold_t amount, int mode, Room * RDR)
{
  Object *obj;

  switch (mode) {
    case SCMD_DROP:
      if (!can_drop_gold(ch, amount, IN_ROOM(ch)))
	return;
      break;
    case SCMD_DONATE:
    case SCMD_FAKEDON:
      if (PLR_FLAGGED(ch, PLR_JAILED)) {
	act("Melhor não tentar isso.", FALSE, ch, NULL, NULL, TO_CHAR);
	return;
      }
      if (!can_drop_gold(ch, amount, RDR))
	return;
      break;
    case SCMD_JUNK:
      if (!can_junk_gold(ch, amount))
	return;
      break;
    default:
      return;
  }

  if (GET_LEVEL(ch) >= LVL_IMMORT && GET_LEVEL(ch) <= LVL_DEMIGOD)
    mode = SCMD_JUNK;

  if (mode == SCMD_DROP || mode == SCMD_DONATE) {
    GET_WAIT_STATE(ch) += PULSE_VIOLENCE;
    obj = create_money(amount);
    if (!can_drop_obj(ch, obj, IN_ROOM(ch))) {
      destroy_object(obj);
      return;
    }

    if (mode == SCMD_DROP) {
      ch_printf(ch, "Você solta um punhado de ouro.\r\n");
      sprintf(buf, "$n solta %s.", money_desc(amount));
      act(buf, TRUE, ch, 0, 0, TO_ROOM);
      obj_to_room(obj, IN_ROOM(ch));
    } else {
      ch_printf(ch, "Você joga um punhado de ouro para o ar que desaparece em uma nuvem de fumaça!\r\n");
      act("$n joga um punhado de ouro para o ar que desaparece em uma nuvem de fumaça!", TRUE, ch, 0, 0, TO_ROOM);
      obj_to_room(obj, RDR);
      act("$p repentinamente aparece em uma nuvem de fumaça!", FALSE, 0, obj, 0, TO_ROOM);
    }
  } else {
    sprintf(buf, "$n solta %s que desaparece em uma nuvem de fumaça!", money_desc(amount));
    act(buf, TRUE, ch, 0, 0, TO_ROOM);
    ch_printf(ch, "Você solta um punhado de ouro que desaparece em uma nuvem de fumaça!\r\n");
  }

  GET_GOLD(ch) -= amount;
}


#define VANISH(mode) ((mode == SCMD_DONATE || mode == SCMD_FAKEDON || mode == SCMD_JUNK) ? \
		      ", que desaparece em uma nuvem de fumaça!" : ".")

int perform_drop(Character * ch, Object * obj, int mode, Room * RDR)
{
  int value;
  const char *act_name = NULL;

  switch (mode) {
    case SCMD_DROP:
      if (!can_drop_obj(ch, obj, IN_ROOM(ch)))
	return (0);
      if (obj_event_special(ch, obj, spEvDrop))
	return (0);
      act_name = "solta";
      break;

    case SCMD_DONATE:
      if (OBJ_FLAGGED(obj, ITEM_NODONATE))
	mode = SCMD_FAKEDON;
      if (GET_LEVEL(ch) >= LVL_IMMORT && GET_LEVEL(ch) <= LVL_DEMIGOD)
	mode = SCMD_FAKEDON;
    case SCMD_FAKEDON:
      if (PLR_FLAGGED(ch, PLR_JAILED)) {
	act("Melhor não tentar isso.", FALSE, ch, NULL, NULL, TO_CHAR);
	return (0);
      }
      if (!can_drop_obj(ch, obj, RDR))
	return (0);
      if (obj_event_special(ch, obj, spEvDonate))
	return (0);
      act_name = "doa";
      break;

    case SCMD_JUNK:
      if (!can_junk_obj(ch, obj))
	return (0);
      if (obj_event_special(ch, obj, spEvJunk))
	return (0);
      act_name = "descarta";
      break;

    default:
      core_dump();
      return (0);
  }

  sprintf(buf, "Você %s $p%s", act_name, VANISH(mode));
  act(buf, FALSE, ch, obj, 0, TO_CHAR);
  sprintf(buf, "$n %s $p%s", act_name, VANISH(mode));
  act(buf, TRUE, ch, obj, 0, TO_ROOM);
  obj_from_char(obj);

  switch (mode) {
    case SCMD_DROP:
      obj_to_room(obj, IN_ROOM(ch));

      /* Track immortal drops */
      if (IS_PC(ch)
	  && GET_LEVEL(ch) >= LVL_IMMORT && GET_LEVEL(ch) <= LVL_DEMIGOD
	  && (IN_ROOM(ch)->special == NULL
	      || IN_ROOM(ch)->special != dump_special)) {
	log(logNrm | logFile, LVL_GRGOD, "(ImmLog) %s: DROP %s at %d.",
	    GET_NAME(ch), GET_OBJ_NAME(obj), IN_ROOM(ch)->vnum);
      }

      return (0);
    case SCMD_DONATE:
      obj_to_room(obj, RDR);
      SET_BIT(OBJ_FLAGS(obj), ITEM_NOSELL);
      act("$p repentinamente aparece em uma nuvem de fumaça!", FALSE, 0, obj, 0, TO_ROOM);
      return (0);
    case SCMD_FAKEDON:
    case SCMD_JUNK:
      value = MAX(1, MIN(200, GET_OBJ_COST(obj) / 16));
      destroy_object(obj);
      return (value);
    default:
      log(logError, 0, "Incorrect argument %d passed to perform_drop", mode);
  }

  return (0);
}



ACMD(do_drop)
{
  Object *obj, *next_obj;
  Room *dest = r_store_room;
  int subcmd, mode = SCMD_DROP;
  int dotmode, amount = 0, multi, found = 0;
  const char *sverb;

  if (cmd == &cmd_drop) {
    mode = subcmd = SCMD_DROP;
    sverb = "soltar";
  } else if (cmd == &cmd_junk) {
    mode = subcmd = SCMD_JUNK;
    sverb = "descartar";
  } else if (cmd == &cmd_donate) {
    subcmd = SCMD_DONATE;
    mode = (!number(0, 3) ? SCMD_FAKEDON : subcmd);
    sverb = "doar";
  } else {
    core_dump();
    return;
  }

  argument = one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "O que você deseja %s?\r\n", sverb);
    return;
  }

  if (is_number(arg)) {

    multi = atoi(arg);
    one_argument(argument, arg);
    transl_name(arg);

    if (!strcasecmp("moeda", arg) || !strcasecmp("moedas", arg))
      perform_drop_gold(ch, multi, mode, dest);
    else if (multi <= 0)
      ch_printf(ch, "Hum... isso faz muito sentido...\r\n");
    else if (!*arg)
      ch_printf(ch, "O que você deseja %s?\r\n", sverb);
    else {
      LIST_FOR_SECURE(ch->carrying, obj, next_obj, l_content) {
	if (!CAN_SEE_OBJ(ch, obj))
	  continue;
	if (!isname(arg, GET_OBJ_KEYWORD(obj)))
	  continue;

	found++;
	amount += perform_drop(ch, obj, mode, dest);

	if (--multi <= 0)
	  break;
      }

      if (multi) {
	if (found)
	  ch_printf(ch, "Não há mais %s em seu inventário.\r\n", arg);
	else
	  ch_printf(ch, "Não há %s em seu inventário.\r\n", arg);
      }
    }

  } else {

    dotmode = find_all_dots(arg);

    if (dotmode == FIND_ALL) {
      if (subcmd == SCMD_JUNK)
	ch_printf(ch, "Vá até o Depósito de Lixo se você deseja descartar TUDO!\r\n");
      else if (subcmd == SCMD_DONATE)
	ch_printf(ch, "Vá até a Sala de Doações para doar TUDO!\r\n");
      else if (LIST_EMPTY(ch->carrying))
	ch_printf(ch, "Você não parece estar carregando nada.\r\n");
      else
	LIST_FOR_SECURE(ch->carrying, obj, next_obj, l_content)
	  amount += perform_drop(ch, obj, mode, dest);
    } else if (dotmode == FIND_ALLDOT) {
      if (!*arg) {
	ch_printf(ch, "Você deseja %s tudo de que?\r\n", sverb);
	return;
      }

      transl_name(arg);
      LIST_FOR_SECURE(ch->carrying, obj, next_obj, l_content) {
	if (!CAN_SEE_OBJ(ch, obj))
	  continue;
	if (!isname(arg, GET_OBJ_KEYWORD(obj)))
	  continue;

	found++;
	amount += perform_drop(ch, obj, mode, dest);
      }

      if (!found)
	ch_printf(ch, "Você não parece ter %s.\r\n", arg);
    } else {
      if (!(obj = get_obj_in_list_vis(ch, arg, NULL, &ch->carrying)))
	ch_printf(ch, "Você não parece ter %s.\r\n", arg);
      else
	amount += perform_drop(ch, obj, mode, dest);
    }
  }

  if (PLR_FLAGGED(ch, PLR_TRNS | PLR_DEAD))
    return;

  if (amount && subcmd == SCMD_JUNK) {
    act("Você foi recompensad$r pelos deuses!", FALSE, ch, NULL, NULL, TO_CHAR);
    act("$n foi recompensad$r pelos deuses!", TRUE, ch, NULL, NULL, TO_ROOM);
    GET_GOLD(ch) += amount;
  }
}

void perform_give(Character *ch, Character *vict, Object *obj)
{
  if (!can_give_obj(ch, vict, obj))
    return;

  obj_from_char(obj);
  obj_to_char(obj, vict);

  /* -- jr - 12/12/99 * ImmLog for GIVE */
  if (IS_PC(ch) && (GET_LEVEL(ch) >= LVL_IMMORT) &&
      (GET_LEVEL(ch) <= LVL_DEMIGOD) && IS_PC_MORT(vict)) {
    log(logNrm | logFile, LVL_GRGOD, "(ImmLog) %s: GIVE %s to %s.",
	GET_NAME(ch), GET_OBJ_NAME(obj), GET_NAME(vict));
  }

  act("Você entrega $p para $N.", FALSE, ch, obj, vict, TO_CHAR);
  act("$n entrega $p para você.", FALSE, ch, obj, vict, TO_VICT);
  act("$n entrega $p para $N.", TRUE, ch, obj, vict, TO_NOTVICT);
}

/* utility function for give */
Character *give_find_vict(Character * ch, char *arg)
{
  Character *vict;

  if (!*arg) {
    ch_printf(ch, "Para quem?\r\n");
    return (NULL);
  } else if (!(vict = get_char_vis(ch, arg, NULL, FIND_CHAR_ROOM))) {
    ch_print(ch, NOPERSON);
    return (NULL);
  } else if (vict == ch) {
    ch_printf(ch, "Esta pessoa não merece receber nada... :-P\r\n");
    return (NULL);
  } else
    return (vict);
}


void perform_give_gold(Character * ch, Character * vict, gold_t amount)
{
  if (!can_give_gold(ch, vict, amount))
    return;

  send_to_char(OK, ch);
  sprintf(buf, "$n entrega %lu moeda%s a você.", amount, amount == 1 ? "" : "s");
  act(buf, FALSE, ch, 0, vict, TO_VICT);
  sprintf(buf, "$n entrega %s para $N.", money_desc(amount));
  act(buf, TRUE, ch, 0, vict, TO_NOTVICT);
  GET_GOLD(ch) -= amount;
  GET_GOLD(vict) += amount;

  /* -- jr - 12/12/99 * ImmLog for GIVE GOLD */
  if (IS_PC(ch) && (GET_LEVEL(ch) >= LVL_IMMORT) &&
      (GET_LEVEL(ch) <= LVL_DEMIGOD) && IS_PC_MORT(vict)) {
    log(logNrm | logFile, LVL_GRGOD, "(ImmLog) %s: GIVE GOLD %lu coins to %s.",
	GET_NAME(ch), amount, GET_NAME(vict));
  }
}


ACMD(do_give)
{
  int amount, dotmode, found = 0;
  Character *vict;
  Object *obj, *next_obj;

  argument = one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "Dar o que a quem?\r\n");
    return;
  }

  if (is_number(arg)) {
    amount = atoi(arg);
    argument = one_argument(argument, arg);
    transl_name(arg);

    if (!strcasecmp("moeda", arg) || !strcasecmp("moedas", arg)) {
      one_argument(argument, arg);
      if ((vict = give_find_vict(ch, arg)) != NULL)
	perform_give_gold(ch, vict, amount);
      return;
    }

    if (!*arg) {	/* Give multiple code. */
      ch_printf(ch, "Você deseja dar %d o quê?\r\n", amount);
      return;
    }

    one_argument(argument, buf1);
    if (!(vict = give_find_vict(ch, buf1)))
      return;

    LIST_FOR_SECURE(ch->carrying, obj, next_obj, l_content) {
      if (!CAN_SEE_OBJ(ch, obj))
	continue;
      if (!isname(arg, GET_OBJ_KEYWORD(obj)))
	continue;

      found++;
      perform_give(ch, vict, obj);

      if (--amount <= 0)
	return;
    }

    if (found)
      ch_printf(ch, "Não há mais %s em seu inventário.\r\n", arg);
    else
      ch_printf(ch, "Não há %s em seu inventário.\r\n", arg);

  } else {

    one_argument(argument, buf1);

    if (!(vict = give_find_vict(ch, buf1)))
      return;

    dotmode = find_all_dots(arg);

    if (dotmode == FIND_INDIV) {
      if (!(obj = get_obj_in_list_vis(ch, arg, NULL, &ch->carrying))) {
	ch_printf(ch, "Não há %s em seu inventário.\r\n", arg);
      } else
	perform_give(ch, vict, obj);
    } else {
      if (dotmode == FIND_ALLDOT && !*arg) {
	ch_printf(ch, "Tudo de que?\r\n");
	return;
      }
      if (LIST_EMPTY(ch->carrying)) {
	ch_printf(ch, "Você não parece estar carregando nada.\r\n");
	return;
      }

      transl_name(arg);
      LIST_FOR_SECURE(ch->carrying, obj, next_obj, l_content) {
	if (!CAN_SEE_OBJ(ch, obj))
	  continue;
	if (dotmode == FIND_ALLDOT && !isname(arg, GET_OBJ_KEYWORD(obj)))
	  continue;

	found++;
	perform_give(ch, vict, obj);
      }

      if (!found)
	ch_printf(ch, "Você não encontra nada para dar para %s.\r\n", PERS(vict, ch));
    }
  }
}



void weight_change_object(Object * obj, int weight)
{
  Object *tmp_obj;
  Character *tmp_ch;

  if (obj->in_room != NULL) {
    GET_OBJ_WEIGHT(obj) += weight;
  } else if ((tmp_ch = obj->carried_by)) {
    obj_from_char(obj);
    GET_OBJ_WEIGHT(obj) += weight;
    obj_to_char(obj, tmp_ch);
  } else if ((tmp_obj = obj->in_obj)) {
    obj_from_obj(obj);
    GET_OBJ_WEIGHT(obj) += weight;
    obj_to_obj(obj, tmp_obj);
  } else {
    log(logError, 0, "Unknown attempt to subtract weight from an object.");
  }
}



ACMD(do_drink)
{
  Object *temp;
  int amount, weight;
  int on_ground = 0;

  one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "Beber daonde?\r\n");
    return;
  }
  if (!(temp = get_obj_in_list_vis(ch, arg, NULL, &ch->carrying))) {
    if (!(temp = get_obj_in_list_vis(ch, arg, NULL, &IN_ROOM(ch)->contents))) {
      ch_printf(ch, "Você não pode encontrar isso!\r\n");
      return;
    } else
      on_ground = 1;
  }
  if ((GET_OBJ_TYPE(temp) != ITEM_DRINKCON) &&
      (GET_OBJ_TYPE(temp) != ITEM_FOUNTAIN)) {
    ch_printf(ch, "Você não pode beber daí!\r\n");
    return;
  }
  if (on_ground && (GET_OBJ_TYPE(temp) == ITEM_DRINKCON)) {
    ch_printf(ch, "Você precisa estar segurando isso para beber dele.\r\n");
    return;
  }
  if (IS_PC(ch)) {
    if ((GET_COND(ch, DRUNK) > 10) && (GET_COND(ch, THIRST) > 0)) {
      /* The pig is drunk */
      ch_printf(ch, "Você não parece saber exatamente onde está sua boca.\r\n");
      act("$n tenta beber algo, mas erra a boca!", TRUE, ch, 0, 0, TO_ROOM);
      return;
    }
    if ((GET_COND(ch, FULL) > 20) && (GET_COND(ch, THIRST) > 0)) {
      ch_printf(ch, "Não cabe mais nada no seu estômago!\r\n");
      return;
    }
  }
  if (!GET_OBJ_VAL(temp, 1)) {
    act("Não há mais nada dentro de $p.", FALSE, ch, temp, 0, TO_CHAR);
    return;
  }
  if (cmd == &cmd_drink) {
    sprintf(buf, "$n bebe %s de $p.", drinks[GET_OBJ_VAL(temp, 2)]);
    act(buf, TRUE, ch, temp, 0, TO_ROOM);

    ch_printf(ch, "Você bebe %s.\r\n", drinks[GET_OBJ_VAL(temp, 2)]);

    if (IS_PC(ch) && drink_aff[GET_OBJ_VAL(temp, 2)][DRUNK] > 0)
      amount = (25 - GET_COND(ch, THIRST)) / drink_aff[GET_OBJ_VAL(temp, 2)][DRUNK];
    else
      amount = number(3, 10);

  } else {
    act("$n bebe um gole do conteúdo de $p.", TRUE, ch, temp, 0, TO_ROOM);
    ch_printf(ch, "Tem sabor de %s.\r\n", drinks[GET_OBJ_VAL(temp, 2)]);
    amount = 1;
  }

  amount = MIN(amount, GET_OBJ_VAL(temp, 1));

  /* You can't subtract more than the object weighs */
  weight = MIN(amount, GET_OBJ_WEIGHT(temp));

  weight_change_object(temp, -weight);	/* Subtract amount */

  if (IS_PC(ch)) {
    gain_condition(ch, DRUNK,
	   (int) ((int) drink_aff[GET_OBJ_VAL(temp, 2)][DRUNK] * amount) / 4);

    gain_condition(ch, FULL,
	    (int) ((int) drink_aff[GET_OBJ_VAL(temp, 2)][FULL] * amount) / 4);

    gain_condition(ch, THIRST,
	  (int) ((int) drink_aff[GET_OBJ_VAL(temp, 2)][THIRST] * amount) / 4);

    if (GET_COND(ch, DRUNK) > 10)
      act("Você se sente bêbad$r.", FALSE, ch, NULL, NULL, TO_CHAR);

    if (GET_COND(ch, THIRST) > 20)
      act("Você não sente mais sede.", FALSE, ch, NULL, NULL, TO_CHAR);

    if (GET_COND(ch, FULL) > 20)
      act("Você está satisfeit$r.", FALSE, ch, NULL, NULL, TO_CHAR);
  }

  if (GET_OBJ_VAL(temp, 3) && (GET_LEVEL(ch) < LVL_IMMORT)) {
    ChAffection af;

    /* The crap was poisoned ! */
    ch_printf(ch, "Opa, isso estava com um gosto estranho!\r\n");
    act("$n tosse e faz alguns sons estranhos.", TRUE, ch, 0, 0, TO_ROOM);

    af.type = SPELL_POISON;
    af.duration = amount * 3;
    af.modifier = 0;
    af.location = APPLY_NONE;
    CLRALL(af.bitvector);
    SET(af.bitvector, AFF_POISON);
    affect_join(ch, &af, FALSE, FALSE, FALSE, FALSE);
  }
  /* empty the container, and no longer poison. */
  GET_OBJ_VAL(temp, 1) -= amount;
  if (!GET_OBJ_VAL(temp, 1)) {	/* The last bit */
    name_from_drinkcon(temp);
    GET_OBJ_VAL(temp, 2) = 0;
    GET_OBJ_VAL(temp, 3) = 0;
  }
}



ACMD(do_eat)
{
  Object *food;
  int amount;

  one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "Comer o quê?\r\n");
    return;
  }
  if (!(food = get_obj_in_list_vis(ch, arg, NULL, &ch->carrying))) {
    ch_printf(ch, "Você não parece ter um(a) %s.\r\n", arg);
    return;
  }
  if (cmd == &cmd_taste && (GET_OBJ_TYPE(food) == ITEM_DRINKCON ||
			    GET_OBJ_TYPE(food) == ITEM_FOUNTAIN)) {
    CALL_COMMAND(ch, cmd_sip, argument);
    return;
  }
  if (GET_OBJ_TYPE(food) != ITEM_FOOD && !HAS_HOLYPOWER(ch, LVL_DEMIGOD)) {
    ch_printf(ch, "Você não pode comer isso!\r\n");
    return;
  }
  if (IS_PC(ch) && GET_COND(ch, FULL) > 20) {/* Stomach full */
    act("Você está muito chei$r para comer mais!", FALSE, ch, 0, 0, TO_CHAR);
    return;
  }
  if (cmd == &cmd_eat) {
    act("Você come $p.", FALSE, ch, food, 0, TO_CHAR);
    act("$n come $p.", TRUE, ch, food, 0, TO_ROOM);
  } else {
    act("Você mordisca um pequeno pedaço de $p.", FALSE, ch, food, 0, TO_CHAR);
    act("$n prova um pedaço de $p.", TRUE, ch, food, 0, TO_ROOM);
  }

  amount = (cmd == &cmd_eat ? GET_OBJ_VAL(food, 0) : 1);

  if (IS_PC(ch)) {
    gain_condition(ch, FULL, amount);

    if (GET_COND(ch, FULL) > 20)
      act("Você está satisfeit$r.", FALSE, ch, 0, 0, TO_CHAR);
  }

  if (GET_OBJ_VAL(food, 3) && (GET_LEVEL(ch) < LVL_IMMORT)) {
    ChAffection af;

    /* The crap was poisoned ! */
    ch_printf(ch, "Opa, isto estava com um gosto muito estranho!\r\n");
    act("$n tosse e solta alguns sons estranhos.", FALSE, ch, 0, 0, TO_ROOM);

    af.type = SPELL_POISON;
    af.duration = amount * 2;
    af.modifier = 0;
    af.location = APPLY_NONE;
    CLRALL(af.bitvector);
    SET(af.bitvector, AFF_POISON);
    affect_join(ch, &af, FALSE, FALSE, FALSE, FALSE);
  }
  if (cmd == &cmd_eat)
    destroy_object(food);
  else {
    if ((--GET_OBJ_VAL(food, 0)) <= 0) {
      ch_printf(ch, "Não sobrou nada agora.\r\n");
      destroy_object(food);
    }
  }
}


ACMD(do_pour)
{
  char arg1[MAX_INPUT_LENGTH];
  char arg2[MAX_INPUT_LENGTH];
  Object *from_obj = NULL, *to_obj = NULL;
  int amount;

  two_arguments(argument, arg1, arg2);

  if (cmd == &cmd_pour) {
    if (!*arg1) {		/* No arguments */
      ch_printf(ch, "O conteúdo do quê você deseja derramar?\r\n");
      return;
    }
    if (!(from_obj = get_obj_in_list_vis(ch, arg1, NULL, &ch->carrying))) {
      ch_printf(ch, "Você não tem %s!\r\n", arg1);
      return;
    }
    if (GET_OBJ_TYPE(from_obj) != ITEM_DRINKCON) {
      ch_printf(ch, "Você não pode derramar o conteúdo disso!\r\n");
      return;
    }
  }

  if (cmd == &cmd_fill) {
    if (!*arg1) {		/* no arguments */
      ch_printf(ch, "O que você deseja encher?  E aonde?\r\n");
      return;
    }
    if (!(to_obj = get_obj_in_list_vis(ch, arg1, NULL, &ch->carrying))) {
      ch_printf(ch, "Você não tem %s!\r\n", arg1);
      return;
    }
    if (GET_OBJ_TYPE(to_obj) != ITEM_DRINKCON) {
      act("Você não pode encher $p!", FALSE, ch, to_obj, 0, TO_CHAR);
      return;
    }
    if (!*arg2) {		/* no 2nd argument */
      act("Você deseja $p aonde?", FALSE, ch, to_obj, 0, TO_CHAR);
      return;
    }
    if (!(from_obj = get_obj_in_list_vis(ch, arg2, NULL, &IN_ROOM(ch)->contents))) {
      ch_printf(ch, "Não parece ter %s aqui.\r\n", arg2);
      return;
    }
    if (GET_OBJ_TYPE(from_obj) != ITEM_FOUNTAIN) {
      act("Você não pode encher nada em $p.", FALSE, ch, from_obj, 0, TO_CHAR);
      return;
    }
  }

  if (GET_OBJ_VAL(from_obj, 1) == 0) {
    act("Não há nada dentro de $p.", FALSE, ch, from_obj, 0, TO_CHAR);
    return;
  }

  if (cmd == &cmd_pour) {	/* pour */
    if (!*arg2) {
      ch_printf(ch, "Derramar aonde?\r\n");
      return;
    }
    if (!strcasecmp(arg2, "fora")) {
      act("$n esvazia $p.", TRUE, ch, from_obj, 0, TO_ROOM);
      act("Você esvazia $p.", FALSE, ch, from_obj, 0, TO_CHAR);

      weight_change_object(from_obj, -GET_OBJ_VAL(from_obj, 1)); /* Empty */

      name_from_drinkcon(from_obj);
      GET_OBJ_VAL(from_obj, 1) = 0;
      GET_OBJ_VAL(from_obj, 2) = 0;
      GET_OBJ_VAL(from_obj, 3) = 0;

      return;
    }
    if (!(to_obj = get_obj_in_list_vis(ch, arg2, NULL, &ch->carrying))) {
      ch_printf(ch, "Não parece ter %s aqui.\r\n", arg2);
      return;
    }
    if ((GET_OBJ_TYPE(to_obj) != ITEM_DRINKCON) &&
	(GET_OBJ_TYPE(to_obj) != ITEM_FOUNTAIN)) {
      ch_printf(ch, "Você não pode derramar nada dentro disso.\r\n");
      return;
    }
  }

  if (to_obj == from_obj) {
    ch_printf(ch, "Algo realmente improdutivo...\r\n");
    return;
  }
  if ((GET_OBJ_VAL(to_obj, 1) != 0) &&
      (GET_OBJ_VAL(to_obj, 2) != GET_OBJ_VAL(from_obj, 2))) {
    act("Já existe outro líquido dentro de $p!", FALSE, ch, to_obj, NULL, TO_CHAR);
    return;
  }
  if (!(GET_OBJ_VAL(to_obj, 1) < GET_OBJ_VAL(to_obj, 0))) {
    act("Não há espaço para mais líquido dentro de $p.", FALSE, ch, to_obj, NULL, TO_CHAR);
    return;
  }

  if (cmd == &cmd_pour)
    ch_printf(ch, "Você derrama %s em %s.\r\n",
	      drinks[GET_OBJ_VAL(from_obj, 2)], OBJS(from_obj, ch));

  if (cmd == &cmd_fill) {
    act("Você gentilmente enche $p em $P.", FALSE, ch, to_obj, from_obj, TO_CHAR);
    act("$n gentilmente enche $p em $P.", TRUE, ch, to_obj, from_obj, TO_ROOM);
  }

  /* New alias */
  if (GET_OBJ_VAL(to_obj, 1) == 0)
    name_to_drinkcon(to_obj, GET_OBJ_VAL(from_obj, 2));

  /* First same type liq. */
  GET_OBJ_VAL(to_obj, 2) = GET_OBJ_VAL(from_obj, 2);

  /* Then how much to pour */
  GET_OBJ_VAL(from_obj, 1) -= (amount =
			 (GET_OBJ_VAL(to_obj, 0) - GET_OBJ_VAL(to_obj, 1)));

  GET_OBJ_VAL(to_obj, 1) = GET_OBJ_VAL(to_obj, 0);

  if (GET_OBJ_VAL(from_obj, 1) < 0) {	/* There was too little */
    GET_OBJ_VAL(to_obj, 1) += GET_OBJ_VAL(from_obj, 1);
    amount += GET_OBJ_VAL(from_obj, 1);
    name_from_drinkcon(from_obj);
    GET_OBJ_VAL(from_obj, 1) = 0;
    GET_OBJ_VAL(from_obj, 2) = 0;
    GET_OBJ_VAL(from_obj, 3) = 0;
  }
  /* Then the poison boogie */
  GET_OBJ_VAL(to_obj, 3) =
    (GET_OBJ_VAL(to_obj, 3) || GET_OBJ_VAL(from_obj, 3));

  /* And the weight boogie */
  weight_change_object(from_obj, -amount);
  weight_change_object(to_obj, amount);	/* Add weight */
}


void wear_message(Character * ch, Object * obj, int where)
{
  const char *wear_messages[][2] = {
    { "$n acende $p.",
      "Você acende $p." },

    { "$n desliza $p em seu dedo anelar direito.",
      "Você desliza $p em seu dedo anelar direito." },

    { "$n desliza $p em seu dedo anelar esquerdo.",
      "Você desliza $p em seu dedo anelar esquerdo." },

    { "$n veste $p em volta do pescoço.",
      "Você veste $p em volta do pescoço." },

    { "$n veste $p em volta do pescoço.",
      "Você veste $p em volta do pescoço." },

    { "$n veste $p no corpo.",
      "Você veste $p no corpo." },

    { "$n veste $p na cabeça.",
      "Você veste $p na cabeça." },

    { "$n coloca $p nas pernas.",
      "Você coloca $p nas pernas." },

    { "$n veste $p nos pés.",
      "Você veste $p nos pés." },

    { "$n coloca $p nas mãos.",
      "Você coloca $p nas mãos." },

    { "$n veste $p nos braços.",
      "Você veste $p nos braços." },

    { "$n prende $p em volta do braço como um escudo.",
      "Você começa a usar $p como um escudo." },

    { "$n veste $p sobre o corpo.",
      "Você veste $p sobre o corpo." },

    { "$n veste $p em volta da cintura.",
      "Você veste $p em volta da cintura." },

    { "$n coloca $p em volta do pulso direito.",
      "Você coloca $p em volta de seu pulso direito." },

    { "$n coloca $p em volta do pulso esquerdo.",
      "Você coloca $p em volta de seu pulso esquerdo." },

    { "$n empunha $p.",
      "Você empunha $p." },

    { "$n segura $p.",
      "Você segura $p." },

    { "$n prende $p às costas, como asas.",
      "Você começa a usar $p como asas." },

    { "$n veste $p em sua orelha direita.",
      "Você veste $p em sua orelha direita." },

    { "$n veste $p em sua orelha esquerda.",
      "Você veste $p em sua orelha esquerda." },

    { "$n coloca $p em seu rosto.",
      "Você coloca $p em seu rosto." },

    { "$n coloca $p em seu nariz.",
      "Você coloca $p em seu nariz." }

  };

  act(wear_messages[where][0], TRUE, ch, obj, 0, TO_ROOM);
  act(wear_messages[where][1], FALSE, ch, obj, 0, TO_CHAR);
}



void perform_wear(Character * ch, Object * obj, int where)
{
  /*
   * ITEM_WEAR_TAKE is used for objects that do not require special bits
   * to be put into that position (e.g. you can hold any object, not just
   * an object with a HOLD bit.)
   */

  int wear_bitvectors[] = {
    ITEM_WEAR_TAKE, ITEM_WEAR_FINGER, ITEM_WEAR_FINGER, ITEM_WEAR_NECK,
    ITEM_WEAR_NECK, ITEM_WEAR_BODY, ITEM_WEAR_HEAD, ITEM_WEAR_LEGS,
    ITEM_WEAR_FEET, ITEM_WEAR_HANDS, ITEM_WEAR_ARMS, ITEM_WEAR_SHIELD,
    ITEM_WEAR_ABOUT, ITEM_WEAR_WAIST, ITEM_WEAR_WRIST, ITEM_WEAR_WRIST,
    ITEM_WEAR_WIELD, ITEM_WEAR_TAKE, ITEM_WEAR_WINGS, ITEM_WEAR_EAR,
    ITEM_WEAR_EAR, ITEM_WEAR_FACE, ITEM_WEAR_NOSE
  };

  const char *already_wearing[] = {
    "Você já está usando uma luz.\r\n",
    "VOCE NUNCA DEVERIA ESTAR VENDO ESTA MENSAGEM.  POR FAVOR, REPORTE.\r\n",
    "Você já está usando algo em ambos seus dedos anelares.\r\n",
    "VOCE NUNCA DEVERIA ESTAR VENDO ESTA MENSAGEM.  POR FAVOR, REPORTE.\r\n",
    "Você não pode colocar mais nada em volta de seu pescoço.\r\n",
    "Você já está vestindo algo em seu corpo.\r\n",
    "Você já está vestindo algo em sua cabeça.\r\n",
    "Você já está vestindo algo em suas pernas.\r\n",
    "Você já está vestindo algo em seus pés.\r\n",
    "Você já está vestindo algo em suas mãos.\r\n",
    "Você já está vestindo algo em seus braços.\r\n",
    "Você já está usando um escudo.\r\n",
    "Você já está vestindo algo sobre seu corpo.\r\n",
    "Você já está vestindo algo em volta de sua cintura.\r\n",
    "VOCE NUNCA DEVERIA ESTAR VENDO ESTA MENSAGEM.  POR FAVOR, REPORTE.\r\n",
    "Você já está vestindo algo em ambos os pulsos.\r\n",
    "Você já tem uma arma empunhada.\r\n",
    "Você já está segurando algo.\r\n",
    "Você já está usando asas.\r\n",
    "VOCE NUNCA DEVERIA ESTAR VENDO ESTA MENSAGEM.  POR FAVOR, REPORTE.\r\n",
    "Você já está usando algo em ambas as orelhas.\r\n",
    "Você já está usando algo em seu rosto.\r\n",
    "Você já está usando algo em seu nariz.\r\n"
  };

  /* first, make sure that the wear position is valid. */
  if (!CAN_WEAR(obj, wear_bitvectors[where])) {
    act("Você não pode vestir $p desta forma.", FALSE, ch, obj, 0, TO_CHAR);
    return;
  }
  /* for neck, finger, and wrist, try pos 2 if pos 1 is already full */
  if ((where == WEAR_FINGER_R) || (where == WEAR_NECK_1) ||
      (where == WEAR_WRIST_R) || (where == WEAR_EAR_R))
    if (GET_EQ(ch, where))
      where++;

  if (GET_EQ(ch, where)) {
    send_to_char(already_wearing[where], ch);
    return;
  }

  /* Armas de 2 maos -- jr - 23/01/99 */
  if ((where == WEAR_WIELD) && GET_EQ(ch, WEAR_HOLD) &&
      OBJ_FLAGGED(obj, ITEM_TWO_HANDS)) {
    ch_printf(ch, "Você precisa das duas mãos para usar esta arma.\r\n");
    return;
  } else if ((where == WEAR_HOLD) && GET_EQ(ch, WEAR_WIELD) &&
	     OBJ_FLAGGED(GET_EQ(ch, WEAR_WIELD), ITEM_TWO_HANDS)) {
    send_to_char(already_wearing[where], ch);
    return;
  }

  wear_message(ch, obj, where);
  obj_from_char(obj);
  equip_char(ch, obj, where, FALSE);

  /*
   * Trigger event-driven special procedures.
   */
  obj_event_special(ch, obj, spEvWear);
}



int find_eq_pos(Character * ch, Object * obj, char *arg)
{
  int where = -1;

  const char *keywords[] = {
    "*RESERVED*",
    "dedo",
    "*RESERVED*",
    "pescoco",
    "*RESERVED*",
    "corpo",
    "cabeca",
    "pernas",
    "pes",
    "maos",
    "bracos",
    "escudo",
    "sobre",
    "cintura",
    "pulso",
    "*RESERVED*",
    "*RESERVED*",
    "*RESERVED*",
    "asas",
    "orelha",
    "*RESERVED*",
    "rosto",
    "nariz",
    NULL,
  };

  if (!arg || !*arg) {
    if (CAN_WEAR(obj, ITEM_WEAR_FINGER))      where = WEAR_FINGER_R;
    if (CAN_WEAR(obj, ITEM_WEAR_NECK))        where = WEAR_NECK_1;
    if (CAN_WEAR(obj, ITEM_WEAR_BODY))        where = WEAR_BODY;
    if (CAN_WEAR(obj, ITEM_WEAR_HEAD))        where = WEAR_HEAD;
    if (CAN_WEAR(obj, ITEM_WEAR_LEGS))        where = WEAR_LEGS;
    if (CAN_WEAR(obj, ITEM_WEAR_FEET))        where = WEAR_FEET;
    if (CAN_WEAR(obj, ITEM_WEAR_HANDS))       where = WEAR_HANDS;
    if (CAN_WEAR(obj, ITEM_WEAR_ARMS))        where = WEAR_ARMS;
    if (CAN_WEAR(obj, ITEM_WEAR_SHIELD))      where = WEAR_SHIELD;
    if (CAN_WEAR(obj, ITEM_WEAR_ABOUT))       where = WEAR_ABOUT;
    if (CAN_WEAR(obj, ITEM_WEAR_WAIST))       where = WEAR_WAIST;
    if (CAN_WEAR(obj, ITEM_WEAR_WRIST))       where = WEAR_WRIST_R;
    if (CAN_WEAR(obj, ITEM_WEAR_WINGS))       where = WEAR_WINGS;
    if (CAN_WEAR(obj, ITEM_WEAR_EAR))         where = WEAR_EAR_R;
    if (CAN_WEAR(obj, ITEM_WEAR_FACE))        where = WEAR_FACE;
    if (CAN_WEAR(obj, ITEM_WEAR_NOSE))        where = WEAR_NOSE;
  } else {
    if ((where = search_block(arg, keywords, FALSE)) < 0)
      ch_printf(ch, "'%s'? Que parte do corpo é esta?\r\n", arg);
  }

  return (where);
}



ACMD(do_wear)
{
  char arg1[MAX_INPUT_LENGTH];
  char arg2[MAX_INPUT_LENGTH];
  Object *obj, *next_obj;
  int where = -1, dotmode, items_worn = 0, found = 0;

  two_arguments(argument, arg1, arg2);

  if (!*arg1) {
    ch_printf(ch, "Vestir o quê?\r\n");
    return;
  }
  dotmode = find_all_dots(arg1);

  if (*arg2 && (dotmode != FIND_INDIV)) {
    ch_printf(ch, "Você não pode especificar o mesmo lugar do corpo para mais do que uma coisa!\r\n");
    return;
  }
  if (dotmode == FIND_ALL) {
    LIST_FOR_SECURE(ch->carrying, obj, next_obj, l_content) {
      if (!CAN_SEE_OBJ(ch, obj))
	continue;
      if ((where = find_eq_pos(ch, obj, 0)) >= 0) {
	items_worn++;
	perform_wear(ch, obj, where);
      }
    }
    if (!items_worn)
      ch_printf(ch, "Você parece não ter nada que possa ser vestido.\r\n");
  } else if (dotmode == FIND_ALLDOT) {
    if (!*arg1) {
      ch_printf(ch, "Vestir tudo do quê?\r\n");
      return;
    }
    LIST_FOR_SECURE(ch->carrying, obj, next_obj, l_content) {
      if (!CAN_SEE_OBJ(ch, obj))
	continue;
      if (!isname(arg1, GET_OBJ_KEYWORD(obj)))
	continue;

      found++;
      if ((where = find_eq_pos(ch, obj, 0)) >= 0) {
	items_worn++;
	perform_wear(ch, obj, where);
      } else
	act("Você não pode vestir $p.", FALSE, ch, obj, 0, TO_CHAR);
    }

    if (!found)
      ch_printf(ch, "Você não parece ter nenhum %s.\r\n", arg1);
  } else {
    if (!(obj = get_obj_in_list_vis(ch, arg1, NULL, &ch->carrying))) {
      ch_printf(ch, "Você não parece ter nenhum %s.\r\n", arg1);
    } else {
      if ((where = find_eq_pos(ch, obj, arg2)) >= 0)
	perform_wear(ch, obj, where);
      else if (!*arg2)
	act("Você não pode vestir $p.", FALSE, ch, obj, 0, TO_CHAR);
    }
  }
}



ACMD(do_wield)
{
  Object *obj;

  one_argument(argument, arg);

  if (!*arg)
    ch_printf(ch, "Empunhar o quê?\r\n");
  else if (!(obj = get_obj_in_list_vis(ch, arg, NULL, &ch->carrying))) {
    ch_printf(ch, "Você não parece ter %s.\r\n", arg);
  } else {
    if (!CAN_WEAR(obj, ITEM_WEAR_WIELD))
      ch_printf(ch, "Você não pode empunhar isso.\r\n");
    else if (GET_OBJ_WEIGHT(obj) > str_app[STRENGTH_APPLY_INDEX(ch)].wield_w)
      ch_printf(ch, "É muito pesado para você usar.\r\n");
    else
      perform_wear(ch, obj, WEAR_WIELD);
  }
}



ACMD(do_grab)
{
  Object *obj;

  one_argument(argument, arg);

  if (!*arg)
    ch_printf(ch, "Segurar o que?\r\n");
  else if (!(obj = get_obj_in_list_vis(ch, arg, NULL, &ch->carrying))) {
    ch_printf(ch, "Você não parece ter nenhum %s.\r\n", arg);
  } else {
    if (GET_OBJ_TYPE(obj) == ITEM_LIGHT)
      perform_wear(ch, obj, WEAR_LIGHT);
    else {
      if (!CAN_WEAR(obj, ITEM_WEAR_HOLD) && GET_OBJ_TYPE(obj) != ITEM_WAND &&
      GET_OBJ_TYPE(obj) != ITEM_STAFF && GET_OBJ_TYPE(obj) != ITEM_SCROLL &&
	  GET_OBJ_TYPE(obj) != ITEM_POTION)
	ch_printf(ch, "Você não pode segurar isso.\r\n");
      else
	perform_wear(ch, obj, WEAR_HOLD);
    }
  }
}



void perform_remove(Character * ch, int pos)
{
  Object *obj;

  if (!(obj = GET_EQ(ch, pos)))
    log(logError, 0, "perform_remove: bad pos %d passed.", pos);
  else if (OBJ_FLAGGED(obj, ITEM_NODROP))
    act("Você não pode remover $p, parece uma MALDIÇÃO!", FALSE, ch, obj, 0, TO_CHAR);
  else if (IS_CARRYING_N(ch) >= CAN_CARRY_N(ch))
    act("$p: você não pode carregar mais coisas!", FALSE, ch, obj, 0, TO_CHAR);
  else {
    obj_to_char(unequip_char(ch, pos), ch);
    act("Você pára de usar $p.", FALSE, ch, obj, 0, TO_CHAR);
    act("$n parou de usar $p.", TRUE, ch, obj, 0, TO_ROOM);
  }

  /*
   * Trigger event-driven special procedures.
   */
  obj_event_special(ch, obj, spEvRemove);
}



ACMD(do_remove)
{
  int i, dotmode, found;

  one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "Remover o quê?\r\n");
    return;
  }

  dotmode = find_all_dots(arg);

  if (dotmode == FIND_ALL) {
    found = 0;
    for (i = 0; i < NUM_WEARS; i++)
      if (GET_EQ(ch, i)) {
	perform_remove(ch, i);
	found = 1;
      }
    if (!found)
      ch_printf(ch, "Você não está usando nada.\r\n");
  } else if (dotmode == FIND_ALLDOT) {
    if (!*arg)
      ch_printf(ch, "Remover tudo do quê?\r\n");
    else {
      found = 0;
      transl_name(arg);
      for (i = 0; i < NUM_WEARS; i++)
	if (GET_EQ(ch, i) && CAN_SEE_OBJ(ch, GET_EQ(ch, i)) &&
	    isname(arg, GET_OBJ_KEYWORD(GET_EQ(ch, i)))) {
	  perform_remove(ch, i);
	  found = 1;
	}

      if (!found)
	ch_printf(ch, "Você não parece estar usando nenhum %s.\r\n", arg);
    }
  } else {
    /* Returns object pointer but we don't need it, just true/false. */
    if (!get_object_in_equip_vis(ch, arg, NULL, ch->equipment, &i))
      ch_printf(ch, "Você não parece estar usando %s.\r\n", arg);
    else
      perform_remove(ch, i);
  }
}
