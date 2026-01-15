/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: informative.c
 *  Usage: Functions of an informative nature
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "room.h"
#include "mobile.h"
#include "object.h"
#include "clan.h"

#include "interpreter.h"
#include "handler.h"
#include "informative.h"
#include "constants.h"
#include "class.h"
#include "spells.h"
#include "special.h"

/* Functions ________________________________________________________________ */
/*
 * This function screams bitvector... -gg 6/45/98
 *
 * A lot of "grep" later:
 * Mode 0: Object description, and auras.
 * Mode 1: Object short description and auras.
 * Mode 2: Object short description and auras.
 * Mode 3: Object short description.		(Unused)
 * Mode 4: Object short description and auras.	(Unused)
 * Mode 5: Notes, drink containers, fountains.
 * Mode 6: Auras.
 */
void show_obj_to_char(Object *object, Character *ch, int mode)
{
  switch (mode) {
    case 0:	/* Object long (room) description */
      if (GET_OBJ_ROOM_DESCR(object))
	ch_printf(ch, "&g%s&w", GET_OBJ_ROOM_DESCR(object));
      else if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_HOLYLIGHT)) {
	if (GET_OBJ_NAME(object))
	  ch_printf(ch, "&g(%s)&w", GET_OBJ_NAME(object));
	else
	  ch_printf(ch, "&g(obj#%d)&w", GET_OBJ_VNUM(object));
      }
      break;

    case 1:	/* Object short description (inventory) */
    case 2:	/* Object short description (inventory) */
    case 3:	/* Object short description (inventory) */
    case 4:	/* Object short description (inventory) */
      if (GET_OBJ_NAME(object))
	ch_printf(ch, "%s", GET_OBJ_NAME(object));
      else if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_HOLYLIGHT))
	ch_printf(ch, "(obj#%d)", GET_OBJ_VNUM(object));
      break;

    case 5:	/* Notes, drink containers, fountains */
      if (GET_OBJ_TYPE(object) == ITEM_NOTE) {
	if (GET_OBJ_ACT_DESCR(object)) {
	  vmString str;

	  vmStrInit(&str);
	  vmStrCat(&str, "Há algo escrito:\r\n\n");
	  vmStrCat(&str, GET_OBJ_ACT_DESCR(object));
	  page_string(ch->desc, vmStrGet(&str), ps_dynamic);
	  return;
	} else
	  ch_printf(ch, "Está em branco.");
      } else if (GET_OBJ_TYPE(object) == ITEM_DRINKCON) {
	ch_printf(ch, "Isso se parece como um recipiente de líquido.");
      } else
	ch_printf(ch, "Você não vê nada de especial.");
      break;
  }

  if (mode == 0) {
    if (OBJ_FLAGGED(object, ITEM_INVISIBLE))
      ch_printf(ch, " (invisível)");
    if (OBJ_FLAGGED(object, ITEM_GLOW))
      ch_printf(ch, " ..Isso tem uma aura brilhante!");
    if (OBJ_FLAGGED(object, ITEM_HUM))
      ch_printf(ch, " ..Isso emite uma fraca melodia!");
    if (OBJ_FLAGGED(object, ITEM_BLESS) && AFF_FLAGGED(ch, AFF_DETECT_ALIGN))
      ch_printf(ch, " ..Isso brilha azul!");
    if (OBJ_FLAGGED(object, ITEM_MAGIC) && AFF_FLAGGED(ch, AFF_DETECT_MAGIC))
      ch_printf(ch, " ..Isso brilha amarelo!");
  } else if (mode != 3) {
    if (OBJ_FLAGGED(object, ITEM_INVISIBLE))
      ch_printf(ch, " (invis)");
    if (OBJ_FLAGGED(object, ITEM_GLOW))
      ch_printf(ch, " &g(&-Caura brilhante&-g)");
    if (OBJ_FLAGGED(object, ITEM_HUM))
      ch_printf(ch, " &g(&-czunindo&-g)");
    if (OBJ_FLAGGED(object, ITEM_BLESS) && AFF_FLAGGED(ch, AFF_DETECT_ALIGN))
      ch_printf(ch, " &g(&-caura azul&-g)");
    if (OBJ_FLAGGED(object, ITEM_MAGIC) && AFF_FLAGGED(ch, AFF_DETECT_MAGIC))
      ch_printf(ch, " &g(&-caura mágica&-g)");
  }
  ch_printf(ch, "&+n\r\n");
}


