/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: fight.c
 *  Usage: Combat system
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#define FIGHT_C

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "zone.h"
#include "room.h"
#include "mobile.h"
#include "object.h"

#include "handler.h"
#include "interpreter.h"
#include "special.h"
#include "db.h"
#include "spells.h"
#include "constants.h"
#include "alias.h"
#include "fight.h"
#include "class.h"
#include "plugin.h"

/* Local global variables ___________________________________________________ */
struct message_list fight_messages[MAX_MESSAGES];	/* fighting messages */
lh_Character_t combat_list		/* head of l-list of fighting chars */
	= LIST_CONSTR;
Character *next_combat_list = NULL;

/* External variables _______________________________________________________ */
extern struct spell_info_type spell_info[TOP_SPELL_DEFINE + 1];
extern int pk_allowed;		/* see config.c */
extern int pk_flag;		/* see config.c */
extern int free_rent;
extern int max_npc_corpse_time, max_pc_corpse_time;

/* External function prototypes _____________________________________________ */
char *fread_action(FILE * fl, int nr);
ACMD(do_flee);
int mag_savingthrow(Character * ch, int type);
void perform_unmount(Character *ch); /* -- VP */
void Crash_rentsave(Character * ch, int cost);
void Crash_quitsave(Character * ch, int cost);
int get_weapon_prof(Character *ch, Object *wield);
void unseize(Character * ch);
void remember(Character * ch, Character * victim);
void forget(Character * ch, Character * victim);


/* Weapon attack texts */
struct attack_hit_type attack_hit_text[] =
{
  {"golpeia",	"golpear",	"seu",	"o",	"golpe"},	//  0: hit
  {"ferroa",	"ferroar",	"sua",	"a",	"ferroada"},	//  1: sting
  {"chicoteia",	"chicotear",	"sua",	"a",	"chicotada"},	//  2: whip
  {"retalha",	"retalhar",	"sua",	"a",	"retalhada"},	//  3: slash
  {"morde",	"morder",	"sua",	"a",	"mordida"},	//  4: bite
  {"caceteia",	"cacetear",	"sua",	"a",	"cacetada"},	//  5: bludgeon
  {"esmaga",	"esmagar",	"sua",	"a",	"esmagada"},	//  6: crush
  {"moe",	"moer",		"sua",	"a",	"moída"},	//  7: pound
  {"arranha",	"arranhar",	"sua",	"a",	"arranhada"},	//  8: claw
  {"espanca",	"espancar",	"sua",	"a",	"espancada"},	//  9: maul
  {"açoita",	"açoitar",	"sua",	"a",	"açoitada"},	// 10: thrash
  {"fura",	"furar",	"sua",	"a",	"furada"},	// 11: pierce
  {"explode",	"explodir",	"sua",	"a",	"explosão"},	// 12: blast
  {"esmurra",	"esmurrar",	"sua",	"a",	"esmurrada"},	// 13: punch
  {"esfaqueia",	"esfaquear",	"sua",	"a",	"esfaqueada"}	// 14: stab
};

#define IS_WEAPON(type) (((type) >= TYPE_HIT) && ((type) < TYPE_SUFFERING))

/* Functions ________________________________________________________________ */
void appear(Character * ch)
{
  if (affected_by_spell(ch, SPELL_INVISIBLE))
    affect_from_char(ch, SPELL_INVISIBLE);

  CLR(AFF_FLAGS(ch), AFF_INVISIBLE);
  CLR(AFF_FLAGS(ch), AFF_HIDE);

  if (GET_LEVEL(ch) < LVL_IMMORT)
    act("$n aparece lentamente.", FALSE, ch, 0, 0, TO_ROOM);
  else
    act("Você sente uma estranha presença a medida que $n aparece, aparentemente do nada.",
	FALSE, ch, 0, 0, TO_ROOM);
}


/* -- jr - 22/08/99 */
int compute_armor_class(Character *ch)
{
  Object *wielded = GET_EQ(ch, WEAR_WIELD);	/* -- jr - 24/08/99 */
  int armorclass = GET_AC(ch);

  if (AWAKE(ch))
    armorclass += dex_app[GET_DEX(ch)].defensive * 10;

  if (IS_PC(ch)) {
    if (wielded && GET_OBJ_TYPE(wielded) == ITEM_WEAPON)	/* -- jr */
      armorclass += wpn_prof[get_weapon_prof(ch, wielded)].to_ac * 10;
    armorclass += nighthammer_info[get_nighthammer(ch, true)].to_ac;
    return (MAX(-200, armorclass));	/* -200 is lowest */
  } else {
    return (armorclass);
  }
}


/* -- jr - May 07, 2001 */
int compute_thaco(Character *ch)
{
  Object *wielded = GET_EQ(ch, WEAR_WIELD);
  int wpnprof = 0;
  int nham = 0;
  int ret = 20;

  if (IS_PC(ch)) {
    /*
     * Check the weapon proficiences and nighthammer.
     */
    if (wielded && GET_OBJ_TYPE(wielded) == ITEM_WEAPON)
      wpnprof = get_weapon_prof(ch, wielded);

    nham = get_nighthammer(ch, true);

    /*
     * Calculate the THAC0 of the attacker.
     * THAC0 for monsters is set in the HitRoll.
     */
    ret = thaco(GET_CLASS(ch), GET_LEVEL(ch));
  }

  ret -= str_app[STRENGTH_APPLY_INDEX(ch)].tohit;
  ret -= GET_HITROLL(ch);
  ret -= wpn_prof[wpnprof].to_hit;
  ret -= nighthammer_info[nham].to_hit;
  ret -= (int) ((GET_INT(ch) - 13) / 2);	/* Intelligence helps! */
  ret -= (int) ((GET_WIS(ch) - 13) / 2);	/* So does wisdom */

  return (ret);
}


/* -- jr - May 07, 2001 */
int attacks_per_round(Character *ch)
{
  int n = 1;

  if (IS_PC(ch)) {
    Object *wielded = GET_EQ(ch, WEAR_WIELD);
    if (wielded && GET_OBJ_TYPE(wielded) == ITEM_WEAPON)
      n += wpn_prof[get_weapon_prof(ch, wielded)].num_of_attacks;
  } else
    n += ((int) GET_LEVEL(ch) / 25);

  return (n);
}


