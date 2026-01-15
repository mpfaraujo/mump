/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: quest.c
 *  Usage: Quest interaction/control functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "room.h"

#include "db.h"
#include "interpreter.h"
#include "handler.h"
#include "constants.h"
#include "quest.h"


/* Command definitions ______________________________________________________ */
game_command_func do_qcontrol;
game_command_func do_quest;

Command cmd_qcontrol	= { LVL_DEMIGOD, POS_DEAD, do_qcontrol };
Command cmd_quest	= { 0, POS_DEAD, do_quest };


/* Global variables _________________________________________________________ */
struct quest_data quest = { qst_none, NULL, 0, 0 };


/* Local function prototypes ________________________________________________ */
static void quest_apply(Character *ch, int force);
static void quest_remove(Character *ch, int force);


/* Functions ________________________________________________________________ */

static void quest_apply(Character *ch, int force)
{
  Character *tch;
  Descriptor *d;

  SLIST_FOR(descriptor_list, d) {
    if (STATE(d) != CON_PLAYING)
      continue;

    if (d->original)
      tch = d->original;
    else if (d->character)
      tch = d->character;
    else
      continue;

    if (IS_NPC(tch) || !PRF_FLAGGED(tch, PRF_QUEST))
      continue;
    if (!CAN_SEE(tch, ch))
      continue;
    ch_printf(tch, "&g(quest)&n %s entra para grupo de busca.\r\n",
	      PERS(ch, tch));
  }

  if (force)
    ch_printf(ch, "&g(quest)&n Você foi incluíd%c no grupo de busca.\r\n",
	      GET_SEX(ch) == SEX_FEMALE ? 'a' : 'o');
  else
    ch_printf(ch, "&g(quest)&n Você entrou para o grupo de busca.\r\n");

  SET_BIT(PRF_FLAGS(ch), PRF_QUEST);
}


static void quest_remove(Character *ch, int force)
{
  Character *tch;
  Descriptor *d;

  REMOVE_BIT(PRF_FLAGS(ch), PRF_QUEST);

  if (force)
    ch_printf(ch, "&g(quest)&n Você foi retirad%c do grupo de busca.\r\n",
	      GET_SEX(ch) == SEX_FEMALE ? 'a' : 'o');
  else
    ch_printf(ch, "&g(quest)&n Você abandonou seus colegas do grupo de busca.\r\n");

  SLIST_FOR(descriptor_list, d) {
    if (STATE(d) != CON_PLAYING)
      continue;

    if (d->original)
      tch = d->original;
    else if (d->character)
      tch = d->character;
    else
      continue;

    if (IS_NPC(tch) || !PRF_FLAGGED(tch, PRF_QUEST))
      continue;
    if (!CAN_SEE(tch, ch))
      continue;
    ch_printf(tch, "&g(quest)&n %s abandonou o grupo de busca.\r\n",
	      PERS(ch, tch));
  }
}


