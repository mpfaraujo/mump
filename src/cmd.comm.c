/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmd.comm.c
 *  Usage: Player-level communication commands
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
#include "object.h"

#include "interpreter.h"
#include "plugin.h"
#include "channels.h"
#include "special.h"
#include "handler.h"
#include "db.h"
#include "constants.h"
#include "editor.h"


/* Command definitions ______________________________________________________ */
game_command_func do_channel;
game_command_func do_say;
game_command_func do_emote;
game_command_func do_gsay;
game_command_func do_tell;
game_command_func do_reply;
game_command_func do_spec_comm;
game_command_func do_write;
game_command_func do_gen_comm;
game_command_func do_qcomm;
game_command_func do_pray;

Command cmd_channel	= { 0, POS_DEAD, do_channel };
Command cmd_say		= { 0, POS_RESTING, do_say };
Command cmd_emote	= { 1, POS_RESTING, do_emote };
Command cmd_gsay	= { 0, POS_SLEEPING, do_gsay };
Command cmd_tell	= { 0, POS_SLEEPING, do_tell };
Command cmd_reply	= { 0, POS_SLEEPING, do_reply };
Command cmd_ask		= { 0, POS_RESTING, do_spec_comm };
Command cmd_whisper	= { 0, POS_RESTING, do_spec_comm };
Command cmd_write	= { 1, POS_STANDING, do_write };
Command cmd_auction	= { 0, POS_SLEEPING, do_gen_comm };
Command cmd_gossip	= { 0, POS_SLEEPING, do_gen_comm };
Command cmd_grats	= { 0, POS_SLEEPING, do_gen_comm };
Command cmd_shout	= { 0, POS_RESTING, do_gen_comm };
Command cmd_qsay	= { 0, POS_RESTING, do_qcomm };
Command cmd_qecho	= { LVL_GRIMM, POS_DEAD, do_qcomm };
Command cmd_pray	= { 1, POS_RESTING, do_pray };


/* External variables _______________________________________________________ */
extern int max_filesize;


/* Local function prototypes ________________________________________________ */
int set_channel(Character *ch, bitvector16_t chan, int value);
void perform_tell(Character *ch, Character *vict, char *arg);
int is_tell_ok(Character *ch, Character *vict);


/* Functions ________________________________________________________________ */
/* -- jr - Aug 07, 2000 */
int set_channel(Character *ch, bitvector16_t chan, int value)
{
  int c = 0;
  size_t nr;

  if (IS_NPC(ch))
    return (c);

  for (nr = 0; nr < sizeof(bitvector16_t) * 8; nr++) {
    if (!channel_bits[nr])
      return (c);
    if (!IS_SET(chan, (1 << nr)))
      continue;
    if (value == false && IS_SET(CHN_FLAGS(ch), (1 << nr))) {
      REMOVE_BIT(CHN_FLAGS(ch), (1 << nr));
      ch_printf(ch, "Canal %s desativado.\r\n", channel_bits[nr]);
    } else if (value == true && !IS_SET(CHN_FLAGS(ch), (1 << nr))) {
      SET_BIT(CHN_FLAGS(ch), (1 << nr));
      ch_printf(ch, "Canal %s ativado.\r\n", channel_bits[nr]);
    } else
      continue;
    c++;
  }
  return (c);
}