/* -- jr - Mar 28, 2000 * Obj stacking */
void list_obj_to_char(lh_Object_t *list, Character *ch, int mode, int show)
{
  Object *i, *j;
  int num, found = 0;

  LIST_FOR(*list, i, l_content) {
    if (!CAN_SEE_OBJ(ch, i))
      continue;

    /*
     * If we are listing the contents of a room, object does not have
     * room description, and ch is not immortal, then the object should be
     * invisible at all.
     */
    if (mode == 0 && GET_OBJ_ROOM_DESCR(i) == NULL &&
	!(IS_PC(ch) && PRF_FLAGGED(ch, PRF_HOLYLIGHT)))
      continue;

    num = 0;
    LIST_FOR(*list, j, l_content)
      if (j == i || is_same_obj(i, j))
	break;

    if (j != i)
      continue;

    for (j = i; j; j = ITEM_NEXT(j, l_content))
      if (is_same_obj(i, j))
	num++;

    if (num > 1)
      ch_printf(ch, "(%dx) ", num);

    show_obj_to_char(i, ch, mode);
    found++;
  }

  if (!found && show)
    ch_printf(ch, "  Nada.\r\n");
}


/* -- jr - 04/06/99 * Translated. */
void diag_char_to_char(Character *i, Character *ch)
{
  int percent;

  if (GET_MAX_HIT(i) > 0)
    percent = (100 * GET_HIT(i)) / GET_MAX_HIT(i);
  else
    percent = -1;		/* How could MAX_HIT be < 1?? */

  strcpy(buf, PERS(i, ch));
  CAP(buf);

  if (percent >= 100)
    strcat(buf, " está em excelente condição.\r\n");
  else if (percent >= 90)
    strcat(buf, " tem alguns arranhões.\r\n");
  else if (percent >= 75)
    strcat(buf, " tem alguns pequenos machucados e dilacerações.\r\n");
  else if (percent >= 50)
    strcat(buf, " tem vários machucados.\r\n");
  else if (percent >= 30)
    strcat(buf, " tem alguns grandes machucados e arranhões.\r\n");
  else if (percent >= 15)
    sprintf(END_OF(buf), " parece bem destruíd%c.\r\n",
	    GET_SEX(i) == SEX_FEMALE ? 'a' : 'o');
  else if (percent >= 0)
    strcat(buf, " está em uma condição horrorosa.\r\n");
  else
    strcat(buf, " está sangrando abundantemente de seus machucados.\r\n");

  ch_print(ch, buf);
}


void look_at_char(Character *i, Character *ch)
{
  int j, pos, found;
  Object *tmp_obj;

  if (!ch->desc)	// -- jr - 03/02/2000
    return;

  if (IS_DEAD(i))
    act("$l está mort$r!", FALSE, i, 0, ch, TO_VICT);

  if (GET_DESCR(i))
    ch_print(ch, GET_DESCR(i));
  else if (!IS_DEAD(i))
    act("Você não vê nada de especial n$l.", FALSE, i, 0, ch, TO_VICT);

  diag_char_to_char(i, ch);

  found = FALSE;
  for (j = 0; !found && j < NUM_WEARS; j++)
    if (GET_EQ(i, j) && CAN_SEE_OBJ(ch, GET_EQ(i, j)))
      found = TRUE;

  if (found) {
    ch_printf(ch, "\r\n");		/* act() does capitalization. */
    act("$n está usando:", FALSE, i, 0, ch, TO_VICT);

    for (j = 0; where_order[j] >= 0; j++) {
      pos = where_order[j];
      if (GET_EQ(i, pos) && CAN_SEE_OBJ(ch, GET_EQ(i, pos))) {
	ch_print(ch, where[pos]);

	if ((pos == WEAR_WIELD) && OBJ_FLAGGED(GET_EQ(i, pos), ITEM_TWO_HANDS))
	  ch_printf(ch, "(duas mãos) ");

	show_obj_to_char(GET_EQ(i, pos), ch, 1);
      }
    }
  }

  if (ch != i && (IS_THIEF(ch) || WAS_THIEF(ch) || GET_LEVEL(ch) >= LVL_IMMORT)) {
    found = FALSE;
    ch_printf(ch, "\r\n");
    act("Você consegue ver em seu inventário:", FALSE, i, 0, ch, TO_VICT);
    LIST_FOR(i->carrying, tmp_obj, l_content)
      if (CAN_SEE_OBJ(ch, tmp_obj) && (number(0, 80) < GET_LEVEL(ch))) {
	show_obj_to_char(tmp_obj, ch, 1);
	found = TRUE;
      }

    if (!found)
      ch_printf(ch, "  Você não pode ver nada.\r\n");
  }
}


