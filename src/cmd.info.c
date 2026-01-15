/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmd.info.c
 *  Usage: Player-level commands of an informative nature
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
#include "room.h"

#include "interpreter.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
#include "constants.h"
#include "clan.h"
#include "color.h"
#include "class.h"
#include "informative.h"
#include "fight.h"

#ifdef USE_THOUSANDS_SEP
#define TH "'"
#else
#define TH
#endif


/* Command definitions ______________________________________________________ */
game_command_func do_exits;
game_command_func do_look;
game_command_func do_examine;
game_command_func do_gold;
game_command_func do_score;
game_command_func do_inventory;
game_command_func do_equipment;
game_command_func do_time;
game_command_func do_weather;
game_command_func do_help;
game_command_func do_who;
game_command_func do_int_ps;
game_command_func do_gen_ps;
game_command_func do_gen_text;
game_command_func do_where;
game_command_func do_levels;
game_command_func do_consider;
game_command_func do_diagnose;
game_command_func do_color;
game_command_func do_term;
game_command_func do_toggle;
game_command_func do_commands;
game_command_func do_spelllist;

Command cmd_exits	= { 0, POS_RESTING, do_exits };
Command cmd_look	= { 0, POS_SLEEPING, do_look };
Command cmd_read	= { 0, POS_RESTING, do_look };
Command cmd_examine	= { 0, POS_SITTING, do_examine };
Command cmd_gold	= { 0, POS_RESTING, do_gold };
Command cmd_score	= { 0, POS_DEAD, do_score };
Command cmd_inventory	= { 0, POS_SLEEPING, do_inventory };
Command cmd_equipment	= { 0, POS_SLEEPING, do_equipment };
Command cmd_time	= { 0, POS_DEAD, do_time };
Command cmd_weather	= { 0, POS_RESTING, do_weather };
Command cmd_help	= { 0, POS_DEAD, do_help };
Command cmd_who		= { 0, POS_DEAD, do_who };
Command cmd_info	= { 0, POS_DEAD, do_int_ps };
Command cmd_news	= { 0, POS_DEAD, do_int_ps };
Command cmd_policy	= { 0, POS_DEAD, do_int_ps };
Command cmd_handbook	= { LVL_IMMORT, POS_DEAD, do_int_ps };
Command cmd_credits	= { 0, POS_DEAD, do_gen_ps };
Command cmd_imotd	= { LVL_IMMORT, POS_DEAD, do_gen_ps };
Command cmd_motd	= { 0, POS_DEAD, do_gen_ps };
Command cmd_clear	= { 0, POS_DEAD, do_gen_text };
Command cmd_version	= { 0, POS_DEAD, do_gen_text };
Command cmd_whoami	= { 0, POS_DEAD, do_gen_text };
Command cmd_where	= { 1, POS_RESTING, do_where };
Command cmd_levels	= { 0, POS_DEAD, do_levels };
Command cmd_consider	= { 0, POS_RESTING, do_consider };
Command cmd_diagnose	= { 0, POS_RESTING, do_diagnose };
Command cmd_color	= { 0, POS_DEAD, do_color };
Command cmd_term	= { 0, POS_DEAD, do_term };
Command cmd_toggle	= { 0, POS_DEAD, do_toggle };
Command cmd_skill	= { 0, POS_DEAD, do_spelllist };
Command cmd_spell	= { 0, POS_DEAD, do_spelllist };


/* External function prototypes _____________________________________________ */
ACMD(do_action);
void get_poofin(char *buffer, Character *ch);
void get_poofout(char *buffer, Character *ch);


/* Local function prototypes ________________________________________________ */
void perform_mortal_where(Character * ch, char *arg);
void perform_immort_where(Character * ch, char *arg);
void sort_commands(void);


/* Functions ________________________________________________________________ */
ACMD(do_exits)
{
  int door, c = 0;
  Room *room;

  *buf = '\0';

  if (AFF_FLAGGED(ch, AFF_BLIND)) {
    act("Você não pode ver nada! Você está ceg$r!", FALSE, ch, NULL, NULL, TO_CHAR);
    return;
  }

  ch_printf(ch, "Saídas:\r\n");

  for (door = 0; door < NUM_OF_DIRS; door++) {
    if (!EXIT(ch, door) || !EXIT(ch, door)->room)
      continue;
    if (IS_NPC(ch) || !PRF_FLAGGED(ch, PRF_HOLYLIGHT)) {
      if (EXIT_FLAGGED(EXIT(ch, door), EX_HIDDEN) &&
	  EXIT_FLAGGED(EXIT(ch, door), EX_CLOSED))
	continue;
    }

    room = get_room(ch, EXIT(ch, door)->room);
    sprintf(buf, "%-9s - ", dirs_pt[door]);

    if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_ROOMFLAGS))
      sprintf(END_OF(buf), "[%5d] ", room->vnum);

    if (EXIT_FLAGGED(EXIT(ch, door), EX_CLOSED)) {
      if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_HOLYLIGHT))
	sprintf(END_OF(buf), "(%s)\r\n", room->name);
      else
	sprintf(END_OF(buf), "(caminho fechado)\r\n");
    }
    else if (IS_DARK(room) && !CAN_SEE_IN_DARK(ch))
      strcat(buf, "(muito escuro para saber)\r\n");
    else
      sprintf(END_OF(buf), "%s\r\n", room->name);

    c++;
    ch_print(ch, CAP(buf));
  }

  if (!c)
    ch_printf(ch, "  Nenhuma!!.\r\n");
}


