/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: spirits.c
 *  Usage: functions for handling spirits of dead players
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "player.h"
#include "object.h"
#include "zone.h"
#include "room.h"

#include "spirits.h"
#include "handler.h"
#include "db.h"
#include "informative.h"

/* External function prototypes _____________________________________________ */
int Crash_write_rentcode(Character * ch, FILE * fl, ObjStoreHeader * rent);
int Crash_save(Object * obj, FILE * fp, int location);
void Crash_extract_objs(Object * obj);
void Crash_extract_norents(Object * obj);
void get_check_money(Character *ch, Object *obj);

/* Local function prototypes ________________________________________________ */
static void Raise_save_objs(Character *ch, Object *corpse);

/* Local variables __________________________________________________________ */
static PlayerStore tmp_store;

/*
 * -- jr - Mar 03, 2000
 * Function to raise a dead player using his corpse. It will check if
 * the player is either online or offline, and call the apropriate function.
 *
 * This function may return the following values:
 *   ar_skip		Leave corpse at place, ignore
 *   ar_dropobjs	Extract corpse, leave objs in room
 *   ar_extract		Extract corpse and all its contents
 */
enum ar_return AutoRaise_corpse(Object *corpse)
{
  Character *ch = NULL;
  const char *temp;
  int idnum, plrpos = 0, offline = FALSE;

  /* Sanity Check */
  if (!corpse) {
    log(logError, 0, "AutoRaise: received null object");
    return (ar_dropobjs);
  } else if (GET_OBJ_TYPE(corpse) != ITEM_CORPSE) {
    log(logError, 0, "AutoRaise: received a non-corpse object");
    return (ar_dropobjs);
  } else if ((idnum = GET_OBJ_VAL(corpse, 0)) <= 0) { /* Monster */
    return (ar_dropobjs);
  }

  /* Verify if the player was not recreated the character */
  if (!(temp = get_name_by_id(idnum))) {
    log(logNrm | logFile, LVL_DEMIGOD, "AutoRaise: Player recreated its character. Extracting %s.",
	GET_OBJ_NAME(corpse));
    if (corpse->carried_by && corpse->worn_on == INVENTORY)
      act("$p cai de suas mãos.", FALSE, corpse->carried_by, corpse, NULL, TO_CHAR);
    else if (corpse->in_room && !LIST_EMPTY(corpse->in_room->people))
      act("$p se desfaz em pó.", TRUE, NULL, corpse, NULL, TO_ROOM);
    return (ar_extract);
  }

  /* May be that the player is online... */
  LIST_FOR(character_list, ch, l_global)
    if (IS_PC(ch) && (GET_IDNUM(ch) == idnum))
      break;

  if (!ch) {
    /* No... it is not online, let's get it from the playerfile */
    if ((plrpos = load_char_by_id(idnum, &tmp_store)) < 0) {
      log(logError, 0, "AutoRaise: Player %s was not found in the playerfile.", temp);
      return (ar_dropobjs);
    }
    ch = create_player();
    GET_PFILEPOS(ch) = plrpos;
    store_to_char(&tmp_store, ch);
    char_to_room(ch, r_void);
    offline = TRUE;
  }

  /* Check if player was deleleted himself */
  if (PLR_FLAGGED(ch, PLR_DELETED)) {
    log(logNrm | logFile, LVL_DEMIGOD, "AutoRaise: Player %s has self-deleted. Extracting %s.",
	GET_NAME(ch), GET_OBJ_NAME(corpse));
    if (corpse->carried_by && corpse->worn_on == INVENTORY)
      act("$p cai de suas mãos.", FALSE, corpse->carried_by, corpse, NULL, TO_CHAR);
    else if (corpse->in_room && !LIST_EMPTY(corpse->in_room->people))
      act("$p se desfaz em pó.", TRUE, NULL, corpse, NULL, TO_ROOM);
    if (offline)
      extract_char_final(ch);
    return (ar_extract);
  }

  /* Check if is it alive (other player was incorrect ressurect him) */
  if (!IS_DEAD(ch)) {
    log(logNrm | logFile, LVL_DEMIGOD, "AutoRaise: Player %s is alive. Extracting %s.", GET_NAME(ch), GET_OBJ_NAME(corpse));
    if (offline)
      extract_char_final(ch);
    return (ar_dropobjs);
  }

  /* Check if he can be raised */
  if (GET_CON(ch) < 8) {
    log(logNrm | logFile, LVL_DEMIGOD, "AutoRaise: Player %s has insufficient constituition.", GET_NAME(ch));
    if (offline)
      extract_char_final(ch);
    return (ar_skip);
  }