ACMD(do_qcontrol)
{
  Character *tch;
  int low = 0, high = LVL_IMPL;
  char value[MAX_INPUT_LENGTH];

  const char *usage =
    "Uso: qcontrol { open | close | end | who }\r\n"
    "     qcontrol { owner | apply | kick | +o | -o } <jogador>\r\n"
    "     qcontrol level [<min>[-<max>]]\r\n";

  skip_spaces(&argument);
  two_arguments(argument, arg, value);

  if (!*arg) {
    if (quest.state == qst_none) {
      ch_printf(ch, "Não há nenhuma quest ativa.\r\n");
      return;
    }
    if (quest.owner)
      ch_printf(ch, "A quest atual está sendo organizada por %s.\r\n",
		PERS(quest.owner, ch));
    else
      ch_printf(ch, "A quest atual não possui organizador.\r\n");
    ch_printf(ch, "A quest está %s para novos buscadores.\r\n",
	      quest.state == qst_open ? "aberta" : "fechada");
    ch_printf(ch, "Jogadores de níveis %d a %d podem participar da quest.\r\n",
	      quest.min, quest.max);
    return;
  }

  if (quest.state == qst_none)
  {
    if (is_abbrev(arg, "open")) {
      quest.state = qst_open;
      quest.owner = ch;
      quest.min = 0; quest.max = LVL_IMMORT - 1;
      SET_BIT(PRF_FLAGS(ch), PRF_QUEST);
      SET_BIT(PLR_FLAGS(ch), PLR_QUESTOP);
      ch_printf(ch, "A quest foi iniciada tendo você como organizador%s.\r\n",
		GET_SEX(ch) == SEX_FEMALE ? "a" : "");
    } else
      ch_printf(ch, "Não há quest ativa no momento.\r\n");
  }
  else if (quest.owner == NULL || ch == quest.owner ||
	   GET_LEVEL(ch) > GET_LEVEL(quest.owner))
  {
    if (is_abbrev(arg, "open")) {		/* QC OPEN */
      if (quest.state != qst_open) {
	quest.state = qst_open;
	ch_printf(ch, "A quest foi aberta para novos buscadores (nívels %d a %d).\r\n",
		  quest.min, quest.max);
      } else
        ch_printf(ch, "A quest atual já está aberta!\r\n");
    } else if (is_abbrev(arg, "close")) {	/* QC CLOSE */
      if (quest.state != qst_closed) {
	quest.state = qst_closed;
	ch_printf(ch, "A quest foi fechada. Não será permitida a entrada de novos buscadores.\r\n");
      } else
	ch_printf(ch, "A quest atual já está fechada!\r\n");
    } else if (is_abbrev(arg, "end")) {		/* QC END */
      LIST_FOR(character_list, tch, l_global)
	if (IS_PC(tch) && (PRF_FLAGGED(tch, PRF_QUEST) ||
			   PLR_FLAGGED(tch, PLR_QUESTOP))) {
	  ch_printf(tch, "&g(quest)&n Quest encerrada!\r\n");
	  REMOVE_BIT(PRF_FLAGS(tch), PRF_QUEST);
	  REMOVE_BIT(PLR_FLAGS(tch), PLR_QUESTOP);
	}
      quest.state = qst_none;
      quest.owner = NULL;
      quest.min = quest.max = 0;
    } else if (is_abbrev(arg, "level")) {	/* QC LEVEL */
      if (!*value) {
	quest.min = 0;
	quest.max = LVL_IMMORT - 1;
	ch_printf(ch, "Quest aberta para todos os mortais.\r\n");
      } else if (isdigit(*value)) {
	sscanf(value, "%d-%d", &low, &high);
	if ((low >= 0) && (high <= LVL_IMPL) && (high >= low)) {
	  quest.min = low;
	  quest.max = high;
	  ch_printf(ch, "Quest aberta apenas para os jogadores de níveis entre %d e %d.\r\n",
		    quest.min, quest.max);
	} else
	  ch_printf(ch, "Valor inválido.\r\n");
      } else
	ch_printf(ch, "Valor inválido.\r\n");
    } else if (is_abbrev(arg, "owner")) {	/* QC OWNER */
      if (!*value) {
	quest.owner = NULL;
	ch_printf(ch, "Não há mais organizador para a quest atual.\r\n");
      } else {
	if ((tch = get_player_vis(ch, value, NULL, FIND_CHAR_WORLD)) == NULL)
	  ch_print(ch, NOPERSON);
	else if (quest.owner == ch)
	  ch_printf(ch, "%s já é organizador%s da quest!\r\n", GET_NAME(tch),
		    GET_SEX(ch) == SEX_FEMALE ? "a" : "");
	else if (tch->desc == NULL)
	  ch_printf(ch, "%s está sem conexão no momento.\r\n", GET_NAME(tch));
	else if (GET_LEVEL(tch) < LVL_DEMIGOD)
	  ch_printf(ch, "%s não pode organizar quests.\r\n", GET_NAME(tch));
	else {
	  ch_printf(ch, "Você transfere a organização da quest atual para %s.\r\n",
		    GET_NAME(tch));
	  quest.owner = tch;
	  SET_BIT(PRF_FLAGS(tch), PRF_QUEST);
	  SET_BIT(PLR_FLAGS(tch), PLR_QUESTOP);
	  ch_printf(tch, "%s transferiu para você a organização da quest atual.\r\n",
		    GET_NAME(ch));
	}
      }
    } else if (!str_cmp(arg, "+o")) {		/* QC +O */
      if (*value) {
	if ((tch = get_player_vis(ch, value, NULL, FIND_CHAR_WORLD)) == NULL)
	  ch_print(ch, NOPERSON);
	else if (PLR_FLAGGED(tch, PLR_QUESTOP))
	  ch_printf(ch, "%s já é operador%s.\r\n", GET_NAME(tch),
		    GET_SEX(tch) == SEX_FEMALE ? "a" : "");
	else if (tch->desc == NULL)
	  ch_printf(ch, "%s está sem conexão no momento.\r\n", GET_NAME(tch));
	else if (GET_LEVEL(tch) < LVL_GRIMM)
	  ch_printf(ch, "%s não pode ser operador%s.\r\n", GET_NAME(tch),
		    GET_SEX(tch) == SEX_FEMALE ? "a" : "");
	else {
	  ch_printf(ch, "Você dá privilégios de operador%s de quest para %s.\r\n",
		    GET_SEX(tch) == SEX_FEMALE ? "a" : "", GET_NAME(tch));
	  SET_BIT(PRF_FLAGS(tch), PRF_QUEST);
	  SET_BIT(PLR_FLAGS(tch), PLR_QUESTOP);
	  ch_printf(tch, "%s deu a você privilégios de operador%s de quest.\r\n",
		    GET_NAME(ch), GET_SEX(tch) == SEX_FEMALE ? "a" : "");
	}
      } else
	ch_printf(ch, "Quem?\r\n");
    } else if (!str_cmp(arg, "-o")) {		/* QC -O */
      if (*value) {
	if ((tch = get_player_vis(ch, value, NULL, FIND_CHAR_WORLD)) == NULL)
	  ch_print(ch, NOPERSON);
	else if (!PLR_FLAGGED(tch, PLR_QUESTOP))
	  ch_printf(ch, "%s não é operador%s.\r\n", GET_NAME(tch),
		    GET_SEX(tch) == SEX_FEMALE ? "a" : "");
	else {
	  ch_printf(ch, "Você retira os privilégios de operador%s de quest de %s.\r\n",
		    GET_SEX(tch) == SEX_FEMALE ? "a" : "", GET_NAME(tch));
	  REMOVE_BIT(PLR_FLAGS(tch), PLR_QUESTOP);
	  ch_printf(tch, "%s retirou de você os privilégios de operador%s de quest.\r\n",
		    GET_NAME(ch), GET_SEX(tch) == SEX_FEMALE ? "a" : "");
	}
      } else
	ch_printf(ch, "Quem?\r\n");
    } else if (is_abbrev(arg, "apply")) {	/* QC APPLY */
      if (*value) {
	if ((tch = get_player_vis(ch, value, NULL, FIND_CHAR_WORLD)) == NULL)
	  ch_print(ch, NOPERSON);
	else if (PRF_FLAGGED(tch, PRF_QUEST))
	  ch_printf(ch, "%s já é participante da quest atual.\r\n",
		    GET_NAME(tch));
	else {
	  ch_printf(ch, "Você inclui %s como participante da quest atual.\r\n",
		    GET_NAME(tch));
	  quest_apply(tch, TRUE);
	}
      } else
	ch_printf(ch, "Quem?\r\n");
    } else if (is_abbrev(arg, "kick")) {	/* QC KICK */
      if (*value) {
	if ((tch = get_player_vis(ch, value, NULL, FIND_CHAR_WORLD)) == NULL)
	  ch_print(ch, NOPERSON);
	else if (!PRF_FLAGGED(tch, PRF_QUEST))
	  ch_printf(ch, "%s não é participante da quest atual.\r\n",
		    GET_NAME(tch));
	else {
	  ch_printf(ch, "Você retira %s da quest atual.\r\n", GET_NAME(tch));
	  quest_remove(tch, TRUE);
	}
      } else
	ch_printf(ch, "Quem?\r\n");
    } else if (is_abbrev(arg, "who")) {		/* QC WHO */
      vmString str;

      vmStrInit(&str);
      if ((tch = quest.owner) && CAN_SEE(ch, tch)) {
	sprintf(buf, "[%3d %3s] [%5d] &G*&B%-12s&n",
		GET_LEVEL(tch), CLASS_ABBR(tch), IN_ROOM(tch)->vnum,
		GET_NAME(tch));
	if (!tch->desc)
	  strcat(buf, " &Y(linkless)");
	strcat(buf, "&+n\r\n");
	vmStrCat(&str, buf);
      }
      LIST_FOR(character_list, tch, l_global) {
	if (IS_NPC(tch) || tch == quest.owner || !PLR_FLAGGED(tch, PLR_QUESTOP))
	  continue;
	sprintf(buf, "[%3d %3s] [%5d] &g@&B%-12s&n",
		GET_LEVEL(tch), CLASS_ABBR(tch), IN_ROOM(tch)->vnum,
		GET_NAME(tch));
	if (!tch->desc)
	  strcat(buf, " &Y(linkless)");
	strcat(buf, "&+n\r\n");
	vmStrCat(&str, buf);
      }
      LIST_FOR(character_list, tch, l_global) {
	if (IS_NPC(tch) || PLR_FLAGGED(tch, PLR_QUESTOP) ||
	    !PRF_FLAGGED(tch, PRF_QUEST))
	  continue;
	sprintf(buf, "[%3d %3s] [%5d]  &B%-12s&n",
		GET_LEVEL(tch), CLASS_ABBR(tch), IN_ROOM(tch)->vnum,
		GET_NAME(tch));
	if (!tch->desc)
	  strcat(buf, " &Y(linkless)");
	strcat(buf, "&+n\r\n");
	vmStrCat(&str, buf);
      }
      new_page_string(ch->desc, vmStrGet(&str), ps_dynamic, NULL);
    } else
      ch_print(ch, usage);
  } else
    ch_printf(ch, "Você não tem permissão para usar este comando.\r\n");
}