ACMD(do_look)
{
  char arg2[MAX_INPUT_LENGTH];
  int look_type;

  if (!ch->desc)
    return;

  if (GET_POS(ch) < POS_SLEEPING)
    act("Você não pode ver nada além de estrelas!", false, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
  else if (GET_POS(ch) < POS_RESTING)
    act("Você vê carneirinhos pulando a cerca!", false, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
  else if (AFF_FLAGGED(ch, AFF_BLIND))
    act("Você não pode ver nada, você está ceg$r!", false, ch, NULL, NULL, TO_CHAR);
  else if (IS_DARK(IN_ROOM(ch)) && !CAN_SEE_IN_DARK(ch)) {
    ch_printf(ch, "Está tudo escuro...\r\n");
    list_char_to_char(IN_ROOM(ch), ch);	/* glowing red eyes */
  } else {
    half_chop(argument, arg, arg2);

    if (cmd == &cmd_read) {
      if (!*arg)
	ch_printf(ch, "Ler o quê?\r\n");
      else
	look_at_target(ch, arg);
      return;
    }
    if (!*arg)			/* "look" alone, without an argument at all */
      look_at_room(ch, 1);
    else if (!strcasecmp(arg, "em") || !strcasecmp(arg, "in"))
      look_in_obj(ch, arg2);
    /* did the char type 'look <direction>?' */
    else if ((look_type = search_block(arg, dirs, FALSE)) >= 0)
      look_in_direction(ch, look_type);
    else if ((look_type = search_block(arg, abbr_dirs, FALSE)) >= 0) // -- jr
      look_in_direction(ch, look_type);
    else if (is_abbrev(arg, "at"))
      look_at_target(ch, arg2);
    else
      look_at_target(ch, arg);
  }
}



ACMD(do_examine)
{
  Character *tmp_char;
  Object *tmp_object;
  char *arg_copy;

  one_argument(argument, arg);

  if (!*arg) {
    send_to_char("Examinar o quê?\r\n", ch);
    return;
  }
  arg_copy = str_dup(arg);
  look_at_target(ch, arg_copy);
  free(arg_copy);

  generic_find(arg, FIND_OBJ_INV | FIND_OBJ_ROOM | FIND_CHAR_ROOM |
		    FIND_OBJ_EQUIP, ch, &tmp_char, &tmp_object);

  if (tmp_object) {
    if ((GET_OBJ_TYPE(tmp_object) == ITEM_DRINKCON) ||
	(GET_OBJ_TYPE(tmp_object) == ITEM_FOUNTAIN) ||
	(GET_OBJ_TYPE(tmp_object) == ITEM_CONTAINER) ||
	(GET_OBJ_TYPE(tmp_object) == ITEM_CORPSE)) {	/* -- jr - 26/06/99 */
      send_to_char("Quando você olha dentro, você vê:\r\n", ch);
      look_in_obj(ch, arg);
    }
  }
}



ACMD(do_gold)
{
  if (GET_GOLD(ch) == 0)
    act("Você está quebrad$r!", FALSE, ch, NULL, NULL, TO_CHAR);
  else if (GET_GOLD(ch) == 1)
    ch_printf(ch, "Você tem uma miserável moedinha de ouro.\r\n");
  else
    ch_printf(ch,
	      "Você tem %" TH "lu moedas de ouro.\r\n",
	      GET_GOLD(ch));
}


#define FM(sm, sf) (GET_SEX(ch) == SEX_FEMALE ? sf : sm)
ACMD(do_score)
{
  const char *underline =
    "________________________________________"
    "________________________________________";

  int info = 0;
  int v1;
  char *s;
  vmString str;

  if (!DESC(ch))
    return;

  one_argument(argument, arg);
  for (s = arg; *s; s++)
    if (*s == '+')
      info++;

  vmStrInit(&str);

  if (IS_PC(ch)) {
    if (GET_TITLE(ch) && *GET_TITLE(ch))
      sprintf(buf1, "%s&+n, %s", GET_NAME(ch), GET_TITLE(ch));
    else
      sprintf(buf1, "%s", GET_NAME(ch));

    v1 = 68 - RANGE(strlenr(buf1), 0, 68);
    strcutr(buf1, 69);
    sprintf(buf, " &+B___[ &+W%s&+n &+B]%.*s___&+n\r\n", buf1, v1, underline);
    vmStrCat(&str, buf);
    sprintf(buf, "  %s, %d anos, nível %d.",
	    pc_class_names[(int) GET_CLASS(ch)][(int) GET_SEX(ch)],
	    GET_AGE(ch), GET_LEVEL(ch));

    if (info == 0 && GET_CLAN(ch) && POS_MEMBER(GET_CLAN_POS(ch))) {
      sprintf(buf1, "&n[&%c%s&n: %s]", GET_CLAN(ch)->color,
	      GET_CLAN(ch)->name, GET_RANK_TITLE(ch));
      v1 = 78 - strlen(buf) - strlenr(buf1);
      v1 = MAX(v1, 0);
      sprintf(END_OF(buf), "%*c%s", v1, ' ', buf1);
    }

    strcat(buf, "\r\n");
    vmStrCat(&str, buf);

    if (GET_LEVEL(ch) >= LVL_IMMORT) {
      sprintf(buf, "  %s, ", imm_name(ch));
      if (GET_INVIS_LEV(ch))
	sprintf(END_OF(buf), "invisível no nível %d.\r\n", GET_INVIS_LEV(ch));
      else
	strcat(buf, "visível.\r\n");
      vmStrCat(&str, buf);
    }

    if (age(ch)->month == 0 && age(ch)->day == 0)
      vmStrCat(&str, "  Hoje é o seu aniversário!\r\n");
  } else {
    sprintf(buf1, "%s", GET_NAME(ch));
    v1 = 68 - RANGE(strlenr(buf1), 0, 68);
    strcutr(buf1, 69);
    sprintf(buf, " &+B___[ &+W%s&+n &+B]%.*s___&+n\r\n", buf, v1, underline);
    vmStrCat(&str, buf);
    sprintf(buf, "  Monstro, nível %d.\r\n", GET_LEVEL(ch));
    vmStrCat(&str, buf);
  }

  if (IS_PC(ch) && !PRF_FLAGGED(ch, PRF_COMPACT))
    vmStrCat(&str, "\n");

  sprintf(buf,
	  "  &+WSaúde&-b......: &n%s%5d&gHp&n (%5d) %s "
	  "  &+WArmadura&-b...: &n%5d/10\r\n",
	  GET_HIT(ch)<(GET_MAX_HIT(ch)/5) ? "&-R" : "",
	  GET_HIT(ch), GET_MAX_HIT(ch),
	  gauge(buf1, 0, GET_HIT(ch), GET_MAX_HIT(ch)),
	  compute_armor_class(ch));
  vmStrCat(&str, buf);

  sprintf(buf,
	  "  &+WMagia&-b......: &n%s%5d&gMn&n (%5d) %s "
	  "  &+WAlinhamento&-b: &n%s%+5d&n %s\r\n",
	  GET_MANA(ch)<(GET_MAX_MANA(ch)/5) ? "&-R" : "",
	  GET_MANA(ch), GET_MAX_MANA(ch),
	  gauge(buf1, 0, GET_MANA(ch), GET_MAX_MANA(ch)),
	  IS_EVIL(ch) ? "&-R" : IS_GOOD(ch) ? "&-B" : "",
	  GET_ALIGNMENT(ch), align_gauge(GET_ALIGNMENT(ch)));
  vmStrCat(&str, buf);

  sprintf(buf,
	  "  &+WMovimento&-b..: &n%s%5d&gMv&n (%5d) %s "
	  "  &+WFôlego&-b.....: &n%4d%% %s\r\n",
	  GET_MOVE(ch)<(GET_MAX_MOVE(ch)/5) ? "&-R" : "",
	  GET_MOVE(ch), GET_MAX_MOVE(ch),
	  gauge(buf1, 0, GET_MOVE(ch), GET_MAX_MOVE(ch)),
	  GET_BREA(ch) * 100 / GET_MAX_BREA(ch),
	  gauge(buf2, 0, GET_BREA(ch), GET_MAX_BREA(ch)));
  vmStrCat(&str, buf);

  if (IS_PC(ch) && !PRF_FLAGGED(ch, PRF_COMPACT))
    vmStrCat(&str, "\n");

  sprintf(buf, "  &+WExperiência&-b: &n%" TH "13lu&gxp&n %13c", GET_EXP(ch), ' ');
  sprintf(END_OF(buf), "  &+WOuro&-b.......: &n%" TH "13lu&Yg&n\r\n", GET_GOLD(ch));
  vmStrCat(&str, buf);

  if (IS_PC(ch) && GET_LEVEL(ch) < LVL_GRIMM) {
    exp_t this_lev, next_lev;

    this_lev = level_exp(GET_CLASS(ch), GET_LEVEL(ch) + 0);
    next_lev = level_exp(GET_CLASS(ch), GET_LEVEL(ch) + 1);

    sprintf(buf, "  &+WPróx Nível&-b.: &n%" TH "13lu&gxp %s\r\n",
	    next_lev - GET_EXP(ch),
	    gauge(buf1, gg_rev, next_lev - GET_EXP(ch), next_lev - this_lev));
    vmStrCat(&str, buf);
  }

  if (IS_PC(ch) && !PRF_FLAGGED(ch, PRF_COMPACT))
    vmStrCat(&str, "\n");

  if (info >= 1) {
    sprintf(buf1, "%2d", GET_STR(ch));
    if (GET_STR(ch) >= 18)
      sprintf(END_OF(buf1), "/%d", GET_ADD(ch));
    sprintf(buf,
	    "  &+WAtrib&-b: &gStr&n [%2s]   &gInt&n [%2d]   &gWis&n [%2d] "
	    "  &gDex&n [%2d]   &gCon&n [%2d]   &gCha&n [%2d]\r\n",
	    buf1, GET_INT(ch), GET_WIS(ch),
	    GET_DEX(ch), GET_CON(ch), GET_CHA(ch));
    vmStrCat(&str, buf);

    if (info >= 2) {
      sprintf(buf,
	      "  &+WResis&-b: &gPar&n [%2d]   &gRod&n [%2d]   &gPet&n [%2d] "
	      "  &gBre&n [%2d]   &gSpe&n [%2d]\r\n",
	      GET_SAVE(ch, SAVING_PARA), GET_SAVE(ch, SAVING_ROD),
	      GET_SAVE(ch, SAVING_PETRI), GET_SAVE(ch, SAVING_BREATH),
	      GET_SAVE(ch, SAVING_SPELL));
      vmStrCat(&str, buf);
    }

    sprintf(buf,
	    "  &+WBônus&-b: &gHitRoll&n [%2d]   &gDamRoll&n [%2d]\r\n",
	    GET_HITROLL(ch), GET_DAMROLL(ch));
    vmStrCat(&str, buf);

    if (IS_PC(ch) && !PRF_FLAGGED(ch, PRF_COMPACT))
      vmStrCat(&str, "\n");
  }

  if (IS_PC(ch) && GET_LEVEL(ch) >= LVL_IMMORT && info >= 1) {
    get_poofin(buf1, ch);
    sprintf(buf, "  PoofIn:  &g%s&:&+n\r\n", buf1);
    vmStrCat(&str, buf);
    get_poofout(buf1, ch);
    sprintf(buf, "  PoofOut: &g%s&:&+n\r\n", buf1);
    vmStrCat(&str, buf);

    if (IS_PC(ch) && !PRF_FLAGGED(ch, PRF_COMPACT))
      vmStrCat(&str, "\n");
  }

  if (IS_PC(ch)) {
    struct time_info_data playing_time =
      *real_time_passed((time(NULL) - PLAYER(ch)->time.access) +
			PLAYER(ch)->time.played, 0);

    if (PLR_FLAGGED(ch, PLR_TRNS))
      vmStrCat(&str, "Você já transcendeu.\r\n");

    if (info >= 1) {
      sprintf(buf, "Você morreu &-R%d&-n %s e caiu em &-R%d&-n %s de morte.\r\n",
	      GET_NUM_DEATH(ch), PLURAL(GET_NUM_DEATH(ch), "vez", "vezes"),
	      GET_NUM_TRAPS(ch), PLURAL(GET_NUM_TRAPS(ch), "armadilha", "armadilhas"));
      vmStrCat(&str, buf);

      sprintf(buf, "Você jogou por &-R%d&-n %s e &-R%d&-n %s.\r\n",
	      playing_time.day, PLURAL(playing_time.day, "dia", "dias"),
	      playing_time.hours, PLURAL(playing_time.hours, "hora", "horas"));
      vmStrCat(&str, buf);
    }

    if (info >= 1 && GET_CLAN(ch)) {
      if (POS_MEMBER(GET_CLAN_POS(ch)))
	sprintf(buf, "Você possui o posto de %s no clã %s (&%c%s&n).\r\n",
		GET_RANK_TITLE(ch), GET_CLAN(ch)->title,
		GET_CLAN(ch)->color, GET_CLAN(ch)->name);
      else
	sprintf(buf, "Você solicita inscrição para o clã %s (&%c%s&n).\r\n",
		GET_CLAN(ch)->title, GET_CLAN(ch)->color, GET_CLAN(ch)->name);
      vmStrCat(&str, buf);
    }
  }

  if (IS_DEAD(ch)) {
    sprintf(buf, "Você está %s!!!\r\n", FM("morto", "morta"));
    vmStrCat(&str, buf);
  }

  *buf = '\0';
  switch (GET_POS(ch)) {
    case POS_MORTALLYW:
      sprintf(buf, "Você está mortalmente %s!  Você precisa de ajuda!\r\n",
	      FM("ferido", "ferida"));
      break;
    case POS_INCAP:
      sprintf(buf, "Você está %s, morrendo lentamente...\r\n",
	      FM("incapacitado", "incapacitada"));
      break;
    case POS_STUNNED:
      sprintf(buf, "Você está %s! Não pode se mover!\r\n",
	      FM("atordoado", "atordoada"));
      break;
    case POS_MEDITATING:
      sprintf(buf, "Você está meditando profundamente.\r\n");
      break;
    case POS_SLEEPING:
      sprintf(buf, "Você está dormindo.\r\n");
      break;
    case POS_RESTING:
      sprintf(buf, "Você está descansando.\r\n");
      break;
    case POS_SITTING:
      sprintf(buf, "Você está %s.\r\n",
	      FM("sentado", "sentada"));
      break;
    case POS_FIGHTING:
      if (FIGHTING(ch))
	sprintf(buf, "Você está lutando contra %s.\r\n",
		PERS(FIGHTING(ch), ch));
      else
	sprintf(buf, "Você está lutando com alguém que já partiu.\r\n");
      break;
    case POS_STANDING:
      sprintf(buf, "Você está em pé.\r\n");
      break;
  }
  if (*buf)
    vmStrCat(&str, buf);

  *buf = '\0';
  if (SWIMMING(ch))
    strcat(buf, "Você está nadando.\r\n");
  else if (FLYING(ch))
    strcat(buf, "Você está voando.\r\n");

  if (IS_MOUNTING(ch))
    sprintf(END_OF(buf), "Você está montando %s.\r\n", PERS(MOUNTING(ch), ch));

  if (IS_PC(ch)) {
    if (GET_COND(ch, DRUNK) > 10)
      sprintf(END_OF(buf), "Você está %s.\r\n", FM("bêbado", "bêbada"));
    if (GET_COND(ch, FULL) == 0)
      sprintf(END_OF(buf), "Você está %s.\r\n", FM("faminto", "faminta"));
    if (GET_COND(ch, THIRST) == 0)
      strcat(buf, "Você está com sede.\r\n");
  }

  if (AFF_FLAGGED(ch, AFF_BREATH))
    strcat(buf, "Você não precisa respirar.\r\n");
  else if (IS_PC(ch) && (SECT(IN_ROOM(ch)) == SECT_UNDERWATER ||
			 ROOM_FLAGGED(IN_ROOM(ch), ROOM_HIGH))) {
    if (GET_BREA(ch) < 12)
      strcat(buf, "&+WVocê realmente precisa de AR!!!&+n\r\n");
    else if (GET_BREA(ch) < 30)
      strcat(buf, "Você precisa de ar.\r\n");
  } else if (IS_PC(ch) && GET_BREA(ch) < 30 && GET_BREA(ch) < GET_MAX_BREA(ch))
    strcat(buf, "Você está tomando ar.\r\n");

  if (info >= 1) {
    if (AFF_FLAGGED(ch, AFF_BLIND))
      sprintf(END_OF(buf), "Você está %s!\r\n", FM("cego", "cega"));

    if (AFF_FLAGGED(ch, AFF_INVISIBLE))
      strcat(buf, "Você está invisível.\r\n");

    if (AFF_FLAGGED(ch, AFF_DETECT_INVIS))
      strcat(buf, "Você sente a presença de objetos e pessoas invisíveis.\r\n");

    if (AFF_FLAGGED(ch, AFF_SANCTUARY))
      sprintf(END_OF(buf), "Você está %s pelo Santuário.\r\n",
	      FM("protegido", "protegida"));

    if (AFF_FLAGGED(ch, AFF_FIRESHIELD))
      sprintf(END_OF(buf), "Você está %s por uma aura de fogo.\r\n",
	      FM("protegido", "protegida"));

    if (AFF_FLAGGED(ch, AFF_POISON))
      sprintf(END_OF(buf), "Você está %s!\r\n",
	      FM("envenenado", "envenenada"));

    if (AFF_FLAGGED(ch, AFF_CHARM))
      sprintf(END_OF(buf), "Você foi %s!\r\n",
	      FM("encantado", "encantada"));

    if (affected_by_spell(ch, SPELL_BLESS))
      sprintf(END_OF(buf), "Você foi %s.\r\n",
	      FM("abençoado", "abençoada"));

    if (affected_by_spell(ch, SPELL_SKIN_LIKE_DIAMOND))
      sprintf(END_OF(buf), "Você está %s como uma pedra preciosa.\r\n",
	      FM("protegido", "protegida"));
    else if (affected_by_spell(ch, SPELL_IMPROVED_ARMOR))
      sprintf(END_OF(buf), "Você se sente muito %s.\r\n",
	      FM("protegido", "protegida"));
    else if (affected_by_spell(ch, SPELL_SKIN_LIKE_STEEL))
      sprintf(END_OF(buf), "Você está %s pela força do aço.\r\n",
	      FM("protegido", "protegida"));
    else if (affected_by_spell(ch, SPELL_SKIN_LIKE_ROCK))
      sprintf(END_OF(buf), "Você está %s pelas Montanhas Dragonhelm.\r\n",
	      FM("protegido", "protegida"));
    else if (affected_by_spell(ch, SPELL_ARMOR))
      sprintf(END_OF(buf), "Você se sente %s.\r\n",
	      FM("protegido", "protegida"));
    else if (affected_by_spell(ch, SPELL_SKIN_LIKE_WOOD))
      sprintf(END_OF(buf), "Você está %s pelo Grande Carvalho.\r\n",
	      FM("protegido", "protegida"));

    if (affected_by_spell(ch, SPELL_FLY))
      strcat(buf, "Você se sente bem leve.\r\n");

    if (AFF_FLAGGED(ch, AFF_FIREFLIES))  /* -- mp - Oct 31, 2001 */
      sprintf(END_OF(buf), "Você está %s de vaga-lumes.\r\n",
	      FM("rodeado", "rodeada"));
    else if (AFF_FLAGGED(ch, AFF_INFRAVISION))
      strcat(buf, "Seus olhos brilham vermelho.\r\n");

    if (AFF_FLAGGED(ch, AFF_STINGING))
      strcat(buf, "Vários insetos rodeiam você, causando muita dor.\r\n");

    if (AFF_FLAGGED(ch, AFF_STONESKIN))
      strcat(buf, "Sua pele está muito dura.\r\n");

    if (AFF_FLAGGED(ch, AFF_THISTLECOAT))
      sprintf(END_OF(buf), "Você está %s por um casaco de espinhos.\r\n",
	      FM("protegido", "protegida"));

    if (AFF_FLAGGED(ch, AFF_WATERWALK))
      strcat(buf, "Você pode andar sobre a água.\r\n");

    if ((v1 = get_nighthammer(ch, false)))
      sprintf(END_OF(buf), "Você está usando a habilidade nighthammer, "
	      "nível %d.\r\n", v1);
  }

  if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_SUMMONABLE))
    sprintf(END_OF(buf), "Você pode ser %s por outros jogadores.\r\n",
	    FM("convocado", "convocada"));

  if (*buf)
    vmStrCat(&str, buf);

  page_string(ch->desc, vmStrGet(&str), ps_dynamic);
}
#undef FM


