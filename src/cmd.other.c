/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmd.other.c
 *  Usage: Miscellaneous player-level commands
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "zone.h"
#include "room.h"
#include "mobile.h"
#include "object.h"

#include "interpreter.h"
#include "special.h"
#include "handler.h"
#include "fight.h"
#include "db.h"
#include "spells.h"
#include "house.h"
#include "constants.h"
#include "color.h"
#include "alias.h"
#include "informative.h"

/* Command definitions ______________________________________________________ */
game_command_func do_quit;
game_command_func do_mount;
game_command_func do_unmount;
game_command_func do_save;
game_command_func do_not_here;
game_command_func do_sneak;
game_command_func do_hide;
game_command_func do_bandage;
game_command_func do_steal;
game_command_func do_seize;
game_command_func do_spy;
game_command_func do_envenom;
game_command_func do_practice;
game_command_func do_visible;
game_command_func do_title;
game_command_func do_group;
game_command_func do_ungroup;
game_command_func do_report;
game_command_func do_split;
game_command_func do_use;
game_command_func do_wimpy;
game_command_func do_display;
game_command_func do_gen_write;
game_command_func do_prf_tog;
game_command_func do_gen_tog;
game_command_func do_lang;
game_command_func do_away;
game_command_func do_recall;

Command cmd_ascii	= { 0, POS_DEAD, do_prf_tog };
Command cmd_autoexit	= { 0, POS_DEAD, do_prf_tog };
Command cmd_away	= { 1, POS_DEAD, do_away };
Command cmd_bandage	= { 1, POS_STANDING, do_bandage };
Command cmd_balance	= { 1, POS_STANDING, do_not_here };
Command cmd_brief	= { 0, POS_DEAD, do_prf_tog };
Command cmd_buy		= { 0, POS_STANDING, do_not_here };
Command cmd_bug		= { 0, POS_DEAD, do_gen_write };
Command cmd_check	= { 1, POS_STANDING, do_not_here };
Command cmd_compact	= { 0, POS_DEAD, do_prf_tog };
Command cmd_deposit	= { 1, POS_STANDING, do_not_here };
Command cmd_display	= { 0, POS_DEAD, do_display };
Command cmd_envenom	= { 1, POS_STANDING, do_envenom };
Command cmd_group	= { 1, POS_RESTING, do_group };
Command cmd_hide	= { 1, POS_RESTING, do_hide };
Command cmd_hitbar	= { 0, POS_DEAD, do_prf_tog };
Command cmd_holylight	= { LVL_IMMORT, POS_DEAD, do_prf_tog };
Command cmd_holypower	= { LVL_DEMIGOD, POS_DEAD, do_prf_tog };
Command cmd_idea	= { 0, POS_DEAD, do_gen_write };
Command cmd_lang	= { 0, POS_DEAD, do_lang };
Command cmd_list	= { 0, POS_STANDING, do_not_here };
Command cmd_mount	= { 0, POS_STANDING, do_mount };
Command cmd_mail	= { 1, POS_STANDING, do_not_here };
Command cmd_nohassle	= { LVL_GRIMM, POS_DEAD, do_prf_tog };
Command cmd_norepeat	= { 0, POS_DEAD, do_prf_tog };
Command cmd_nosummon	= { 1, POS_DEAD, do_prf_tog };
Command cmd_practice	= { 1, POS_RESTING, do_practice };
Command cmd_prompt	= { 0, POS_DEAD, do_display };
Command cmd_quaff	= { 0, POS_RESTING, do_use };
Command cmd_qui		= { 0, POS_DEAD, do_quit };
Command cmd_quit	= { 0, POS_DEAD, do_quit };
Command cmd_recite	= { 0, POS_RESTING, do_use };
Command cmd_recall	= { 1, POS_RESTING, do_recall };
Command cmd_receive	= { 1, POS_STANDING, do_not_here };
Command cmd_report	= { 0, POS_RESTING, do_report };
Command cmd_roomflags	= { LVL_IMMORT, POS_DEAD, do_prf_tog };
Command cmd_save	= { 0, POS_SLEEPING, do_save };
Command cmd_seize	= { 1, POS_FIGHTING, do_seize };
Command cmd_sell	= { 0, POS_STANDING, do_not_here };
Command cmd_slowns	= { LVL_CREATOR, POS_DEAD, do_gen_tog };
Command cmd_sneak	= { 1, POS_STANDING, do_sneak };
Command cmd_split	= { 1, POS_SITTING, do_split };
Command cmd_spy		= { 1, POS_STANDING, do_spy };
Command cmd_steal	= { 1, POS_STANDING, do_steal };
Command cmd_stripclr	= { 0, POS_DEAD, do_prf_tog };
Command cmd_title	= { 0, POS_DEAD, do_title };
Command cmd_trackthru	= { LVL_CREATOR, POS_DEAD, do_gen_tog };
Command cmd_typo	= { 0, POS_DEAD, do_gen_write };
Command cmd_ungroup	= { 0, POS_DEAD, do_ungroup };
Command cmd_unmount	= { 0, POS_STANDING, do_unmount };
Command cmd_use		= { 1, POS_SITTING, do_use };
Command cmd_value	= { 0, POS_STANDING, do_not_here };
Command cmd_visible	= { 1, POS_RESTING, do_visible };
Command cmd_wimpy	= { 0, POS_DEAD, do_wimpy };
Command cmd_withdraw	= { 1, POS_STANDING, do_not_here };


/* External variables _______________________________________________________ */
extern int free_rent;
extern int pt_allowed;
extern int pt_flag;
extern int max_filesize;
extern int auto_save;
extern Command cmd_return;


/* External function prototypes _____________________________________________ */
void list_skills(Character * ch);
void perform_immort_vis(Character *ch);
void perform_return(Character *ch);
void Crash_rentsave(Character * ch, int cost);
void Crash_quitsave(Character * ch, int cost);


/* Local function prototypes ________________________________________________ */
void check_thief(Character * ch, Character * vict);
int perform_group(Character *ch, Character *vict);
void print_group(Character *ch);

/* Functions ________________________________________________________________ */
ACMD(do_quit)
{
  if (IS_NPC(ch) || !DESC(ch))
    return;

  if (cmd != &cmd_quit && GET_LEVEL(ch) < LVL_IMMORT) {
    ch_printf(ch, "Você tem que escrever o comando inteiro -- não menos do que isso!\r\n");
    return;
  }
  if (GET_POS(ch) == POS_FIGHTING) {
    ch_printf(ch, "Sem chances!  Você está lutando pela sua vida!\r\n");
    return;
  }
  if (GET_POS(ch) < POS_STUNNED) {
    ch_printf(ch, "Você morreu antes do tempo...\r\n");
    die(ch, TRUE);
    return;
  }

  if (DESC(ch)->original)
    perform_return(ch);

  act("$n deixou o jogo.", TRUE, ch, 0, 0, TO_ROOM);
  log(logNrm | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(ch)),
      "%s has quit the game.", GET_NAME(ch));

  /*  We used to check here for duping attempts, but we may as well
   *  do it right in extract_char(), since there is no check if a
   *  player rents out and it can leave them in an equally screwy
   *  situation.
   */

  if (free_rent)
    Crash_rentsave(ch, 0);
  else
    Crash_quitsave(ch, 0); /* NEW */

  write_aliases(ch);

  if (!PLR_FLAGGED(ch, PLR_LOADROOM))
    GET_LOADROOM(ch) = IN_ROOM(ch)->vnum;

  extract_char_final(ch);		/* Char is saved in extract char */
}