#define CHANNEL_USAGE "Uso: channel [ {+|-}canal ]\r\n"
ACMD(do_channel)
{
  const char *usage =
    "Uso: channel [ +all | -all ] [ +canal | -canal ] ...\r\n";
  struct {
    const char *name;
    level_t minlev;
    bitvector16_t bit;
    int mod;
  } channels[] = {
    { "TELL"	, 0		, CHN_TELL	, 0 },
    { "GOSSIP"	, 0		, CHN_GOSSIP	, 0 },
    { "SHOUT"	, 0		, CHN_SHOUT	, 0 },
    { "AUCTION"	, 0		, CHN_AUCTION	, 0 },
    { "GRATS"	, 0		, CHN_GRATS	, 0 },
    { "CLAN"	, 0		, CHN_CLAN	, 0 },
    { "WIZNET"	, LVL_IMMORT	, CHN_WIZNET	, 0 },
    { NULL, 0, 0 }
  };

  int i, c, setbit;
  int count_mods = 0;

  if (IS_NPC(ch))
    return;

  skip_spaces(&argument);

  if (!*argument) {
    for (i = 0, c = 0; channels[i].name; i++)
      if (GET_LEVEL(ch) >= channels[i].minlev) {
	ch_printf(ch, "[%s] %-12s",
	    ONOFF_C(CHN_FLAGGED(ch, channels[i].bit)), channels[i].name);
	if (!(++c % 4))
	  ch_printf(ch, "\r\n");
      }

    if (c == 0)
      ch_printf(ch, "Nenhum canal disponível.\r\n");
    else if (c % 4)
      ch_printf(ch, "\r\n");
    return;
  }

  argument = any_one_arg(argument, arg);

  if (!strcasecmp(arg, "+all")) {
    for (i = 0; channels[i].name; i++)
      if (channels[i].minlev == 0)
	channels[i].mod = +1;
    argument = any_one_arg(argument, arg);
  } else if (!strcasecmp(arg, "-all")) {
    for (i = 0; channels[i].name; i++)
      if (channels[i].minlev == 0)
	channels[i].mod = -1;
    argument = any_one_arg(argument, arg);
  }

  while (*arg) {
    if ((arg[0] != '+' && arg[0] != '-') || arg[1] == '\0') {
      send_to_char(usage, ch);
      return;
    }

    setbit = (arg[0] == '+');

    for (i = 0; channels[i].name; i++)
      if (GET_LEVEL(ch) >= channels[i].minlev)
	if (is_abbrev(arg+1, channels[i].name)) {
	  if (channels[i].mod > 1 || channels[i].mod < -1) {
	    send_to_char(usage, ch);
	    return;
	  }
	  channels[i].mod = setbit ? +2 : -2;
	  break;
	}

    if (channels[i].name == NULL) {
      ch_printf(ch, "Não existe canal '%s'.\r\n", arg+1);
      return;
    }

    argument = any_one_arg(argument, arg);
  }

  for (i = 0, c = 0; channels[i].name; i++) {
    if (channels[i].mod > 0 && ++c)
      count_mods += set_channel(ch, channels[i].bit, true);
    else if (channels[i].mod < 0 && ++c)
      count_mods += set_channel(ch, channels[i].bit, false);
  }

  if (c == 0)
    send_to_char(usage, ch);
  else if (count_mods == 0)
    ch_printf(ch, "Os seus canais já estão ajustados corretamente.\r\n");
}


ACMD(do_say)
{
  skip_spaces(&argument);

  if (!*argument) {
    ch_printf(ch, "Sim, mas O QUÊ você deseja dizer?\r\n");
    return;
  }

  if (!IN_ROOM(ch)) {
    ch_printf(ch, "Ninguém vai te escutar aqui...\r\n");
    return;
  }

  strcpy(arg, argument);

#ifdef PLUGIN_SUPPORT
  if (IS_PC(ch)) {
    Plugin *plg;

    SLIST_FOR(loaded_plugins, plg)
      if (plg->on_player_speech)
	if (plg->on_player_speech(ch, CHANNEL_SAY, IN_ROOM(ch), arg))
	  return;
  }
#endif

  sprintf(buf, "$n disse, '&[%s&:&]'", arg);

  if (IS_DEAD(ch)) /* IMPLEMENTED */
    act(buf, FALSE, ch, 0, 0, TO_DEAD);
  else
    act(buf, FALSE, ch, 0, 0, TO_ROOM);

  if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_NOREPEAT))
    ch_print(ch, OK);
  else {
    sprintf(buf, "Você disse, '&[%s&:&]'", arg);
    act(buf, FALSE, ch, 0, 0, TO_CHAR);
  }

  /*
   * Trigger event-driven special procedures.
   */
  event_special(ch, spEvTalk, arg);
}