ACMD(do_inventory)
{
  send_to_char("&-WVocê está carregando:&-n\r\n", ch);
  list_obj_to_char(&ch->carrying, ch, 1, TRUE);
}


ACMD(do_equipment)
{
  int i, pos, found = 0;

  ch_printf(ch, "&-WVocê está usando:&-n\r\n");
  for (i = 0; where_order[i] >= 0; i++) {
    pos = where_order[i];
    if (GET_EQ(ch, pos)) {
      ch_print(ch, where[pos]);

      if ((pos == WEAR_WIELD) && OBJ_FLAGGED(GET_EQ(ch, pos), ITEM_TWO_HANDS))
	ch_printf(ch, "(duas mãos) ");

      if (CAN_SEE_OBJ(ch, GET_EQ(ch, pos)))
	show_obj_to_char(GET_EQ(ch, pos), ch, 1);
      else
	ch_printf(ch, "algo\r\n");

      found = TRUE;
    }
  }
  if (!found)
    ch_printf(ch, "  Nada.\r\n");
}


ACMD(do_time)
{
  int weekday, day;

  if (mud.time.hours < 6)
    strcpy(buf1, "madrugada");
  else if (mud.time.hours < 12)
    strcpy(buf1, "manhã");
  else if (mud.time.hours < 18)
    strcpy(buf1, "tarde");
  else
    strcpy(buf1, "noite");

  day = mud.time.day + 1;	/* day in [1..35] */
  weekday = ((35 * mud.time.month) + day) % 7;

  ch_printf(ch, "São %d hora%s da %s do %s.\r\n",
	    ((mud.time.hours % 12 == 0) ? 12 : ((mud.time.hours) % 12)),
	    ((mud.time.hours % 12 != 1) ? "s" : ""), buf1,
	    weekdays[weekday]);

  ch_printf(ch, "O %dº dia do %s, ano de %d.\r\n",
	    day, month_name[(int) mud.time.month], mud.time.year);
}


