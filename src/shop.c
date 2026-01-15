/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: shop.c
 *  Usage: shopkeepers: loading config files, spec procs.
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

/*
 * The entire shop rewrite for Circle 3.0 was done by Jeff Fink.  Thanks Jeff!
 */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "room.h"
#include "mobile.h"
#include "object.h"

#include "handler.h"
#include "db.h"
#include "interpreter.h"
#include "special.h"
#include "shop.h"
#include "constants.h"

/* External function prototypes _____________________________________________ */
void perform_tell(Character *ch, Character *vict, char *arg);
ACMD(do_action);

/* External variable prototypes _____________________________________________ */
extern Command cmd_say, cmd_tell, cmd_emote;
extern Command cmd_buy, cmd_sell, cmd_value, cmd_list;
extern Command cmd_steal;


/* Local variables __________________________________________________________ */
SpecProc *shop_special = NULL;
struct shop_data *shop_index;
int top_shop = -1;


/* Local function prototypes ________________________________________________ */
void sort_keeper_objs(Character * keeper, int shop_nr);
int read_type_list(FILE * shop_f, struct shop_buy_data * list, int new_format, int max);
int read_list(FILE * shop_f, struct shop_buy_data * list, int new_format, int max, int type);
void shopping_list(char *arg, Character * ch, Character * keeper, int shop_nr);
void shopping_value(char *arg, Character * ch, Character * keeper, int shop_nr);
void shopping_sell(char *arg, Character * ch, Character * keeper, int shop_nr);
Object *get_selling_obj(Character * ch, char *name, Character * keeper, int shop_nr, int msg);
void slide_obj(Object * obj, Character * keeper, int shop_nr);
void shopping_buy(char *arg, Character * ch, Character * keeper, int shop_nr);
Object *get_purchase_obj(Character * ch, char *arg, Character * keeper, int shop_nr, int msg);
Object *get_hash_obj_vis(Character * ch, char *name, lh_Object_t * list);
Object *get_slide_obj_vis(Character * ch, char *name, lh_Object_t * list);
void boot_the_shops(FILE * shop_f, char *filename, int rec_count);
void assign_the_shopkeepers(void);
char *customer_string(int shop_nr, int detailed);
void push(struct stack_data * stack, int pushval);
int top(struct stack_data * stack);
int pop(struct stack_data * stack);
void evaluate_operation(struct stack_data * ops, struct stack_data * vals);
int find_oper_num(char token);
int evaluate_expression(Object * obj, char *expr);
int trade_with(Object * item, int shop_nr);
int same_obj(Object * obj1, Object * obj2);
int same_obj_p(Object * obj1, ObjProto * obj2);
int shop_producing(Object * item, int shop_nr);
int transaction_amt(char *arg);
char *times_message(Object * obj, char *name, int num);
gold_t buy_price(Object * obj, int shop_nr);
gold_t sell_price(Character * ch, Object * obj, int shop_nr);
char *list_object(Object * obj, int cnt, int index, int shop_nr);
int ok_shop_room(int shop_nr, int room);
int ok_damage_shopkeeper(Character * ch, Character * victim);
int add_to_list(struct shop_buy_data * list, int type, int *len, int *val);
int end_read_list(struct shop_buy_data * list, int len, int error);
void read_line(FILE * shop_f, const char *string, void *data);
SPECIAL(shop_keeper);


/* config arrays */
const char *operator_str[] = {
  "[({",
  "])}",
  "|+",
  "&*",
  "^'"
};

/* Constant list for printing out who we sell to */
const char *trade_letters[] = {
  "Good",                 /* First, the alignment based ones */
  "Evil",
  "Neutral",
  "Magic User",           /* Then the class based ones */
  "Cleric",
  "Thief",
  "Warrior",
  NULL
};


const char *shop_bits[] = {
  "WILL_FIGHT",
  "USES_BANK",
  NULL
};

/* Functions ________________________________________________________________ */
static int is_ok_char(Character * keeper, Character * ch, int shop_nr)
{
  if (!(CAN_SEE(keeper, ch))) {
    CALL_COMMAND(keeper, cmd_say, MSG_NO_SEE_CHAR);
    return (FALSE);
  }

  if (PLR_FLAGGED(ch, PLR_TRNS) || IS_DEAD(ch)) {
    perform_tell(keeper, ch, MSG_DEAD_CHAR);
    return (FALSE);
  }

  if (IS_GOD(ch))
    return (TRUE);

  if ((IS_GOOD(ch) && NOTRADE_GOOD(shop_nr)) ||
      (IS_EVIL(ch) && NOTRADE_EVIL(shop_nr)) ||
      (IS_NEUTRAL(ch) && NOTRADE_NEUTRAL(shop_nr))) {
    perform_tell(keeper, ch, MSG_NO_SELL_ALIGN);
    return (FALSE);
  }

  if (IS_NPC(ch))
    return (TRUE);

  if ((IS_MAGIC_USER(ch) && NOTRADE_MAGIC_USER(shop_nr)) ||
      (IS_CLERIC(ch) && NOTRADE_CLERIC(shop_nr)) ||
      (IS_THIEF(ch) && NOTRADE_THIEF(shop_nr)) ||
      (IS_WARRIOR(ch) && NOTRADE_WARRIOR(shop_nr))) {
    perform_tell(keeper, ch, MSG_NO_SELL_CLASS);
    return (FALSE);
  }
  return (TRUE);
}


static int is_open(Character * keeper, int shop_nr, int msg)
{
  char buf[MAX_INPUT_LENGTH];

  *buf = '\0';

  if (SHOP_OPEN1(shop_nr) > mud.time.hours)
    strcpy(buf, MSG_NOT_OPEN_YET);
  else if (SHOP_CLOSE1(shop_nr) < mud.time.hours) {
    if (SHOP_OPEN2(shop_nr) > mud.time.hours)
      strcpy(buf, MSG_NOT_REOPEN_YET);
    else if (SHOP_CLOSE2(shop_nr) < mud.time.hours)
      strcpy(buf, MSG_CLOSED_FOR_DAY);
  }

  if (!(*buf))
    return (TRUE);
  if (msg)
    CALL_COMMAND(keeper, cmd_say, buf);
  return (FALSE);
}


static int is_ok(Character * keeper, Character * ch, int shop_nr)
{
  if (HAS_HOLYPOWER(ch, LVL_DEMIGOD))			/* -- jr - 06/06/99 */
    return (TRUE);
  if (is_open(keeper, shop_nr, TRUE))
    return (is_ok_char(keeper, ch, shop_nr));
  else
    return (FALSE);
}