ACMD(do_emote)
{
  skip_spaces(&argument);

  if (!*argument) {
    ch_printf(ch, "Sim.. mas o que?\r\n");
    return;
  }

  if (!IN_ROOM(ch)) {
    ch_printf(ch, "Ninguém vai te escutar aqui...\r\n");
    return;
  }

  strcpy(arg, argument);

#ifdef PLUGIN_SUPPORT
  if (IS_PC(ch)) {
    Plugin *plg;

    SLIST_FOR(loaded_plugins, plg)
      if (plg->on_player_speech)
	if (plg->on_player_speech(ch, CHANNEL_EMOTE, IN_ROOM(ch), arg))
	  return;
  }
#endif

  sprintf(buf, "$n &[%s&:&]", arg);

  act(buf, FALSE, ch, 0, 0, TO_ROOM);
  if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_NOREPEAT))
    ch_print(ch, OK);
  else
    act(buf, FALSE, ch, 0, 0, TO_CHAR);
}


ACMD(do_gsay)
{
  Character *k;
  Follower *f;

  skip_spaces(&argument);

  if (IS_DEAD(ch)) {
    act("Sinto muito, mas você está mort$r.", TRUE, ch, NULL, NULL, TO_CHAR);
    return;
  }

  if (!AFF_FLAGGED(ch, AFF_GROUP)) {
    ch_printf(ch, "Mas você não é membro de um grupo!\r\n");
    return;
  }

  if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_SOUNDPROOF) && !HAS_HOLYPOWER(ch, LVL_DEMIGOD)) {
    ch_printf(ch, "As paredes parecem absorver seus pensamentos.\r\n");
    return;
  }

  if (!*argument) {
    ch_printf(ch, "Sim, mas O QUÊ você quer falar para o grupo?\r\n");
    return;
  }

  if (ch->master)
    k = ch->master;
  else
    k = ch;

  strcpy(arg, argument);

#ifdef PLUGIN_SUPPORT
  if (IS_PC(ch)) {
    Plugin *plg;

    SLIST_FOR(loaded_plugins, plg)
      if (plg->on_player_speech)
	if (plg->on_player_speech(ch, CHANNEL_GROUP, NULL, arg))
	  return;
  }
#endif

  sprintf(buf, "$n falou por telepatia com o grupo, '&[%s&:&]'", arg);

  if (AFF_FLAGGED(k, AFF_GROUP) && (k != ch))
    if (GET_LEVEL(k) >= LVL_DEMIGOD || !ROOM_FLAGGED(IN_ROOM(k), ROOM_SOUNDPROOF))
      act(buf, FALSE, ch, 0, k, TO_VICT | TO_SLEEP);

  for (f = k->followers; f; f = f->next)
    if (AFF_FLAGGED(f->follower, AFF_GROUP) && (f->follower != ch))
      if (GET_LEVEL(f->follower) >= LVL_DEMIGOD
	  || !ROOM_FLAGGED(IN_ROOM(f->follower), ROOM_SOUNDPROOF))
	act(buf, FALSE, ch, 0, f->follower, TO_VICT | TO_SLEEP);

  if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_NOREPEAT))
    send_to_char(OK, ch);
  else {
    sprintf(buf, "Você falou por telepatia com o grupo, '&[%s&:&]'", arg);
    act(buf, FALSE, ch, 0, 0, TO_CHAR | TO_SLEEP);
  }
}


void perform_tell(Character *ch, Character *vict, char *arg)
{
  sprintf(buf, "&B$n falou por telepatia com você, '&[%s&:&]'&n", arg);
  act(buf, FALSE, ch, 0, vict, TO_VICT | TO_SLEEP);

  if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_NOREPEAT))
    send_to_char(OK, ch);
  else {
    sprintf(buf, "&BVocê falou por telepatia com $N, '&[%s&:&]'&n", arg);
    act(buf, FALSE, ch, 0, vict, TO_CHAR | TO_SLEEP);
  }

  if (IS_PC(vict) && IS_PC(ch))
    GET_LAST_TELL(vict) = GET_IDNUM(ch);
}