ACMD(do_weather)
{
  const char *sky_look[] = {
    "limpo",
    "nublado",
    "chuvoso",
    "relampejando"
  };

  if (OUTSIDE(ch))
    ch_printf(ch, "O tempo está %s e %s.\r\n",
	      sky_look[mud.weather.sky],
	      mud.weather.change >= 0 ?
	      "você sente um vento quente vindo do sul" :
	      "seu pé lhe diz que um tempo ruim se aproxima");
  else
    ch_printf(ch, "Você não faz idéia de como o tempo possa estar.\r\n");
}


ACMD(do_help)
{
  int chk, bot, top, mid, minlen;

  if (!ch->desc)
    return;

  skip_spaces(&argument);

  if (!*argument) {
    page_string(ch->desc, txtRecall("HELP"), 0);
    return;
  }

  if (!help_table) {
    d_printf(ch->desc, "Não há ajuda disponível.\r\n");
    return;
  }

  bot = 0;
  top = top_of_helpt;
  minlen = strlen(argument);

  for (;;) {
    mid = (bot + top) / 2;

    if (bot > top) {
      d_printf(ch->desc, "Não há ajuda para esta palavra.\r\n");
      return;
    } else if (!(chk = strncasecmp(argument, help_table[mid].keyword, minlen))) {
      /* trace backwards to find first matching entry. Thanks Jeff Fink! */
      while ((mid > 0) &&
	 (!(chk = strncasecmp(argument, help_table[mid - 1].keyword, minlen))))
	mid--;
      if (GET_LEVEL(ch) < help_table[mid].min_level)
	d_printf(ch->desc, "Não há ajuda para esta palavra.\r\n");
      else
        page_string(ch->desc, help_table[mid].entry, 0);
      return;
    } else {
      if (chk > 0)
        bot = mid + 1;
      else
        top = mid - 1;
    }
  }
}