void push(struct stack_data * stack, int pushval)
{
  S_DATA(stack, S_LEN(stack)++) = pushval;
}


int top(struct stack_data * stack)
{
  if (S_LEN(stack) > 0)
    return (S_DATA(stack, S_LEN(stack) - 1));
  else
    return (NOTHING);
}


int pop(struct stack_data * stack)
{
  if (S_LEN(stack) > 0)
    return (S_DATA(stack, --S_LEN(stack)));
  else {
    log(logError, 0, "Illegal expression %d in shop keyword list", S_LEN(stack));
    return (0);
  }
}


void evaluate_operation(struct stack_data * ops, struct stack_data * vals)
{
  int oper;

  if ((oper = pop(ops)) == OPER_NOT)
    push(vals, !pop(vals));
  else {
    int val1 = pop(vals),
	val2 = pop(vals);

    /* Compiler would previously short-circuit these. */
    if (oper == OPER_AND)
      push(vals, val1 && val2);
    else if (oper == OPER_OR)
      push(vals, val1 || val2);
  }
}


int find_oper_num(char token)
{
  int index;

  for (index = 0; index <= MAX_OPER; index++)
    if (strchr(operator_str[index], token))
      return (index);
  return (NOTHING);
}


int evaluate_expression(Object * obj, char *expr)
{
  struct stack_data ops, vals;
  char *ptr, *end, name[200];
  int temp, index;

  if (!expr || !*expr)	/* Allows opening ( first. */
    return (TRUE);

  ops.len = vals.len = 0;
  ptr = expr;
  while (*ptr) {
    if (isspace(*ptr))
      ptr++;
    else {
      if ((temp = find_oper_num(*ptr)) == NOTHING) {
	end = ptr;
	while (*ptr && !isspace(*ptr) && (find_oper_num(*ptr) == NOTHING))
	  ptr++;
	strncpy(name, end, ptr - end);
	name[ptr - end] = 0;
	for (index = 0; extra_bits[index]; index++)
	  if (!str_cmp(name, extra_bits[index])) {
	    push(&vals, IS_SET(OBJ_FLAGS(obj), 1 << index));
	    break;
	  }
	if (extra_bits[index] == NULL)
	  push(&vals, isname(name, GET_OBJ_KEYWORD(obj)));
      } else {
	if (temp != OPER_OPEN_PAREN)
	  while (top(&ops) > temp)
	    evaluate_operation(&ops, &vals);

	if (temp == OPER_CLOSE_PAREN) {
	  if ((temp = pop(&ops)) != OPER_OPEN_PAREN) {
	    log(logError, 0, "Illegal parenthesis in shop keyword expression.");
	    return (FALSE);
	  }
	} else
	  push(&ops, temp);
	ptr++;
      }
    }
  }
  while (top(&ops) != NOTHING)
    evaluate_operation(&ops, &vals);
  temp = pop(&vals);
  if (top(&vals) != NOTHING) {
    log(logError, 0, "Extra operands left on shop keyword expression stack.");
    return (FALSE);
  }
  return (temp);
}


int trade_with(Object * item, int shop_nr)
{
  int counter;

  if (GET_OBJ_COST(item) < 1)
    return (OBJECT_NOVAL);

  if (OBJ_FLAGGED(item, ITEM_NOSELL))
    return (OBJECT_NOTOK);

  if (OBJ_FLAGGED(item, ITEM_NODROP))	// -- jr - Mar 28, 2000
    return (OBJECT_CURSED);

  for (counter = 0; SHOP_BUYTYPE(shop_nr, counter) != NOTHING; counter++)
    if (SHOP_BUYTYPE(shop_nr, counter) == GET_OBJ_TYPE(item)) {
      if ((GET_OBJ_VAL(item, 2) == 0) &&
	  ((GET_OBJ_TYPE(item) == ITEM_WAND) ||
	   (GET_OBJ_TYPE(item) == ITEM_STAFF)))
	return (OBJECT_DEAD);
      else if (!LIST_EMPTY(item->contains))	// -- jr - Mar 28, 2000
	return (OBJECT_CONTAINS);
      else if (evaluate_expression(item, SHOP_BUYWORD(shop_nr, counter)))
	return (OBJECT_OK);
    }

  return (OBJECT_NOTOK);
}


int same_obj(Object * obj1, Object * obj2)
{
  int index;

  if (!obj1 || !obj2)
    return (obj1 == obj2);

  if (GET_OBJ_PROTO(obj1) != GET_OBJ_PROTO(obj2))
    return (FALSE);

  if (GET_OBJ_COST(obj1) != GET_OBJ_COST(obj2))
    return (FALSE);

  if (OBJ_FLAGS(obj1) != OBJ_FLAGS(obj2))
    return (FALSE);

  for (index = 0; index < MAX_OBJ_AFFECT; index++)
    if ((OBJ_APPLY(obj1, index).location != OBJ_APPLY(obj2, index).location) ||
	(OBJ_APPLY(obj1, index).modifier != OBJ_APPLY(obj2, index).modifier))
      return (FALSE);

  return (TRUE);
}


int same_obj_p(Object * obj1, ObjProto * obj2)
{
  int index;

  if (!obj1 || !obj2)
    return (FALSE);

  if (GET_OBJ_PROTO(obj1) != obj2)
    return (FALSE);

  if (GET_OBJ_COST(obj1) != obj2->data.cost)
    return (FALSE);

  if (OBJ_FLAGS(obj1) != obj2->data.flags)
    return (FALSE);

  for (index = 0; index < MAX_OBJ_AFFECT; index++)
    if ((OBJ_APPLY(obj1, index).location != obj2->data.affect_fields[index].location) ||
	(OBJ_APPLY(obj1, index).modifier != obj2->data.affect_fields[index].modifier))
      return (FALSE);

  return (TRUE);
}


int shop_producing(Object * item, int shop_nr)
{
  int counter;

  if (!GET_OBJ_PROTO(item))
    return (FALSE);

  for (counter = 0; SHOP_PRODUCT(shop_nr, counter); counter++)
    if (same_obj_p(item, SHOP_PRODUCT(shop_nr, counter)))
      return (TRUE);

  return (FALSE);
}