/* -- jr - 30/11/1999
 * Check if vict may receive a tell message from ch.
 *
 * -- jr - May 30, 2000 * AFK support
 */
int is_tell_ok(Character *ch, Character *vict)
{
  if (ch == vict)
    act("Você tentou dizer algo para si mesm$r.", FALSE, ch, 0, 0, TO_CHAR | TO_SLEEP);
  else if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_SOUNDPROOF) && !HAS_HOLYPOWER(ch, LVL_DEMIGOD))
    act("Este lugar parece absorver seus pensamentos.", FALSE, ch, 0, 0, TO_CHAR | TO_SLEEP);
  else if (IS_PC(vict) && !vict->desc)	/* linkless */
    act("$N está sem conexão no momento.", FALSE, ch, 0, vict, TO_CHAR | TO_SLEEP);
  else if (IS_PC(vict) && vict->desc && DSC_FLAGGED(vict->desc, DSC_AFK))
    act("$N parece estar em outra realidade...", FALSE, ch, 0, vict, TO_CHAR | TO_SLEEP);
  else if (vict->desc && vict->desc->editor)
    act("$N está escrevendo uma mensagem no momento. Tente em alguns minutos.", FALSE, ch, 0, vict, TO_CHAR | TO_SLEEP);
  else if (!HAS_HOLYPOWER(ch, LVL_DEMIGOD) &&
	   ((IS_PC(vict) && !CHN_FLAGGED(vict, CHN_TELL)) ||
	    ROOM_FLAGGED(IN_ROOM(vict), ROOM_SOUNDPROOF)))
    act("$N não consegue lhe ouvir.", FALSE, ch, 0, vict, TO_CHAR | TO_SLEEP);
  else
    return (TRUE);

  return (FALSE);
}

/*
 * Yes, do_tell probably could be combined with whisper and ask, but
 * called frequently, and should IMHO be kept as tight as possible.
 */
ACMD(do_tell)
{
  Character *vict = NULL;

  /* -- jr 15/09/99 * Evitar que mobs sejam ordenados a falar telepaticamente */
  if (!ch->desc)
    return;

  set_channel(ch, CHN_TELL, TRUE);

  half_chop(argument, buf, arg);

  if (!*buf || !*arg) {
    ch_printf(ch, "Com quem você deseja falar? E o quê?\r\n");
    return;
  }
  if (GET_LEVEL(ch) < LVL_IMMORT && !(vict = get_player_vis(ch, buf, NULL, FIND_CHAR_WORLD))) {
    ch_print(ch, NOPERSON);
    return;
  }
  if (GET_LEVEL(ch) >= LVL_IMMORT && !(vict = get_char_vis(ch, buf, NULL, FIND_CHAR_WORLD))) {
    ch_print(ch, NOPERSON);
    return;
  }
  if (!is_tell_ok(ch, vict))
    return;

#ifdef PLUGIN_SUPPORT
  if (IS_PC(ch)) {
    Plugin *plg;

    SLIST_FOR(loaded_plugins, plg)
      if (plg->on_player_speech)
	if (plg->on_player_speech(ch, CHANNEL_TELL, vict, arg))
	  return;
  }
#endif

  perform_tell(ch, vict, arg);
}