void list_one_char(Character *i, Character *ch)
{
  char art;

  const char *positions[] = {
    " está caíd%c aqui, mort%c.",
    " está caíd%c aqui, mortalmente ferid%c.",
    " está caíd%c aqui, incapacitad%c.",
    " está caíd%c aqui, atordoad%c.",
    " está em um transe profundo, meditando.",
    " está dormindo aqui.",
    " está descansando aqui.",
    " está sentad%c aqui.",
    "!FIGHTING!",
    " está em pé aqui."
  };
  const char *fly_positions[] = {
    " está flutuando aqui, mort%c.",
    " está flutuando aqui, mortalmente ferid%c.",
    " está flutuando aqui, incapacitad%c.",
    " está flutuando aqui, atordoad%c.",
    " está em um transe profundo, meditando enquanto levita.",
    " está aqui, dormindo no ar.",
    " está aqui, descansando no ar.",
    " está aqui, sentad%c no ar.",
    "!FIGHTING!",
    " está voando aqui."
  };

  art = (GET_SEX(i) == SEX_FEMALE ? 'a' : 'o');

  if (IS_NPC(i) && MOBILE(i)->room_descr && GET_POS(i) == GET_DEFAULT_POS(i)) {
    if (AFF_FLAGGED(i, AFF_INVISIBLE))
      strcpy(buf, "*");
    else
      *buf = '\0';

    if (AFF_FLAGGED(ch, AFF_DETECT_ALIGN)) {
      if (IS_EVIL(i))
	strcat(buf, "&R(Aura Vermelha) ");
      else if (IS_GOOD(i))
	strcat(buf, "&B(Aura Azul) ");
    }
    strcat(buf, "&y");

    strcat(buf, MOBILE(i)->room_descr);
    strcat(buf, "&+n");
    ch_print(ch, buf);

    if (AFF_FLAGGED(i, AFF_SANCTUARY))
      act("&W...$l brilha com uma luz branca!&n", FALSE, i, 0, ch, TO_VICT);
    if (AFF_FLAGGED(i, AFF_FIRESHIELD))
      act("&R...$l está envolvid$r por uma aura de fogo!&n", FALSE, i, 0, ch, TO_VICT);
    if (AFF_FLAGGED(i, AFF_BLIND))
      act("&w...$l está tateando ao redor, ceg$r!&n", FALSE, i, 0, ch, TO_VICT);
    if (AFF_FLAGGED(i, AFF_FIREFLIES))
      act("&G...$l está rodead$r por vaga-lumes!&n", FALSE, i, 0, ch, TO_VICT);
    if (AFF_FLAGGED(i, AFF_THISTLECOAT))
      act("&y...$l está protegid$r por uma barreira espinhos!&n", FALSE, i,  0, ch, TO_VICT);

    return;
  }

  if (IS_NPC(i)) {
    if (AFF_FLAGGED(i, AFF_INVISIBLE))
      strcpy(buf, "*&y");
    else
      strcpy(buf, "&y");
    strcat(buf, GET_NAME(i));
    CAP(buf);
  } else {
    if (IS_DEAD(i))
      sprintf(buf, "&yO espírito de %s %s", GET_NAME(i), GET_TITLE(i));
    else
      sprintf(buf, "&y%s %s", GET_NAME(i), GET_TITLE(i));
  }

  if (AFF_FLAGGED(i, AFF_INVISIBLE))
    strcat(buf, " &w(invisível)");
  if (AFF_FLAGGED(i, AFF_HIDE))
    strcat(buf, " &w(escondido)");
  if (IS_PC(i)) {
    if (!i->desc)
      strcat(buf, " &g(&-Wlinkless&-g)");
    else if (DSC_FLAGGED(i->desc, DSC_AFK))	// -- jr
      strcat(buf, " &g(&-caway&-g)");
    else if (i->desc->mailer)
      strcat(buf, " &g(&-Wmailer&-g)");
    else if (i->desc->editor)
      strcat(buf, " &g(&-Wescrevendo&-g)");
  }

  if (IS_DEAD(i))
    strcat(buf, "&y está flutuando aqui.");
  else {
    strcat(buf, "&y");
    if ((GET_POS(i) != POS_FIGHTING) && !IS_MOUNTING(i) && !SWIMMING(i)) {
      if FLYING(i)
	sprintf(END_OF(buf), fly_positions[(int) GET_POS(i)], art, art);
      else
	sprintf(END_OF(buf), positions[(int) GET_POS(i)], art, art);
    } else {
      if (FIGHTING(i)) {
	strcat(buf, " está aqui, lutando contra ");
	if (FIGHTING(i) == ch)
	  strcat(buf, "VOCÊ!");
	else {
	  if (IN_ROOM(i) == IN_ROOM(FIGHTING(i)))
	    strcat(buf, PERS(FIGHTING(i), ch));
	  else
	    strcat(buf, "alguém que já se foi");
	  strcat(buf, "!");
	}
      } else if (SWIMMING(i)) { // -- VP
	strcat(buf, " está nadando aqui");
	if (IS_MOUNTING(i)) {
	  strcat(buf, " com ");
	  strcat(buf, PERS(MOUNTING(i), ch));
	}
	strcat(buf, ".");
      } else if (IS_MOUNTING(i)) { // -- VP
	if (FLYING(MOUNTING(i)))
	  strcat(buf, " está voando aqui, montando ");
	else
	  strcat(buf, " está aqui, montando ");

	if (MOUNTING(i) == ch)
	  strcat(buf, "VOCÊ!");
	else {
	  if (IN_ROOM(i) == IN_ROOM(MOUNTING(i))) {
	    strcat(buf, PERS(MOUNTING(i), ch));
	    strcat(buf, ".");
	  }
	  else
	    strcat(buf, "o ar.");
	}
      } else			/* NIL fighting pointer */
	strcat(buf, " está aqui brigando com o nada.");
    }
  }

  if (AFF_FLAGGED(ch, AFF_DETECT_ALIGN)) {
    if (IS_EVIL(i))
      strcat(buf, " &R(Aura Vermelha)");
    else if (IS_GOOD(i))
      strcat(buf, " &B(Aura Azul)");
  }
  strcat(buf, "&+n\r\n");
  send_to_char(buf, ch);

  if (AFF_FLAGGED(i, AFF_SANCTUARY))
    act("&W...$l brilha com uma luz branca!&n", FALSE, i, 0, ch, TO_VICT);
  if (AFF_FLAGGED(i, AFF_FIRESHIELD))
    act("&R...$l está envolvid$r por uma aura de fogo!&n", FALSE, i, 0, ch, TO_VICT);
  if (AFF_FLAGGED(i, AFF_FIREFLIES))
    act("&G...$l está rodead$r por vaga-lumes!&n", FALSE, i, 0, ch, TO_VICT);
  if (AFF_FLAGGED(i, AFF_THISTLECOAT))
    act("&y...$l está protegid$r por uma barreira de espinhos!&n", FALSE, i, 0, ch, TO_VICT);
}