void perform_mount(Character *ch, Character *vict)
{
  if (IS_SK_ACTIVE(ch) || IS_SK_PASSIVE(vict))
    abort();

  if (FLYING(ch))
    CLR(AFF_FLAGS(ch), AFF_FLYING);

  if (chLink(ch, vict, SKILL_MOUNT)) {
    act("Você monta $m.", FALSE, ch, 0, vict, TO_CHAR);
    act("$n monta sobre você.", FALSE, ch, 0, vict, TO_VICT);
    act("$n monta sobre $N.", TRUE, ch, 0, vict, TO_NOTVICT);
  } else
    flog(logError, 0, "Coudn't link %s and %s!", GET_NAME(ch), GET_NAME(vict));
}


ACMD(do_mount) /* IMPLEMENTED */
{
  Character *vict;

  one_argument(argument, arg);

  if (IS_MOUNTING(ch))
    ch_printf(ch, "Você já está montando.\r\n");
  else if (FIGHTING(ch) || IS_SK_ACTIVE(ch))
    ch_printf(ch, "Você não pode montar agora.\r\n");
  else if ((vict = get_char_vis(ch, arg, NULL, FIND_CHAR_ROOM)) == NULL)
    send_to_char(NOPERSON, ch);
  else if (!MOB_FLAGGED(vict, MOB_MOUNTABLE))
    act("$L não pode ser montad$R.", FALSE, ch, 0, vict, TO_CHAR);
  else if (FIGHTING(vict) || IS_SK_PASSIVE(ch))
    act("Você não pode montar n$L agora!", FALSE, ch, 0, vict, TO_CHAR);
  else if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_NOMOUNT))
    ch_printf(ch, "Você não pode montar aqui.\r\n");
  else if (!(AFF_FLAGGED(vict, AFF_CHARM) && vict->master == ch) &&
           (number(1,3) != 3 || MOB_FLAGGED(vict, MOB_AGGRESSIVE))) {
    act("$N fica nervos$R e lhe ataca.", TRUE, ch, 0, vict, TO_CHAR);
    act("Você fica nervos$r quando percebe que $N tentou montar sobre você.", TRUE, vict, 0, ch, TO_CHAR);
    hit(vict, ch, TYPE_UNDEFINED);
  }
  else
    perform_mount(ch, vict);
}


ACMD(do_unmount) /* IMPLEMENTED */
{
  if (!IS_MOUNTING(ch))
    act("Você não está montando sobre ninguém.", FALSE, ch, 0, 0, TO_CHAR);
  else if (FIGHTING(ch))
    act("Você não pode desmontar agora!\r\n", FALSE, ch, 0, 0, TO_CHAR);
  else if (FLYING(MOUNTING(ch)))
    act("Pode ser uma melhor idéia ordenar sua montaria a aterrissar antes.", FALSE, ch, 0, MOUNTING(ch), TO_CHAR);
  else
    chUnLink(ch);
}


ACMD(do_save)
{
  if (IS_NPC(ch))
    return;

  ch_printf(ch, "Salvando atalhos (alias).\r\n");
  write_aliases(ch);

  if (!auto_save || GET_LEVEL(ch) >= LVL_IMMORT) {
    /*
     * This prevents item duplication by two PC's using coordinated saves
     * (or one PC with a house) and system crashes. Note that houses are
     * still automatically saved without this enabled. This code assumes
     * that guest immortals aren't trustworthy. If you've disabled guest
     * immortal advances from mortality, you may want < instead of <=.
     */
    ch_printf(ch, "Salvando personagem %s.\r\n", GET_NAME(ch));
    save_char(ch);
    ch_printf(ch, "Salvando objetos.\r\n");
    Crash_crashsave(ch);
  }

  if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_HOUSE)) {
    House *house;

    if ((house = find_house_by_room(IN_ROOM(ch))) &&
	house->ownership == housePrivate) {
      ch_printf(ch, "Salvando casa.\r\n");
      houseCrashsave(house);
    }
  }
}


/* generic function for commands which are normally overridden by
   special procedures - i.e., shop commands, mail commands, etc. */
ACMD(do_not_here)
{
  send_to_char("Desculpe, mas você não pode fazer isso aqui!\r\n", ch);
}



ACMD(do_sneak)
{
  ChAffection af;
  int percent;

  if (IS_NPC(ch) || !GET_SKILL_PRAC(ch, SKILL_SNEAK)) {
    send_to_char("Você não tem idéia de como fazer isso.\r\n", ch);
    return;
  }

  send_to_char("Ok, você vai tentar mover-se silenciosamente por um tempo.\r\n", ch);
  if (AFF_FLAGGED(ch, AFF_SNEAK))
    affect_from_char(ch, SKILL_SNEAK);

  percent = number(1, 101);	/* 101% is a complete failure */

  if (percent > GET_SKILL_PRAC(ch, SKILL_SNEAK) + dex_app_skill[GET_DEX(ch)].sneak)
    return;

  af.type = SKILL_SNEAK;
  af.duration = MIN(GET_LEVEL(ch), 24);
  af.modifier = 0;
  af.location = APPLY_NONE;
  CLRALL(af.bitvector);
  SET(af.bitvector, AFF_SNEAK);
  affect_to_char(ch, &af);
}



ACMD(do_hide)
{
  int percent;

  if (IS_NPC(ch) || !GET_SKILL_PRAC(ch, SKILL_HIDE)) {
    send_to_char("Você não tem idéia de como fazer isso.\r\n", ch);
    return;
  }

  send_to_char("Você tenta se esconder.\r\n", ch);

  if (AFF_FLAGGED(ch, AFF_HIDE))
    CLR(AFF_FLAGS(ch), AFF_HIDE);

  percent = number(1, 101);	/* 101% is a complete failure */

  if (percent > GET_SKILL_PRAC(ch, SKILL_HIDE) + dex_app_skill[GET_DEX(ch)].hide)
    return;

  SET(AFF_FLAGS(ch), AFF_HIDE);
}



ACMD(do_bandage)        /* IMPLEMENTED */
{
  Character *vict;
  char vict_name[MAX_INPUT_LENGTH];

  one_argument(argument,vict_name);

  if (IS_DEAD(ch))
    act("Você está mort$r!! Não pode fazer curativos em ninguém!", FALSE, ch, NULL, NULL, TO_CHAR);
  else if (!(vict = get_char_vis(ch, vict_name, NULL, FIND_CHAR_ROOM)))
    ch_print(ch, NOPERSON);
  else if (IS_DEAD(vict))
    act("$L está mort$R!! Como você pretende fazer curativos??", FALSE, ch, NULL, vict, TO_CHAR);
  else if (ch == vict)
    act("Você não pode fazer curativos em si mesm$r", FALSE, ch, NULL, NULL, TO_CHAR);
  else if (GET_HIT(vict) > 0)
    act("$L não precisa de curativos.", TRUE, ch, NULL, vict, TO_CHAR);
  else if (FIGHTING(ch))
    act("Você não pode ajudá-l$R agora!", FALSE, ch, NULL, vict, TO_CHAR);
  else {
    act("Você faz alguns curativos n$L.", FALSE, ch, NULL, vict, TO_CHAR);
    act("$n faz alguns curativos em você.", FALSE, ch, NULL, vict, TO_VICT | TO_SLEEP);
    act("$n faz alguns curativos em $N.", TRUE, ch, NULL, vict, TO_NOTVICT);
    GET_HIT(vict) = 1;
    update_pos(vict);
  }
}


/* -- jr - 03/07/99 * Checks if a character is thief and sets the THIEF
 * flag for him/her.
 */