ACMD(do_who)
{
  const char *usage =
    "Uso: who [min[-max]] [nome] [-c classes] [-s] [-l] [-o] [-q] [-e] [-r] [-z]\r\n";

  Descriptor *d;
  vmString str;
  int c_total = 0, c_mortal = 0, c_immortal = 0, c_dead = 0;
  int lvl;
  size_t i;
  char mode;

  struct {
    int low, high;
    int classes;
    unsigned room:1;
    unsigned zone:1;
    unsigned quest:1;
    unsigned outlaw:1;
    unsigned reinc:1;
    unsigned short_list:1;
    unsigned long_list:1;
    unsigned indent:1;
    char name[MAX_INPUT_LENGTH];
  } who;

  int who_line(Descriptor *d, int low, int high) {
    Character *tch;

    if (STATE(d) != CON_PLAYING)
      return (0);

    if ((tch = d->original ? d->original : d->character) == NULL)
      return (0);

    if (!CAN_SEE(ch, tch))
      return (0);
    if (GET_LEVEL(tch) < low || GET_LEVEL(tch) > high)
      return (0);
    if (GET_LEVEL(ch) < LVL_IMMORT && PLR_FLAGGED(tch, PLR_FROZEN))
      return (0);
    if (who.reinc && GET_INCARNATIONS(tch) <= 1)
      return (0);
    if (who.outlaw && !PLR_FLAGGED(tch, PLR_KILLER | PLR_THIEF))
      return (0);
    if (who.quest && !PRF_FLAGGED(tch, PRF_QUEST))
      return (0);
    if (who.zone && (IN_ROOM(ch)->zone != IN_ROOM(tch)->zone ||
	IN_ROOM(ch)->subzone != IN_ROOM(tch)->subzone))
      return (0);
    if (who.room && IN_ROOM(tch) != IN_ROOM(ch))
      return (0);
    if (who.classes && GET_LEVEL(tch) < LVL_IMMORT &&
	!(who.classes & (1 << GET_CLASS(tch))))
      return (0);
    if (who.name[0] &&
	!is_abbrev(who.name, GET_NAME(tch)) &&
	!is_substr(who.name, GET_TITLE(tch)))
      return (0);

    c_total++;

    if (GET_LEVEL(tch) >= LVL_IMMORT) {
      if (c_immortal++ == 0)
	vmStrCat(&str, "&C-&-G=&-Y> &WImortais:&n\r\n");
    } else {
      if (c_mortal++ == 0 && c_immortal)
	vmStrCat(&str, "\r\n&C-&-G=&-Y> &WMortais:&n\r\n");
      if (IS_DEAD(tch))
	c_dead++;
    }

    if (who.short_list)
      sprintf(buf, "  %s %-12.12s", who_tag(tch, buf2), GET_NAME(tch));
    else
    {
      int ln1, ln2, ln3, spaces;
      char *s;

      /*
       * !!WARNING!!
       * The following block of code was written by an abnormal C programmer
       * while it's brain are working at full power.  If you are a normal,
       * human programmer, be aware that you will probably get seriously hurt
       * if you try to understand it.  The only thing you really need to know
       * is: it works!
       *
       *  -- jr - May 16, 2001
       */

      sprintf(buf, "%s%s &B%s", who.indent ? "  " : "",
	      who_tag(tch, buf2), GET_NAME(tch));

      if (!who.long_list) {
	ln1 = strlenr(buf);
	ln2 = strlenr(GET_TITLE(tch));

	if (who_flags(ch, tch, d, buf1, 0)) {
	  ln3 = strlenr(buf1);

	  if (!(ln1 + ln2 + ln3 + 1 > 78 && ln1 + ln3 + 4 >= 78)) {
	    sprintf(END_OF(buf), " &w%s&+n", GET_TITLE(tch));
	    ln1 += 1 + ln2;

	    if (ln1 + ln3 > 78) {
	      strcutr(buf, MAX(75 - ln3, 0));
	      strcat(buf, "&+n...");
	    }
	  }
	  spaces = MAX(78 - ln1 - ln3, 0);

	  s = buf + strlen(buf);

	  while (spaces-- > 0)
	    *(s++) = ' ';
	  *s = '\0';

	  strcat(buf, buf1);
	} else {
	  sprintf(END_OF(buf), " &w%s&+n", GET_TITLE(tch));
	  if (ln1 + ln2 + 1 > 78) {
	    strcutr(buf, 75);
	    strcat(buf, "&+n...");
	  }
	}
      } else {
	sprintf(END_OF(buf), " &w%s&+n", GET_TITLE(tch));
	who_flags(ch, tch, d, END_OF(buf), 0);
      }

      strcat(buf, "\r\n");
    }
    vmStrCat(&str, buf);
    return (1);
  }

  if (ch->desc == NULL)
    return;

  skip_spaces(&argument);
  strcpy(buf, argument);

  who.low = 0;
  who.high = LVL_IMPL;
  who.classes = 0;
  who.room = who.zone = 0;
  who.reinc = who.quest = who.outlaw = 0;
  who.long_list = who.short_list = 0;
  who.name[0] = '\0';

  while (*buf) {
    half_chop(buf, arg, buf1);
    if (isdigit(*arg)) {
      sscanf(arg, "%d-%d", &who.low, &who.high);
      strcpy(buf, buf1);
    } else if (*arg == '-') {
      mode = *(arg + 1);       /* just in case; we destroy arg in the switch */
      switch (mode) {
	case 'o':
	case 'k':
	  who.outlaw = true;
	  strcpy(buf, buf1);
	  break;
	case 'z':
	  who.zone = true;
	  strcpy(buf, buf1);
	  break;
	case 's':
	  who.short_list = true;
	  strcpy(buf, buf1);
	  break;
	case 'l':
	  who.long_list = true;
	  strcpy(buf, buf1);
	  break;
	case 'q':
	  who.quest = true;
	  strcpy(buf, buf1);
	  break;
	case 'e':
	  who.reinc = true;
	  strcpy(buf, buf1);
	  break;
	case 'r':
	  who.room = 1;
	  strcpy(buf, buf1);
	  break;
	case 'c':
	  half_chop(buf1, arg, buf);
	  for (i = 0; i < strlen(arg); i++)
	    who.classes |= find_class_bitvector(arg[i]);
	  break;
	default:
	  send_to_char(usage, ch);
	  return;
      }
    } else if (who.name[0]) {
      send_to_char(usage, ch);
      return;
    } else
      half_chop(arg, who.name, buf);
  }

  vmStrInit(&str);

  who.indent = true;

  for (lvl = MIN(LVL_IMPL, who.high); lvl >= MAX(LVL_IMMORT, who.low); lvl--)
    SLIST_FOR(descriptor_list, d)
      if (who_line(d, lvl, lvl) && who.short_list && !(c_immortal % 2))
	vmStrCat(&str, "\r\n");

  if (who.short_list && c_immortal && c_immortal % 2)
    vmStrCat(&str, "\r\n");

  if (c_immortal == 0)
    who.indent = false;

  SLIST_FOR(descriptor_list, d)
    if (who_line(d, who.low, MIN(who.high, LVL_IMMORT - 1)) && who.short_list &&
	!(c_mortal % 3))
      vmStrCat(&str, "\r\n");

  if (who.short_list && c_mortal && c_mortal % 3)
    vmStrCat(&str, "\r\n");

  if (c_total == 0) {
    ch_printf(ch, "Ninguém ao todo!\r\n");
    vmStrFree(&str);
    return;
  }

  if (c_immortal && c_mortal)
    sprintf(buf, "\r\n&gVocê pode ver %d %s, sendo %d %s e %d %s.&n\r\n",
	    c_total, PLURAL(c_total, "jogador", "jogadores"),
	    c_immortal, PLURAL(c_immortal, "imortal", "imortais"),
	    c_mortal, PLURAL(c_mortal, "mortal", "mortais"));
  else if (c_immortal)
    sprintf(buf, "\r\n&gVocê pode ver %d %s.&n\r\n",
	    c_immortal, PLURAL(c_immortal, "imortal", "imortais"));
  else
    sprintf(buf, "\r\n&gVocê pode ver %d %s.&n\r\n",
	    c_mortal, PLURAL(c_mortal, "mortal", "mortais"));

  vmStrCat(&str, buf);
  page_string(ch->desc, vmStrGet(&str), ps_dynamic);
}