ACMD(do_reply)
{
  Character *tch;

  if (IS_NPC(ch))
    return;

  skip_spaces(&argument);

  if (!GET_LAST_TELL(ch)) {
    ch_printf(ch, "Você não tem ninguém para responder!\r\n");
    return;
  }
  if (!*argument) {
    ch_printf(ch, "O que você deseja responder?\r\n");
    return;
  }
  /*
   * Make sure the person you're replying to is still playing by searching
   * for them.  Note, now last tell is stored as player IDnum instead of
   * a pointer, which is much better because it's safer, plus will still
   * work if someone logs out and back in again.
   */

  LIST_FOR(character_list, tch, l_global)
    if (IS_PC(tch) && GET_IDNUM(tch) == GET_LAST_TELL(ch))
      break;

  if (tch == NULL) {
    ch_printf(ch, "Esta pessoa já não está mais jogando.\r\n");
    GET_LAST_TELL(ch) = 0;
    return;
  }

  if (!is_tell_ok(ch, tch))
    return;

#ifdef PLUGIN_SUPPORT
  {
    Plugin *plg;

    SLIST_FOR(loaded_plugins, plg)
      if (plg->on_player_speech)
	if (plg->on_player_speech(ch, CHANNEL_TELL, tch, arg))
	  return;
  }
#endif

  perform_tell(ch, tch, argument);

  if (GET_LEVEL(ch) < LVL_DEMIGOD)
    GET_LAST_TELL(ch) = 0;
}


ACMD(do_spec_comm)
{
  struct {
    Command *cmd;
    int channel;
    const char *action;
    const char *action_verb;
    const char *action_others;
  } cmdlist[] = {
    { &cmd_whisper, CHANNEL_WHISPER, "sussurra para", "sussurrar", "$n sussurra algo para $N." },
    { &cmd_ask, CHANNEL_ASK, "pergunta para", "perguntar", "$n faz uma pergunta para $N." },
    { NULL, 0, NULL, NULL, NULL }
  };

  Character *vict;
  int subcmd;

  for (subcmd = 0; cmdlist[subcmd].cmd; subcmd++)
    if (cmdlist[subcmd].cmd == cmd)
      break;
  if (!cmdlist[subcmd].cmd)
    return;

  half_chop(argument, buf, arg);

  if (!*buf || !*arg) {
    ch_printf(ch, "Para quem você deseja %s... e o quê??\r\n", cmdlist[subcmd].action_verb);
    return;
  }
  if (!(vict = get_char_vis(ch, buf, NULL, FIND_CHAR_ROOM))) {
    ch_print(ch, NOPERSON);
    return;
  }
  if (IS_DEAD(ch)) {
    ch_printf(ch, "É difícil %s algo quando você está morto...\r\n", cmdlist[subcmd].action_verb);
    return;
  }
  if (vict == ch) {
    ch_printf(ch, "Você não consegue esticar sua boca até sua própria orelha...\r\n");
    return;
  }

#ifdef PLUGIN_SUPPORT
  if (IS_PC(ch)) {
    Plugin *plg;

    SLIST_FOR(loaded_plugins, plg)
      if (plg->on_player_speech)
	if (plg->on_player_speech(ch, cmdlist[subcmd].channel, vict, arg))
	  return;
  }
#endif

  sprintf(buf, "$n %s você, '&[%s&:&]'", cmdlist[subcmd].action, arg);
  act(buf, FALSE, ch, 0, vict, TO_VICT);

  if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_NOREPEAT))
    ch_print(ch, OK);
  else
    ch_printf(ch, "Você %s %s, '&[%s&:&]'\r\n", cmdlist[subcmd].action, GET_NAME(vict), arg);

  act(cmdlist[subcmd].action_others, FALSE, ch, 0, vict, TO_NOTVICT);
}



#define MAX_NOTE_LENGTH 2048	/* arbitrary */