void check_thief(Character * ch, Character * vict)
{
  if (IS_PC(ch) && IS_PC(vict) && (ch != vict) &&
      !PLR_FLAGGED(vict, PLR_KILLER) && !PLR_FLAGGED(vict, PLR_THIEF)) {
    if (!PLR_FLAGGED(ch, PLR_THIEF)) {
      SET_BIT(PLR_FLAGS(ch), PLR_THIEF);
      log(logBrf | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(ch)),
	  "PC Thief bit set on %s while trying to steal %s at %s.",
	  GET_NAME(ch), GET_NAME(vict), IN_ROOM(vict)->name);
      auto_karma(ch, -2);	/* -- jr - 11/08/99 */
      send_to_char("Agora você é um JOGADOR LADRÃO, que pena...\r\n", ch);
    } else {
      log(logBrf | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(ch)),
	  "PC Thief %s trying to steal %s at %s.",
	  GET_NAME(ch), GET_NAME(vict), IN_ROOM(vict)->name);
    }
  }
}


ACMD(do_steal)
{
  Character *vict;
  Object *obj;
  char vict_name[MAX_INPUT_LENGTH], obj_name[MAX_INPUT_LENGTH];
  int percent, gold, eq_pos, pcsteal = 0, ohoh = 0;

  if (IS_NPC(ch) || !GET_SKILL_PRAC(ch, SKILL_STEAL)) {
    send_to_char("Você não tem idéia de como fazer isso.\r\n", ch);
    return;
  }

  two_arguments(argument, obj_name, vict_name);

  if (!(vict = get_char_vis(ch, vict_name, NULL, FIND_CHAR_ROOM))) {
    send_to_char("Roubar o quê de quem?\r\n", ch);
    return;
  } else if (vict == ch) {
    send_to_char("Pare, isto é muito estúpido!\r\n", ch);
    return;
  } else if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_PEACEFUL)) {
    send_to_char("Você sente muita paz neste lugar para roubar alguma coisa...\r\n", ch);
    return;
  } else if (IS_DEAD(ch)) {
    act("Você não pode roubar d$L, você está mort$r!", FALSE, ch, 0, vict, TO_CHAR);
    return;
  } else if (IS_DEAD(vict)) {
    act("Suas mãos passam por $N... $L é apenas um espírito...", FALSE, ch, 0, vict, TO_CHAR);
    return;
  }

  /* 101% is a complete failure */
  percent = number(1, 101) - dex_app_skill[GET_DEX(ch)].p_pocket;

  if (GET_POS(vict) < POS_SLEEPING)
    percent = -1;		/* ALWAYS SUCCESS, unless heavy object */

  if (!pt_allowed && !IS_NPC(vict))
    pcsteal = 1;

  if (!AWAKE(vict))	/* Easier to steal from sleeping people. */
    percent -= 50;

  /* NO NO With Imp's and Shopkeepers, and if player thieving is not allowed */
  if (GET_LEVEL(vict) >= LVL_IMMORT || pcsteal ||
      (IS_PC(vict) && !vict->desc) || PLR_FLAGGED(ch, PLR_TRNS))
    percent = 101;		/* Failure */

  if (strcasecmp(obj_name, "moedas") && strcasecmp(obj_name, "dinheiro")) {

    if (!(obj = get_obj_in_list_vis(ch, obj_name, NULL, &vict->carrying))) {

      transl_name(obj_name);
      for (eq_pos = 0; eq_pos < NUM_WEARS; eq_pos++)
	if (GET_EQ(vict, eq_pos) &&
	    isname(obj_name, GET_OBJ_KEYWORD(GET_EQ(vict, eq_pos))) &&
	    CAN_SEE_OBJ(ch, GET_EQ(vict, eq_pos))) {
	  obj = GET_EQ(vict, eq_pos);
	  break;
	}
      if (!obj) {
	act("$L não tem este objeto.", FALSE, ch, 0, vict, TO_CHAR);
	return;
      } else {			/* It is equipment */
	if ((GET_POS(vict) > POS_STUNNED)) {
	  ch_printf(ch, "Roubar equipamento agora?  Impossível!\r\n");
	  return;
	} else {
	  act("Você desequipa $p rouba.", FALSE, ch, obj, 0, TO_CHAR);
	  act("$n rouba $p de $N.", FALSE, ch, obj, vict, TO_NOTVICT);
	  obj_to_char(unequip_char(vict, eq_pos), ch);
	}
      }
    } else {			/* obj found in inventory */

      percent += GET_OBJ_WEIGHT(obj);	/* Make heavy harder */

      if (percent > GET_SKILL_PRAC(ch, SKILL_STEAL)) {
	ohoh = TRUE;
	ch_printf(ch, "Opa..\r\n");
	act("$n tentou roubar algo de você!", FALSE, ch, 0, vict, TO_VICT);
	act("$n tentou roubar algo de $N.", TRUE, ch, 0, vict, TO_NOTVICT);
      } else {			/* Steal the item */
	if ((IS_CARRYING_N(ch) + 1 < CAN_CARRY_N(ch))) {
	  if ((IS_CARRYING_W(ch) + GET_OBJ_WEIGHT(obj)) < CAN_CARRY_W(ch)) {
	    obj_from_char(obj);
	    obj_to_char(obj, ch);
	    ch_printf(ch, "Você pegou!\r\n");
	  }
	} else
	  ch_printf(ch, "Você não consegue carregar tanto peso.\r\n");
      }
    }
  } else {			/* Steal some coins */
    if (percent > GET_SKILL_PRAC(ch, SKILL_STEAL)) {
      ohoh = TRUE;
      act("Opa..", FALSE, ch, 0, 0, TO_CHAR);
      act("Você descobre que $n estava com as mãos em sua carteira.", FALSE, ch, 0, vict, TO_VICT);
      act("$n tentou roubar dinheiro de $N.", TRUE, ch, 0, vict, TO_NOTVICT);
    } else {
      /* Steal some gold coins */
      gold = (int) ((GET_GOLD(vict) * number(1, 10)) / 100);
      gold = MIN(1782, gold);
      if (gold > 0) {
	GET_GOLD(ch) += gold;
	GET_GOLD(vict) -= gold;
        if (gold > 1)
	  ch_printf(ch, "Feito!  Você conseguiu %d moedas.\r\n", gold);
	else
	  ch_printf(ch, "Você conseguiu apenas uma única moeda.\r\n");
      } else
	ch_printf(ch, "Você não conseguiu roubar nada...\r\n");
    }
  }

  if (ohoh && IS_NPC(vict) && AWAKE(vict))
    hit(vict, ch, TYPE_UNDEFINED);

  if (IS_PC(ch) && IS_PC(vict))
    SET_BIT(PLR_FLAGS(ch), PLR_H_THIEF);

  if (ohoh && pt_flag)		/* -- jr - 03/07/99 */
    check_thief(ch, vict);
}


/* -- jr - Sep 15, 2000
 * SEIZE skill.
 */