int transaction_amt(char *arg)
{
  int num;
  char *buywhat;

  one_argument(arg, buf);
  /*
   * If we have two arguments, it means 'buy 5 3', or buy 5 of #3.
   * We don't do that if we only have one argument, like 'buy 5', buy #5.
   * Code from Andrey Fidrya <andrey@ALEX-UA.COM>
   */
  buywhat = one_argument(arg, buf);
  if (*buywhat && *buf && is_number(buf)) {
    num = atoi(buf);
    strcpy(arg, arg + strlen(buf) + 1);
    return (num);
  }
  return (1);
}


char *times_message(Object * obj, char *name, int num)
{
  static char buf[256];
  char *ptr;

  if (obj)
    strcpy(buf, GET_OBJ_NAME(obj));
  else {
    if ((ptr = strchr(name, '.')) == NULL)
      ptr = name;
    else
      ptr++;
    sprintf(buf, "um(a) %s", ptr);
  }

  if (num > 1)
    sprintf(END_OF(buf), " (x %d)", num);
  return (buf);
}


Object *get_slide_obj_vis(Character * ch, char *name, lh_Object_t * list)
{
  Object *i, *last_match = 0;
  int j, number;
  char tmpname[MAX_INPUT_LENGTH];
  char *tmp;

  strcpy(tmpname, name);
  transl_name(tmpname);
  tmp = tmpname;
  if (!(number = get_number(&tmp)))
    return (0);

  j = 1;
  LIST_FOR(*list, i, l_content) {
    if (j > number)
      break;
    if (isname(tmp, GET_OBJ_KEYWORD(i)))
      if (CAN_SEE_OBJ(ch, i) && !same_obj(last_match, i)) {
	if (j == number)
	  return (i);
	last_match = i;
	j++;
      }
  }
  return (0);
}


Object *get_hash_obj_vis(Character * ch, char *name, lh_Object_t * list)
{
  Object *loop, *last_obj = 0;
  int index;

  if (is_number(name))
    index = atoi(name);
  else if (is_number(name + 1))
    index = atoi(name + 1);
  else
    return (0);

  LIST_FOR(*list, loop, l_content)
    if (CAN_SEE_OBJ(ch, loop) && GET_OBJ_COST(loop) > 0)
      if (!same_obj(last_obj, loop)) {
	if (--index == 0)
	  return (loop);
	last_obj = loop;
      }
  return (0);
}


Object *get_purchase_obj(Character * ch, char *arg,
		            Character * keeper, int shop_nr, int msg)
{
  char buf[MAX_STRING_LENGTH], name[MAX_INPUT_LENGTH];
  Object *obj;

  one_argument(arg, name);
  do {
    if (*name == '#' || is_number(name))
      obj = get_hash_obj_vis(ch, name, &keeper->carrying);
    else
      obj = get_slide_obj_vis(ch, name, &keeper->carrying);
    if (!obj) {
      if (msg) {
	strcpy(buf, shop_index[shop_nr].no_such_item1);
	perform_tell(keeper, ch, buf);
      }
      return (0);
    }
    if (GET_OBJ_COST(obj) <= 0) {
      destroy_object(obj);
      obj = 0;
    }
  } while (!obj);
  return (obj);
}


gold_t buy_price(Object * obj, int shop_nr)
{
  return ((gold_t) (GET_OBJ_COST(obj) * SHOP_BUYPROFIT(shop_nr)));
}


void shopping_buy(char *arg, Character * ch,
		       Character * keeper, int shop_nr)
{
  char tempstr[200], buf[MAX_STRING_LENGTH];
  Object *obj, *last_obj = NULL;
  gold_t goldamt = 0;
  int buynum, bought = 0;

  if (!(is_ok(keeper, ch, shop_nr)))
    return;

  if (SHOP_SORT(shop_nr) < IS_CARRYING_N(keeper))
    sort_keeper_objs(keeper, shop_nr);

  if ((buynum = transaction_amt(arg)) < 0) {
    perform_tell(keeper, ch, "Uma quantidade negativa?  Tente me vender algo.");
    return;
  }
  if (!(*arg) || !(buynum)) {
    perform_tell(keeper, ch, "O que voce deseja comprar??");
    return;
  }
  if (!(obj = get_purchase_obj(ch, arg, keeper, shop_nr, TRUE)))
    return;

  if ((buy_price(obj, shop_nr) > GET_GOLD(ch)) && !IS_GOD(ch)) {
    strcpy(buf, shop_index[shop_nr].missing_cash2);
    perform_tell(keeper, ch, buf);

    switch (SHOP_BROKE_TEMPER(shop_nr)) {
      case 0:
	execute_social(find_social("puke"), keeper, ch);
	return;
      case 1:
	CALL_COMMAND(keeper, cmd_emote, "fuma seu cigarro.");
	return;
      default:
	return;
    }
  }
  if ((IS_CARRYING_N(ch) + 1 > CAN_CARRY_N(ch))) {
    sprintf(buf, "%s: Voce nao pode carregar mais itens.\r\n",
	    GET_OBJ_NAME(obj));
    send_to_char(buf, ch);
    return;
  }
  if ((IS_CARRYING_W(ch) + GET_OBJ_WEIGHT(obj)) > CAN_CARRY_W(ch)) {
    sprintf(buf, "%s: Voce nao pode carregar tanto peso.\r\n",
	    GET_OBJ_NAME(obj));
    send_to_char(buf, ch);
    return;
  }
  if (GET_OBJ_LEVEL(obj) > GET_LEVEL(ch)) {
    sprintf(buf, "%s: Este item nao e' para voce.\r\n",
	    GET_OBJ_NAME(obj));
    send_to_char(buf, ch);
    return;
  }
  while ((obj) && ((GET_GOLD(ch) >= buy_price(obj, shop_nr)) || IS_GOD(ch))
	 && (IS_CARRYING_N(ch) < CAN_CARRY_N(ch)) && (bought < buynum)
	 && (IS_CARRYING_W(ch) + GET_OBJ_WEIGHT(obj) <= CAN_CARRY_W(ch))) {
    bought++;
    /* Test if producing shop ! */
    if (shop_producing(obj, shop_nr))
      obj = create_object((ObjProto *) GET_OBJ_PROTO(obj));
    else {
      obj_from_char(obj);
      SHOP_SORT(shop_nr)--;
    }
    obj_to_char(obj, ch);

    goldamt += buy_price(obj, shop_nr);
    if (!IS_GOD(ch))
      GET_GOLD(ch) -= buy_price(obj, shop_nr);

    last_obj = obj;
    obj = get_purchase_obj(ch, arg, keeper, shop_nr, FALSE);
    if (!same_obj(obj, last_obj))
      break;
  }

  if (bought < buynum) {
    if (!obj || !same_obj(last_obj, obj))
      sprintf(buf, "Eu tenho somente %d para vender para voce.", bought);
    else if (GET_GOLD(ch) < buy_price(obj, shop_nr))
      sprintf(buf, "Voce so pode pagar %d.", bought);
    else if (IS_CARRYING_N(ch) >= CAN_CARRY_N(ch))
      sprintf(buf, "Voce so pode segurar %d.", bought);
    else if (IS_CARRYING_W(ch) + GET_OBJ_WEIGHT(obj) > CAN_CARRY_W(ch))
      sprintf(buf, "Voce so pode carregar %d.", bought);
    else
      sprintf(buf, "Algo esquisito me fez lhe dar %d.", bought);
    perform_tell(keeper, ch, buf);
  }
  if (!IS_GOD(ch))
    GET_GOLD(keeper) += goldamt;

  strcpy(tempstr, times_message(LIST_HEAD(ch->carrying), 0, bought));
  sprintf(buf, "$n comprou %s.", tempstr);
  act(buf, FALSE, ch, obj, 0, TO_ROOM);

  sprintf(buf, shop_index[shop_nr].message_buy, (int) goldamt);
  perform_tell(keeper, ch, buf);
  sprintf(buf, "Voce agora tem %s.\r\n", tempstr);
  send_to_char(buf, ch);

  if (SHOP_USES_BANK(shop_nr))
    if (GET_GOLD(keeper) > MAX_OUTSIDE_BANK) {
      SHOP_BANK(shop_nr) += (GET_GOLD(keeper) - MAX_OUTSIDE_BANK);
      GET_GOLD(keeper) = MAX_OUTSIDE_BANK;
    }
}


