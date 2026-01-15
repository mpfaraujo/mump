/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: mobile.c
 *  Usage: Functions for mobile (prototyped and non-prototyped) manipulation
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define MOBILE_C
#include "common.h"
#include "zone.h"
#include "mobile.h"
#include "spells.h"


/* Functions ________________________________________________________________ */

/* ************************************************************************** *
 * GENERAL MOBILE UTILITY
 * ************************************************************************** */

Character * create_mobile(MobProto *proto) {
  Character *mob;

  mob = create_character(CHAR_MOBILE);

  if (proto) {
    GET_MOB_PROTO(mob) = proto;
    GET_KEYWORD(mob) = proto->keyword;
    GET_NAME(mob) = proto->name;
    GET_DESCR(mob) = proto->long_descr;
    GET_SEX(mob) = proto->sex;
    GET_LEVEL(mob) = proto->level;
    GET_MAX_HIT(mob) = dice(proto->hp.num, proto->hp.size) + proto->hp.bonus;
    GET_ALIGNMENT(mob) = proto->align;
    GET_AC(mob) = proto->armor;
    GET_HITROLL(mob) = 20 - proto->thaco;
    GET_DAMROLL(mob) = proto->bhd.bonus;
    GET_GOLD(mob) = proto->gold;
    GET_EXP(mob) = proto->exp;
    mob->aff_abils = proto->abils;
    MOBILE(mob)->room_descr = proto->room_descr;
    MOBILE(mob)->flags = proto->flags;
    MOBILE(mob)->attack_type = proto->attack_type;
    MOBILE(mob)->bhd = proto->bhd;
    MOBILE(mob)->bhd.bonus = 0;
    GET_DEFAULT_POS(mob) = proto->pos_default;
    GET_POS(mob) = proto->pos_load;
    memcpy(AFF_FLAGS(mob), proto->affect_bits, AFF_BITVECTOR_SZ);
  } else {
    GET_MAX_HIT(mob) = 18;
    GET_AC(mob) = 100;
    GET_STR(mob) = 11;
    GET_INT(mob) = 11;
    GET_WIS(mob) = 11;
    GET_DEX(mob) = 11;
    GET_CON(mob) = 11;
    GET_CHA(mob) = 11;
    MOBILE(mob)->attack_type = 0;
    MOBILE(mob)->bhd = DICE(1, 1, 0);
    GET_DEFAULT_POS(mob) = POS_STANDING;
    GET_POS(mob) = POS_STANDING;
  }

  SK_ACTIVE(mob) = TYPE_UNDEFINED;
  SK_PASSIVE(mob) = TYPE_UNDEFINED;
  GET_MAX_MANA(mob) = 10;
  GET_MAX_MOVE(mob) = 50;
  GET_HIT(mob) = GET_MAX_HIT(mob);
  GET_MANA(mob) = GET_MAX_MANA(mob);
  GET_MOVE(mob) = GET_MAX_MOVE(mob);
  GET_WEIGHT(mob) = 200;
  GET_HEIGHT(mob) = 198;
  mob->real_abils = mob->aff_abils;
  GET_MOB_VAL(mob, 0) = 0;
  MEMORY(mob) = NULL;

  if (proto)
    proto->load_count++;

  /* Unlike Players, mobiles are loaded directely on character_list */
  LIST_APPEND(character_list, mob, l_global);

  return (mob);
}


void clear_mob_memory(Character * ch) {
  MobMemory *curr;

  while (MEMORY(ch)) {
    curr = MEMORY(ch);
    MEMORY(ch) = curr->next;
    free(curr);
  }
}