/* Intelligent page_string function for displaying text */
ACMD(do_int_ps)
{
  extern Command cmd_clan_policy;

  struct {
    Command *cmd;
    const char *txtname;
  } cmdlist[] = {
    { &cmd_news, "NEWS" },
    { &cmd_handbook, "HANDBOOK" },
    { &cmd_policy, "POLICY" },
    { &cmd_clan_policy, "CLAN-POLICY" },
    { &cmd_info, "INFO" },
    { NULL, NULL }
  };

  vmString str;
  int subcmd;

  /* find command */
  for (subcmd = 0; cmdlist[subcmd].cmd; subcmd++)
    if (cmdlist[subcmd].cmd == cmd)
      break;
  if (!cmdlist[subcmd].cmd)
    return;

  vmStrInit(&str);
  txtRecallP(&str, cmdlist[subcmd].txtname, argument, GET_REAL_LEVEL(ch));
  page_string(ch->desc, vmStrGet(&str), ps_dynamic);
}


/* Generic page_string function for displaying text */
ACMD(do_gen_ps)
{
  struct {
    Command *cmd;
    const char *txtname;
  } cmdlist[] = {
    { &cmd_credits, "CREDITS" },
    { &cmd_motd, "MOTD" },
    { &cmd_imotd, "IMOTD" },
    { NULL, NULL }
  };

  int subcmd;

  /* find command */
  for (subcmd = 0; cmdlist[subcmd].cmd; subcmd++)
    if (cmdlist[subcmd].cmd == cmd)
      break;
  if (!cmdlist[subcmd].cmd)
    return;

  page_string(ch->desc, txtRecall(cmdlist[subcmd].txtname), ps_point);
}


ACMD(do_gen_text)
{
  if (cmd == &cmd_clear)
    ch_print(ch, "\033[H\033[J");
  else if (cmd == &cmd_version) {
    if (GET_LEVEL(ch) >= LVL_GOD)
      ch_printf(ch, "O Mundo de Vitália (VitaliaMUD) v%d.%d.%d.\r\n",
	      VERSION_MAJOR, VERSION_MINOR, VERSION_REVISION);
    else
      ch_printf(ch, "O Mundo de Vitália (VitaliaMUD) v%d.%d.\r\n",
	      VERSION_MAJOR, VERSION_MINOR);
  } else if (cmd == &cmd_whoami)
    ch_printf(ch, "%s &B%s &n%s\r\n",
	      who_tag(ch, buf2), GET_NAME(ch), GET_TITLE(ch));
}


void perform_mortal_where(Character * ch, char *arg)
{
  Character *i, *partial = NULL;
  Descriptor *d;
  int count = 0, r;

  *buf = '\0';

  if (!*arg)
  {
    SLIST_FOR(descriptor_list, d) {
      if (STATE(d) != CON_PLAYING || d->character == ch)
	continue;
      if ((i = (d->original ? d->original : d->character)) == NULL)
	continue;
      if (IN_ROOM(i) == NULL || !CAN_SEE(ch, i))
	continue;
      if (IN_ROOM(ch)->zone != IN_ROOM(i)->zone)
	continue;
      count++;
      sprintf(END_OF(buf), "%-20s - %s\r\n", GET_NAME(i), IN_ROOM(i)->name);
    }
    if (!count)
      act("Você está sozinh$r aqui! :-(", FALSE, ch, NULL, NULL, TO_CHAR);
    else
      new_page_string(ch->desc, buf, TRUE, "&WJogadores nesta área:&n\r\n");
  }
  else
  {			/* print only FIRST char, not all. */
    transl_name(arg);

    LIST_FOR(character_list, i, l_global) {
      if (IN_ROOM(i) == NULL || i == ch)
	continue;
      if (!CAN_SEE(ch, i) || IN_ROOM(i)->zone != IN_ROOM(ch)->zone)
	continue;

      if ((r = isname(arg, GET_KEYWORD(i))) == 0)
	continue;
      else if (r == 1)
	partial = i;
      else
	break;
    }

    if (i == NULL)
      i = partial;

    if (i == NULL)
      ch_printf(ch, "Ninguém ao redor com este nome.\r\n");
    else
      ch_printf(ch, "%-25s - %s\r\n", GET_NAME(i), IN_ROOM(i)->name);
  }
}



void perform_immort_where(Character * ch, char *arg)
{
  Descriptor *d;
  Character *i;
  Object *k;
  int num, abbr, mode, found = 0;
  vmString str;

  int print_object_location(int num, Object * obj)
  {
    int result = FALSE;

    if (num > 0)
      sprintf(buf, "O%3d. %-25s - ", num, GET_OBJ_NAME(obj));
    else
      sprintf(buf, "%34s", " - ");

    if (obj->in_room != NULL) {
      sprintf(END_OF(buf), "[%5d] %s\r\n",
	      obj->in_room->vnum, obj->in_room->name);
      vmStrCat(&str, buf);
      result = TRUE;
    } else if (obj->carried_by) {
      if (CAN_SEE(ch, obj->carried_by)) {                 /* -- jr - 12/05/99 */
	sprintf(END_OF(buf), "%s por %s\r\n",
		obj->worn_on == INVENTORY ? "carregado" : "vestido",
		PERS(obj->carried_by, ch));
	vmStrCat(&str, buf);
	result = TRUE;
      }
    } else if (obj->in_obj) {
      /* -- jr - 12/02/99 */
      if (obj->in_obj->carried_by && CAN_SEE(ch, obj->in_obj->carried_by)) {
	sprintf(END_OF(buf), "dentro de %s, que está\r\n",
		GET_OBJ_NAME(obj->in_obj));
	vmStrCat(&str, buf);
	print_object_location(0, obj->in_obj);
	result = TRUE;
      }
    } else {
      sprintf(END_OF(buf), "em um lugar desconhecido\r\n");
      vmStrCat(&str, buf);
      result = TRUE;
    }

    return (result);
  }


  vmStrInit(&str);

  if (!*arg) {

    SLIST_FOR(descriptor_list, d) {
      if (STATE(d) != CON_PLAYING)
	continue;
      i = (d->original ? d->original : d->character);
      if (i == NULL || !CAN_SEE(ch, i) || IN_ROOM(i) == NULL)
	continue;

      sprintf(buf, "&%c%-12s - [%5d] %s",
	      IN_ROOM(d->character)->zone == IN_ROOM(ch)->zone ? 'g' : 'w',
	      GET_NAME(i), IN_ROOM(d->character)->vnum,
	      IN_ROOM(d->character)->name);

      if (d->original)
	sprintf(END_OF(buf), " (em %s)", GET_NAME(d->character));

      strcat(buf, "&n\r\n");

      vmStrCat(&str, buf);
    }

    new_page_string(ch->desc, vmStrGet(&str), ps_dynamic, "&WJogadores:&n\r\n");
  }
  else
  {
    transl_name(arg);

    num = 0;
    for (abbr = 2; abbr >= (mud.opt.use_abbrevs ? 1 : 2); abbr--)
      for (mode = 0; mode <= 1; mode++)
	LIST_FOR(character_list, i, l_global) {
	  if (isname(arg, GET_KEYWORD(i)) != abbr)
	    continue;
	  if (!CAN_SEE(ch, i))
	    continue;
	  if ((IN_ROOM(i) == IN_ROOM(ch)) == mode)
	    continue;

	  found++;

	  if (IN_ROOM(i) == NULL)
	    continue;

	  sprintf(buf, "M%3d. %-25s - [%5d] %s\r\n", ++num, GET_NAME(i),
		  IN_ROOM(i)->vnum, IN_ROOM(i)->name);
	  vmStrCat(&str, buf);
	}

    num = 0;
    for (abbr = 2; abbr >= (mud.opt.use_abbrevs ? 1 : 2); abbr--)
      LIST_FOR(object_list, k, l_global) {
	if (!CAN_SEE_OBJ(ch, k))
	  continue;
	if (isname(arg, GET_OBJ_KEYWORD(k)) != abbr)
	  continue;

	if (print_object_location(++num, k))  // -- jr - 12/05/99
	  found++;
	else
	  --num;
      }

    if (found)
      page_string(ch->desc, vmStrGet(&str), ps_dynamic);
    else {
      vmStrFree(&str);
      ch_printf(ch, "Não foi possível achar isso.\r\n");
    }
  }
}