void list_char_to_char(Room *room, Character *ch)
{
  Character *i;

  LIST_FOR(room->people, i, l_room)
    if (ch != i) {
      if (CAN_SEE(ch, i))
	list_one_char(i, ch);
      else if (IS_DARK(IN_ROOM(ch)) && !CAN_SEE_IN_DARK(ch) &&
	       AFF_FLAGGED(i, AFF_INFRAVISION))
	ch_printf(ch, "&yVocê vê um par de &-rolhos vermelhos&-y olhando em sua direção.&n\r\n");
      else if (IS_DEAD(i) && !number(0, 5))
	ch_printf(ch, "&yVocê sente a presença de alguém na sala...&n\r\n");
    }
}


void look_at_room(Character *ch, int ignore_brief)
{
  int i;

  if (!DESC(ch))	// -- jr - 03/02/2000
    return;

  /* Trigger event-driven specials (stage 0) */
  if (room_event_special(ch, spEvLookRoom, 0, NULL))
    return;

  if (GET_POS(ch) < POS_SLEEPING && !ignore_brief) {
    act("Você não pode ver nada além de estrelas!", false, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
    return;
  } else if (GET_POS(ch) < POS_RESTING && !ignore_brief) {
    act("Você vê carneirinhos pulando a cerca!", false, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
    return;
  } else if (IS_DARK(IN_ROOM(ch)) && !CAN_SEE_IN_DARK(ch)) {
    act("Está tudo escuro...", false, ch, NULL, NULL, TO_CHAR);
    return;
  } else if (AFF_FLAGGED(ch, AFF_BLIND)) {
    act("Você não vê nada... apenas a infinita escuridão...", false, ch, NULL, NULL, TO_CHAR);
    return;
  }

  if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_ROOMFLAGS)) {
    sprintbit(ROOM_FLAGS(IN_ROOM(ch)), room_bits, buf);
    if (IN_ROOM(ch)->level)
      ch_printf(ch, "&c%d: %s [ (&G%d&n&c) %s]&n\r\n",
		IN_ROOM(ch)->vnum, IN_ROOM(ch)->name,
		IN_ROOM(ch)->level, buf);
    else
      ch_printf(ch, "&c%d: %s [ %s]&n\r\n",
		IN_ROOM(ch)->vnum, IN_ROOM(ch)->name, buf);
  } else
    ch_printf(ch, "&c%s&n\r\n", IN_ROOM(ch)->name);

  if (IN_ROOM(ch)->description)
    if ((IS_PC(ch) && !PRF_FLAGGED(ch, PRF_BRIEF)) || ignore_brief
	|| ROOM_FLAGGED(IN_ROOM(ch), ROOM_DEATH))
      ch_printf(ch, "%s", IN_ROOM(ch)->description);

  /* Trigger event-driven specials (stage 1) */
  room_event_special(ch, spEvLookRoom, 1, NULL);

  /* -- jr - Jan 16, 2001 */
  for (i = 0; i < NUM_OF_DIRS; i++)
    if (EXIT(ch, i) && EXIT(ch, i)->room &&
	ROOM_FLAGGED(EXIT(ch, i)->room, ROOM_DEATH)) {
      ch_printf(ch, "\a&+WVocê sente &-f&RPERIGO&n&W por perto.&+n\r\n");
      break;
    }

  /* autoexits */
  /* -- jr - 10/07/99 * Don't show exits if walking in a death trap */
  if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_AUTOEXIT)
      && (!ROOM_FLAGGED(IN_ROOM(ch), ROOM_DEATH)
	  || (GET_LEVEL(ch) >= LVL_IMMORT)))
    do_auto_exits(ch);

  /* now list characters & objects */
  list_obj_to_char(&IN_ROOM(ch)->contents, ch, 0, FALSE);
  list_char_to_char(IN_ROOM(ch), ch);

  /* Trigger event-driven specials (stage 2) */
  room_event_special(ch, spEvLookRoom, 2, NULL);
}