ACMD(do_quest)
{
  skip_spaces(&argument);

  if (IS_NPC(ch)) {
    ch_printf(ch, "Monstros não podem participar de buscas!\r\n");
    return;
  }
  if (IS_DEAD(ch)) {
    act("Hum... difícil... você está mort$r!", TRUE, ch, NULL, NULL, TO_CHAR);
    return;
  }

  if (quest.owner && quest.owner == ch) {
    ch_printf(ch, "Você é organizador%s da quest! Não pode deixá-la desta maneira.\r\n",
	      GET_SEX(ch) == SEX_FEMALE ? "a" : "");
  } else if (PLR_FLAGGED(ch, PLR_QUESTOP)) {
    REMOVE_BIT(PLR_FLAGS(ch), PLR_QUESTOP);
    ch_printf(ch, "&g(quest)&n Você deixou de ser operador da quest.\r\n");
  } else if (PRF_FLAGGED(ch, PRF_QUEST)) {
    quest_remove(ch, FALSE);
  } else {
    if (quest.state == qst_open) {
      if (GET_LEVEL(ch) >= LVL_DEMIGOD ||
	  (GET_LEVEL(ch) >= quest.min && GET_LEVEL(ch) <= quest.max)) {
	quest_apply(ch, FALSE);
      } else
	ch_printf(ch, "Sinto muito, mas esta quest não é para você.\r\n");
    } else if (quest.state == qst_closed)
      ch_printf(ch, "A quest atual está fechada para a entrada de novos buscadores.\r\n");
    else
      ch_printf(ch, "Não há nenhuma quest ativa no momento.\r\n");
  }
}