ACMD(do_where)
{
  one_argument(argument, arg);

  if (HAS_HOLYPOWER(ch, LVL_DEMIGOD) || PLR_FLAGGED(ch, PLR_QUESTOP))
    perform_immort_where(ch, arg);
  else
    perform_mortal_where(ch, arg);
}


/* -- jr - 04/06/99 * Adjusted column weights of LEVELS command.
 * -- jr - 27/06/99 * Imms can see Immortal levels with this command.
 */
ACMD(do_levels)
{
  int i, maxlev;

  if (IS_NPC(ch)) {
    send_to_char("Você não é nada além de um vira-latas.\r\n", ch);
    return;
  }
  *buf = '\0';
  maxlev = (GET_LEVEL(ch) >= LVL_IMMORT) ? LVL_GRIMM : LVL_IMMORT;

  for (i = 1; i < maxlev; i++) {
    sprintf(buf + strlen(buf), "[%s%3d&n] %s%10lu-%-10lu &n: ",
	    GET_LEVEL(ch) == i ? "&C" : "&y", i,
	    GET_LEVEL(ch) == i ? "&G" : "&g",
	    level_exp(GET_CLASS(ch), i), level_exp(GET_CLASS(ch), i+1) - 1);
    switch (GET_SEX(ch)) {
    case SEX_MALE:
    case SEX_NEUTRAL:
      strcat(buf, title_male(GET_CLASS(ch), i));
      break;
    case SEX_FEMALE:
      strcat(buf, title_female(GET_CLASS(ch), i));
      break;
    default:
      send_to_char("Oh querido.  Você parece não ter sexo...\r\n", ch);
      log(logBrf | logError | logFile, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	  "%s have an invalid sex.", GET_NAME(ch));
      return;
    }
    strcat(buf, "\r\n");
  }
  if (GET_LEVEL(ch) < LVL_IMMORT)
    sprintf(buf + strlen(buf), "[&Y%3d&n] &g%10lu            &n: Imortalidade\r\n",
	    LVL_IMMORT, level_exp(GET_CLASS(ch), LVL_IMMORT));
  else
    sprintf(buf + strlen(buf), "[&Y%3d&n] &g%10lu            &n: Grande Imortalidade\r\n",
	    LVL_GRIMM, level_exp(GET_CLASS(ch), LVL_GRIMM));
  new_page_string(ch->desc, buf, 1, "&WNível Experiência             Título&n\r\n");
}


/* -- jr - 04/06/99 * Translated and added more messages */
ACMD(do_consider)
{
  Character *victim;
  int diff;

  one_argument(argument, buf);

  if (!ch->desc)
    return;

  if (IS_NPC(ch)) {
    ch_printf(ch, "Acho melhor você voltar para o seu lugar...\r\n");
    return;
  }
  if (!(victim = get_char_vis(ch, buf, NULL, FIND_CHAR_ROOM))) {
    ch_printf(ch, "Avaliar quem?\r\n");
    return;
  }
  if (victim == ch) {
    ch_printf(ch, "Fácil! Realmente muito fácil!\r\n");
    return;
  }
  if (IS_PC(victim)) {
    ch_printf(ch, "Você gostaria que eu pedisse emprestado uma cruz e uma pá?\r\n");
    return;
  }

#ifdef USE_OLD_CONSIDER
  diff = (GET_LEVEL(victim) - GET_LEVEL(ch));

  if (diff <= -30)
    send_to_char("Você mal chega perto e essa pobre criatura começa tremer de medo...\r\n", ch);
  else if (diff <= -20)
    send_to_char("Agora, para onde este franguinho vai?\r\n", ch);
  else if (diff <= -10)
    send_to_char("Você pode matar com um dedo!\r\n", ch);
  else if (diff <= -5)
    send_to_char("Fácil.\r\n", ch);
  else if (diff <= -2)
    send_to_char("Honestamente fácil.\r\n", ch);
  else if (diff <= 1)
    send_to_char("A partida perfeita!\r\n", ch);
  else if (diff <= 3)
    send_to_char("Você vai precisar de alguma sorte!\r\n", ch);
  else if (diff <= 4)
    send_to_char("Você vai precisar de muita sorte!\r\n", ch);
  else if (diff <= 6)
    send_to_char("Você vai precisar de muita sorte e de grande equipamento!\r\n", ch);
  else if (diff <= 8)
    send_to_char("Você realmente confia na sua sorte. Que pena...\r\n", ch);
  else if (diff <= 12)
    act("Você é louc$r!?", FALSE, ch, NULL, NULL, TO_CHAR);
  else if (diff <= 20)
    act("Entendi. Você é mesmo louc$r!", FALSE, ch, NULL, NULL, TO_CHAR);
  else if (diff <= 50)
    send_to_char("Espere! Você ainda não escreveu seu testamento!\r\n", ch);
  else
    send_to_char("Já começaram a preparar o seu velório.\r\n", ch);
#else
  diff = fightcmp(ch, victim);

  if (diff <= -50)
    ch_printf(ch, "Nem preciso dar minha opinião... olhe para ele e veja o medo que ele sente de você!!\r\n");
  else if (diff <= -30)
    ch_printf(ch, "Mas... e agora? Para onde este franguinho vai?\r\n");
  else if (diff <= -20)
    ch_printf(ch, "Você pode matar com um dedo!\r\n");
  else if (diff <= -15)
    ch_printf(ch, "Será uma luta muito fácil!\r\n");
  else if (diff <= -10)
    ch_printf(ch, "Será uma luta fácil.\r\n");
  else if (diff <= -5)
    ch_printf(ch, "Você terá que suar um pouco, mas não será tão difícil.\r\n");
  else if (diff <= -2)
    ch_printf(ch, "Honestamente fácil.\r\n");
  else if (diff <= 0)
    ch_printf(ch, "A partida perfeita!\r\n");
  else if (diff <= 1)
    ch_printf(ch, "Tome muito cuidado...\r\n");
  else if (diff <= 2)
    ch_printf(ch, "Não será algo tão fácil para você...\r\n");
  else if (diff <= 4)
    ch_printf(ch, "Você vai precisar de sorte!\r\n");
  else if (diff <= 6)
    ch_printf(ch, "Você vai precisar de muita sorte!\r\n");
  else if (diff <= 8)
    ch_printf(ch, "Você realmente confia na sua sorte...\r\n");
  else if (diff <= 10)
    act("Você é louc$r!?", FALSE, ch, NULL, NULL, TO_CHAR);
  else if (diff <= 14)
    act("Entendi. Você é mesmo louc$r!", FALSE, ch, NULL, NULL, TO_CHAR);
  else if (diff <= 24)
    ch_printf(ch, "Espere! Você ainda não escreveu seu testamento!\r\n");
  else
    ch_printf(ch, "Já começaram a preparar o seu velório.\r\n");
#endif

}