Object *get_selling_obj(Character * ch, char *name,
		            Character * keeper, int shop_nr, int msg)
{
  char buf[MAX_STRING_LENGTH];
  Object *obj;
  int result;

  if (!(obj = get_obj_in_list_vis(ch, name, NULL, &ch->carrying))) {
    if (msg) {
      strcpy(buf, shop_index[shop_nr].no_such_item2);
      perform_tell(keeper, ch, buf);
    }
    return (0);
  }
  if ((result = trade_with(obj, shop_nr)) == OBJECT_OK)
    return (obj);

  switch (result) {
    case OBJECT_CURSED:
      strcpy(buf, MSG_NO_CURSED_ITEMS);
      break;
    case OBJECT_CONTAINS:
      strcpy(buf, MSG_NO_CONTAINERS);
      break;
    case OBJECT_NOVAL:
      strcpy(buf, "Quem você pensa enganar? Isso não vale nada!");
      break;
    case OBJECT_NOTOK:
      strcpy(buf, shop_index[shop_nr].do_not_buy);
      break;
    case OBJECT_DEAD:
      strcpy(buf, MSG_NO_USED_WANDSTAFF);
      break;
    default:
      flog(logError, 0, "Illegal return value of %d from trade_with()",
	   result);	/* Someone might rename it... */
      strcpy(buf, "Um erro ocorreu.");
      break;
  }
  if (msg)
    perform_tell(keeper, ch, buf);
  return (0);
}


gold_t sell_price(Character * ch, Object * obj, int shop_nr)
{
  return ((gold_t) (GET_OBJ_COST(obj) * SHOP_SELLPROFIT(shop_nr)));
}


void slide_obj(Object * obj, Character * keeper, int shop_nr)
/*
   This function is a slight hack!  To make sure that duplicate items are
   only listed once on the "list", this function groups "identical"
   objects together on the shopkeeper's inventory list.  The hack involves
   knowing how the list is put together, and manipulating the order of
   the objects on the list.  (But since most of DIKU is not encapsulated,
   and information hiding is almost never used, it isn't that big a deal) -JF
*/
{
  Object *loop;

  if (SHOP_SORT(shop_nr) < IS_CARRYING_N(keeper))
    sort_keeper_objs(keeper, shop_nr);

  /* Extract the object if it is identical to one produced */
  if (shop_producing(obj, shop_nr)) {
    destroy_object(obj);
    return;
  }

  SHOP_SORT(shop_nr)++;

  obj_to_char(obj, keeper);
  LIST_REMOVE(keeper->carrying, obj, l_content);

  LIST_FOR(keeper->carrying, loop, l_content) {
    if (same_obj(obj, loop)) {
      LIST_APP_AFTER(keeper->carrying, obj, loop, l_content);
      return;
    }
  }
  LIST_INSERT(keeper->carrying, obj, l_content);
}


void sort_keeper_objs(Character * keeper, int shop_nr)
{
  lh_Object_t list = LIST_CONSTR;
  Object *temp;

  while (SHOP_SORT(shop_nr) < IS_CARRYING_N(keeper)) {
    temp = LIST_HEAD(keeper->carrying);
    obj_from_char(temp);
    LIST_INSERT(list, temp, l_content);
  }

  while (!LIST_EMPTY(list)) {
    temp = LIST_HEAD(list);
    LIST_REMOVE(list, temp, l_content);
    if ((shop_producing(temp, shop_nr)) &&
	!(get_obj_in_list_proto(GET_OBJ_PROTO(temp), &keeper->carrying))) {
      obj_to_char(temp, keeper);
      SHOP_SORT(shop_nr)++;
    } else
      slide_obj(temp, keeper, shop_nr);
  }
}