ACMD(do_seize)
{
  Character *vict;
  int percent, prob;

  one_argument(argument, arg);

  if (IS_NPC(ch)
      || !GET_SKILL_PRAC(ch, SKILL_SEIZE)
      || PLR_FLAGGED(ch, PLR_TRNS)) {
    ch_printf(ch, "Você não tem idéia de como fazer isso.\r\n");
    return;
  }
  if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_PEACEFUL)) {
    send_to_char("Este lugar é muito calmo, sem violências...\r\n", ch);
    return;
  }

  if ((vict = get_char_vis(ch, arg, NULL, FIND_CHAR_ROOM)) == NULL) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch)))
      vict = FIGHTING(ch);
    else {
      ch_printf(ch, "Imobilizar quem?\r\n");
      return;
    }
  }
  if (vict == ch) {
    ch_printf(ch, "Tá... entendí... faz muito sentido...\r\n");
    return;
  }

  if (IS_DEAD(ch)) {
    act("Você não pode imobilizar $N, você está mort$r!", FALSE, ch, NULL, vict, TO_CHAR);
    return;
  } else if (IS_DEAD(vict)) {
    act("Como você pretende imobilizar $N? $E está mort$R!", FALSE, ch, NULL, vict, TO_CHAR);
    return;
  } else if (IS_SEIZING(ch)) {
    act("Você já está imobilizando alguém, como pretende imobilizar mais alguém??", FALSE, ch, NULL, NULL, TO_CHAR);
    return;
  } else if (IS_SEIZED(vict)) {
    act("$N já está imobilizad$R!", FALSE, ch, NULL, vict, TO_CHAR);
    return;
  } else if (IS_MOUNTING(ch)) {
    act("Você está montando, não há como imobilizar alguém!", FALSE, ch, NULL, NULL, TO_CHAR);
    return;
  } else if (IS_MOUNTED(vict)) {
    act("$N está montad$R. Não há como agarrá-l$R!", FALSE, ch, NULL, vict, TO_CHAR);
    return;
  } else if (IS_SK_ACTIVE(ch)) {
    act("Você não pode imobilizar ninguém agora.", FALSE, ch, NULL, vict, TO_CHAR);
    return;
  } else if (IS_SK_PASSIVE(vict)) {
    act("Você não pode imobilizar $N agora.", FALSE, ch, NULL, vict, TO_CHAR);
    return;
  }

  percent = number(1, 101) - dex_app_skill[GET_DEX(ch)].seize;
  prob = GET_SKILL_PRAC(ch, SKILL_SEIZE);

  if (GET_STR(vict) > GET_STR(ch))	// vict is stronger than ch
    percent += (GET_STR(vict) - GET_STR(ch)) * 10;

  if (MOB_FLAGGED(vict, MOB_NOBASH))
    percent = 101;

  if (percent > prob) {
    act("Você tenta imobilizar $N, mas acaba sendo arremessad$r longe.", FALSE, ch, NULL, vict, TO_CHAR);
    act("$n tenta imobilizar $N, mas é arremessad$r longe.", FALSE, ch, NULL, vict, TO_NOTVICT);
    act("$n tenta imobilizar você, mas você facimente $r arremessa longe.", FALSE, ch, NULL, vict, TO_VICT);
    GET_POS(ch) = POS_SITTING;
    GET_WAIT_STATE(ch) += 2 * PULSE_VIOLENCE;
  } else {
    int immovable = number(2, 4);

    if (chLink(ch, vict, SKILL_SEIZE) == vmOK) {
      act("Você conseguiu imobilizar $N!", FALSE, ch, NULL, vict, TO_CHAR);
      act("$n segura $N por trás, imobilizando-$R!", FALSE, ch, NULL, vict, TO_NOTVICT);
      act("$n segura você por trás, lhe deixando imóvel!", FALSE, ch, NULL, vict, TO_VICT);
      GET_WAIT_STATE(ch) += immovable * PULSE_VIOLENCE;
      GET_WAIT_STATE(vict) += immovable * PULSE_VIOLENCE;
    } else {
      flog(logError, 0, "Coudn't link %s and %s!", GET_NAME(ch), GET_NAME(vict));
      act("Você não conseguiu imobilizá-l$R!", FALSE, ch, NULL, vict, TO_CHAR);
    }
  }
}


/* -- jr - May 15, 2000
 * SPY skill.
 */
ACMD(do_spy)
{
  int dir, need_movement;
  Room *was_in, *dest;

  if (IS_NPC(ch) || !GET_SKILL_PRAC(ch, SKILL_SPY)) {
    send_to_char("Você não tem idéia de como fazer isso.\r\n", ch);
    return;
  }

  one_argument(argument, arg);

  if ((dir = search_block(arg, dirs, FALSE)) < 0 &&
      (dir = search_block(arg, abbr_dirs, FALSE)) < 0) {
    send_to_char("Espiar aonde?\r\n", ch);
    return;
  }

  if (!EXIT(ch, dir) || !(dest = EXIT(ch, dir)->room)) {
    send_to_char("Espiar aonde?\r\n", ch);
    return;
  }

  if (EXIT_FLAGGED(EXIT(ch, dir), EX_CLOSED)) {
    if (door_name(EXIT(ch, dir))) {
      sprintf(buf, "%s parece estar fechad%s.\r\n", door_name(EXIT(ch, dir)),
	      (EXIT(ch, dir)->genre == SEX_FEMALE) ? "a" : "o");
      CAP(buf);
      send_to_char(buf, ch);
    } else
      send_to_char("Este caminho parece estar fechado.\r\n", ch);

    return;
  }

  if (GET_LEVEL(ch) < LVL_IMMORT) {
    need_movement = (movement_loss[SECT(IN_ROOM(ch))] +
		     movement_loss[SECT(dest)]);

    if (GET_MOVE(ch) < need_movement) {
      act("Você está muito cansad$r para isso.", FALSE, ch, NULL, NULL, TO_CHAR);
      return;
    }

    GET_MOVE(ch) -= need_movement;
  }

  if (number(1, 101) > GET_SKILL_PRAC(ch, SKILL_SPY)) {
    send_to_char("Você tenta espiar na sala ao lado mas não consegue.\r\n", ch);
    return;
  }

  if (roomCanEnter(ch, NULL, dest) != RCE_OK)
    return;

  was_in = IN_ROOM(ch);
  char_from_room(ch);
  char_to_room(ch, dest);
  send_to_char("Você espia a outra sala e vê: \r\n\r\n", ch);
  look_at_room(ch, 1);
  char_from_room(ch);
  char_to_room(ch, was_in);
  act("$n dá uma espiada na sala ao lado.", TRUE, ch, NULL, NULL, TO_ROOM);
}



ACMD(do_envenom)
{
  const char *usage =
    "Uso: envenom <arma> <recipiente>\r\n";

  Object *weapon, *liqcon;
  int prob, percent, num, dummy, liqneeded;
  char *name;

  if (IS_NPC(ch) || !GET_SKILL_PRAC(ch, SKILL_ENVENOM)) {
    ch_printf(ch, "Você não faz idéia de como fazer isso.\r\n");
    return;
  }

  argument = one_argument(argument, arg);

  if (!*arg) {
    ch_print(ch, usage);
    return;
  }

  name = arg;
  if (!(num = get_number(&name))) {
    ch_printf(ch, "Envenenar o quê??\r\n");
    return;
  }

  if ((weapon = get_object_in_equip_vis(ch, name, &num, ch->equipment, &dummy)) == NULL)
    if ((weapon = get_obj_in_list_vis(ch, name, &num, &ch->carrying)) == NULL) {
      ch_printf(ch, "Você não parece ter %s.\r\n", name);
      return;
    }

  if (GET_OBJ_TYPE(weapon) != ITEM_WEAPON) {
    ch_printf(ch, "Somente armas podem ser envenenadas!\r\n");
    return;
  }

  if (weapon->worn_on != INVENTORY && weapon->worn_on != WEAR_WIELD) {
    ch_printf(ch, "Você só pode envenenar armas empunhadas ou que esteja carregando.\r\n");
    return;
  }

  /* We have the weapon at this point. Let's find the poison. */

  one_argument(argument, arg);

  if (!*arg) {
    ch_print(ch, usage);
    return;
  }

  name = arg;
  if (!(num = get_number(&name))) {
    ch_printf(ch, "Como? Daonde você pretende extrair o veneno?\r\n");
    return;
  }

  if ((liqcon = get_obj_in_list_vis(ch, name, &num, &ch->carrying)) == NULL)
    if ((liqcon = get_obj_in_list_vis(ch, name, &num, &IN_ROOM(ch)->contents)) == NULL) {
      ch_printf(ch, "Você não parece ter %s.\r\n", name);
      return;
    }

  if (GET_OBJ_TYPE(liqcon) != ITEM_DRINKCON &&
      GET_OBJ_TYPE(liqcon) != ITEM_FOUNTAIN) {
    ch_printf(ch, "Isso faz sentido para você?\r\n");
    return;
  }

  if (GET_OBJ_VAL(liqcon, 1) <= 0) {
    act("Mas não há nada em $p!", FALSE, ch, liqcon, NULL, TO_CHAR);
    return;
  }

  /*
   * It's OK to try to poison a weapon with a non-poisoned liquid, but,
   * the player will not be aware if it was really poisoned.
   *
   * It shouldn't also know if it's skills had been successfully poisoned
   * the weapon (much like sneak and hide skills).
   */

  percent = number(1, 101);	/* 101% is a complete failure */
  prob = GET_SKILL_PRAC(ch, SKILL_ENVENOM);
  liqneeded = number(5, 10);

  if (GET_OBJ_VAL(liqcon, 1) < liqneeded) {
    GET_OBJ_VAL(liqcon, 1) = 0;
    act("Não havia líquido suficiente em $p para envenenar $P.", FALSE, ch, liqcon, weapon, TO_CHAR);
    return;
  }

  GET_OBJ_VAL(liqcon, 1) -= liqneeded;
  act("Você tenta envenenar $p com o conteúdo de $P.", FALSE, ch, weapon, liqcon, TO_CHAR);
  act("$n parece se divertir com $p e $P.", TRUE, ch, weapon, liqcon, TO_ROOM);

  /*
   * The effective poison will only occour if it's skills matched, and if the
   * liquid on liqcon was poisoned.
   */

  if (percent < prob && GET_OBJ_VAL(liqcon, 3))
    SET_BIT(OBJ_FLAGS(weapon), ITEM_POISONED);
}