  /* Check if player is either online or offline and call correct function */
  if (offline) {
    Raise_offline(ch, corpse);
    log(logNrm | logFile, LVL_DEMIGOD, "AutoRaise: %s (offline, lev %d) was taken back to live.", GET_NAME(ch), GET_LEVEL(ch));
    extract_char_final(ch);
  } else {
    Raise_online(ch, NULL, corpse, corpse->in_room, FALSE);
    log(logNrm | logFile, LVL_DEMIGOD, "AutoRaise: %s (online, lev %d) was taken back to live.", GET_NAME(ch), GET_LEVEL(ch));
  }
  return (ar_extract);
}


/*
 * -- jr - Mar03/2000
 * Function to raise an offline player using his corpse.
 *
 * ch -> Offline player loaded with loadchar()
 * corpse -> The corpse of the player
 */
void Raise_offline(Character *ch, Object *corpse)
{
  /* Raise player */
  REMOVE_BIT(PLR_FLAGS(ch), PLR_DEAD);
  if (!PLR_FLAGGED(ch, PLR_LOADROOM))
    GET_LOADROOM(ch) = GET_HOME(ch)->ressurect->vnum;

  /* System shock roll */
  if ((GET_CON(ch) > 3) && (number(1, 101) > (75 + GET_CON(ch))))
    GET_CON(ch) -= 1;

  /* Restore points */
  GET_HIT(ch) = GET_MAX_HIT(ch);
  GET_MANA(ch) = GET_MAX_MANA(ch);
  GET_MOVE(ch) = GET_MAX_MOVE(ch);
  if (GET_LEVEL(ch) < LVL_IMMORT) {
    GET_COND(ch, FULL) = 24;
    GET_COND(ch, THIRST) = 24;
  }

  /* If corpse has objects, save them to file */
  if (!LIST_EMPTY(corpse->contains))
    Raise_save_objs(ch, corpse);

  /* Show message */
  if (corpse->carried_by)
    act("$p é envolvido por uma forte luz branca e desaparece.", FALSE, corpse->carried_by, corpse, NULL, TO_CHAR);
  else if (corpse->in_room)
    act("$p é envolvido por uma forte luz branca e desaparece.", TRUE, NULL, corpse, NULL, TO_ROOM);

  /* Store player */
  char_to_store(ch, &tmp_store);
  fseek(player_fl, GET_PFILEPOS(ch) * sizeof(PlayerStore), SEEK_SET);
  fwrite(&tmp_store, sizeof(PlayerStore), 1, player_fl);
}


/*
 * -- jr - Mar03/2000
 * Function to raise a player and transfer all objects stored in his
 * corpse to him.
 *
 * ch -> Player to be raised.
 * raiser -> Player that is raising ch (NULL for autoraise)
 * corpse -> Corpse of ch (NULL for no corpse)
 * targ_room -> Target room (NOWHERE to leave in place)
 * restore -> Restore player after raise
 */