void shopping_sell(char *arg, Character * ch,
		        Character * keeper, int shop_nr)
{
  char tempstr[200], buf[MAX_STRING_LENGTH], name[MAX_INPUT_LENGTH];
  Object *obj;
  gold_t goldamt = 0;
  int sellnum, sold = 0;

  if (!is_ok(keeper, ch, shop_nr))
    return;

  if ((sellnum = transaction_amt(arg)) < 0) {
    perform_tell(keeper, ch, "Uma quantidade negativa?  Tente comprar algo.");
    return;
  }
  if (!*arg || !sellnum) {
    perform_tell(keeper, ch, "O que voce deseja vender??");
    return;
  }
  one_argument(arg, name);
  if (!(obj = get_selling_obj(ch, name, keeper, shop_nr, TRUE)))
    return;

  if (GET_GOLD(keeper) + SHOP_BANK(shop_nr) < sell_price(ch, obj, shop_nr)) {
    strcpy(buf, shop_index[shop_nr].missing_cash1);
    perform_tell(keeper, ch, buf);
    return;
  }
  while (obj && GET_GOLD(keeper) + SHOP_BANK(shop_nr) >=
	 sell_price(ch, obj, shop_nr) && sold < sellnum) {
    sold++;

    goldamt += sell_price(ch, obj, shop_nr);
    GET_GOLD(keeper) -= sell_price(ch, obj, shop_nr);

    obj_from_char(obj);
    slide_obj(obj, keeper, shop_nr);	/* Seems we don't use return value. */
    obj = get_selling_obj(ch, name, keeper, shop_nr, FALSE);
  }

  if (sold < sellnum) {
    if (!obj)
      sprintf(buf, "Você só tem %d destes.", sold);
    else if (GET_GOLD(keeper) + SHOP_BANK(shop_nr) <
	     sell_price(ch, obj, shop_nr))
      sprintf(buf, "Eu só posso pagar por %d destes.", sold);
    else
      sprintf(buf, "Algo realmente estranho me fez comprar %d.", sold);

    perform_tell(keeper, ch, buf);
  }
  GET_GOLD(ch) += goldamt;
  strcpy(tempstr, times_message(0, name, sold));
  sprintf(buf, "$n vendeu %s.", tempstr);
  act(buf, FALSE, ch, obj, 0, TO_ROOM);

  sprintf(buf, shop_index[shop_nr].message_sell, (int) goldamt);
  perform_tell(keeper, ch, buf);
  sprintf(buf, "O lojista agora tem %s.\r\n", tempstr);
  send_to_char(buf, ch);

  if (GET_GOLD(keeper) < MIN_OUTSIDE_BANK) {
    goldamt = MIN(MAX_OUTSIDE_BANK - GET_GOLD(keeper), SHOP_BANK(shop_nr));
    SHOP_BANK(shop_nr) -= goldamt;
    GET_GOLD(keeper) += goldamt;
  }
}


void shopping_value(char *arg, Character * ch,
		         Character * keeper, int shop_nr)
{
  char buf[MAX_STRING_LENGTH];
  Object *obj;
  char name[MAX_INPUT_LENGTH];

  if (!(is_ok(keeper, ch, shop_nr)))
    return;

  if (!(*arg)) {
    perform_tell(keeper, ch, "O preco de que voce pretende ver??");
    return;
  }
  one_argument(arg, name);
  if (!(obj = get_selling_obj(ch, name, keeper, shop_nr, TRUE)))
    return;

  sprintf(buf, "Eu vou dar a voce %lu moedas de ouro por isso!", sell_price(ch, obj, shop_nr));
  perform_tell(keeper, ch, buf);

  return;
}


char *list_object(Object * obj, int cnt, int index, int shop_nr)
{
  static char buf[256];
  char buf2[300], buf3[200];

  if (shop_producing(obj, shop_nr))
    strcpy(buf2, "Ilimitado   ");
  else
    sprintf(buf2, "%5d       ", cnt);
  sprintf(buf, " %2d)  %s", index, buf2);

  /* Compile object name and information */
  strcpy(buf3, GET_OBJ_NAME(obj));
  if ((GET_OBJ_TYPE(obj) == ITEM_DRINKCON) && (GET_OBJ_VAL(obj, 1)))
    sprintf(END_OF(buf3), " de %s", drinks[GET_OBJ_VAL(obj, 2)]);

  /* FUTURE: */
  /* Add glow/hum/etc */

  if ((GET_OBJ_TYPE(obj) == ITEM_WAND) || (GET_OBJ_TYPE(obj) == ITEM_STAFF))
    if (GET_OBJ_VAL(obj, 2) < GET_OBJ_VAL(obj, 1))
      strcat(buf3, " (parcialmente usado)");

  sprintf(buf2, "%-48s %6lu [%3d]\r\n", buf3, buy_price(obj, shop_nr),
	  GET_OBJ_LEVEL(obj));
  strcat(buf, CAP(buf2));
  return (buf);
}


void shopping_list(char *arg, Character * ch,
		        Character * keeper, int shop_nr)
{
  char buf[MAX_STRING_LENGTH], name[MAX_INPUT_LENGTH];
  Object *obj, *last_obj = 0;
  int cnt = 0, index = 0;

  if (!(is_ok(keeper, ch, shop_nr)))
    return;

  if (SHOP_SORT(shop_nr) < IS_CARRYING_N(keeper))
    sort_keeper_objs(keeper, shop_nr);

  one_argument(arg, name);
  transl_name(name);
  strcpy(buf, " ##   Disponivel  Item                                              Custo Nivel\r\n");
  strcat(buf, "-------------------------------------------------------------------------------\r\n");
  LIST_FOR(keeper->carrying, obj, l_content)
    if (CAN_SEE_OBJ(ch, obj) && GET_OBJ_COST(obj) > 0) {
      if (!last_obj) {
	last_obj = obj;
	cnt = 1;
      } else if (same_obj(last_obj, obj))
	cnt++;
      else {
	index++;
	if (!(*name) || isname(name, GET_OBJ_KEYWORD(last_obj)))
	  strcat(buf, list_object(last_obj, cnt, index, shop_nr));
	cnt = 1;
	last_obj = obj;
      }
    }
  index++;
  if (!last_obj) {
    if (*name)
      strcpy(buf, "Neste momento, nenhum deste esta' a venda.\r\n");
    else
      strcpy(buf, "Por enquanto, nao ha' nada a venda.\r\n");
  } else if (!(*name) || isname(name, GET_OBJ_KEYWORD(last_obj)))
    strcat(buf, list_object(last_obj, cnt, index, shop_nr));

  page_string(ch->desc, buf, 1);
}


int ok_shop_room(int shop_nr, int room)
{
  int index;

  for (index = 0; SHOP_ROOM(shop_nr, index) != NOWHERE; index++)
    if (SHOP_ROOM(shop_nr, index) == room)
      return (TRUE);
  return (FALSE);
}