ACMD(do_practice)
{
  if (IS_NPC(ch))
    return;

  one_argument(argument, arg);

  if (*arg)
    send_to_char("Você só pode praticar na presença de seu mestre.\r\n", ch);
  else
    list_skills(ch);
}



ACMD(do_visible)
{
  /* -- jr - 11/06/99 */
  if (IS_PC(ch) && (GET_LEVEL(ch) >= LVL_IMMORT || GET_INVIS_LEV(ch))) {
    if (PLR_FLAGGED(ch, PLR_TRNS))
      ch_printf(ch, "Você não pode ficar totalmente visível.\r\n");
    else
      perform_immort_vis(ch);
    return;
  }

  if (AFF_FLAGGED(ch, AFF_INVISIBLE)) {
    appear(ch);
    ch_printf(ch, "Você encerra a magia da invisibilidade.\r\n");
  } else
    ch_printf(ch, "Você já está visível.\r\n");
}



ACMD(do_title)
{
  skip_spaces(&argument);
  delete_doubledollar(argument);

  if (IS_NPC(ch)) {
    ch_printf(ch, "Seu título já está ótimo... deixe assim.\r\n");
    return;
  }

  if (PLR_FLAGGED(ch, PLR_NOTITLE | PLR_JAILED)) {
    ch_printf(ch, "Você não pode mudar seu título -- você deve ter abusado!\r\n");
    return;
  }

  strcpy(arg, argument);

  if (strchr(arg, '(') || strchr(arg, ')') || strchr(arg, '[') ||
      strchr(arg, ']') || strchr(arg, '<') || strchr(arg, '>') ||
      strchr(arg, '{') || strchr(arg, '}')) {
    ch_printf(ch, "Títulos não podem conter os caracteres (, ), [, ], <, >, { ou }.\r\n");
    return;
  }

  /* -- jr - May 13, 2000
   * Players will not be able to use colors on theyr titles.
   */
  if (GET_LEVEL(ch) < LVL_IMMORT)
    ColorProcess(arg, MAX_INPUT_LENGTH, clrOff, cpPreProc);

  if (strlen(arg) > MAX_TITLE_LENGTH) {
    ch_printf(ch, "Sinto muito, os títulos não podem ser maiores que %d letras.\r\n",
	      MAX_TITLE_LENGTH);
    return;
  }

  set_title(ch, arg);
  ch_printf(ch, "Pronto, você agora é %s %s.\r\n", GET_NAME(ch), GET_TITLE(ch));
}


int perform_group(Character *ch, Character *vict)
{
  if (AFF_FLAGGED(vict, AFF_GROUP) || !CAN_SEE(ch, vict))
    return (0);

  /* -- jr - 20/06/99
   * Prevents people of too high level to group with newbies.
   * -- jr - 20/06/99
   * Mobs may group with players of any level.
   */
  if (IS_PC(vict) &&
      ((GET_LEVEL(ch) > GET_LEVEL(vict) + 15) ||
       ((GET_LEVEL(ch) >= LVL_IMMORT) && (GET_LEVEL(vict) < LVL_IMMORT))))
    act("$N é muito pouco experiente para te acompanhar.", FALSE, ch, NULL, vict, TO_CHAR);
  else if (IS_PC(vict) &&
	   ((GET_LEVEL(ch) < GET_LEVEL(vict) - 15) ||
            ((GET_LEVEL(ch) < LVL_IMMORT) && (GET_LEVEL(vict) >= LVL_IMMORT))))
    act("Você é muito pouco experiente para que $N fique em seu grupo.", FALSE, ch, NULL, vict, TO_CHAR);
  else if (PLR_FLAGGED(ch, PLR_TRNS) != PLR_FLAGGED(vict, PLR_TRNS))
    act("Você não pode participar do mesmo grupo que $N.", FALSE, ch, NULL, vict, TO_CHAR);
  else {
    SET(AFF_FLAGS(vict), AFF_GROUP);
    if (ch != vict)
      act("$N é agora um membro do seu grupo.", FALSE, ch, 0, vict, TO_CHAR);
    act("Você agora é um membro do grupo d$r $n.", FALSE, ch, 0, vict, TO_VICT);
    act("$N agora é um membro do grupo d$r $n.", FALSE, ch, 0, vict, TO_NOTVICT);
  }
  return (1);
}


void print_group(Character *ch)
{
  Character *k;
  Follower *f;

  if (!AFF_FLAGGED(ch, AFF_GROUP))
    send_to_char("Mas voce nao e' membro de um grupo!\r\n", ch);
  else {
    send_to_char("&W&uSeu grupo consiste de:&n\r\n", ch);

    k = (ch->master ? ch->master : ch);

    if (AFF_FLAGGED(k, AFF_GROUP)) {
      sprintf(buf, "  &W[&n%3d&gHp&n %3d&gMn&n %3d&gMv&W]&n [%3d %s] &B$N &+W(Mestre do Grupo)&+n",
	      GET_HIT(k), GET_MANA(k), GET_MOVE(k), GET_LEVEL(k), CLASS_ABBR(k));
      act(buf, FALSE, ch, 0, k, TO_CHAR);
    }

    for (f = k->followers; f; f = f->next) {
      if (!AFF_FLAGGED(f->follower, AFF_GROUP))
	continue;

      sprintf(buf, "  &W[&n%3d&gHp&n %3d&gMn&n %3d&gMv&W]&n [%3d %s] &B$N&+n", GET_HIT(f->follower),
	      GET_MANA(f->follower), GET_MOVE(f->follower),
	      GET_LEVEL(f->follower), CLASS_ABBR(f->follower));
      act(buf, FALSE, ch, 0, f->follower, TO_CHAR);
    }
  }
}