void Raise_online(Character *ch, Character *raiser, Object *corpse,
    Room *targ_room, int restore)
{
  Object *obj = NULL;

  if (targ_room && roomCheckEnter(ch, targ_room) != RCE_OK)
    targ_room = GET_HOME(ch)->ressurect;

  if (targ_room && targ_room != IN_ROOM(ch)) {
    act("O espírito de $n começa a brilhar e é violentamente puxado para longe.", TRUE, ch, NULL, NULL, TO_ROOM);
    char_from_room(ch);
    char_to_room(ch, targ_room);
  } else {
    act("O espírito de $n começa a brilhar.", TRUE, ch, NULL, NULL, TO_ROOM);
  }

  act("&gUma estranha sensação percorre seu espírito, que é puxado por uma força\r\n"
      "divina, carregando-$r por uma longa distância.",
      FALSE, ch, NULL, NULL, TO_CHAR);

  REMOVE_BIT(PLR_FLAGS(ch), PLR_DEAD);
  CLR(AFF_FLAGS(ch), AFF_FLYING);

  if (corpse) {
    if (corpse->in_room)
      obj_from_room(corpse);
    else if (corpse->carried_by)
      obj_from_char(corpse);
    else if (corpse->in_obj)
      obj_from_obj(corpse);

    act("Você perde a noção de espaço e antes que você possa gritar por socorro,\r\n"
        "você percebe que está sendo puxad$r para dentro de seu corpo!&n",
	FALSE, ch, NULL, NULL, TO_CHAR);
  } else {
    ch_printf(ch, "Estranhamente, seu espírito começa a voltar ao formato de um corpo humano.\r\n"
	      "Você começa a sentir novamente seus braços, suas pernas, o chão, o ar\r\n"
	      "entrando pelos seus pulmões!&n\r\n");
  }
  ch_printf(ch, "\r\n");

  if (!restore && (GET_CON(ch) > 3) && (number(1, 101) > (75 + GET_CON(ch)))) { // System Shock roll
    GET_CON(ch) -= 1;
    act("$n grita de dor enquanto é ressucitad$r.", TRUE, ch, NULL, NULL, TO_ROOM);
    ch_printf(ch, "ARRRGH!! Você sente uma dor muito forte!\r\n\r\n");
  }

  if (targ_room)
    look_at_room(ch, TRUE);

  if (!raiser) {
    act("$n foi trazid$r devolta à vida pelos Deuses!", TRUE, ch, NULL, NULL, TO_ROOM);
    act("&WVocê foi trazid$r devolta à vida pelos Deuses!&n", FALSE, ch, NULL, NULL, TO_CHAR);
  } else if (GET_LEVEL(raiser) >= LVL_IMMORT) {
    act("Sua força divina trouxe $N devolta à vida.", FALSE, raiser, NULL, ch, TO_CHAR);
    act("$n foi trazid$r devolta à vida pela força divina de $N!", FALSE, ch, NULL, raiser, TO_NOTVICT);
    act("&WVocê foi trazid$r devolta à vida pela força divina de $N!&n", FALSE, ch, NULL, raiser, TO_CHAR);
  } else {
    act("Você sente a força de seu Deus trazendo $N devolta à vida!&n", FALSE, raiser, NULL, ch, TO_CHAR);
    act("$n foi trazid$r devolta à vida pelo Deus de $N!", FALSE, ch, NULL, raiser, TO_NOTVICT);
    act("&WVocê foi trazid$r devolta à vida pela força divina dos Deuses de $N!&n", FALSE, ch, NULL, raiser, TO_CHAR);
  }

  if (restore >= 2) {
    GET_HIT(ch) = GET_MAX_HIT(ch);
    GET_MANA(ch) = GET_MAX_MANA(ch);
    GET_MOVE(ch) = GET_MAX_MOVE(ch);
    if (GET_LEVEL(ch) < LVL_IMMORT) {
      GET_COND(ch, FULL) = 24;
      GET_COND(ch, THIRST) = 24;
    }
  } else if (restore == 1) {
    GET_HIT(ch) = MAX(GET_MAX_HIT(ch) / 4, 1);
    GET_MANA(ch) = MAX(GET_MAX_MANA(ch) / 4, 0);
    GET_MOVE(ch) = MAX(GET_MAX_MOVE(ch) / 4, 0);
    if (GET_LEVEL(ch) < LVL_IMMORT) {
      GET_COND(ch, FULL) = 12;
      GET_COND(ch, THIRST) = 12;
    }
  } else {
    GET_HIT(ch) = 1;
    GET_MANA(ch) = 0;
    GET_MOVE(ch) = 0;
    if (GET_LEVEL(ch) < LVL_IMMORT) {
      GET_COND(ch, FULL) = 2;
      GET_COND(ch, THIRST) = 2;
    }
  }

  if (corpse)
    while ((obj = LIST_TAIL(corpse->contains))) {
      obj_from_obj(obj);
      obj_to_char(obj, ch);
      get_check_money(ch, obj);
    }

  save_char(ch);
  Crash_crashsave(ch);
}


/*
 * -- jr - Mar03/2000
 * Function to save player objs to rentfile and report any strange
 * ocurrences during this operation
 */
static void Raise_save_objs(Character *ch, Object *corpse)
{
  ObjStoreHeader rent;
  Object *obj = NULL, *next_obj = NULL;
  FILE *f;

  /* Find any golds on the corpse and add to character */
  LIST_FOR_SECURE(corpse->contains, obj, next_obj, l_content)
    if (GET_OBJ_TYPE(obj) == ITEM_MONEY) {
      GET_GOLD(ch) += GET_OBJ_VAL(obj, 0);
      destroy_object(obj);
    }

  /* Return if there is no more items */
  if (LIST_EMPTY(corpse->contains))
    return;

  /* Open player rentfile */
  if (!get_filename(GET_NAME(ch), buf, CRASH_FILE) ||
      !(f = fopen(buf, "wb"))) {
    log(logError, 0, "Raise_save_objs: Error opening %s's rentfile.", GET_NAME(ch));
    return;
  }

  /* Prepare rentinfo */
  rent.version = 0;
  rent.code = RENT_RENTED;
  rent.time = time(0);

  /* Write rentinfo */
  if (!Crash_write_rentcode(ch, f, &rent)) {
    log(logError, 0, "Raise_save_objs: Error writing rentcode to %s's rentfile.", GET_NAME(ch));
    fclose(f);
    return;
  }

  /* Remove unrentable itens from corpse */
  Crash_extract_norents(LIST_HEAD(corpse->contains));

  /* Save items */
  while ((obj = LIST_HEAD(corpse->contains))) {
    obj_from_obj(obj);
    if (!Crash_save(obj, f, 0)) {
      log(logError, 0, "Raise_save_objs: Error storing obj to %s's rentfile.", GET_NAME(ch));
      fclose(f);
      return;
    }
    Crash_extract_objs(obj);
  }

  /* Close rentfile */
  fclose(f);
}