SPECIAL(shop_keeper)
{
  char argm[MAX_INPUT_LENGTH];
  Character *keeper = (Character *) me;
  int shop_nr;
  Command *cmd;
  char *argument;

  for (shop_nr = 0; shop_nr <= top_shop; shop_nr++)
    if (SHOP_KEEPER(shop_nr) == GET_MOB_VNUM(keeper))
      break;

  if (shop_nr > top_shop)
    return (FALSE);

  if (SHOP_SPECIAL(shop_nr))	/* Check secondary function */
    if ((SPEC_EVENT == spEvPulse && IS_SET(SHOP_SPECIAL(shop_nr)->flags, spPulseDrv))
	|| (SPEC_EVENT == spEvCommand && IS_SET(SHOP_SPECIAL(shop_nr)->flags, spCmdDrv))
	|| (SPEC_EVENT != spEvPulse && SPEC_EVENT != spEvCommand && IS_SET(SHOP_SPECIAL(shop_nr)->flags, spEventDrv)))
      if (SHOP_SPECIAL(shop_nr)->func(event, me, ch, ap))
	return (TRUE);

  if (SPEC_EVENT != spEvCommand)
    return (FALSE);

  cmd = va_arg(ap, Command *);
  argument = va_arg(ap, char *);

  if (keeper == ch) {
    if (cmd)
      SHOP_SORT(shop_nr) = 0;	/* Safety in case "drop all" */
    return (FALSE);
  }

  if (!ok_shop_room(shop_nr, IN_ROOM(ch)->vnum))
    return (0);

  if (!AWAKE(keeper))
    return (FALSE);

  if (cmd == &cmd_steal) {
    execute_social(find_social("slap"), keeper, ch);
    sprintf(argm, "$N grita '%s'", MSG_NO_STEAL_HERE);
    act(argm, FALSE, ch, 0, keeper, TO_CHAR);
    return (TRUE);
  }

  if (cmd == &cmd_buy) {
    shopping_buy(argument, ch, keeper, shop_nr);
    return (TRUE);
  } else if (cmd == &cmd_sell) {
    shopping_sell(argument, ch, keeper, shop_nr);
    return (TRUE);
  } else if (cmd == &cmd_value) {
    shopping_value(argument, ch, keeper, shop_nr);
    return (TRUE);
  } else if (cmd == &cmd_list) {
    shopping_list(argument, ch, keeper, shop_nr);
    return (TRUE);
  }
  return (FALSE);
}


int ok_damage_shopkeeper(Character * ch, Character * victim)
{
  SpecProc *spec;
  int index;

  if ((spec = GET_MOB_SPEC(victim)) && spec == shop_special)
    for (index = 0; index <= top_shop; index++)
      if ((GET_MOB_VNUM(victim) == SHOP_KEEPER(index)) && !SHOP_KILL_CHARS(index)) {
	execute_social(find_social("slap"), victim, ch);
	perform_tell(victim, ch, MSG_CANT_KILL_KEEPER);
	return (FALSE);
      }
  return (TRUE);
}


int add_to_list(struct shop_buy_data * list, int type, int *len, int *val)
{
  if (*val >= 0) {
    if (*len < MAX_SHOP_OBJ) {
      if (*val >= 0) {
	BUY_TYPE(list[*len]) = *val;
	BUY_WORD(list[(*len)++]) = 0;
      } else
	*val = 0;
      return (FALSE);
    } else
      return (TRUE);
  }
  return (FALSE);
}


int end_read_list(struct shop_buy_data * list, int len, int error)
{
  if (error)
    log(logError, 0, "Raise MAX_SHOP_OBJ constant in shop.h to %d", len + error);
  BUY_WORD(list[len]) = 0;
  BUY_TYPE(list[len++]) = NOTHING;
  return (len);
}


void read_line(FILE * shop_f, const char *string, void *data)
{
  if (!get_line(shop_f, buf) || !sscanf(buf, string, data)) {
    log(logError, 0, "Error in shop #%d", SHOP_NUM(top_shop));
    exit(1);
  }
}


int read_list(FILE * shop_f, struct shop_buy_data * list, int new_format,
	          int max, int type)
{
  int count, temp, len = 0, error = 0;

  if (new_format) {
    do {
      read_line(shop_f, "%d", &temp);
      error += add_to_list(list, type, &len, &temp);
    } while (temp >= 0);
  } else
    for (count = 0; count < max; count++) {
      read_line(shop_f, "%d", &temp);
      error += add_to_list(list, type, &len, &temp);
    }
  return (end_read_list(list, len, error));
}


int read_type_list(FILE * shop_f, struct shop_buy_data * list,
		       int new_format, int max)
{
  int index, num, len = 0, error = 0;
  char *ptr;

  if (!new_format)
    return (read_list(shop_f, list, 0, max, LIST_TRADE));
  do {
    fgets(buf, MAX_STRING_LENGTH - 1, shop_f);
    if ((ptr = strchr(buf, ';')) != NULL)
      *ptr = 0;
    else
      *(END_OF(buf) - 1) = 0;
    for (index = 0, num = NOTHING; item_types[index]; index++)
      if (!strn_cmp(item_types[index], buf, strlen(item_types[index]))) {
	num = index;
	strcpy(buf, buf + strlen(item_types[index]));
	break;
      }
    ptr = buf;
    if (num == NOTHING) {
      sscanf(buf, "%d", &num);
      while (!isdigit(*ptr))
	ptr++;
      while (isdigit(*ptr))
	ptr++;
    }
    while (isspace(*ptr))
      ptr++;
    while (isspace(*(END_OF(ptr) - 1)))
      *(END_OF(ptr) - 1) = 0;
    error += add_to_list(list, LIST_TRADE, &len, &num);
    if (*ptr)
      BUY_WORD(list[len - 1]) = str_dup(ptr);
  } while (num >= 0);
  return (end_read_list(list, len, error));
}


char *read_shop_message(int mnum, room_vnum shr, FILE *shop_f)
{
  int cht, ds = 0, err = 0;
  char *tbuf;

  sprintf(buf2, "message #%d of shop #%d.", mnum + 1, shr);

  if ((tbuf = fread_string(shop_f, buf2)) == NULL)
    return (NULL);

  for (cht = 0; tbuf[cht]; cht++) {
    if (tbuf[cht] != '%')
      continue;

    if (tbuf[cht + 1] == 'd' && (mnum == 5 || mnum == 6)) {
      ds++;
    } else if (tbuf[cht + 1] != '%') {
      log(logError, 0, "Shop #%d has invalid format '%%%c' in message #%d.", shr, tbuf[cht + 1], mnum + 1);
      err++;
    }
  }

  if (ds > 1) {
    log(logError, 0, "Shop #%d has too many specifiers for message #%d. %%d=%d", shr, mnum + 1, ds);
    err++;
  }
  if (err) {
    free(tbuf);
    return (NULL);
  }
  return (tbuf);
}