void load_messages(void)
{
  FILE *fl;
  int i, type;
  struct message_type *messages;
  char chk[128];

  if (!(fl = fopen(FILE_MESSAGES, "r"))) {
    log(logError, 0, "Error reading combat message file %s: %s", FILE_MESSAGES,	strerror(errno));
    exit(EXIT_FAILURE);
  }
  for (i = 0; i < MAX_MESSAGES; i++) {
    fight_messages[i].a_type = 0;
    fight_messages[i].number_of_attacks = 0;
    fight_messages[i].msg = 0;
  }


  fgets(chk, 128, fl);
  while (!feof(fl) && (*chk == '\n' || *chk == '*'))
    fgets(chk, 128, fl);

  while (*chk == 'M') {
    fgets(chk, 128, fl);
    sscanf(chk, " %d\n", &type);
    for (i = 0; (i < MAX_MESSAGES) && (fight_messages[i].a_type != type) &&
	 (fight_messages[i].a_type); i++);
    if (i >= MAX_MESSAGES) {
      slog("SYSERR: Too many combat messages.  Increase MAX_MESSAGES and recompile.");
      exit(1);
    }
    CREATE(messages, struct message_type, 1);
    fight_messages[i].number_of_attacks++;
    fight_messages[i].a_type = type;
    messages->next = fight_messages[i].msg;
    fight_messages[i].msg = messages;

    messages->die_msg.attacker_msg = fread_action(fl, i);
    messages->die_msg.victim_msg = fread_action(fl, i);
    messages->die_msg.room_msg = fread_action(fl, i);
    messages->miss_msg.attacker_msg = fread_action(fl, i);
    messages->miss_msg.victim_msg = fread_action(fl, i);
    messages->miss_msg.room_msg = fread_action(fl, i);
    messages->hit_msg.attacker_msg = fread_action(fl, i);
    messages->hit_msg.victim_msg = fread_action(fl, i);
    messages->hit_msg.room_msg = fread_action(fl, i);
    messages->god_msg.attacker_msg = fread_action(fl, i);
    messages->god_msg.victim_msg = fread_action(fl, i);
    messages->god_msg.room_msg = fread_action(fl, i);
    fgets(chk, 128, fl);
    while (!feof(fl) && (*chk == '\n' || *chk == '*'))
      fgets(chk, 128, fl);
  }

  fclose(fl);
}


void destroy_messages(void)
{
  int i;
  struct message_type *msg;

  for (i = 0; i < MAX_MESSAGES; i++) {
    if (fight_messages[i].a_type == 0)
      break;
    while ((msg = fight_messages[i].msg)) {
      if (msg->die_msg.attacker_msg)
	free(msg->die_msg.attacker_msg);
      if (msg->die_msg.victim_msg)
	free(msg->die_msg.victim_msg);
      if (msg->die_msg.room_msg)
	free(msg->die_msg.room_msg);
      if (msg->miss_msg.attacker_msg)
	free(msg->miss_msg.attacker_msg);
      if (msg->miss_msg.victim_msg)
	free(msg->miss_msg.victim_msg);
      if (msg->miss_msg.room_msg)
	free(msg->miss_msg.room_msg);
      if (msg->hit_msg.attacker_msg)
	free(msg->hit_msg.attacker_msg);
      if (msg->hit_msg.victim_msg)
	free(msg->hit_msg.victim_msg);
      if (msg->hit_msg.room_msg)
	free(msg->hit_msg.room_msg);
      if (msg->god_msg.attacker_msg)
	free(msg->god_msg.attacker_msg);
      if (msg->god_msg.victim_msg)
	free(msg->god_msg.victim_msg);
      if (msg->god_msg.room_msg)
	free(msg->god_msg.room_msg);
      fight_messages[i].msg = msg->next;
      free(msg);
    }
  }
}


void update_pos(Character * victim)
{
  if (IS_DEAD(victim)) {
    /* -- jr - Mar 19, 2000 * Dead players support */
    if (GET_POS(victim) <= POS_STUNNED)
      GET_POS(victim) = POS_STANDING;
  } else {
    if ((GET_HIT(victim) > 0) && (GET_POS(victim) > POS_STUNNED))
      return;
    else if (GET_HIT(victim) > 0)
      GET_POS(victim) = POS_STANDING;
    else if (GET_HIT(victim) <= -11)
      GET_POS(victim) = POS_DEAD;
    else if (GET_HIT(victim) <= -6)
      GET_POS(victim) = POS_MORTALLYW;
    else if (GET_HIT(victim) <= -3)
      GET_POS(victim) = POS_INCAP;
    else
      GET_POS(victim) = POS_STUNNED;
  }
}


void check_killer(Character * ch, Character * vict)
{
  if (ROOM_FLAGGED(IN_ROOM(vict), ROOM_ARENA))
    return;
  if (PLR_FLAGGED(vict, PLR_KILLER) || PLR_FLAGGED(vict, PLR_THIEF))
    return;
  if (PLR_FLAGGED(ch, PLR_KILLER) || IS_NPC(ch) || IS_NPC(vict) || ch == vict)
    return;

  SET_BIT(PLR_FLAGS(ch), PLR_KILLER);
  auto_karma(ch, -4);				/* -- jr - 11/08/99 */
  log(logBrf | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(ch)),
      "PC Killer bit set on %s for initiating attack on %s at %s.",
      GET_NAME(ch), GET_NAME(vict), IN_ROOM(vict)->name);
  ch_printf(ch, "Se você deseja ser um JOGADOR ASSASSINO, você será...\r\n");
}


/* start one char fighting another (yes, it is horrible, I know... )  */
void set_fighting(Character * ch, Character * vict, skill_t skill)
{
  if (ch == vict)
    return;

  if (FIGHTING(ch)) {
    core_dump();
    return;
  }

  LIST_APPEND(combat_list, ch, l_combat);

  if (AFF_FLAGGED(ch, AFF_SLEEP))
    affect_from_char(ch, SPELL_SLEEP);

  FIGHTING(ch) = vict;
  FIGHTSK(ch) = skill;
  GET_POS(ch) = POS_FIGHTING;

  if (pk_flag)
    check_killer(ch, vict);
}



/* remove a char from the list of fighting chars */
void stop_fighting(Character * ch)
{
  if (ch == next_combat_list)
    next_combat_list = ch->l_combat.next;

  LIST_REMOVE(combat_list, ch, l_combat);
  FIGHTING(ch) = NULL;
  FIGHTSK(ch) = TYPE_UNDEFINED;
  GET_POS(ch) = POS_STANDING;
  update_pos(ch);
}


/* -- jr - 26/06/99 * Chaged corpse handling */
#define CORPSE_VNUM 5
void make_corpse(Character * ch)
{
  ObjProto *cprot;
  Object *corpse, *o, *next_o;
  Object *money;
  int i;

  if (!(cprot = get_obj_by_vnum(CORPSE_VNUM))) {
    flog(logError, 0, "Couldn't find corpse object.");
    return;
  }

  corpse = create_object(cprot);

  sprintf(buf2, "O corpo de %s está aqui.", GET_NAME(ch));
  GET_OBJ_ROOM_DESCR(corpse) = strdup(buf2);

  sprintf(buf2, "o corpo de %s", GET_NAME(ch));
  GET_OBJ_NAME(corpse) = strdup(buf2);

  GET_OBJ_WEIGHT(corpse) = GET_WEIGHT(ch) + IS_CARRYING_W(ch);
  if (IS_NPC(ch)) {
    OBJ_WEAR(corpse) = ITEM_WEAR_TAKE;
    GET_OBJ_TIMER(corpse) = max_npc_corpse_time;
  } else
    GET_OBJ_TIMER(corpse) = max_pc_corpse_time;

  /* transfer character's inventory to the corpse */
  LIST_FOR_SECURE(ch->carrying, o, next_o, l_content) {
    obj_from_char(o);
    obj_to_obj(o, corpse);
  }

  /* transfer character's equipment to the corpse */
  for (i = 0; i < NUM_WEARS; i++)
    if (GET_EQ(ch, i))
      obj_to_obj(unequip_char(ch, i), corpse);

  /* transfer gold */
  if (GET_GOLD(ch) > 0) {
    /* following 'if' clause added to fix gold duplication loophole */
    if (IS_NPC(ch) || DESC(ch)) {
      money = create_money(GET_GOLD(ch));
      obj_to_obj(money, corpse);
    }
    GET_GOLD(ch) = 0;
  }
  IS_CARRYING_N(ch) = 0;
  IS_CARRYING_W(ch) = 0;

  if (IS_PC(ch)) {
    GET_OBJ_VAL(corpse, 0) = GET_IDNUM(ch);
    obj_to_room(corpse, GET_HOME(ch)->ressurect);
    act("Uma enorme mão aparece e pega o corpo de $n em segurança.", TRUE, ch, 0, 0, TO_ROOM);
    act("Uma enorme mão aparece e delicadamente deixa $p no chão.", FALSE, 0, corpse, 0, TO_ROOM);
  } else
    obj_to_room(corpse, IN_ROOM(ch));
}