void look_in_direction(Character *ch, int dir)
{
  if (EXIT(ch, dir)) {
    if (EXIT(ch, dir)->description)
      ch_print(ch, EXIT(ch, dir)->description);
    else
      ch_print(ch, "Você não vê nada de especial.\r\n");

    /* -- jr - Apr 10, 2000 * New door fields: name, genre. */
    if (EXIT(ch, dir)->keyword || EXIT(ch, dir)->name) {
      char *name;

      if ((name = door_name(EXIT(ch, dir))) != NULL)
	CAP(name);

      if (EXIT_FLAGGED(EXIT(ch, dir), EX_CLOSED))
	ch_printf(ch, "%s está fechad%c.\r\n", name,
		  (EXIT(ch, dir)->genre == SEX_FEMALE) ? 'a' : 'o');
      else if (EXIT_FLAGGED(EXIT(ch, dir), EX_ISDOOR))
	ch_printf(ch, "%s está abert%c.\r\n", name,
		  (EXIT(ch, dir)->genre == SEX_FEMALE) ? 'a' : 'o');
    }
  } else
    ch_printf(ch, "Você não vê nada de especial.\r\n");
}


/* -- jr - 02/07/99 * Show closed doors in autoexits */
void do_auto_exits(Character *ch)
{
  int door, count = 0;
  const char **array = abbr_dirs;

  *buf = '\0';

  if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_PT))
    array = abbr_dirs_pt;

  for (door = 0; door < NUM_OF_DIRS; door++) {
    if (EXIT(ch, door) == NULL || !EXIT(ch, door)->room)
      continue;

    if (EXIT_FLAGGED(EXIT(ch, door), EX_CLOSED)) {
      if (EXIT_FLAGGED(EXIT(ch, door), EX_HIDDEN)) {
	if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_HOLYLIGHT)) {
	  sprintf(END_OF(buf), "?%s ", array[door]);
	  count++;
	}
      } else {
	sprintf(END_OF(buf), "!%s ", array[door]);
	count++;
      }
    } else {
      sprintf(END_OF(buf), "%s ", array[door]);
      count++;
    }
  }

  if (!count)
    strcpy(buf, "&RNenhuma!! ");

  ch_printf(ch, "&c[ %s: %s&c]&n\r\n", PLURAL(count, "Saída", "Saídas"), buf);
}