void boot_the_shops(FILE * shop_f, char *filename, int rec_count)
{
  char *buf, buf2[150];
  int temp, count, i, new_format = 0;
  struct shop_buy_data list[MAX_SHOP_OBJ + 1];
  int done = 0;
  ObjProto *obj;

  sprintf(buf2, "beginning of shop file %s", filename);

  while (!done) {
    buf = fread_string(shop_f, buf2);
    if (*buf == '#') {		/* New shop */
      sscanf(buf, "#%d\n", &temp);
      sprintf(buf2, "shop #%d in shop file %s", temp, filename);
      free(buf);		/* Plug memory leak! */
      top_shop++;
      if (!top_shop)
	CREATE(shop_index, struct shop_data, rec_count);

      SHOP_NUM(top_shop) = temp;
      temp = read_list(shop_f, list, new_format, MAX_PROD, LIST_PRODUCE);
      CREATE(shop_index[top_shop].producing, ObjProto *, temp);
      for (count = 0, i = 0; count < temp; count++)
	if ((obj = get_obj_by_vnum(BUY_TYPE(list[count]))))
	  SHOP_PRODUCT(top_shop, i++) = obj;

      read_line(shop_f, "%f", &SHOP_BUYPROFIT(top_shop));
      read_line(shop_f, "%f", &SHOP_SELLPROFIT(top_shop));

      temp = read_type_list(shop_f, list, new_format, MAX_TRADE);
      CREATE(shop_index[top_shop].type, struct shop_buy_data, temp);
      for (count = 0; count < temp; count++) {
	SHOP_BUYTYPE(top_shop, count) = BUY_TYPE(list[count]);
	SHOP_BUYWORD(top_shop, count) = BUY_WORD(list[count]);
      }

      shop_index[top_shop].no_such_item1 = read_shop_message(0, SHOP_NUM(top_shop), shop_f);
      shop_index[top_shop].no_such_item2 = read_shop_message(1, SHOP_NUM(top_shop), shop_f);
      shop_index[top_shop].do_not_buy = read_shop_message(2, SHOP_NUM(top_shop), shop_f);
      shop_index[top_shop].missing_cash1 = read_shop_message(3, SHOP_NUM(top_shop), shop_f);
      shop_index[top_shop].missing_cash2 = read_shop_message(4, SHOP_NUM(top_shop), shop_f);
      shop_index[top_shop].message_buy = read_shop_message(5, SHOP_NUM(top_shop), shop_f);
      shop_index[top_shop].message_sell = read_shop_message(6, SHOP_NUM(top_shop), shop_f);
      read_line(shop_f, "%d", &SHOP_BROKE_TEMPER(top_shop));
      read_line(shop_f, "%d", &SHOP_BITVECTOR(top_shop));
      read_line(shop_f, "%hd", &SHOP_KEEPER(top_shop));

      read_line(shop_f, "%d", &SHOP_TRADE_WITH(top_shop));

      temp = read_list(shop_f, list, new_format, 1, LIST_ROOM);
      CREATE(shop_index[top_shop].in_room, room_vnum, temp);
      for (count = 0; count < temp; count++)
	SHOP_ROOM(top_shop, count) = BUY_TYPE(list[count]);

      read_line(shop_f, "%d", &SHOP_OPEN1(top_shop));
      read_line(shop_f, "%d", &SHOP_CLOSE1(top_shop));
      read_line(shop_f, "%d", &SHOP_OPEN2(top_shop));
      read_line(shop_f, "%d", &SHOP_CLOSE2(top_shop));

      SHOP_BANK(top_shop) = 0;
      SHOP_SORT(top_shop) = 0;
      SHOP_SPECIAL(top_shop) = NULL;
    } else {
      if (*buf == '$')		/* EOF */
	done = TRUE;
      else if (strstr(buf, VERSION3_TAG))	/* New format marker */
	new_format = 1;
      free(buf);		/* Plug memory leak! */
    }
  }
}


void assign_the_shopkeepers(void)
{
  MobProto *mproto;
  int index;

  register_special("shop:keeper",
		   spAuto | spMobile | spCmdDrv | spPulseDrv | spEventDrv,
		   shop_keeper);

  if ((shop_special = find_special("shop:keeper", spMobile)) == NULL)
    log(logWarn, 0, "Shopkeeper special not loaded!");

  for (index = 0; index <= top_shop; index++) {
    mproto = get_mob_by_vnum(SHOP_KEEPER(index));
    if (!mproto)
      continue;
    if (mproto->special)
      SHOP_SPECIAL(index) = mproto->special;
    raw_assign_mob_special(mproto, shop_special);
  }
}


char *customer_string(int shop_nr, int detailed)
{
  int index, cnt = 1;
  static char buf[256];

  *buf = 0;
  for (index = 0; trade_letters[index]; index++, cnt *= 2)
    if (!(SHOP_TRADE_WITH(shop_nr) & cnt)) {
      if (detailed) {
	if (*buf)
	  strcat(buf, ", ");
	strcat(buf, trade_letters[index]);
      } else
	sprintf(END_OF(buf), "%c", *trade_letters[index]);
    } else if (!detailed)
      strcat(buf, "_");

  return (buf);
}



/*
 * SHOW SHOP [shop number]
 */
void handle_detailed_list(char *buf, char *buf1, vmString *str)
{
  if ((strlen(buf1) + strlen(buf) < 78) || (strlen(buf) < 20))
    strcat(buf, buf1);
  else {
    strcat(buf, "\r\n");
    vmStrCat(str, buf);
    sprintf(buf, "            %s", buf1);
  }
}