/* -- jr
 * Extract all objs from character, useful for disintegrate spell
 */
void junk_corpse(Character *ch)
{
  int i;
  Object *obj;

  while ((obj = LIST_HEAD(ch->carrying)))
    destroy_object(obj);

  for (i = 0; i < NUM_WEARS; i++)
    if (GET_EQ(ch, i))
      destroy_object(GET_EQ(ch, i));
}


/* When ch kills victim */
void change_alignment(Character * ch, Character * victim)
{
  /*
   * new alignment change algorithm: if you kill a monster with alignment A,
   * you move 1/16th of the way to having alignment -A.  Simple and fast.
   */
  GET_ALIGNMENT(ch) += (-GET_ALIGNMENT(victim) - GET_ALIGNMENT(ch)) / 16;
}



/* -- jr - 01/07/99 * Translation and removal of unnecessary code. */
void death_cry(Character * ch)
{
  int door;

  act("Você se arrepia ao escutar o grito de morte de $n.", FALSE, ch, 0, 0, TO_ROOM);

  for (door = 0; door < NUM_OF_DIRS; door++)
    if (CAN_GO(ch, door))
      send_to_room("Você se arrepia ao escutar o grito de morte de alguém.\r\n",
		   EXIT(ch, door)->room);
}



void raw_kill(Character * ch, int corpse)
{
  if (FIGHTING(ch))
    stop_fighting(ch);

  if (IS_SK_ACTIVE(ch))
    chUnLink(ch);
  if (IS_SK_PASSIVE(ch))
    chUnLink(SK_PASSIVE_CH(ch));

  CLR(AFF_FLAGS(ch), AFF_FLYING);

  while (ch->affected)
    affect_remove(ch, ch->affected);

  death_cry(ch);

  // -- jr - Mar 17, 2000 * Enhancement of player death
  if (IS_PC(ch)) {
    if (GET_LEVEL(ch) < LVL_IMMORT) {
      SET_BIT(PLR_FLAGS(ch), PLR_DEAD);
      GET_COND(ch, FULL) = -1;
      GET_COND(ch, THIRST) = -1;
    }
    GET_NUM_DEATH(ch)++;
    GET_HIT(ch) = 0;
    GET_MANA(ch) = 0;
    GET_MOVE(ch) = 0;

    if (!PLR_FLAGGED(ch, PLR_LOADROOM))
      GET_LOADROOM(ch) = NOWHERE;

    if (ch->desc)
      SET_BIT(DSC_FLAGS(ch->desc), DSC_PAUSE);

    write_aliases(ch);
  }

#ifdef PLUGIN_SUPPORT
  {
    Plugin *plg;

    if (IS_PC(ch)) {
      SLIST_FOR(loaded_plugins, plg)
	if (plg->on_pc_death)
	  plg->on_pc_death(ch);
    } else {
      SLIST_FOR(loaded_plugins, plg)
	if (plg->on_npc_death)
	  plg->on_npc_death(ch);
    }
  }
#endif

  if (IS_PC(ch) && (GET_LEVEL(ch) >= LVL_IMMORT)) {
    if (free_rent)
      Crash_rentsave(ch, 0);
    else
      Crash_quitsave(ch, 0);
  } else if (corpse)
    make_corpse(ch);
  else
    junk_corpse(ch);

  extract_char(ch);
}

void fake_kill(Character * ch)
{
  if (FIGHTING(ch))
    stop_fighting(ch);

  if (IS_SK_ACTIVE(ch))
    chUnLink(ch);
  if (IS_SK_PASSIVE(ch))
    chUnLink(SK_PASSIVE_CH(ch));

  while (ch->affected)
    affect_remove(ch, ch->affected);

  extract_char(ch);
}


void die(Character * ch, int corpse)
{
  exp_t this_lev, next_lev, exp_loss;

  if (IS_DEAD(ch)) {	/* -- jr - 27/06/99 * Sanity check! */
    log(logBrf | logError | logFile, LVL_GRGOD, "spirit of %s trying to die!",
	GET_NAME(ch));
    fake_kill(ch);
    return;
  }

  if (IS_PC(ch)) {
    if (!ROOM_FLAGGED(IN_ROOM(ch), ROOM_ARENA)) {
      this_lev = level_exp(GET_CLASS(ch), GET_LEVEL(ch) + 0);
      next_lev = level_exp(GET_CLASS(ch), GET_LEVEL(ch) + 1);
      exp_loss = MIN(GET_EXP(ch) / 4, next_lev - this_lev);
      gain_exp(ch, -exp_loss);
    }
    REMOVE_BIT(PLR_FLAGS(ch), PLR_KILLER | PLR_THIEF | PLR_H_THIEF);
  }

  raw_kill(ch, corpse);
}



void perform_group_gain(Character * ch, int base,
			     Character * victim)
{
  exp_t share, max_exp_gain;
  exp_t this_lev, next_lev, exp_dif;

  this_lev = (level_exp(GET_CLASS(ch), GET_LEVEL(ch) + 0));
  next_lev = (level_exp(GET_CLASS(ch), GET_LEVEL(ch) + 1));
  exp_dif = (next_lev - this_lev);

  if (GET_LEVEL(ch) <= 5)
    max_exp_gain = (exp_dif / 8);
  else if (GET_LEVEL(ch) <= 10)
    max_exp_gain = (exp_dif / 14);
  else
    max_exp_gain = (exp_dif / 20);

  share = MIN(max_exp_gain, MAX(1, base));

  if (GET_LEVEL(ch) > GET_LEVEL(victim))
    share -= MAX(0, (share * MIN(20, (GET_LEVEL(ch) - GET_LEVEL(victim)))) / 40);
  else
    share += MAX(0, (share * MIN(4, (GET_LEVEL(victim) - GET_LEVEL(ch)))) / 8);

  /* -- jr - 20/06/99 * Immortals receive no xp when killing mortals. */
  if (IS_IMMKILLER(ch) && !IS_IMMKILLER(victim))
    ch_printf(ch, "Você não recebe nenhuma experiência.\r\n");
  else {
    if (share > 1)
      ch_printf(ch, "Você recebe sua parte da experiência -- %lu pontos.\r\n", share);
    else
      ch_printf(ch, "Você recebe sua parte da experiência -- um mísero ponto!\r\n");
    gain_exp(ch, share);
  }

  change_alignment(ch, victim);
}


