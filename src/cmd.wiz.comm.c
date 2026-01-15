/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmd.wiz.comm.c
 *  Usage: Wizard commands for communication
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "object.h"
#include "room.h"

#include "interpreter.h"
#include "handler.h"
#include "db.h"
#include "constants.h"
#include "plugin.h"
#include "channels.h"


/* Command definitions ______________________________________________________ */
game_command_func do_echo;
game_command_func do_send;
game_command_func do_gecho;
game_command_func do_page;
game_command_func do_wiznet;

Command cmd_echo	= { LVL_GRIMM, POS_SLEEPING, do_echo };
Command cmd_gecho	= { LVL_GOD, POS_DEAD, do_gecho };
Command cmd_page	= { LVL_DEMIGOD, POS_DEAD, do_page };
Command cmd_send	= { LVL_GOD, POS_SLEEPING, do_send };
Command cmd_wiznet	= { LVL_IMMORT, POS_DEAD, do_wiznet };


/* External function prototypes _____________________________________________ */
int set_channel(Character *ch, bitvector16_t chan, int value);


/* Functions ________________________________________________________________ */
/* -- Jun 04, 2001 - jr
 * Convert backslashes to newlines on a string.
 */
static void bs2nl(char *buf, const char *txt)
{
  for (; *txt; txt++) {
    if (*txt == '\\') {
      *(buf++) = '\r';
      *(buf++) = '\n';
    } else
      *(buf++) = *txt;
  }

  *buf = '\0';
}


ACMD(do_echo)
{
  skip_spaces(&argument);

  if (!*argument) {
    ch_printf(ch, "Sim.. mas o que?\r\n");
    return;
  }

  if (HAS_HOLYPOWER(ch, LVL_GOD) && *argument == '\\')
    bs2nl(buf, argument + 1);
  else
    strcpy(buf, argument);

  act(buf, FALSE, ch, 0, 0, TO_ROOM);
  if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_NOREPEAT))
    ch_print(ch, OK);
  else
    act(buf, FALSE, ch, 0, 0, TO_CHAR);
}


ACMD(do_send)
{
  Character *vict;

  if (IS_NPC(ch))
    return;

  half_chop(argument, arg, buf);

  if (!*arg) {
    ch_printf(ch, "Enviar o que para quem?\r\n");
    return;
  }
  if (!(vict = get_char_vis(ch, arg, NULL, FIND_CHAR_WORLD))) {
    ch_print(ch, NOPERSON);
    return;
  }

  delete_doubledollar(buf);

  ch_printf(vict, "%s\r\n", buf);
  if (PRF_FLAGGED(ch, PRF_NOREPEAT))
    ch_printf(ch, "Enviado.\r\n");
  else
    ch_printf(ch, "Você enviou '%s&+n' para %s.\r\n", buf, GET_NAME(vict));
}


ACMD(do_gecho)
{
  Descriptor *d;

  if (IS_NPC(ch))
    return;

  skip_spaces(&argument);
  delete_doubledollar(argument);

  if (!*argument) {
    ch_printf(ch, "Deve haver um engano...\r\n");
    return;
  }

  if (HAS_HOLYPOWER(ch, LVL_GOD) && *argument == '\\')
    bs2nl(buf, argument+1);
  else
    strcpy(buf, argument);

  SLIST_FOR(descriptor_list, d)
    if (STATE(d) == CON_PLAYING && d->character && d->character != ch)
      ch_printf(d->character, "%s\r\n", buf);
  if (PRF_FLAGGED(ch, PRF_NOREPEAT))
    ch_print(ch, OK);
  else
    ch_printf(ch, "%s\r\n", buf);
}