ACMD(do_group)
{
  Character *vict;
  Follower *f;
  int found;

  one_argument(argument, buf);

  if (!*buf) {
    print_group(ch);
    return;
  }

  if (ch->master) {
    act("Você não pode inscrever membros para seu grupo sem ser o mestre.",
	FALSE, ch, 0, 0, TO_CHAR);
    return;
  }

  if (!str_cmp(buf, "all") || !str_cmp(buf, "todos")) {
    perform_group(ch, ch);
    for (found = 0, f = ch->followers; f; f = f->next)
      found += perform_group(ch, f->follower);
    if (!found)
      send_to_char("Todos que estão seguindo você já estão em seu grupo.\r\n", ch);
    return;
  }

  if (!(vict = get_char_vis(ch, buf, NULL, FIND_CHAR_ROOM)))
    send_to_char(NOPERSON, ch);
  else if ((vict->master != ch) && (vict != ch))
    act("$N deve seguir você para poder entrar em seu grupo.", FALSE, ch, 0, vict, TO_CHAR);
  else {
    if (!AFF_FLAGGED(vict, AFF_GROUP))
      perform_group(ch, vict);
    else {
      if (ch != vict)
	act("$N não é mais membro de seu grupo.", FALSE, ch, 0, vict, TO_CHAR);
      act("Você foi chutado para fora do grupo d$r $n!", FALSE, ch, 0, vict, TO_VICT);
      act("$N foi chutado para fora do grupo d$r $n!", FALSE, ch, 0, vict, TO_NOTVICT);
      CLR(AFF_FLAGS(vict), AFF_GROUP);
    }
  }
}



ACMD(do_ungroup)
{
  Follower *f, *next_fol;
  Character *tch;

  one_argument(argument, buf);

  if (!*buf) {
    if (ch->master || !(AFF_FLAGGED(ch, AFF_GROUP))) {
      send_to_char("Mas você não é mestre de um grupo!\r\n", ch);
      return;
    }
    sprintf(buf2, "%s cancela o grupo.\r\n", GET_NAME(ch));
    for (f = ch->followers; f; f = next_fol) {
      next_fol = f->next;
      if (AFF_FLAGGED(f->follower, AFF_GROUP)) {
	CLR(AFF_FLAGS(f->follower), AFF_GROUP);
	send_to_char(buf2, f->follower);
        if (!AFF_FLAGGED(f->follower, AFF_CHARM))
	  stop_follower(f->follower);
      }
    }

    CLR(AFF_FLAGS(ch), AFF_GROUP);
    send_to_char("Você cancela o grupo.\r\n", ch);
    return;
  }
  if (!(tch = get_char_vis(ch, buf, NULL, FIND_CHAR_ROOM))) {
    send_to_char("Você não vê esta pessoa aqui!\r\n", ch);
    return;
  }
  if (tch->master != ch) {
    send_to_char("Esta pessoa não está te seguindo!\r\n", ch);
    return;
  }

  if (!AFF_FLAGGED(tch, AFF_GROUP)) {
    send_to_char("Esta pessoa não está em seu grupo.\r\n", ch);
    return;
  }

  CLR(AFF_FLAGS(tch), AFF_GROUP);

  act("$N não é mais membro do seu grupo.", FALSE, ch, 0, tch, TO_CHAR);
  act("Você foi chutado para fora do grupo d$r $n!", FALSE, ch, 0, tch, TO_VICT);
  act("$N foi chutado para fora do grupo d$r $n!", FALSE, ch, 0, tch, TO_NOTVICT);

  if (!AFF_FLAGGED(tch, AFF_CHARM))
    stop_follower(tch);
}




ACMD(do_report)
{
  Character *k;
  Follower *f;

  if (!AFF_FLAGGED(ch, AFF_GROUP)) {
    send_to_char("Mas você não é membro de um grupo!\r\n", ch);
    return;
  }
  sprintf(buf, "%s relata: %d/%d&gHp&n, %d/%d&gMn&n, %d/%d&gMv&n, %d/10&mAC&n.\r\n",
	  GET_NAME(ch), GET_HIT(ch), GET_MAX_HIT(ch),
	  GET_MANA(ch), GET_MAX_MANA(ch),
	  GET_MOVE(ch), GET_MAX_MOVE(ch), compute_armor_class(ch));

  CAP(buf);

  k = (ch->master ? ch->master : ch);

  for (f = k->followers; f; f = f->next)
    if (AFF_FLAGGED(f->follower, AFF_GROUP) && f->follower != ch)
      send_to_char(buf, f->follower);
  if (k != ch)
    send_to_char(buf, k);
  send_to_char("Você relata suas condições para o grupo.\r\n", ch);
}



ACMD(do_split)
{
  gold_t amount;
  int num, share, rest;
  Character *k;
  Follower *f;

  if (IS_NPC(ch))
    return;

  one_argument(argument, buf);

  if (is_number(buf)) {
    amount = atoi(buf);
    if (amount <= 0) {
      send_to_char("Desculpe, mas você não pode fazer isso.\r\n", ch);
      return;
    }
    if (amount > GET_GOLD(ch)) {
      send_to_char("Você não parece ter tanto ouro para dividir.\r\n", ch);
      return;
    }
    if (GET_LEVEL(ch) < mud.level.drop_gold) {		/* -- jr - 15/09/99 */
      send_to_char("Não... este ouro pode ser útil para você no futuro.\r\n", ch);
      return;
    }

    k = (ch->master ? ch->master : ch);

    if (AFF_FLAGGED(k, AFF_GROUP) && (IN_ROOM(k) == IN_ROOM(ch)))
      num = 1;
    else
      num = 0;

    for (f = k->followers; f; f = f->next)
      if (AFF_FLAGGED(f->follower, AFF_GROUP) &&
	  (!IS_NPC(f->follower)) &&
	  (IN_ROOM(f->follower) == IN_ROOM(ch)))
	num++;

    if (num && AFF_FLAGGED(ch, AFF_GROUP)) {
      share = amount / num;
      rest = amount % num;
    } else {
      send_to_char("Com quem você deseja dividir seu ouro?\r\n", ch);
      return;
    }

    GET_GOLD(ch) -= share * (num - 1);

    sprintf(buf, "%s divide %lu moedas; você recebe %d.\r\n", GET_NAME(ch),
            amount, share);
    if (rest) {
      sprintf(END_OF(buf), "%d moeda%s não %s, então %s fica com o resto.\r\n",
              rest, (rest == 1) ? "" : "s",
	      (rest == 1) ? "foi dividida" : "foram divididas", GET_NAME(ch));
    }
    if (AFF_FLAGGED(k, AFF_GROUP) && (IN_ROOM(k) == IN_ROOM(ch))
	&& !(IS_NPC(k)) && k != ch) {
      GET_GOLD(k) += share;
      send_to_char(buf, k);
    }
    for (f = k->followers; f; f = f->next) {
      if (AFF_FLAGGED(f->follower, AFF_GROUP) &&
	  (!IS_NPC(f->follower)) &&
	  (IN_ROOM(f->follower) == IN_ROOM(ch)) &&
	  f->follower != ch) {
	GET_GOLD(f->follower) += share;
	send_to_char(buf, f->follower);
      }
    }
    sprintf(buf, "Voce divide %lu moedas entre %d membros -- %d moedas para cada um.\r\n",
	    amount, num, share);
    if (rest) {
      sprintf(END_OF(buf), "%d moeda%s não %s, então você fica com o resto.\r\n",
              rest, (rest == 1) ? "" : "s",
	      (rest == 1) ? "foi dividida" : "foram divididas");
      GET_GOLD(ch) += rest;
    }
    send_to_char(buf, ch);
  } else {
    send_to_char("Quantas moedas voce deseja dividir com o resto do grupo?\r\n", ch);
    return;
  }
}