/* -- jr - 26/06/99 * Changed to handle new corpse system. */
void look_in_obj(Character *ch, char *arg)
{
  Object *obj = NULL;
  Character *dummy = NULL;
  int amt, bits;

  if (!*arg)
    ch_printf(ch, "Olhar dentro do quê?\r\n");
  else if (!(bits = generic_find(arg, FIND_OBJ_INV | FIND_OBJ_ROOM |
				 FIND_OBJ_EQUIP, ch, &dummy, &obj)))
    ch_printf(ch, "Não parece ter %s aqui.\r\n", arg);
  else if ((GET_OBJ_TYPE(obj) != ITEM_DRINKCON) &&
	     (GET_OBJ_TYPE(obj) != ITEM_FOUNTAIN) &&
	     (GET_OBJ_TYPE(obj) != ITEM_CONTAINER) &&
	     (GET_OBJ_TYPE(obj) != ITEM_CORPSE))
    ch_printf(ch, "Não há nada dentro disso!\r\n");
  else {
    if ((GET_OBJ_TYPE(obj) == ITEM_CONTAINER) ||
	(GET_OBJ_TYPE(obj) == ITEM_CORPSE)) {
      if ((GET_OBJ_TYPE(obj) == ITEM_CONTAINER) &&
	  OBJVAL_FLAGGED(obj, CONT_CLOSED))
        ch_printf(ch, "Está fechado.\r\n");
      else {
	ch_print(ch, GET_OBJ_NAME(obj));
	switch (bits) {
	  case FIND_OBJ_INV:
	    ch_printf(ch, " (carregando): \r\n");
	    break;
	  case FIND_OBJ_ROOM:
	    ch_printf(ch, " (aqui): \r\n");
	    break;
	  case FIND_OBJ_EQUIP:
	    ch_printf(ch, " (usando): \r\n");
	    break;
	}

	list_obj_to_char(&obj->contains, ch, 2, TRUE);
      }
    } else {		/* item must be a fountain or drink container */
      if (GET_OBJ_VAL(obj, 1) <= 0)
        ch_printf(ch, "Está vazio.\r\n");
      else {
	if (GET_OBJ_VAL(obj, 0) <= 0 || GET_OBJ_VAL(obj, 1) > GET_OBJ_VAL(obj, 0)) {
          ch_printf(ch, "Seu conteúdo parece ser algo escuro, como graxa.\r\n"); /* BUG */
	} else {
	  amt = (GET_OBJ_VAL(obj, 1) * 3) / GET_OBJ_VAL(obj, 0);
	  sprinttype(GET_OBJ_VAL(obj, 2), color_liquid, buf2);
          ch_printf(ch, "Está %s de um liquido %s.\r\n", fullness[amt], buf2);
	}
      }
    }
  }
}


char *find_exdesc(char *word, ExDesc *list)
{
  ExDesc *i;
  int r;

  for (r = 2; r >= (mud.opt.use_abbrevs ? 1 : 2); r--)
    for (i = list; i; i = i->next)
      if (isname(word, i->keyword) == r)
	return (i->description);

  return (NULL);
}