ACMD(do_page)
{
  Descriptor *d;
  Character *vict;

  half_chop(argument, arg, buf2);

  if (IS_NPC(ch)) {
    ch_printf(ch, "Monstros não podem paginar... vá embora.\r\n");
    return;
  }
  if (!*arg) {
    ch_printf(ch, "Quem você gostaria de paginar?\r\n");
    return;
  }

  /*
   * It is needed to use SEND_TO_Q() to send messages, so we will be able to
   * stantly page people on editor.
   */

  if (!strcasecmp(arg, "all") || !strcasecmp(arg, "todos")) {
    if (GET_LEVEL(ch) < LVL_GOD) {
      ch_printf(ch, "Você não é onipotente suficiente para fazer isso!\r\n");
      return;
    }
    sprintf(buf, "\a\a&+G***&+W %s &+G***&+n\r\n", buf2);
    SLIST_FOR(descriptor_list, d)
      if (STATE(d) == CON_PLAYING && d->character)
	SEND_TO_Q(buf, d);
  } else if ((vict = get_char_vis(ch, arg, NULL, FIND_CHAR_WORLD)) != NULL) {
    if (IS_NPC(vict)) {
      ch_printf(ch, "Um monstro? Tem certeza?\r\n");
      return;
    }
    if (vict->desc == NULL) {
      act("$N está sem conexão com o jogo no momento.", FALSE, ch, NULL, vict, TO_CHAR);
      return;
    }
    sprintf(buf, "\a\a&+G*%s*&+W %s&+n\r\n", PERS(ch, vict), buf2);
    SEND_TO_Q(buf, vict->desc);
    if (PRF_FLAGGED(ch, PRF_NOREPEAT))
      ch_print(ch, OK);
    else
      ch_printf(ch, "\a\a&+G-> %s -&+W %s&+n\r\n", GET_NAME(vict), buf2);
  } else
    ch_printf(ch, "Esta pessoa não está jogando!\r\n");
}


ACMD(do_wiznet)
{
  const char *usage = "Uso: wiznet [#<nivel>] [*] <texto>\r\n";

  Descriptor *d;
  Character *tch;
  int emote = FALSE, backslash = FALSE;
  level_t level = 0;

  skip_spaces(&argument);
  delete_doubledollar(argument);

  if (!*argument) {
    ch_print(ch, usage);
    return;
  }

  switch (*argument) {
    case '#':
      one_argument(argument + 1, buf1);
      if (is_number(buf1)) {
	half_chop(argument+1, buf1, argument);
	level = atoi(buf1);
	if (level < 0) {
	  ch_printf(ch, "Não entendi... você pode me dizer algo que faça sentido?\r\n");
	  return;
	} else if (level == 0)
	  level = 110;
	else if (level <= 10)
	  level += 100;
	level = MAX(level, LVL_IMMORT);
	if (level > GET_LEVEL(ch)) {
	  ch_printf(ch, "Você não pode enviar wiznet acima de seu próprio nível.\r\n");
	  return;
	}
      }
      break;
    default:
      break;
  }

  if (*argument == '*') {
    argument++;
    emote = TRUE;
  } else if (*argument == '\\' && HAS_HOLYPOWER(ch, LVL_GOD)) {
    argument += 1;
    backslash = TRUE;
  }

  if (!level)
    level = GET_LEVEL(ch);

  level = MAX(level, LVL_IMMORT);

  skip_spaces(&argument);

  if (!*argument) {
    ch_printf(ch, "Não entendi... você pode me dizer algo que faça sentido?\r\n");
    return;
  }

  strcpy(arg, argument);

#ifdef PLUGIN_SUPPORT
  {
    Plugin *plg;

    SLIST_FOR(loaded_plugins, plg)
      if (plg->on_player_speech)
	if (plg->on_player_speech(ch, CHANNEL_WIZNET, &level, arg))
	  return;
  }
#endif

  set_channel(ch, CHN_WIZNET, TRUE);

  if (backslash)
    bs2nl(buf, arg);
  else
    strcpy(buf, arg);

  SLIST_FOR(descriptor_list, d) {
    if (STATE(d) != CON_PLAYING)
      continue;

    if (d->original)
      tch = d->original;
    else if (!(tch = d->character))
      continue;

    if (level > GET_LEVEL(tch) || !CHN_FLAGGED(tch, CHN_WIZNET))
      continue;

    if (d == ch->desc && PRF_FLAGGED(ch, PRF_NOREPEAT))
      continue;
    if (emote)
      ch_printf(d->character, "&c[WIZ-&%c%d&n&c] %s %s&:&+n\r\n",
	        imm_color[level - LVL_IMMORT], level, PERS(ch, tch), buf);
    else
      ch_printf(d->character, "&c[WIZ-&%c%d&n&c] <%s> %s&:&+n\r\n",
	        imm_color[level - LVL_IMMORT], level, PERS(ch, tch), buf);
  }

  if (PRF_FLAGGED(ch, PRF_NOREPEAT))
    ch_print(ch, OK);
}