ACMD(do_use)
{
  char spell_arg[MAX_INPUT_LENGTH];
  Object *obj;
  int dummy;

  half_chop(argument, arg, spell_arg);
  transl_name(arg);

  if (!*arg) {
    ch_printf(ch, "O quê você deseja %s?\r\n",
	      cmd == &cmd_recite ? "recitar" :
	      cmd == &cmd_quaff ? "tomar" : "usar");
    return;
  }

  obj = GET_EQ(ch, WEAR_HOLD);

  if (obj == NULL || !isname(arg, GET_OBJ_KEYWORD(obj))) {
    if (cmd == &cmd_recite || cmd == &cmd_quaff) {
      if ((obj = get_obj_in_list_vis(ch, arg, NULL, &ch->carrying)) == NULL) {
	ch_printf(ch, "Você não parece ter %s.\r\n", arg);
	return;
      }
    } else if (cmd == &cmd_use) {
      if ((obj = get_object_in_equip_vis(ch, arg, NULL, ch->equipment, &dummy)) == NULL) {
	ch_printf(ch, "Você não parece estar usando %s.\r\n", arg);
	return;
      }
    } else {
      log(logError, 0, "Unknown command received by do_use().");
      return;
    }
  }

  /*
   * Trigger event-driven special procedures.
   */
  if (obj_event_special(ch, obj, spEvUse, spell_arg))
    return;

  if (cmd == &cmd_quaff) {
    if (GET_OBJ_TYPE(obj) != ITEM_POTION) {
      ch_printf(ch, "Você só pode tomar poções.\r\n");
      return;
    }
  } else if (cmd == &cmd_recite) {
    if (GET_OBJ_TYPE(obj) != ITEM_SCROLL) {
      ch_printf(ch, "Você só pode recitar pergaminhos.\r\n");
      return;
    }
  } else if (cmd == &cmd_use) {
    if ((GET_OBJ_TYPE(obj) != ITEM_WAND) &&
	(GET_OBJ_TYPE(obj) != ITEM_STAFF)) {
      ch_printf(ch, "Você não imagina como usar isso.\r\n");
      return;
    }
  }

  mag_objectmagic(ch, obj, spell_arg);
}



ACMD(do_wimpy)
{
  int wimp_lev;

  if (IS_NPC(ch))
    return;

  one_argument(argument, arg);

  if (!*arg) {
    if (GET_WIMP_LEV(ch))
      ch_printf(ch, "Seu nível atual de fuga automática é de %d pontos de saúde.\r\n",
		GET_WIMP_LEV(ch));
    else
      ch_printf(ch, "Você não tem fuga automática...\r\n");

    return;
  }

  if (isdigit(*arg)) {
    if ((wimp_lev = atoi(arg)) != 0) {
      if (wimp_lev < 0)
	ch_printf(ch, "Ha, ha, ha.. você acha engraçado?\r\n");
      else if (wimp_lev > GET_MAX_HIT(ch))
	ch_printf(ch, "Não faz muito sentido, ou faz?\r\n");
      else if (wimp_lev > (GET_MAX_HIT(ch) / 2))
	ch_printf(ch, "Você não pode ajustar seu nível de fuga acima da metade da sua saúde total.\r\n");
      else {
	ch_printf(ch, "Certo, Você irá fugir se sua saúde ficar abaixo de %d pontos.\r\n", wimp_lev);
	GET_WIMP_LEV(ch) = wimp_lev;
      }
    } else {
      ch_printf(ch, "Certo, você irá lutar até o fim (seja lá qual for).\r\n");
      GET_WIMP_LEV(ch) = 0;
    }
  } else
    ch_printf(ch, "Diga com quantos pontos de saúde você deseja fugir (0 para desabilitar).\r\n");
}


ACMD(do_display)
{
  const char *usage = "Uso: prompt { [H][M][V] | tudo | nada }\r\n";
  size_t i;

  if (IS_NPC(ch))
    return;

  skip_spaces(&argument);

  if (!*argument) {
    send_to_char(usage, ch);
    return;
  }

  if (!strcasecmp(argument, "liga") || !strcasecmp(argument, "tudo") ||
      !strcasecmp(argument, "on") || !strcasecmp(argument, "all"))
    SET_BIT(PRF_FLAGS(ch), PRF_DISPHP | PRF_DISPMANA | PRF_DISPMOVE);
  else if (!strcasecmp(argument, "desliga") || !strcasecmp(argument, "nada") ||
	   !str_cmp(argument, "off") || !str_cmp(argument, "none"))
    REMOVE_BIT(PRF_FLAGS(ch), PRF_DISPHP | PRF_DISPMANA | PRF_DISPMOVE);
  else {
    REMOVE_BIT(PRF_FLAGS(ch), PRF_DISPHP | PRF_DISPMANA | PRF_DISPMOVE);

    for (i = 0; i < strlen(argument); i++) {
      switch (LOWER(argument[i])) {
	case 'h':
	  SET_BIT(PRF_FLAGS(ch), PRF_DISPHP);
	  break;
	case 'm':
	  SET_BIT(PRF_FLAGS(ch), PRF_DISPMANA);
	  break;
	case 'v':
	  SET_BIT(PRF_FLAGS(ch), PRF_DISPMOVE);
	  break;
	default:
	  send_to_char(usage, ch);
	  return;
      }
    }
  }

  send_to_char(OK, ch);
}



ACMD(do_gen_write)
{
  struct {
    Command *cmd;
    const char *type;
    const char *filename;
  } cmdlist[] = {
    { &cmd_bug, "bug", FILE_BUG },
    { &cmd_typo, "typo", FILE_TYPO },
    { &cmd_idea, "idea", FILE_IDEA },
    { NULL, NULL }
  };

  int subcmd;
  FILE *fl;
  char *tmp;
  struct stat fbuf;
  time_t ct;

  if (!DESC(ch))
    return;

  if (IS_NPC(ch)) {
    ch_printf(ch, "Monstros não podem dar idéias - Vá embora.\r\n");
    return;
  }

  for (subcmd = 0; cmdlist[subcmd].cmd; subcmd++)
    if (cmdlist[subcmd].cmd == cmd)
      break;
  if (!cmdlist[subcmd].cmd)
    return;

  ct = time(0);
  tmp = asctime(localtime(&ct));

  skip_spaces(&argument);
  delete_doubledollar(argument);

  if (strlen(argument) < 15) {
    ch_printf(ch, "Deve haver um engano...\r\n");
    return;
  }

  log(logNrm, MAX(LVL_DEMIGOD, GET_INVIS_LEV(ch)), "%s %s (room %d): %s",
       GET_NAME(ch), cmdlist[subcmd].type, IN_ROOM(ch)->vnum, argument);

  if (stat(cmdlist[subcmd].filename, &fbuf) < 0) {
    log(logError, 0, "Can't stat() file '%s': %s", cmdlist[subcmd].filename, strerror(errno));
    ch_printf(ch, "Não foi possível abrir o arquivo,  Sinto muito.\r\n");
    return;
  }

  if (fbuf.st_size >= max_filesize) {
    ch_printf(ch, "Sinto muito, o arquivo está cheio agora.. tente novamente mais tarde.\r\n");
    return;
  }

  if (!(fl = fopen(cmdlist[subcmd].filename, "a"))) {
    log(logError, 0, "do_gen_write: %s", strerror(errno));
    ch_printf(ch, "Não foi possível abrir o arquivo,  Sinto muito.\r\n");
    return;
  }

  fprintf(fl, "%-8s (%6.6s) [%5d] %s\n", GET_NAME(ch), (tmp + 4),
	  IN_ROOM(ch)->vnum, argument);
  fclose(fl);
  ch_printf(ch, "Ok.  Obrigado!\r\n");
}



#define PRF_TOG_CHK(ch,flag) ((TOGGLE_BIT(PRF_FLAGS(ch), (flag))) & (flag))