/*
 * Find if is necessary to run a command when a player looks at an object.
 * To run a command, the exdesc should begin with "$> ", and be followed by
 * the command to be ran.
 *
 * E
 * mirror~
 * $> look self
 * ~
 */
static int exec_exdesc(Character *ch, const char *desc)
{
  static int running = 0;
  char cmd[MAX_INPUT_LENGTH];

  /* Prevent loops */
  if (running)
    return (1);

  if (strncmp(desc, "$> ", 3))
    return (0);

  if (first_line(desc+3, cmd) == 0)
    return (1);

  running = 1;
  command_interpreter(ch, cmd);
  running = 0;

  return (1);
}

/*
 * Given the argument "look at <target>", figure out what object or char
 * matches the target.  First, see if there is another char in the room
 * with the name.  Then check local objs for exdescs.
 *
 * Thanks to Angus Mezick <angus@EDGIL.CCMAIL.COMPUSERVE.COM> for the
 * suggested fix to this problem.
 */
void look_at_target(Character *ch, char *arg)
{
  int bits, found = FALSE, j, fnum, i = 0;
  Character *found_char = NULL;
  Object *obj = NULL, *found_obj = NULL;
  char *desc;

  if (!ch->desc)
    return;

  if (!*arg) {
    ch_printf(ch, "Olhar para o quê?\r\n");
    return;
  }

  transl_name(arg);
  bits = generic_find(arg, FIND_OBJ_INV | FIND_OBJ_ROOM | FIND_OBJ_EQUIP |
		      FIND_CHAR_ROOM, ch, &found_char, &found_obj);

  /* Is the target a character? */
  if (found_char != NULL) {
    look_at_char(found_char, ch);
    if (ch != found_char) {
      if (CAN_SEE(found_char, ch))
	act("$n olha para você.", TRUE, ch, 0, found_char, TO_VICT);
      act("$n olha para $N.", TRUE, ch, 0, found_char, TO_NOTVICT);
    }
    return;
  }

  /* Strip off "number." from 2.foo and friends. */
  if (!(fnum = get_number(&arg))) {
    ch_printf(ch, "Olhar para o quê?\r\n");
    return;
  }

  /* Does the argument match an extra desc in the room? */
  if ((desc = find_exdesc(arg, IN_ROOM(ch)->extra_desc)) != NULL && ++i == fnum) {
    if (!exec_exdesc(ch, desc))
      page_string(ch->desc, desc, ps_point);
    return;
  }

  /* Does the argument match an extra desc in the char's equipment? */
  for (j = 0; j < NUM_WEARS && !found; j++)
    if (GET_EQ(ch, j) && CAN_SEE_OBJ(ch, GET_EQ(ch, j)))
      if ((desc = find_exdesc(arg, GET_OBJ_EX_DESCR(GET_EQ(ch, j)))) != NULL && ++i == fnum) {
	if (!exec_exdesc(ch, desc))
	  page_string(ch->desc, desc, ps_point);
	found = TRUE;
      }

  /* Does the argument match an extra desc in the char's inventory? */
  LIST_FOR(ch->carrying, obj, l_content) {
    if (found)
      break;
    if (CAN_SEE_OBJ(ch, obj))
      if ((desc = find_exdesc(arg, GET_OBJ_EX_DESCR(obj))) != NULL && ++i == fnum) {
	if (!exec_exdesc(ch, desc))
	  page_string(ch->desc, desc, ps_point);
	found = TRUE;
      }
  }

  /* Does the argument match an extra desc of an object in the room? */
  LIST_FOR(IN_ROOM(ch)->contents, obj, l_content) {
    if (found)
      break;
    if (CAN_SEE_OBJ(ch, obj))
      if ((desc = find_exdesc(arg, GET_OBJ_EX_DESCR(obj))) != NULL && ++i == fnum) {
	if (!exec_exdesc(ch, desc))
	  page_string(ch->desc, desc, ps_point);
	found = TRUE;
      }
  }

  /* If an object was found back in generic_find */
  if (bits) {
    if (!found)
      show_obj_to_char(found_obj, ch, 5);	/* Show no-description */
#if 0
    else
      show_obj_to_char(found_obj, ch, 6);	/* Find hum, glow etc */
#endif
  } else if (!found)
    ch_printf(ch, "Você não vê isso aqui.\r\n");
}