ACMD(do_write)
{
  Object *paper, *pen = NULL;
  char *papername, *penname;
  Editor *ed;

  papername = buf1;
  penname = buf2;

  two_arguments(argument, papername, penname);

  if (!ch->desc)
    return;

  if (!*papername) {		/* nothing was delivered */
    ch_printf(ch, "Escrever?  Com o quê?  Aonde?  O que você está tentando fazer?!?\r\n");
    return;
  }

  if IS_DEAD(ch) {
    act("Você não pode escrever enquanto estiver mort$r, certo?", FALSE, ch, NULL, NULL, TO_CHAR);
    return;
  }


  if (*penname) {		/* there were two arguments */
    if (!(paper = get_obj_in_list_vis(ch, papername, NULL, &ch->carrying))) {
      ch_printf(ch, "Você não tem %s.\r\n", papername);
      return;
    }
    if (!(pen = get_obj_in_list_vis(ch, penname, NULL, &ch->carrying))) {
      ch_printf(ch, "Você não tem %s.\r\n", penname);
      return;
    }
  } else {		/* there was one arg.. let's see what we can find */
    if (!(paper = get_obj_in_list_vis(ch, papername, NULL, &ch->carrying))) {
      ch_printf(ch, "Não há nenhum %s em seu inventário.\r\n", papername);
      return;
    }
    if (GET_OBJ_TYPE(paper) == ITEM_PEN) {	/* oops, a pen.. */
      pen = paper;
      paper = NULL;
    } else if (GET_OBJ_TYPE(paper) != ITEM_NOTE) {
      ch_printf(ch, "Isso não foi feito para ter algo escrito.\r\n");
      return;
    }
    /* One object was found.. now for the other one. */
    if (!GET_EQ(ch, WEAR_HOLD)) {
      ch_printf(ch, "Você não pode escrever apenas com um(a) %s.\r\n", papername);
      return;
    }
    if (!CAN_SEE_OBJ(ch, GET_EQ(ch, WEAR_HOLD))) {
      ch_printf(ch, "A coisa que você está segurando está invisível!  Eca!!\r\n");
      return;
    }
    if (pen)
      paper = GET_EQ(ch, WEAR_HOLD);
    else
      pen = GET_EQ(ch, WEAR_HOLD);
  }


  /* ok.. now let's see what kind of stuff we've found */
  if (GET_OBJ_TYPE(pen) != ITEM_PEN)
    act("$p não serve para escrever.", FALSE, ch, pen, 0, TO_CHAR);
  else if (GET_OBJ_TYPE(paper) != ITEM_NOTE)
    act("$p não foi feito para ter algo escrito.", FALSE, ch, paper, 0, TO_CHAR);
  else {

    act("$n começa a escrever uma anotação.", TRUE, ch, 0, 0, TO_ROOM);

    ed = create_editor(&GET_OBJ_ACT_DESCR(paper), MAX_NOTE_LENGTH);
    editor_start(DESC(ch), ed);
  }
}



/***********************************************************************
 * generalized communication func, originally by Fred C. Merkel (Torg) *
 ***********************************************************************/

ACMD(do_gen_comm)
{
  struct {
    Command *cmd;
    int channel;
    bitvector16_t bit;
    const char *actverb;
    const char *actname;
    const char *color;
  } cmdlist[] = {
    { &cmd_shout, CHANNEL_SHOUT, CHN_SHOUT, "gritar", "grita", "&-y" },
    { &cmd_gossip, CHANNEL_GOSSIP, CHN_GOSSIP, "tagarelar", "tagarela", "&-y" },
    { &cmd_auction, CHANNEL_AUCTION, CHN_AUCTION, "leiloar", "leiloa", "&-m" },
    { &cmd_grats, CHANNEL_GRATS, CHN_GRATS, "parabenizar", "parabeniza", "&-g"},
    { NULL, 0, 0, NULL, NULL, NULL }
  };

  Descriptor *i;
  int subcmd;

  /* to keep pets, etc from being ordered to shout */
  if (!DESC(ch))
    return;

  /* find command */
  for (subcmd = 0; cmdlist[subcmd].cmd; subcmd++)
    if (cmdlist[subcmd].cmd == cmd)
      break;
  if (!cmdlist[subcmd].cmd)
    return;

  if (PLR_FLAGGED(ch, PLR_NOSHOUT)) {
    ch_printf(ch, "Você não pode %s!!\r\n", cmdlist[subcmd].actverb);
    return;
  }
  if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_SOUNDPROOF) &&
      !HAS_HOLYPOWER(ch, LVL_GOD)) {
    ch_printf(ch, "As paredes parecem absorver suas palavras.\r\n");
    return;
  }

  /* level_can_shout defined in config.c */
  if (GET_LEVEL(ch) < mud.level.shout) {
    ch_printf(ch, "Você precisa chegar no nível %d para poder %s.\r\n",
	      mud.level.shout, cmdlist[subcmd].actverb);
    return;
  }

  /* make sure the char is on the channel */
  set_channel(ch, cmdlist[subcmd].bit, TRUE);

  /* skip leading spaces */
  skip_spaces(&argument);

  /* make sure that there is something there to say! */
  if (!*argument) {
    ch_printf(ch, "Sim, %s, legal, %s você pode, mas O QUÊ???\r\n",
	      cmdlist[subcmd].actverb, cmdlist[subcmd].actverb);
    return;
  }

  strcpy(arg, argument);