void group_gain(Character * ch, Character * victim)
{
  int tot_members, base, tot_gain;
  Character *k;
  Follower *f;

  if (!(k = ch->master))
    k = ch;

  if (AFF_FLAGGED(k, AFF_GROUP) && (IN_ROOM(k) == IN_ROOM(ch)))
    tot_members = 1;
  else
    tot_members = 0;

  for (f = k->followers; f; f = f->next)
    if (AFF_FLAGGED(f->follower, AFF_GROUP) && IN_ROOM(f->follower) == IN_ROOM(ch))
      tot_members++;

  /* round up to the next highest tot_members */
  tot_gain = (GET_EXP(victim) / 3) + tot_members - 1;

  if (IS_PC(victim))	/* -- jr - 22/08/99 */
    tot_gain = 0;

  if (tot_members >= 1)
    base = MAX(1, tot_gain / tot_members);
  else
    base = 0;

  if (AFF_FLAGGED(k, AFF_GROUP) && IN_ROOM(k) == IN_ROOM(ch))
    perform_group_gain(k, base, victim);

  for (f = k->followers; f; f = f->next)
    if (AFF_FLAGGED(f->follower, AFF_GROUP) && IN_ROOM(f->follower) == IN_ROOM(ch))
      perform_group_gain(f->follower, base, victim);
}


/* -- jr - 22/08/99 */
void solo_gain(Character * ch, Character * victim)
{
  exp_t exp, max_exp_gain;				/* -- jr - 11/06/99 */
  exp_t this_lev, next_lev, exp_dif;

  this_lev = (level_exp(GET_CLASS(ch), GET_LEVEL(ch) + 0));
  next_lev = (level_exp(GET_CLASS(ch), GET_LEVEL(ch) + 1));
  exp_dif = (next_lev - this_lev);

  if (GET_LEVEL(ch) <= 5)
    max_exp_gain = (exp_dif / 8);
  else if (GET_LEVEL(ch) <= 10)
    max_exp_gain = (exp_dif / 14);
  else
    max_exp_gain = (exp_dif / 20);

  exp = MIN(max_exp_gain, GET_EXP(victim) / 3);

  /* Calculate level-difference bonus */
  /* -- jr - 09/07/99 * Less xp for kill someone with a smaller level */
  if (GET_LEVEL(ch) > GET_LEVEL(victim))
    exp -= MAX(0, (exp * MIN(20, (GET_LEVEL(ch) - GET_LEVEL(victim)))) / 40);
  else
    exp += MAX(0, (exp * MIN(4, (GET_LEVEL(victim) - GET_LEVEL(ch)))) / 8);

  /* -- jr - 20/06/99
   * A mortal that kills an immortal receives 30% more experience
   */
  if (!IS_IMMKILLER(ch) && IS_IMMKILLER(victim))
    exp *= 1.15;
  exp = MAX(exp, 1);

  if (IS_PC(ch) && IS_PC(victim))
    exp = 0;	/* -- jr - 09/07/99 * No xp if PC killing */

  if (exp > 1)
    ch_printf(ch, "Você recebeu %lu pontos de experiência.\r\n", exp);
  else if (exp == 1)
    ch_printf(ch, "Você recebeu um mísero ponto de experiência.\r\n");
  else
    ch_printf(ch, "Você não recebeu nenhuma experiência.\r\n");

  if (exp)
    gain_exp(ch, exp);

  change_alignment(ch, victim);
}


char *replace_string(const char *str, const char *form1, const char *form2,
		     const char *form3, const char *form4, const char *form5)
{
  static char buf[256];
  char *cp = buf;

  for (; *str; str++) {
    if (*str == '#') {
      switch (*(++str)) {
      case '1':
	for (; *form1; *(cp++) = *(form1++));
	break;
      case '2':
	for (; *form2; *(cp++) = *(form2++));
	break;
      case '3':
	for (; *form3; *(cp++) = *(form3++));
	break;
      case '4':
	for (; *form4; *(cp++) = *(form4++));
	break;
      case '5':
	for (; *form5; *(cp++) = *(form5++));
	break;
      default:
	*(cp++) = '#';
	break;
      }
    } else
      *(cp++) = *str;

    *cp = 0;
  }				/* For */

  return (buf);
}


/* message for doing damage with a weapon
 * -- jr - Mar 16, 2000 * Translation and addition of more messages
 */
void dam_message(int dam, Character * ch, Character * victim,
		      int w_type)
{
  char *buf;
  int msgnum;
  int vh = GET_MAX_HIT(victim);

  static struct dam_weapon_type {
    const char *to_room;
    const char *to_char;
    const char *to_victim;
  } dam_weapons[] = {

    /*
     * #1 for indicative (i.e. "golpeia")
     * #2 for infinitive (i.e. "golpear")
     * #3 for possessive noun (i.e. "seu")
     * #4 for article (i.e. "o")
     * #5 for noun (i.e. "golpe")
     */

    { /* 0 */
      "$n tenta #2 $N, mas erra.",
      "Você tenta #2 $N, mas erra.",
      "$n tenta #2 você, mas erra."
    },

    { /* 1 */
      "$n faz cócegas em $N tentando #2 $L.",
      "Você faz cócegas em $N ao tentar #2 $L.",
      "$n faz cócegas em você, tentando lhe #2."
    },

    { /* 2 */
      "Com muita dificuldade, $n #1 $N.",
      "Com muita dificuldade, você #1 $N.",
      "Com muita dificuldade, $n #1 você."
    },

    { /* 3 */
      "$n #1 $N.",
      "Você #1 $N.",
      "$n #1 você."
    },

    { /* 4 */
      "$n #1 $N com força.",
      "Você #1 $N com força.",
      "$n #1 você com força."
    },

    { /* 5 */
      "$n #1 $N com muita força.",
      "Você #1 $N com muita força.",
      "$n #1 você com muita força."
    },

    { /* 6 */
      "$n #1 $N extremamente forte.",
      "Você #1 $N extremamente forte.",
      "$n #1 você extremamente forte."
    },

    { /* 7 */
      "$n massacra $N com #3 #5.",
      "Você massacra $N com #3 #5.",
      "$n massacra você com #3 #5."
    },

    { /* 8 */
      "$n esmigalha $N com #3 forte #5!",
      "Você esmigalha $N com #3 forte #5!",
      "$n esmigalha você com #3 forte #5!"
    },

    { /* 9 */
      "$n estraçalha $N com #3 poderos#4 #5!",
      "Você estraçalha $N com #3 poderos#4 #5!",
      "$n estraçalha você com #3 poderos#4 #5!"
    },

    { /* 10 */
      "$n ANIQUILA $N com #3 #5 mortal!!",
      "Você ANIQUILA $N com #3 #5 mortal!!",
      "$n ANIQUILA você com #3 #5 mortal!!"
    },

    { /* 11 */
      "$n EXTERMINA $N com #3 #5 mortal!!",
      "Você EXTERMINA $N com #3 #5 mortal!!",
      "$n EXTERMINA você com #3 #5 mortal!!"
    }

  };


  w_type -= TYPE_HIT;		/* Change to base of table with text */

  if (dam == 0)             msgnum = 0;
  else if (dam <= vh * .01) msgnum = 1;
  else if (dam <= vh * .02) msgnum = 2;
  else if (dam <= vh * .05) msgnum = 3;
  else if (dam <= vh * .08) msgnum = 4;
  else if (dam <= vh * .12) msgnum = 5;
  else if (dam <= vh * .28) msgnum = 6;
  else if (dam <= vh * .35) msgnum = 7;
  else if (dam <= vh * .50) msgnum = 8;
  else if (dam <= vh * .70) msgnum = 9;
  else if (dam <= vh * .90) msgnum = 10;
  else                      msgnum = 11;

  /* damage message to onlookers */
  buf = replace_string(dam_weapons[msgnum].to_room,
	  attack_hit_text[w_type].form1, attack_hit_text[w_type].form2,
	  attack_hit_text[w_type].form3, attack_hit_text[w_type].form4,
	  attack_hit_text[w_type].form5);
  act(buf, FALSE, ch, NULL, victim, TO_NOTVICT);

  /* damage message to damager */
  send_to_char("&-y", ch);
  buf = replace_string(dam_weapons[msgnum].to_char,
	  attack_hit_text[w_type].form1, attack_hit_text[w_type].form2,
	  attack_hit_text[w_type].form3, attack_hit_text[w_type].form4,
	  attack_hit_text[w_type].form5);
  act(buf, FALSE, ch, NULL, victim, TO_CHAR);
  send_to_char("&-n", ch);

  /* damage message to damagee */
  send_to_char("&-r", victim);
  buf = replace_string(dam_weapons[msgnum].to_victim,
	  attack_hit_text[w_type].form1, attack_hit_text[w_type].form2,
	  attack_hit_text[w_type].form3, attack_hit_text[w_type].form4,
	  attack_hit_text[w_type].form5);
  act(buf, FALSE, ch, NULL, victim, TO_VICT | TO_SLEEP);
  send_to_char("&-n", victim);
}