ACMD(do_diagnose)
{
  Character *vict;

  one_argument(argument, buf);

  if (*buf) {
    if ((vict = get_char_vis(ch, buf, NULL, FIND_CHAR_ROOM)) == NULL)
      send_to_char(NOPERSON, ch);
    else
      diag_char_to_char(vict, ch);
  } else {
    if (FIGHTING(ch))
      diag_char_to_char(FIGHTING(ch), ch);
    else
      send_to_char("Diagnosticar quem?\r\n", ch);
  }
}


const char *ctypes[] =
  { "desligado", "escasso", "normal", "completo", NULL };

ACMD(do_color)
{
  const char *usage =
    "Uso: color { desligado | escasso | normal | completo }\r\n";

  int tp;

  if (IS_NPC(ch))
    return;

  one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "Seu nível de cores atual é %s.\r\n", ctypes[COLOR_LEV(ch)]);
    return;
  }
  if (((tp = search_block(arg, ctypes, FALSE)) == -1)) {
    send_to_char(usage, ch);
    return;
  }
  REMOVE_BIT(PRF_FLAGS(ch), PRF_COLOR_1 | PRF_COLOR_2);
  SET_BIT(PRF_FLAGS(ch), (PRF_COLOR_1 * (tp & 1)) | (PRF_COLOR_2 * (tp & 2) >> 1));

  ch_printf(ch, "Seu nível de &+rc&-go&yr&-be&cs&+n agora está %s.\r\n", ctypes[tp]);
}


ACMD(do_term)
{
  const char *usage =
    "Uso: term [ tipo-de-terminal ]\r\n"
    "Consulte HELP TERM para uma lista dos terminais possíveis.\r\n";

  int r;

  if (ch->desc == NULL || IS_NPC(ch))
    return;

  if (ch->desc->original) {
    ch_printf(ch, "Esse comando só pode ser executado em seu próprio corpo.\r\n");
    return;
  }

  one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "Seu terminal atual é %s.\r\n",
	      term_types[(int) GET_TERM_TYPE(ch)]);
    if (GET_TERM_TYPE(ch) != DSC_TERM_TYPE(ch->desc))
      ch_printf(ch, "Porém, sua conexão está configurada para %s.\r\n",
		term_types[(int) DSC_TERM_TYPE(ch->desc)]);
    return;
  }

  if (((r = search_block(arg, term_types, false)) == -1)) {
    send_to_char(usage, ch);
    return;
  }
  DSC_TERM_TYPE(ch->desc) = r;
  GET_TERM_TYPE(ch) = r;

  ch_printf(ch, "Seu terminal foi alterado para %s.\r\n",
	    term_types[(int) GET_TERM_TYPE(ch)]);
}


ACMD(do_toggle)
{
  if (IS_NPC(ch))
    return;

  if (GET_WIMP_LEV(ch) == 0)
    strcpy(buf2, "DES");
  else
    sprintf(buf2, "%-3d", GET_WIMP_LEV(ch));

  if (GET_LEVEL(ch) >= LVL_IMMORT)
    ch_printf(ch,
	  "      No Hassle: %s    "
	  "      Holylight: %s    "
	  "     Room Flags: %s\r\n"

	  "      Holypower: %s\r\n\n",

	  ONOFF_C(PRF_FLAGGED(ch, PRF_NOHASSLE)),
	  ONOFF_C(PRF_FLAGGED(ch, PRF_HOLYLIGHT)),
	  ONOFF_C(PRF_FLAGGED(ch, PRF_ROOMFLAGS)),

	  ONOFF_C(PRF_FLAGGED(ch, PRF_HOLYPOWER)));

  ch_printf(ch,
	  "      Exibir Hp: %s    "
	  "     Modo Breve: %s    "
	  " Protec. Summon: %s\r\n"

	  "      Exibir Mv: %s    "
	  "  Modo Compacto: %s    "
	  "          Quest: %s\r\n"

	  "      Exibir Mn: %s    "
	  "   Repetir Com.: %s    "
	  " Auto Show Exit: %s\r\n"

	  "  Nível de fuga: %s    "
	  "     Modo ASCII: %s    "
	  " Exibir Hp opon: %s\r\n"

	  "   Limpar cores: %s    "
	  "   Nível de cor: %s\r\n",

	  ONOFF_C(PRF_FLAGGED(ch, PRF_DISPHP)),
	  ONOFF_C(PRF_FLAGGED(ch, PRF_BRIEF)),
	  ONOFF_C(!PRF_FLAGGED(ch, PRF_SUMMONABLE)),

	  ONOFF_C(PRF_FLAGGED(ch, PRF_DISPMOVE)),
	  ONOFF_C(PRF_FLAGGED(ch, PRF_COMPACT)),
	  YESNO_C(PRF_FLAGGED(ch, PRF_QUEST)),

	  ONOFF_C(PRF_FLAGGED(ch, PRF_DISPMANA)),
	  YESNO_C(!PRF_FLAGGED(ch, PRF_NOREPEAT)),
	  ONOFF_C(PRF_FLAGGED(ch, PRF_AUTOEXIT)),

	  buf2,
	  ONOFF_C(PRF_FLAGGED(ch, PRF_ASCII)),
	  ONOFF_C(PRF_FLAGGED(ch, PRF_HITBAR)),

	  ONOFF_C(PRF_FLAGGED(ch, PRF_NOUSRCLR)),
	  ctypes[COLOR_LEV(ch)]);
}


ACMD(do_spelllist)
{
  int i, j, class, start, end;
  const char *type, *classname;
  int count = 0, lvl_shown;
  vmString str;

  one_argument(argument, arg);

  if (cmd == &cmd_spell) {
    start = 1;
    end = MAX_SPELLS;
    type = "magia";
  } else if (cmd == &cmd_skill) {
    start = MAX_SPELLS + 1;
    end = MAX_SKILLS;
    type = "habilidade";
  } else
    return;

  if (*arg) {
    class = search_block(arg, pc_class_types, FALSE);
    if (class < 0 || class >= NUM_CLASSES) {
      ch_printf(ch, "Não é uma classe válida.\r\n");
      return;
    }
  } else
    class = GET_CLASS(ch);

  classname = pc_class_types[class];
  vmStrInit(&str);

  for (j = 1; j < LVL_IMMORT; j++) {
    lvl_shown = FALSE;
    for (i = start; i <= end; i++) {
      if (spell_info[i].min_level[class] != j)
	continue;

      if (!lvl_shown) {
	sprintf(buf, "[&y%3d&n] ", j);
	vmStrCat(&str, buf);
	lvl_shown = TRUE;
      } else
	vmStrCat(&str, "      ");

      vmStrCat(&str, spell_info[i].name);
      vmStrCat(&str, "\r\n");
      count++;
    }
  }

  if (count) {
    ch_printf(ch, "Estas são as %ss que um %s aprende:\r\n", type, classname);
    sprintf(buf, "&Wnível %s&n\r\n", type);
    new_page_string(ch->desc, vmStrGet(&str), ps_dynamic, buf);
  } else {
    ch_printf(ch, "%s nenhum aprende qualquer %s.\r\n", classname, type);
    vmStrFree(&str);
  }
}