char *who_tag(Character *ch, char *buf)
{
  if (GET_LEVEL(ch) >= LVL_IMMORT) {
    sprintf(buf, "[&+%c%-12s%s&+n]", imm_color[GET_LEVEL(ch) - LVL_IMMORT],
	    imm_shortname(ch), PLR_FLAGGED(ch, PLR_TRNS) ? "&+W*" : " ");
  } else {
    sprintf(buf, "[&+w%3d &c%3s%s&+n]", GET_LEVEL(ch), CLASS_ABBR(ch),
	    IS_DEAD(ch)			? "&+R&f+" :
	    PLR_FLAGGED(ch, PLR_TRNS)	? "&+W*" :
	    GET_INCARNATIONS(ch) > 4	? "&+G*" : " ");
  }
  return (buf);
}


/*
 * who_flags(ch, tch, tdesc, buf, mode)
 *
 * mode:
 *  0: Normal WHO command
 *  1: CLAN WHO command
 */
int who_flags(Character *ch, Character *tch, Descriptor *tdesc, char *buf,
    int mode)
{
  int r = 0;

  buf[0] = '\0';

  if (GET_LEVEL(tch) < LVL_IMMORT && GET_INCARNATIONS(tch) > 1 && ++r)
    sprintf(END_OF(buf), " &n(%dª Enc)", GET_INCARNATIONS(tch));

  if (GET_INVIS_LEV(tch) && ++r)
    sprintf(END_OF(buf), " &n(&Wi&G%d&n)", GET_INVIS_LEV(tch));
  else if (AFF_FLAGGED(tch, AFF_INVISIBLE) && ++r)
    strcat(buf, " &n(invis)");

  if (DSC_FLAGGED(tdesc, DSC_AFK) && ++r)
    strcat(buf, " &g(&-caway&-g)");

  if (tdesc->mailer && ++r)
    strcat(buf, " &g(&-Wmailer&-g)");
  else if (tdesc->editor && ++r)
    strcat(buf, " &g(&-Wescrevendo&-g)");

  if (mode == 1 && !CHN_FLAGGED(tch, CHN_CLAN) && ++r)
    strcat(buf, " &n(noclan)");
  if (!CHN_FLAGGED(tch, CHN_TELL) && ++r)
    strcat(buf, " &n(notell)");

  if (PLR_FLAGGED(tch, PLR_QUESTOP) && ++r)
    strcat(buf, " &g(&-Gquest-op&-g)");
  else if (PRF_FLAGGED(tch, PRF_QUEST) && ++r)
    strcat(buf, " &g(quest)");

  if (PLR_FLAGGED(tch, PLR_H_THIEF) && (GET_LEVEL(ch) >= LVL_DEMIGOD) && ++r)
    strcat(buf, " &R(&-rHT&-R)");
  if (PLR_FLAGGED(tch, PLR_THIEF) && ++r)
    sprintf(END_OF(buf), " &R(LADR%s)",
	    GET_SEX(tch) == SEX_FEMALE ? "A" : "ÃO");
  if (PLR_FLAGGED(tch, PLR_KILLER) && ++r)
    sprintf(END_OF(buf), " &R(ASSASSIN%c)",
	    GET_SEX(tch) == SEX_FEMALE ? 'A' : 'O');
  if (PLR_FLAGGED(tch, PLR_JAILED) && ++r)
    sprintf(END_OF(buf), " &Y(ENCARCERAD%c)",
	    GET_SEX(tch) == SEX_FEMALE ? 'A' : 'O');
  if (PLR_FLAGGED(tch, PLR_FROZEN) && ++r)
    sprintf(END_OF(buf), " &Y(CONGELAD%c)",
	    GET_SEX(tch) == SEX_FEMALE ? 'A' : 'O');

  if (mode == 0 && GET_CLAN(tch)
      && GET_LEVEL(ch) >= GET_CLAN(tch)->visible
      && POS_MEMBER(GET_CLAN_POS(tch)) && ++r)
    sprintf(END_OF(buf), " &n[&%c%s&n: %s]", GET_CLAN(tch)->color,
	    GET_CLAN(tch)->name, GET_RANK_TITLE(tch));

  strcat(buf, "&+n");
  return (r);
}