/*
 * message for doing damage with a spell or skill
 *  C3.0: Also used for weapon damage on miss and death blows
 */
int skill_message(int dam, Character * ch, Character * vict,
		      int attacktype)
{
  int i, j, nr;
  struct message_type *msg;

  Object *weap = GET_EQ(ch, WEAR_WIELD);

  for (i = 0; i < MAX_MESSAGES; i++) {
    if (fight_messages[i].a_type == attacktype) {
      nr = dice(1, fight_messages[i].number_of_attacks);
      for (j = 1, msg = fight_messages[i].msg; (j < nr) && msg; j++)
	msg = msg->next;

      if (dam != 0) {
	if (GET_POS(vict) == POS_DEAD) {
          if (msg->die_msg.attacker_msg) {
	    send_to_char("&-y", ch);
	    act(msg->die_msg.attacker_msg, FALSE, ch, weap, vict, TO_CHAR);
	    send_to_char("&-n", ch);
	  }

	  send_to_char("&-r", vict);
	  act(msg->die_msg.victim_msg, FALSE, ch, weap, vict, TO_VICT | TO_SLEEP);
	  send_to_char("&-n", vict);

	  act(msg->die_msg.room_msg, FALSE, ch, weap, vict, TO_NOTVICT);
	} else {
          if (msg->hit_msg.attacker_msg) {
	    send_to_char("&-y", ch);
	    act(msg->hit_msg.attacker_msg, FALSE, ch, weap, vict, TO_CHAR);
	    send_to_char("&-n", ch);
	  }

	  send_to_char("&-r", vict);
	  act(msg->hit_msg.victim_msg, FALSE, ch, weap, vict, TO_VICT | TO_SLEEP);
	  send_to_char("&-n", vict);

	  act(msg->hit_msg.room_msg, FALSE, ch, weap, vict, TO_NOTVICT);
	}
      } else if (IS_PC(vict) && (GET_LEVEL(vict) >= LVL_IMMORT)) {
	act(msg->god_msg.attacker_msg, FALSE, ch, weap, vict, TO_CHAR);
	act(msg->god_msg.victim_msg, FALSE, ch, weap, vict, TO_VICT);
	act(msg->god_msg.room_msg, FALSE, ch, weap, vict, TO_NOTVICT);
      } else if (ch != vict) {	/* Dam == 0 */
	send_to_char("&-y", ch);
	act(msg->miss_msg.attacker_msg, FALSE, ch, weap, vict, TO_CHAR);
	send_to_char("&-n", ch);

	send_to_char("&-r", vict);
	act(msg->miss_msg.victim_msg, FALSE, ch, weap, vict, TO_VICT | TO_SLEEP);
	send_to_char("&-n", vict);

	act(msg->miss_msg.room_msg, FALSE, ch, weap, vict, TO_NOTVICT);
      } else
	return (0);
      return (1);
    }
  }
  return (0);
}

/* -- jr - 16/06/99 * Updated damage function.
 *
 * Alert: As of bpl14, this function returns the following codes:
 *	< 0	Victim died.
 *	= 0	No damage.
 *	> 0	How much damage done.
 */