#ifdef PLUGIN_SUPPORT
  if (IS_PC(ch)) {
    Plugin *plg;

    SLIST_FOR(loaded_plugins, plg)
      if (plg->on_player_speech)
	if (plg->on_player_speech(ch, cmdlist[subcmd].channel, NULL, arg))
	  return;
  }
#endif

  /* first, set up strings to be given to the communicator */
  if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_NOREPEAT))
    ch_print(ch, OK);
  else
    ch_printf(ch, "%sVocê %s, '&[%s&:&]'&n\r\n",
	      cmdlist[subcmd].color, cmdlist[subcmd].actname, arg);

  sprintf(buf, "%s$n %s, '&[%s&:&]'&n",
	  cmdlist[subcmd].color, cmdlist[subcmd].actname, arg);
  sprintf(buf1, "%s$n %s (na área %d), '&[%s&:&]'&n",
	  cmdlist[subcmd].color, cmdlist[subcmd].actname,
          IN_ROOM(ch)->zone->vnum, arg);

  /* now send all the strings out */
  SLIST_FOR(descriptor_list, i) {
    if (STATE(i) != CON_PLAYING || i == ch->desc || i->character == NULL)
      continue;
    if (IS_PC(i->character) && !CHN_FLAGGED(i->character, cmdlist[subcmd].bit))
      continue;
    if (GET_LEVEL(i->character) < LVL_DEMIGOD &&
	ROOM_FLAGGED(IN_ROOM(i->character), ROOM_SOUNDPROOF))
      continue;

    if (cmd == &cmd_shout) {
      if ((IN_ROOM(ch)->zone == IN_ROOM(i->character)->zone) &&
	  (IN_ROOM(ch)->subzone == IN_ROOM(i->character)->subzone) &&
	  AWAKE(i->character))
	act(buf, FALSE, ch, 0, i->character, TO_VICT | TO_SLEEP);
      else if (GET_LEVEL(i->character) >= LVL_DEMIGOD)
	act(buf1, FALSE, ch, 0, i->character, TO_VICT | TO_SLEEP);
    } else
      act(buf, FALSE, ch, 0, i->character, TO_VICT | TO_SLEEP);
  }
}