ACMD(do_prf_tog)
{
  struct {
    Command *cmd;
    const char *msg_off;
    const char *msg_on;
    bitvector_t flag;
  } cmdlist[] = {
    { &cmd_nosummon,
      "Você agora não poderá ser convocado por outros jogadores.\r\n",
      "Você agora pode ser convocado por outros jogadores.\r\n",
      PRF_SUMMONABLE
    }, {
      &cmd_nohassle,
      "NoHassle desabilitado.\r\n",
      "NoHassle habilitado.\r\n",
      PRF_NOHASSLE
    }, {
      &cmd_brief,
      "Modo 'Breve' desligado.\r\n",
      "Modo 'Breve' ligado.\r\n",
      PRF_BRIEF
    }, {
      &cmd_compact,
      "Modo 'Compacto' desligado.\r\n",
      "Modo 'Compacto' ligado.\r\n",
      PRF_COMPACT
    }, {
      &cmd_ascii,
      "Modo ASCII desativado, os caracteres extendidos serão exibidos.\r\n",
      "Modo ASCII ativado, os caracteres extendidos serão filtrados.\r\n",
      PRF_ASCII
    }, {
      &cmd_roomflags,
      "Você não irá mais ver as flags das salas.\r\n",
      "Agora você irá ver as flags das salas.\r\n",
      PRF_ROOMFLAGS
    }, {
      &cmd_norepeat,
      "Agora você verá suas frases repetidas.\r\n",
      "Você não irá mais ver suas frases repetidas.\r\n",
      PRF_NOREPEAT
    }, {
      &cmd_holylight,
      "Modo 'HolyLight' desligado.\r\n",
      "Modo 'HolyLight' ligado.\r\n",
      PRF_HOLYLIGHT
    }, {
      &cmd_holypower,
      "Modo 'HolyPower' desligado.\r\n",
      "Modo 'HolyPower' ligado.\r\n",
      PRF_HOLYPOWER
    }, {
      &cmd_autoexit,
      "AutoExits desligado.\r\n",
      "AutoExits ligado.\r\n",
      PRF_AUTOEXIT
    }, {
      &cmd_hitbar,
      "Vocã não verá mais a saúde do oponente durante a luta.\r\n",
      "Agora você verá a saúde do oponente durante a luta.\r\n",
      PRF_HITBAR
    }, {
      &cmd_stripclr,
      "Você verá todas as cores usadas por outros jogadores.\r\n",
      "Você não verá mais as cores usadas por outros jogadores.\r\n",
      PRF_NOUSRCLR
    },
    { NULL, NULL, NULL, 0 }
  };

  int subcmd;

  if (IS_NPC(ch))
    return;

  for (subcmd = 0; cmdlist[subcmd].cmd; subcmd++)
    if (cmdlist[subcmd].cmd == cmd)
      break;
  if (!cmdlist[subcmd].cmd)
    return;

  if (PRF_TOG_CHK(ch, cmdlist[subcmd].flag))
    ch_print(ch, cmdlist[subcmd].msg_on);
  else
    ch_print(ch, cmdlist[subcmd].msg_off);
}


ACMD(do_gen_tog)
{
  struct {
    Command *cmd;
    const char *msg_off;
    const char *msg_on;
  } cmdlist[] = {
    {
      &cmd_slowns,
      "Modo 'SlowNS' desligado. Endereços IP serão resolvidos.\r\n",
      "Modo 'SlowNS' ligado. Endereços IP não serão resolvidos.\r\n"
    }, {
      &cmd_trackthru,
      "Não será mais possível rastrear através de portas.\r\n",
      "Agora será possível rastrear através de portas.\r\n"
    },
    { NULL, NULL, NULL }
  };

  int subcmd, result = 0;

  if (IS_NPC(ch))
    return;

  for (subcmd = 0; cmdlist[subcmd].cmd; subcmd++)
    if (cmdlist[subcmd].cmd == cmd)
      break;
  if (!cmdlist[subcmd].cmd)
    return;

  if (cmd == &cmd_slowns)
    result = (mud.opt.slow_ns = !mud.opt.slow_ns);
  else if (cmd == &cmd_trackthru)
    result = (mud.opt.track_doors = !mud.opt.track_doors);

  if (result)
    ch_print(ch, cmdlist[subcmd].msg_on);
  else
    ch_print(ch, cmdlist[subcmd].msg_off);
}


/* -- jr - Feb 15, 2002
 * LANG Command
 * Syntax: lang [ en | pt ]
 */
ACMD(do_lang)
{
  const char *usage =
    "Uso: -lang [ en | pt ]\r\n";

  if (!DESC(ch))
    return;

  one_argument(argument, arg);
  transl_name(arg);

  if (!*arg) {
    ch_printf(ch, "Você está usando comandos em %s.\r\n",
	      PRF_FLAGGED(ch, PRF_PT) ? "português" : "inglês");
  } else if (isname(arg, "pt portuguese portugues")) {
    SET_BIT(PRF_FLAGS(ch), PRF_PT);
    ch_printf(ch, "Os comandos agora estão em português.\r\n");
  } else if (isname(arg, "en english ingles")) {
    REMOVE_BIT(PRF_FLAGS(ch), PRF_PT);
    ch_printf(ch, "Os comandos agora estão em inglês.\r\n");
  } else
    ch_print(ch, usage);
}


/* -- jr - May 28, 2000
 * AWAY Command
 * Syntax: away [ -l ]
 */
#define AWAY_USAGE "Uso: away [ -l ]\r\n"
ACMD(do_away)
{
  int lock = FALSE;
  char mode;

  if (!ch->desc)
    return;

  if (IS_NPC(ch)) {
    ch_printf(ch, "O quê? Um monstro pedindo para se ausentar do MUD?\r\n"
	      "Agora eu já ví de tudo!\r\n");
    return;
  } else if (FIGHTING(ch)) {
    ch_printf(ch, "Não agora!! Você está lutando por sua vida!\r\n");
    return;
  }

  skip_spaces(&argument);
  strcpy(buf, argument);

  while (*buf) {
    half_chop(buf, arg, buf1);
    if (*arg == '-') {
      mode = *(arg + 1);
      switch (mode) {
        case 'l':
	  lock = TRUE;
	  strcpy(buf, buf1);
	  break;
	default:
	  send_to_char(AWAY_USAGE, ch);
	  return;
      }
    } else {
      break;
    }
  }

  SET_BIT(DSC_FLAGS(ch->desc), DSC_AFK);
  if (lock) {
    SET_BIT(DSC_FLAGS(ch->desc), DSC_LOCK);
    GET_BAD_PWS(ch) = 0;
    echo_off(ch->desc);
  }
  send_to_char(OK, ch);
}


/* -- jr - Dec 28, 2001 */
ACMD(do_recall)
{
  Character *was_fighting = NULL;
  skill_t using_skill = TYPE_UNDEFINED;

  if (IS_NPC(ch))
    return;

  if (GET_LEVEL(ch) > mud.level.recall) {
    ch_printf(ch, "Você não pode mais usar este comando.\r\n");
    return;
  }

  if (PLR_FLAGGED(ch, PLR_DEAD | PLR_JAILED)) {
    ch_printf(ch, "Nah... nem pensar!\r\n");
    return;
  }

  if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_NOMAGIC) ||
      ZONE_FLAGGED(IN_ROOM(ch)->zone, ZONE_NORECALL)) {
    ch_print(ch, NOEFFECT);
    return;
  }

  if (FIGHTING(ch)) {
    was_fighting = FIGHTING(ch);
    using_skill = FIGHTSK(ch);
  }

  act("$n desaparece.", TRUE, ch, 0, 0, TO_ROOM);
  char_from_room(ch);
  char_to_room(ch, GET_HOME(ch)->start);
  act("$n aparece no meio da sala.", TRUE, ch, 0, 0, TO_ROOM);
  look_at_room(ch, 0);

  if (was_fighting)
    on_player_flee(ch, was_fighting, using_skill);
}