int damage(Character * ch, Character * victim, int dam, int attacktype)
{
  if (GET_POS(victim) <= POS_DEAD) {
    if (victim->extract)
      return (-1);

    log(logError, 0, "Attempt to damage corpse '%s' in room #%d by %s.",
	GET_NAME(victim), IN_ROOM(victim)->vnum, GET_NAME(ch));

    if (attacktype != SPELL_FIRESHIELD && attacktype != SPELL_THISTLECOAT)
      die(victim, attacktype != SPELL_DISINTEGRATE);

    return (-1);
  }

  if (!can_fight(ch, victim)) {
    if (FIGHTING(ch) && (FIGHTING(ch) == victim))
      stop_fighting(ch);
    if (FIGHTING(victim) && (FIGHTING(victim) == ch))
      stop_fighting(victim);
    return (0);
  }

  if (FIGHTING(ch) == NULL && MOB_FLAGGED(victim, MOB_SPEC) &&
      mob_event_special(ch, victim, spEvFight)) {
    if (FIGHTING(victim) && (FIGHTING(victim) == ch))
      stop_fighting(victim);
    return (0);
  }

  if (IS_PC_GOD(victim))	/* No-one can damage a god */
    dam = 0;
  if ((IS_PC_IMM(victim)) &&	/* To damage an Immortal-PC */
      (!IS_IMMKILLER(ch)))	/*   The damager needs to be an ImmKiller */
    dam = 0;
  if ((IS_PC_MORT(victim)) &&	/* To damage an Mortal-PC */
      (IS_PC_IMM(ch)))		/*   The damager can't be an Immortal */
    dam = 0;

  if (pk_flag)
    check_killer(ch, victim);

  if (victim != ch) {
    if ((GET_POS(ch) > POS_STUNNED) && (FIGHTING(ch) == NULL)) {
      set_fighting(ch, victim, attacktype);
    }

    if ((GET_POS(victim) > POS_STUNNED) && (FIGHTING(victim) == NULL)) {
      set_fighting(victim, ch, TYPE_UNDEFINED);
      if (MOB_FLAGGED(victim, MOB_MEMORY) && IS_PC(ch))
	remember(victim, ch);
    }
  }

  if (victim->master == ch)
    stop_follower(victim);

  if (AFF_FLAGGED(ch, AFF_INVISIBLE) || AFF_FLAGGED(ch, AFF_HIDE))
    appear(ch);

  if (AFF_FLAGGED(victim, AFF_STONESKIN)) {
    dam = 0;		/* no damage when using stoneskin */
    one_affect_update(victim, SPELL_STONESKIN);
  } else {
    if (dam >= 2 && AFF_FLAGGED(victim, AFF_SANCTUARY))
      dam /= 2;		/* 1/2 damage when sanctuary */
    if (dam >= 4) {	/* alignment protection */
      if ((IS_EVIL(ch) && AFF_FLAGGED(victim, AFF_PROTECT_EVIL)) ||
	  (IS_GOOD(ch) && AFF_FLAGGED(victim, AFF_PROTECT_GOOD)))
	dam *= 0.80;
    }
  }

  if (pk_flag)
    if (PLR_FLAGGED(ch, PLR_KILLER) && (ch != victim))
      dam /= 2;

  dam = MAX(dam, 0);

  /* -- jr - Mar 16, 2000 * Fireshield protection */
  /* -- mp - Nov 05, 2001 * Added Thistlecoat protection */
  if ((attacktype == SPELL_FIRESHIELD ||
       attacktype == SPELL_THISTLECOAT) && (dam > GET_HIT(victim)))
    dam = MAX(GET_HIT(victim), 0);

  GET_HIT(victim) -= dam;
  update_pos(victim);

  /*
   * skill_message sends a message from the messages file in lib/misc.
   * dam_message just sends a generic "You hit $n extremely hard.".
   * skill_message is preferable to dam_message because it is more
   * descriptive.
   *
   * If we are _not_ attacking with a weapon (i.e. a spell), always use
   * skill_message. If we are attacking with a weapon: If this is a miss or a
   * death blow, send a skill_message if one exists; if not, default to a
   * dam_message. Otherwise, always send a dam_message.
   */
  if (attacktype != TYPE_UNDEFINED) {
    if (!IS_WEAPON(attacktype))
      skill_message(dam, ch, victim, attacktype);
    else {
      if (GET_POS(victim) == POS_DEAD || dam == 0) {
	if (!skill_message(dam, ch, victim, attacktype))
	  dam_message(dam, ch, victim, attacktype);
      } else
	dam_message(dam, ch, victim, attacktype);
    }
  }

  if ((ch != victim) && (IS_NPC(ch) || IS_NPC(victim)) &&
      (!IS_IMMKILLER(ch) || IS_IMMKILLER(victim)))
    gain_exp(ch, GET_LEVEL(victim) * dam / 6);		// TODO: Better formula

  /*
   * Trigger event-driven special procedures.
   */
  if (GET_POS(victim) == POS_DEAD) {
    mob_event_special(ch, victim, spEvDeath);
    mob_event_special(victim, ch, spEvKill);
  }

  switch (GET_POS(victim)) {
    case POS_MORTALLYW:
      act("$n está mortalmente ferid$r, e vai morrer logo, se não for medicad$r.", TRUE, victim, NULL, NULL, TO_ROOM);
      act("Você está mortalmente ferid$r, e vai morrer logo, se não medicad$r.", TRUE, victim, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    case POS_INCAP:
      act("$n está incapacitad$r e vai morrer lentamente, se não for medicad$r.", TRUE, victim, NULL, NULL, TO_ROOM);
      act("Você está incapacitad$r e vai morrer lentamente, se não for medicad$r.", TRUE, victim, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    case POS_STUNNED:
      act("$n está atordoad$r, mas provavelmente irá recuperar a consiencia novamente.", TRUE, victim, NULL, NULL, TO_ROOM);
      act("Você está atordoad$r, mas provavelmente irá recuperar a consciencia novamente.", TRUE, victim, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;
    case POS_DEAD:
      act("$n está mort$r!  R.I.P.", FALSE, victim, NULL, NULL, TO_ROOM);
      act("Você está mort$r!  Sinto muito...\r\n", TRUE, victim, NULL, NULL, TO_CHAR | TO_SLEEP);
      break;

    default:			/* >= POSITION SLEEPING */
      if (dam > (GET_MAX_HIT(victim) / 4))
	send_to_char("Isto realmente DOEU!\r\n", victim);

      if (GET_HIT(victim) < (GET_MAX_HIT(victim) / 4)) {
	ch_printf(victim, "&+rVocê espera que seus ferimentos parem de SANGRAR tanto!&+n\r\n");
	if (ch != victim && MOB_FLAGGED(victim, MOB_WIMPY))
	  do_flee(victim, NULL, 0, 0);
      }

      if (IS_PC(victim) && GET_WIMP_LEV(victim) && (victim != ch) &&
	  GET_HIT(victim) < GET_WIMP_LEV(victim) && GET_HIT(victim) > 0) {
	ch_printf(victim, "Você se desespera e tenta fugir!\r\n");
	do_flee(victim, NULL, 0, 0);
      }
      break;
  }

   /* Help out poor linkless people who are attacked */
  if (ch != victim && IS_PC(victim) && GET_POS(victim) > POS_STUNNED &&
      (victim->desc == NULL || DSC_FLAGGED(victim->desc, DSC_AFK))) {
    do_flee(victim, NULL, 0, 0);
    if (FIGHTING(victim)) {
      act("Você é resgatad$r por forças divinas.", FALSE, victim, NULL, NULL, TO_CHAR);
      act("$n é resgatad$r por forças divinas.", FALSE, victim, NULL, NULL, TO_ROOM);
      GET_WAS_IN(victim) = IN_ROOM(victim);
      char_from_room(victim);
      char_to_room(victim, r_limbo);
    }
  }

  if ((GET_POS(victim) <= POS_STUNNED) && (FIGHTING(victim) != NULL))
    stop_fighting(victim);

  if (GET_POS(victim) == POS_DEAD) {
    if ((ch != victim) && (IS_NPC(victim) || victim->desc)) {
      /* -- jr - 20/06/99 * Immortals receive no xp when killing mortals. */
      if (IS_IMMKILLER(ch) && !IS_IMMKILLER(victim))
        send_to_char("Você não recebe nenhuma experiência.\r\n", ch);
      else if (AFF_FLAGGED(ch, AFF_GROUP))
	group_gain(ch, victim);
      else {
        solo_gain(ch, victim);
      }
    }

    if (IS_PC(victim)) {
      switch (attacktype) {
	case TYPE_SUFFERING:
	  log(logBrf | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(victim)),
	      "(RIP) %s died at %s (suffering).",
	      GET_NAME(victim), IN_ROOM(victim)->name);
	  break;
	case TYPE_HUNGRY:
	  log(logBrf | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(victim)),
	      "(RIP) %s died at %s (hungry).",
	      GET_NAME(victim), IN_ROOM(victim)->name);
	  break;
	case TYPE_THIRSTY:
	  log(logBrf | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(victim)),
	      "(RIP) %s died at %s (thirsty).",
	      GET_NAME(victim), IN_ROOM(victim)->name);
	  break;
	case TYPE_FALLING:
	  log(logBrf | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(victim)),
	      "(RIP) %s died at %s (falling to the ground).",
	      GET_NAME(victim), IN_ROOM(victim)->name);
	  break;
	default:
	  log(logBrf | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(victim)),
	      "(RIP) %s killed by %s at %s", GET_NAME(victim),
	      GET_NAME(ch), IN_ROOM(victim)->name);
	  break;
      }

      if (MOB_FLAGGED(ch, MOB_MEMORY))
	forget(ch, victim);
    }

    die(victim, attacktype != SPELL_DISINTEGRATE);
    return (-1);
  }

  return (dam);
}