void list_detailed_shop(vmString *str, int shop_nr)
{
  MobProto *mproto;
  ObjProto *obj;
  Character *k;
  Room *room;
  int index;

  sprintf(buf, "Vnum:       [%5d], Rnum: [%5d]\r\n", SHOP_NUM(shop_nr),
	  shop_nr + 1);
  vmStrCat(str, buf);

  strcpy(buf, "Salas:      ");
  for (index = 0; SHOP_ROOM(shop_nr, index) != NOWHERE; index++) {
    if (index)
      strcat(buf, ", ");
    if ((room = get_room_by_vnum(SHOP_ROOM(shop_nr, index))))
      sprintf(buf1, "%s (#%d)", room->name, room->vnum);
    else
      sprintf(buf1, "<DESCONHECIDO> (#%d)", SHOP_ROOM(shop_nr, index));
    handle_detailed_list(buf, buf1, str);
  }
  if (!index)
    vmStrCat(str, "Salas:      Nenhuma!\r\n");
  else {
    strcat(buf, "\r\n");
    vmStrCat(str, buf);
  }

  if ((mproto = get_mob_by_vnum(SHOP_KEEPER(shop_nr)))) {
    strcpy(buf, "Lojista:    ");
    sprintf(END_OF(buf), "%s (#%d), Funcao Especial: %s\r\n",
	    mproto->name, mproto->vnum, YESNO(SHOP_SPECIAL(shop_nr)));

    if ((k = get_char_proto(mproto))) {
      vmStrCat(str, buf);
      sprintf(buf, "Moedas:     [%9lu], Banco: [%9lu] (Total: %lu)\r\n",
	 GET_GOLD(k), SHOP_BANK(shop_nr), GET_GOLD(k) + SHOP_BANK(shop_nr));
    }
    vmStrCat(str, buf);
  }

  strcpy(buf1, customer_string(shop_nr, TRUE));
  sprintf(buf, "Clientes:   %s\r\n", (*buf1) ? buf1 : "Nenhum");
  vmStrCat(str, buf);

  strcpy(buf, "Produz:     ");
  for (index = 0; SHOP_PRODUCT(shop_nr, index); index++) {
    obj = SHOP_PRODUCT(shop_nr, index);
    if (index)
      strcat(buf, ", ");
    sprintf(buf1, "%s (#%d)", obj->data.name, obj->vnum);
    handle_detailed_list(buf, buf1, str);
  }
  if (!index)
    vmStrCat(str, "Produz:     Nada!\r\n");
  else {
    strcat(buf, "\r\n");
    vmStrCat(str, buf);
  }

  strcpy(buf, "Compra:     ");
  for (index = 0; SHOP_BUYTYPE(shop_nr, index) != NOTHING; index++) {
    if (index)
      strcat(buf, ", ");
    sprintf(buf1, "%s (#%d) ", item_types[SHOP_BUYTYPE(shop_nr, index)],
	    SHOP_BUYTYPE(shop_nr, index));
    if (SHOP_BUYWORD(shop_nr, index))
      sprintf(END_OF(buf1), "[%s]", SHOP_BUYWORD(shop_nr, index));
    else
      strcat(buf1, "[tudo]");
    handle_detailed_list(buf, buf1, str);
  }
  if (!index)
    vmStrCat(str, "Compra:     Nada!\r\n");
  else {
    strcat(buf, "\r\n");
    vmStrCat(str, buf);
  }

  sprintf(buf, "Compra a:   [%4.2f], Vende a: [%4.2f], Aberto: [%d-%d, %d-%d]%s",
     SHOP_SELLPROFIT(shop_nr), SHOP_BUYPROFIT(shop_nr), SHOP_OPEN1(shop_nr),
     SHOP_CLOSE1(shop_nr), SHOP_OPEN2(shop_nr), SHOP_CLOSE2(shop_nr), "\r\n");

  vmStrCat(str, buf);

  sprintbit((long) SHOP_BITVECTOR(shop_nr), shop_bits, buf1);
  sprintf(buf, "Bits:       %s\r\n", buf1);
  vmStrCat(str, buf);
}


vmReturn show_shops(SHOWPRT)
{
  int shop_nr;

  one_argument(argument, arg);

  if (!*arg) {
    for (shop_nr = 0; shop_nr <= top_shop; shop_nr++) {
      sprintf(buf, "%3d   %6d   %6d    ", shop_nr + 1, SHOP_NUM(shop_nr),
	      SHOP_ROOM(shop_nr, 0));
      if (SHOP_KEEPER(shop_nr) == NOWHERE)
	strcpy(buf1, "<NENHUM>");
      else
	sprintf(buf1, "%6d", SHOP_KEEPER(shop_nr));
      sprintf(END_OF(buf), "%s   %3.2f   %3.2f    ", buf1,
	      SHOP_SELLPROFIT(shop_nr), SHOP_BUYPROFIT(shop_nr));
      strcat(buf, customer_string(shop_nr, FALSE));
      strcat(buf, "\r\n");
      vmStrCat(str, buf);
    }

    *header = " ##   Virtual   Onde     Lojista  Compr  Venda  Clientes\r\n";
    return (vmOK);
  }

  if (!strcmp(arg, ".")) {
    for (shop_nr = 0; shop_nr <= top_shop; shop_nr++)
      if (ok_shop_room(shop_nr, IN_ROOM(ch)->vnum))
	break;

    if (shop_nr > top_shop) {
      if (ch)
	ch_printf(ch, "Isso não é uma loja!\r\n");
      return (vmError);
    }
  } else if (is_number(arg))
    shop_nr = atoi(arg) - 1;
  else
    shop_nr = -1;

  if ((shop_nr < 0) || (shop_nr > top_shop)) {
    if (ch)
      ch_printf(ch, "Número de loja inválido.\r\n");
    return (vmError);
  }

  list_detailed_shop(str, shop_nr);
  return (vmOK);
}


void destroy_shops(void)
{
  ssize_t cnt, itr;

  for (cnt = 0; cnt <= top_shop; cnt++) {
    if (shop_index[cnt].no_such_item1)
      free(shop_index[cnt].no_such_item1);
    if (shop_index[cnt].no_such_item2)
      free(shop_index[cnt].no_such_item2);
    if (shop_index[cnt].missing_cash1)
      free(shop_index[cnt].missing_cash1);
    if (shop_index[cnt].missing_cash2)
      free(shop_index[cnt].missing_cash2);
    if (shop_index[cnt].do_not_buy)
      free(shop_index[cnt].do_not_buy);
    if (shop_index[cnt].message_buy)
      free(shop_index[cnt].message_buy);
    if (shop_index[cnt].message_sell)
      free(shop_index[cnt].message_sell);
    if (shop_index[cnt].in_room)
      free(shop_index[cnt].in_room);
    if (shop_index[cnt].producing)
      free(shop_index[cnt].producing);

    if (shop_index[cnt].type) {
      for (itr = 0; BUY_TYPE(shop_index[cnt].type[itr]) != NOTHING; itr++)
        if (BUY_WORD(shop_index[cnt].type[itr]))
          free(BUY_WORD(shop_index[cnt].type[itr]));
      free(shop_index[cnt].type);
    }
  }
  free(shop_index);
}