ACMD(do_qcomm)
{
  Descriptor *i;

  if (IS_PC(ch) && !PRF_FLAGGED(ch, PRF_QUEST)) {
    ch_printf(ch, "Você não faz parte do grupo de busca (quest)!\r\n");
    return;
  }
  if (cmd == &cmd_qecho && !PLR_FLAGGED(ch, PLR_QUESTOP) &&
      GET_LEVEL(ch) < LVL_DEMIGOD) {
    ch_printf(ch, "Você não tem permissão para usar este comando!\r\n");
    return;
  }
  skip_spaces(&argument);

  if (!*argument) {
    ch_printf(ch, "Sim, legal, mas O QUÊ??\r\n");
    return;
  }

  strcpy(arg, argument);

#ifdef PLUGIN_SUPPORT
  if (IS_PC(ch) && cmd == &cmd_qsay) {
    Plugin *plg;

    SLIST_FOR(loaded_plugins, plg)
      if (plg->on_player_speech)
	if (plg->on_player_speech(ch, CHANNEL_QUEST, NULL, arg))
	  return;
  }
#endif

  if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_NOREPEAT))
    ch_print(ch, OK);
  else {
    if (cmd == &cmd_qsay)
      sprintf(buf, "Você disse para o grupo de \"quest\", '&[%s&:&]'", arg);
    else
      strcpy(buf, arg);
    act(buf, FALSE, ch, NULL, NULL, TO_CHAR);
  }

  if (cmd == &cmd_qsay)
    sprintf(buf, "$n disse para o grupo de \"quest\", '&[%s&:&]'", arg);
  else
    strcpy(buf, arg);

  SLIST_FOR(descriptor_list, i)
    if (STATE(i) == CON_PLAYING && i != ch->desc &&
	(IS_NPC(i->character) || PRF_FLAGGED(i->character, PRF_QUEST)))
      act(buf, FALSE, ch, NULL, i->character, TO_VICT | TO_SLEEP);
}


/* -- jr - Sep 17, 2000
 * PRAY channel.
 * A one-way channel betwen mortals and gods.
 */
ACMD(do_pray)
{
  Descriptor *d;
  Character *tch;
  FILE *fl;
  time_t ct = time(0);
  char *tmp = ctime(&ct);
  struct stat fbuf;

  if (!DESC(ch) || IS_NPC(ch))
    return;

  if (GET_LEVEL(ch) < mud.level.shout) {
    ch_printf(ch, "Suas preces só serão ouvidas a partir do nível %d.\r\n",
	      mud.level.shout);
    return;
  }

  skip_spaces(&argument);
  delete_doubledollar(argument);

  if (!*argument) {
    ch_printf(ch, "Rezar? O quê?\r\n");
    return;
  }

  strcpy(arg, argument);

#ifdef PLUGIN_SUPPORT
  {
    Plugin *plg;

    SLIST_FOR(loaded_plugins, plg)
      if (plg->on_player_speech)
	if (plg->on_player_speech(ch, CHANNEL_PRAY, NULL, arg))
	  return;
  }
#endif

  if (PRF_FLAGGED(ch, PRF_NOREPEAT))
    ch_print(ch, OK);
  else
    ch_printf(ch, "Você reza, '&[%s&:&]'\r\n", arg);

  act("$n se ajoelha e conversa com os Deuses.", FALSE, ch, NULL, NULL, TO_ROOM);

  if (PLR_FLAGGED(ch, PLR_HERETIC)) {
    ch_printf(ch, "Você tem a nítida impressão de que suas preces não serão ouvidas...\r\n");
    return;
  }

  SLIST_FOR(descriptor_list, d) {
    if (STATE(d) != CON_PLAYING)
      continue;

    if (d->original)
      tch = d->original;
    else if (!(tch = d->character))
      continue;

    if (GET_LEVEL(tch) < LVL_DEMIGOD)
      continue;
    if (!CHN_FLAGGED(tch, CHN_LOG1 | CHN_LOG2))
      continue;
    ch_printf(tch, "&G%s reza, '&[%s&:&]'&n\r\n", GET_NAME(ch), arg);
  }

  if (stat(FILE_PRAY, &fbuf) < 0) {
    if (errno != ENOENT) {
      log(logError, 0, "Can't stat() file: %s", strerror(errno));
      return;
    }
  } else if (fbuf.st_size >= max_filesize)
    return;

  if (!(fl = fopen(FILE_PRAY, "a"))) {
    log(logError, 0, "do_pray: %s", strerror(errno));
    return;
  }
  fprintf(fl, "%-15.15s :: %s: %s\n", (tmp + 4), GET_NAME(ch), arg);
  fclose(fl);
}