void hit(Character * ch, Character * victim, int type)
{
  Object *wielded = GET_EQ(ch, WEAR_WIELD);
  int w_type, victim_ac, calc_thaco, dam, diceroll, totdam;
  int wpnprof = 0, nham = 0;

  /* Do some sanity checking, in case someone flees, etc. */
  if (IN_ROOM(ch) != IN_ROOM(victim)) {
    if (FIGHTING(ch) && FIGHTING(ch) == victim)
      stop_fighting(ch);
    return;
  }

  /* Find the weapon type (for display purposes only) */
  if (wielded && GET_OBJ_TYPE(wielded) == ITEM_WEAPON)
    w_type = GET_OBJ_VAL(wielded, 3) + TYPE_HIT;
  else {
    if (IS_NPC(ch) && (MOBILE(ch)->attack_type != 0))
      w_type = MOBILE(ch)->attack_type + TYPE_HIT;
    else
      w_type = TYPE_HIT;
  }

  /* Skill bonuses */
  if (IS_PC(ch)) {
    if (wielded && GET_OBJ_TYPE(wielded) == ITEM_WEAPON)
      wpnprof = get_weapon_prof(ch, wielded);
    nham = get_nighthammer(ch, true);
  }

  if (IS_MOUNTED(ch) && MOUNTED(ch) == victim) { /* NEW */
    ch_printf(victim, "Sua montaria lhe atira longe!\r\n");
    ch_printf(ch, "Você atira seu montador longe!\r\n");
    act("$n cai das costas de $N.", TRUE, victim, 0, ch, TO_NOTVICT);
    chUnLink(victim);
    if (check_fly(victim))
      return;
  }

  calc_thaco = compute_thaco(ch);

  /* Calculate the raw armor including magic armor.  Lower AC is better. */
  victim_ac = compute_armor_class(victim) / 10;

  /* roll the dice and take your chances... */
  diceroll = number(1, 20);

  /* decide whether this is a hit or a miss */
  if (AWAKE(victim) && diceroll < 20 &&
      (diceroll == 1 ||	(calc_thaco - diceroll) > victim_ac)) {
    /* the attacker missed the victim */
    if (type == SKILL_BACKSTAB)
      damage(ch, victim, 0, SKILL_BACKSTAB);
    else
      damage(ch, victim, 0, w_type);

    return;
  }

  /* okay, we know the guy has been hit.  now calculate damage. */

  /* Start with the damage bonuses: the damroll and strength apply */
  dam = str_app[STRENGTH_APPLY_INDEX(ch)].todam;
  dam += GET_DAMROLL(ch);
  dam += nighthammer_info[nham].to_dam;

  /* Maybe holding arrow? */
  if (wielded && GET_OBJ_TYPE(wielded) == ITEM_WEAPON) {
    /* Add weapon-based damage if a weapon is being wielded */
    dam += dice(GET_OBJ_VAL(wielded, 1), GET_OBJ_VAL(wielded, 2));
    dam += wpn_prof[wpnprof].to_dam;
  } else {
    /* If no weapon, add bare hand damage instead */
    if (IS_NPC(ch)) {
      dam += dice(MOBILE(ch)->bhd.num, MOBILE(ch)->bhd.size);
    } else
      dam += number(0, 2);	/* Max 2 bare hand damage for players */
  }

  /*
   * Include a damage multiplier if victim isn't ready to fight:
   *
   * Position sitting  1.33 x normal
   * Position resting  1.66 x normal
   * Position sleeping 2.00 x normal
   * Position stunned  2.33 x normal
   * Position incap    2.66 x normal
   * Position mortally 3.00 x normal
   *
   * Note, this is a hack because it depends on the particular
   * values of the POSITION_XXX constants.
   *
   * -- jr - TODO: Check damage caused when victim is in MEDITATE position.
   */
  if (GET_POS(victim) < POS_FIGHTING)
    dam *= 1 + (POS_FIGHTING - GET_POS(victim)) / 3;

  dam = MAX(1, dam);		/* at least 1 hp damage min per hit */

  if (type == SKILL_BACKSTAB) {
    dam *= backstab_mult(GET_LEVEL(ch));
    totdam = damage(ch, victim, dam, SKILL_BACKSTAB);
  } else
    totdam = damage(ch, victim, dam, w_type);

  if (totdam < 0)
    return;

  /*
   * Poisoned weapons.
   */
  if (wielded && GET_OBJ_TYPE(wielded) == ITEM_WEAPON &&
      OBJ_FLAGGED(wielded, ITEM_POISONED)) {
    ChAffection af;

    af.type = SPELL_POISON;
    af.modifier = -2;
    af.location = APPLY_STR;
    CLRALL(af.bitvector);
    SET(af.bitvector, AFF_POISON);

    if (AFF_FLAGGED(victim, AFF_POISON))
      af.duration = 1;
    else {
      af.duration = number(2, 5);
      act("Você se sente doente.", FALSE, victim, 0, ch, TO_CHAR);
      act("$n fica muito doente!", TRUE, victim, 0, ch, TO_ROOM);
    }

    affect_join(victim, &af, TRUE, FALSE, FALSE, FALSE);

    if (number(0, 3) == 0)
      REMOVE_BIT(OBJ_FLAGS(wielded), ITEM_POISONED);
  }

  /* Counter-attack spells */
  if (totdam > 0 &&
      !AFF_FLAGGED(ch, AFF_FIRESHIELD) &&
      !AFF_FLAGGED(ch, AFF_THISTLECOAT)) {

    /* -- jr - Mar 16, 2000 */
    if (AFF_FLAGGED(victim, AFF_FIRESHIELD)) {
      if (mag_savingthrow(ch, SAVING_SPELL))
	damage(victim, ch, totdam / 2, SPELL_FIRESHIELD);
      else
	damage(victim, ch, totdam, SPELL_FIRESHIELD);
    }

    /* -- mp - Nov 05, 2001 */
    else if (AFF_FLAGGED(victim, AFF_THISTLECOAT)) {
      if (mag_savingthrow(ch, SAVING_SPELL))
	damage(victim, ch, totdam / 3, SPELL_THISTLECOAT);
      else
	damage(victim, ch, totdam, SPELL_THISTLECOAT);
    }
  }
}



/* control the fights going on.  Called every 2 seconds from comm.c. */
void perform_violence(void)
{
  Character *ch;
  int num_of_attacks = 1, loop_attacks;

  LIST_FOR_SECURE(combat_list, ch, next_combat_list, l_combat) {
    if (FIGHTING(ch) == NULL || IN_ROOM(ch) != IN_ROOM(FIGHTING(ch))) {
      stop_fighting(ch);
      continue;
    }

    if (IS_NPC(ch)) {
      if (GET_MOB_WAIT(ch) > 0) {
	GET_MOB_WAIT(ch) -= PULSE_VIOLENCE;
	continue;
      }
      GET_MOB_WAIT(ch) = 0;
      if (GET_POS(ch) < POS_FIGHTING) {
	GET_POS(ch) = POS_FIGHTING;
	act("$n se levanta!", TRUE, ch, 0, 0, TO_ROOM);
      }
      if (IS_SEIZED(ch))
	chUnLink(SEIZED_BY(ch));
      if (IS_SEIZING(ch))
	chUnLink(ch);
      if (IS_BFLIPPED(ch) && FIGHTING(ch) == SK_PASSIVE_CH(ch)) {
	stop_fighting(ch);
	continue;
      }
      if (IS_BFLIPPING(ch))
	chUnLink(ch);
    }

    if (GET_POS(ch) < POS_FIGHTING) {
      act("Você não pode lutar sentad$r!!", FALSE, ch, NULL, NULL, TO_CHAR);
      continue;
    } else if (IS_SEIZED(ch)) {
      act("Você está imobilizad$r!!", FALSE, ch, NULL, NULL, TO_CHAR);
      continue;
    } else if (IS_SEIZING(ch)) {
      continue;
    } else if (IS_BFLIPPING(ch)) {
      continue;
    }

    num_of_attacks = attacks_per_round(ch);

    for (loop_attacks = 0; loop_attacks < num_of_attacks && FIGHTING(ch); loop_attacks++)
      hit(ch, FIGHTING(ch), TYPE_UNDEFINED);

    if (IS_MOB(ch) && !ch->extract) {
      /*
       * Trigger event-driven special procedures.
       */
      if (FIGHTING(ch) && MOB_FLAGGED(FIGHTING(ch), MOB_SPEC))
	mob_event_special(ch, FIGHTING(ch), spEvHit);
      if (MOB_FLAGGED(ch, MOB_SPEC))
	mob_event_special(ch, ch, spEvRound);
    }
  }
}

/* -- jr - 24/08/99 * Weapon Proficiencies -- (C) 1999 by Fabrizio Baldi */
int get_weapon_prof(Character *ch, Object *wield)
{
  int value = 0, bonus = 0, learned = 0, type = -1;

  /* No mobs here */
  if (IS_NPC(ch))
    return (bonus);

  /* Only current class warriors gain bonuses
   *
   * Other classes should use weapon proficientes too.
   *  -- jr - Mar 17, 2001
   *
  if (!IS_WARRIOR(ch) && (GET_LEVEL(ch) < LVL_IMMORT))
    return (bonus);
   *
   */

  value = GET_OBJ_VAL(wield, 3) + TYPE_HIT;
  switch (value) {
    case TYPE_SLASH:
      type = SKILL_WEAPON_SWORDS;
      break;

    case TYPE_STING:
    case TYPE_PIERCE:
    case TYPE_STAB:
      type = SKILL_WEAPON_DAGGERS;
      break;

    case TYPE_THRASH:
    case TYPE_WHIP:
      type = SKILL_WEAPON_WHIPS;
      break;

    case TYPE_CLAW:
      type = SKILL_WEAPON_TALONOUS_ARMS;
      break;

    case TYPE_BLUDGEON:
    case TYPE_MAUL:
    case TYPE_POUND:
    case TYPE_CRUSH:
      type = SKILL_WEAPON_BLUDGEONS;
      break;

    case TYPE_HIT:
    case TYPE_PUNCH:
    case TYPE_BITE:
    case TYPE_BLAST:
      type = SKILL_WEAPON_EXOTICS;
      break;

    default:
      type = -1;
      break;
  }

  if (type != -1) {
    if ((learned = GET_SKILL_PRAC(ch, type)) != 0) {
      if (learned <= 20)
	bonus = 1;
      else if (learned <= 40)
	bonus = 2;
      else if (learned <= 60)
	bonus = 3;
      else if (learned <= 80)
	bonus = 4;
      else if (learned <= 85)
	bonus = 5;
      else if (learned <= 90)
	bonus = 6;
      else if (learned <= 95)
	bonus = 7;
      else if (learned <= 99)
	bonus = 8;
      else
	bonus = 9;
    } else if (GET_LEVEL(ch) >= spell_info[type].min_level[(int) GET_CLASS(ch)]) {
      /*
       * warriors are less effective with weapons that they don't know
       * and have penalities to hitroll & damroll (-2 & -2)
       */
      bonus = 10;
    }
  }
  return (bonus);
}


/* -- jr - Oct 07, 2001 */
#define NIGHTHAMMER_LVL 50
int get_nighthammer(Character *ch, bool real) {
  int mod, learned;

  if (IS_NPC(ch))
    return (0);

  if (GET_LEVEL(ch) < NIGHTHAMMER_LVL)
    return (0);

  if (!(learned = GET_SKILL_PRAC(ch, SKILL_NIGHTHAMMER)))
    return (0);

  if (mud.time.hours > 4 && mud.time.hours < 21)
    return (0);

  mod = 1;
  mod += (mud.time.hours < 4 || mud.time.hours > 21);
  mod += ((GET_LEVEL(ch) - NIGHTHAMMER_LVL) / 8);
  mod = MIN(mod, 8);

  if (real && number(0, 101) > learned)
    mod--;

  return (RANGE(mod, 0, 8));
}


/*
 * Functions used for combat simulation.
 */
static int avgdam(Character *ch)
{
  Object *wielded = GET_EQ(ch, WEAR_WIELD);
  int dam = 0;

  if (wielded && GET_OBJ_TYPE(wielded) == ITEM_WEAPON) {
    dam = GET_OBJ_VAL(wielded, 1) * (GET_OBJ_VAL(wielded, 2) + 1) / 2.0;
  } else if (IS_NPC(ch)) {
    dam = MOBILE(ch)->bhd.num * (MOBILE(ch)->bhd.size + 1) / 2.0;
  } else {
    dam = 1;
  }

  dam += GET_DAMROLL(ch);

  if (dam <= 0)
    dam = 1;

  return (dam);
}


/*
 * Function to compare two fighters, using a combat simulation.
 * Used in CONSIDER.
 */
int fightcmp(Character *ch, Character *vict)
{
  struct {
    int thaco, dam, apr, ac, hp, hitp, rounds;
  } chcmb, victcmb;

  chcmb.thaco = compute_thaco(ch);
  chcmb.dam = avgdam(ch);
  chcmb.apr = attacks_per_round(ch);
  chcmb.ac = compute_armor_class(ch) / 10;
  chcmb.hp = GET_HIT(ch);

  victcmb.thaco = compute_thaco(vict);
  victcmb.dam = avgdam(vict);
  victcmb.apr = attacks_per_round(vict);
  victcmb.ac = compute_armor_class(vict) / 10;
  victcmb.hp = GET_HIT(vict);

  chcmb.hitp = MIN(19, MAX(1, 21 + victcmb.ac - chcmb.thaco));
  victcmb.hitp = MIN(19, MAX(1, 21 + chcmb.ac - victcmb.thaco));

  chcmb.rounds = (victcmb.hp / (chcmb.dam * chcmb.apr)) * 20 / chcmb.hitp;
  victcmb.rounds = (chcmb.hp / (victcmb.dam * victcmb.apr)) * 20 / victcmb.hitp;

#if 0
  ch_printf(ch, "             você   %s\r\n", GET_NAME(vict));
  ch_printf(ch, "THAC0:       %6d %6d\r\n", chcmb.thaco, victcmb.thaco);
  ch_printf(ch, "Dano médio:  %6d %6d\r\n", chcmb.dam, victcmb.dam);
  ch_printf(ch, "Ataques:     %6d %6d\r\n", chcmb.apr, victcmb.apr);
  ch_printf(ch, "Armadura:    %6d %6d\r\n", chcmb.ac, victcmb.ac);
  ch_printf(ch, "Saúde:       %6d %6d\r\n", chcmb.hp, victcmb.hp);
  ch_printf(ch, "Prob acerto: %6d %6d\r\n", chcmb.hitp, victcmb.hitp);
  ch_printf(ch, "\nVocê pode matar %s em %d rounds.\r\n", GET_NAME(vict), chcmb.rounds);
  ch_printf(ch, "%s pode matar você em %d rounds.\r\n", GET_NAME(vict), victcmb.rounds);
#endif

  return (chcmb.rounds - victcmb.rounds);
}
