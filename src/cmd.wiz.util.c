/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmd.wiz.util.c
 *  Usage: Wizard utilitary commands
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "room.h"
#include "object.h"
#include "house.h"
#include "editor.h"

#include "interpreter.h"
#include "handler.h"
#include "db.h"
#include "constants.h"
#include "informative.h"
#include "spells.h"
#include "fight.h"


/* Command definitions ______________________________________________________ */
game_command_func do_align;
game_command_func do_at;
game_command_func do_goto;
game_command_func do_syslog;
game_command_func do_poofset;
game_command_func do_invis;
game_command_func do_appear;
game_command_func do_log;
game_command_func do_ip;
game_command_func do_cmdtimer;
game_command_func do_note;

Command cmd_at		= { LVL_GRIMM, POS_DEAD, do_at };
Command cmd_align	= { LVL_IMMORT, POS_SLEEPING, do_align };
Command cmd_appear	= { LVL_DEMIGOD, POS_DEAD, do_appear };
Command cmd_cmdtimer	= { LVL_CREATOR, POS_DEAD, do_cmdtimer };
Command cmd_goto	= { LVL_IMMORT, POS_SLEEPING, do_goto };
Command cmd_invis	= { LVL_IMMORT, POS_DEAD, do_invis };
Command cmd_ip		= { LVL_DEMIGOD, POS_DEAD, do_ip };
Command cmd_log		= { LVL_CREATOR, POS_DEAD, do_log };
Command cmd_note	= { LVL_DEMIGOD, POS_DEAD, do_note };
Command cmd_poofin	= { LVL_GRIMM, POS_DEAD, do_poofset };
Command cmd_poofout	= { LVL_GRIMM, POS_DEAD, do_poofset };
Command cmd_sgoto	= { LVL_GRGOD, POS_SLEEPING, do_goto };
Command cmd_syslog	= { LVL_IMMORT, POS_DEAD, do_syslog };


/* External function prototypes _____________________________________________ */
void timediff(struct timeval *diff, struct timeval *a, struct timeval *b);


/* Local function prototypes ________________________________________________ */
void get_poofin(char *buffer, Character *ch);
void get_poofout(char *buffer, Character *ch);


/* Local editor support _____________________________________________________ */
static editor_callback_func note_editor_cb;


/* Functions ________________________________________________________________ */
void perform_immort_vis(Character *ch)
{
  if (GET_INVIS_LEV(ch) == 0 &&
      !AFF_FLAGGED(ch, AFF_HIDE) &&
      !AFF_FLAGGED(ch, AFF_INVISIBLE)) {
    ch_printf(ch, "Você já está totalmente visível.\r\n");
    return;
  }

  GET_INVIS_LEV(ch) = 0;
  appear(ch);
  ch_printf(ch, "Você agora está totalmente visível.\r\n");
}


void perform_immort_invis(Character *ch, int level)
{
  Character *tch;

  LIST_FOR(IN_ROOM(ch)->people, tch, l_room) {
    if (SELF(tch, ch) || DESC(tch) == NULL)
      continue;
    if (!AWAKE(tch) || AFF_FLAGGED(tch, AFF_BLIND))
      continue;
    if (GET_LEVEL(tch) >= GET_INVIS_LEV(ch) && GET_LEVEL(tch) < level)
      ch_printf(tch, "Você pisca e repentinamente percebe que %s se foi.\r\n",
		GET_NAME(ch));
    if (GET_LEVEL(tch) < GET_INVIS_LEV(ch) && GET_LEVEL(tch) >= level)
      ch_printf(tch, "Você repentinamente percebe que %s está ao seu lado.\r\n",
		GET_NAME(ch));
  }

  ch_printf(ch, "Agora o seu nível de invisibilidade é %d.\r\n",
	    (GET_INVIS_LEV(ch) = level));
}


void perform_immort_appear(Character *ch)
{
  Character *tch;

  SET_BIT(PRF_FLAGS(ch), PRF_APPEAR);

  LIST_FOR(IN_ROOM(ch)->people, tch, l_room) {
    if (SELF(tch, ch) || DESC(tch) == NULL || !AWAKE(tch))
      continue;
    if (CAN_SEE_NO_APPEAR(tch, ch) || !CAN_SEE(tch, ch))
      continue;

    act("Você sente uma estranha presença a medida que $n aparece, aparentemente do nada.",
	FALSE, ch, 0, tch, TO_VICT);
  }

  ch_printf(ch, "Você aparece para as pessoas da sala.\r\n");
}


void perform_immort_rehide(Character *ch)
{
  Character *tch;

  LIST_FOR(IN_ROOM(ch)->people, tch, l_room) {
    if (SELF(tch, ch) || DESC(tch) == NULL || !AWAKE(tch))
      continue;
    if (CAN_SEE_NO_APPEAR(tch, ch) || !CAN_SEE(tch, ch))
      continue;

    act("Você pisca e repentinamente percebe que $n se foi.",
	FALSE, ch, 0, tch, TO_VICT);
  }

  REMOVE_BIT(PRF_FLAGS(ch), PRF_APPEAR);

  ch_printf(ch, "Você não está mais visível para as pessoas da sala.\r\n");
}


/* -- jr - Jul 10, 2000
 * get_poofin(buffer, ch)
 * get_poofout(buffer, ch)
 */
const char *def_poofin = "aparece fazendo um barulho estrondoso.";
const char *def_poofout = "desaparece em uma nuvem de fumaça.";

void get_poofin(char *buffer, Character *ch)
{
  if (IS_PC(ch) && POOFIN(ch))
    sprintf(buffer, "%s %s", GET_NAME(ch), POOFIN(ch));
  else
    sprintf(buffer, "%s %s", GET_NAME(ch), def_poofin);
}

void get_poofout(char *buffer, Character *ch)
{
  if (IS_PC(ch) && POOFOUT(ch))
    sprintf(buffer, "%s %s", GET_NAME(ch), POOFOUT(ch));
  else
    sprintf(buffer, "%s %s", GET_NAME(ch), def_poofout);
}


/* -- jr - 24/08/99 * ALIGN command, for imms to set your own align */
ACMD(do_align)
{
  char alstr[MAX_INPUT_LENGTH];
  int al, before, after;

  one_argument(argument, alstr);

  before = (GET_ALIGNMENT(ch) <= -350) ? -1 : (GET_ALIGNMENT(ch) >= 350) ? 1 : 0;

  if (!*alstr)
    GET_ALIGNMENT(ch) = number(-1000, 1000);
  else {
    al = atoi(alstr);
    al += number(-80,80);
    al = MAX(MIN(al, 1000), -1000);
    GET_ALIGNMENT(ch) = al;
  }

  after = (GET_ALIGNMENT(ch) <= -350) ? -1 : (GET_ALIGNMENT(ch) >= 350) ? 1 : 0;

  sprintf(buf, "Seu alinhamento agora é %+d.\r\n", GET_ALIGNMENT(ch));
  send_to_char(buf, ch);
  if (after != before)
    act("$n mudou a expressão.", TRUE, ch, NULL, NULL, TO_ROOM);
}


ACMD(do_at)
{
  char command[MAX_INPUT_LENGTH];
  Room *location, *original_loc;
  int need_reappear = false;

  half_chop(argument, buf, command);
  if (!*buf) {
    send_to_char("Você precisa fornecer um número de sala ou um nome.\r\n", ch);
    return;
  }

  if (!*command) {
    send_to_char("O quê você deseja fazer lá?\r\n", ch);
    return;
  }

  if ((location = get_room(ch, roomFindTarget(ch, buf))) == NULL)
    return;

  // -- jr - Jun 12, 2000
  if (roomCanEnter(ch, NULL, location) != RCE_OK)
    return;

  if (PRF_FLAGGED(ch, PRF_APPEAR))
    need_reappear = true;

  /* a location has been found. */
  original_loc = IN_ROOM(ch);
  char_from_room(ch);
  char_to_room(ch, location);
  command_interpreter(ch, command);

  /* check if the char is still there */
  if (IN_ROOM(ch) == location) {
    char_from_room(ch);
    char_to_room(ch, original_loc);
    if (need_reappear)
      SET_BIT(PRF_FLAGS(ch), PRF_APPEAR);
  }
}


ACMD(do_goto)
{
  Room *location;

  if ((location = get_room(ch, roomFindTarget(ch, argument))) == NULL)
    return;

  if (location == IN_ROOM(ch)) {	// -- jr - Jun 14, 2000
    send_to_char("Você já está nesta sala...\r\n", ch);
    return;
  }

  /* -- jr - 23/06/99 * Imms can't use GOTO to escape from a fight */
  if ((GET_LEVEL(ch) < LVL_GRIMM) && FIGHTING(ch)) {
    send_to_char("Sem saída... você está lutando pela sua vida!\r\n", ch);
    return;
  }

  if (roomCanEnter(ch, NULL, location) != RCE_OK)
    return;

  if (cmd != &cmd_sgoto) {
    get_poofout(buf1, ch);
    sprintf(buf, "&g&[%s&:&]&n", buf1);
    act(buf, TRUE, ch, 0, 0, TO_ROOM);
  }

  char_from_room(ch);
  char_to_room(ch, location);

  if (IS_MOUNTING(ch)) {
    char_from_room(MOUNTING(ch));
    char_to_room(MOUNTING(ch), location);
  }

  if (cmd != &cmd_sgoto) {
    get_poofin(buf1, ch);
    sprintf(buf, "&g&[%s&:&]&n", buf1);
    act(buf, TRUE, ch, 0, 0, TO_ROOM);
  }

  look_at_room(ch, 0);
}


const char *logtypes[] =
  { "desligado", "breve", "normal", "completo", NULL };

ACMD(do_syslog)
{
  int tp;

  one_argument(argument, arg);

  if (!*arg) {
    tp = ((CHN_FLAGGED(ch, CHN_LOG1) ? 1 : 0) +
	  (CHN_FLAGGED(ch, CHN_LOG2) ? 2 : 0));
    ch_printf(ch, "Seu syslog está atualmente %s.\r\n", logtypes[tp]);
    return;
  }
  if (((tp = search_block(arg, logtypes, FALSE)) == -1)) {
    ch_printf(ch, "Uso: syslog { desligado | breve | normal | completo }\r\n");
    return;
  }
  REMOVE_BIT(CHN_FLAGS(ch), CHN_LOG1 | CHN_LOG2);
  SET_BIT(CHN_FLAGS(ch), (CHN_LOG1 * (tp & 1)) | (CHN_LOG2 * (tp & 2) >> 1));

  ch_printf(ch, "Seu syslog agora está %s.\r\n", logtypes[tp]);
}


ACMD(do_poofset)
{
  char **msg;

  if (cmd == &cmd_poofin)
    msg = &(POOFIN(ch));
  else if (cmd == &cmd_poofout)
    msg = &(POOFOUT(ch));
  else
    return;

  skip_spaces(&argument);

  if (*msg)
    free(*msg);

  if (!*argument)
    *msg = NULL;
  else
    *msg = strdup(argument);

  ch_print(ch, OK);
}


ACMD(do_invis)
{
  if (IS_NPC(ch))
    return;

  one_argument(argument, arg);

  if (!*arg) {
    if (PRF_FLAGGED(ch, PRF_APPEAR))
      perform_immort_rehide(ch);
    else if (GET_INVIS_LEV(ch) < GET_LEVEL(ch))
      perform_immort_invis(ch, GET_LEVEL(ch));
    else
      perform_immort_vis(ch);
  } else {
    level_t level = atoi(arg);
    if (level > GET_LEVEL(ch))
      ch_printf(ch, "Você não pode ficar invisível acima de seu próprio nível.\r\n");
    else if (level < 1)
      perform_immort_vis(ch);
    else
      perform_immort_invis(ch, level);
  }
}


ACMD(do_appear) {
  if (IS_NPC(ch))
    return;

  if (PRF_FLAGGED(ch, PRF_APPEAR))
    perform_immort_rehide(ch);
  else
    perform_immort_appear(ch);
}


/* -- jr
 * Writes a message to system log, for future reference.
 */
ACMD(do_log)
{
  skip_spaces(&argument);

  if (!*argument) {
    ch_printf(ch, "O que você deseja gravar no registro?\r\n");
  } else {
    send_to_char(OK, ch);
    log(logNrm | logFile, MAX(GET_INVIS_LEV(ch), LVL_CREATOR),
	"(GodNote) %s: %s", GET_NAME(ch), argument);
  }
}


/* -- jr - Jul 17, 2000
 * IP command
 * Syntax: ip <ip number>
 */
#define IP_USAGE "Uso: ip <número-ip>\r\n"

ACMD(do_ip)
{
  unsigned long rawip;
  int ip[4] = {0, 0, 0, 0};
  int r, i;

  skip_spaces(&argument);
  argument = one_argument(argument, arg);

  if ((r = sscanf(arg, "%3d.%3d.%3d.%3d", ip, ip + 1, ip + 2, ip + 3)) == 4) {
    for (i = 0; i < 4; i++)
      if (ip[i] < 0 || ip[i] > 255) {
	send_to_char("Endereço inválido.\r\n", ch);
	return;
      }

    rawip = ((ip[0] << 24) | (ip[1] << 16) | (ip[2] << 8) | ip[3]);

    sprintf(buf, "&n[%d.%d.%d.%d] -> [&c%08lx&n]\r\n",
	    ip[0], ip[1], ip[2], ip[3], rawip);
  } else if ((r = sscanf(arg, "%8lx", &rawip)) == 1) {
    ip[0] = (rawip & 0xFF000000ul) >> 24;
    ip[1] = (rawip & 0x00FF0000ul) >> 16;
    ip[2] = (rawip & 0x0000FF00ul) >> 8;
    ip[3] = (rawip & 0x000000FFul);

    sprintf(buf, "&n[%08lx] -> [&c%d.%d.%d.%d&n]\r\n",
	    rawip, ip[0], ip[1], ip[2], ip[3]);
  } else {
    send_to_char(IP_USAGE, ch);
    return;
  }

  send_to_char(buf, ch);
}


ACMD(do_cmdtimer)
{
  char command[MAX_INPUT_LENGTH];
  struct timeval before_time, now_time, took_time;

  skip_spaces(&argument);
  strcpy(command, argument);

  if (!*command) {
    send_to_char("Forneça um comando.\r\n", ch);
    return;
  }

  gettimeofday(&before_time, NULL);
  command_interpreter(ch, command);
  gettimeofday(&now_time, NULL);
  timediff(&took_time, &now_time, &before_time);

  ch_printf(ch, "\r\n&W(CmdTimer)&n O comando demorou %ld,%06ld segundos.\r\n", took_time.tv_sec,
	    took_time.tv_usec);
}


/* -- jr - Jul 12, 2000
 * NOTE command
 * Syntax: note list
 *         note read <name>
 *         note write <name>
 *         note erase <mask>
 */
ACMD(do_note)
{
  const char *usage =
    "Uso: note list\r\n"
    "     note { read | write } <name>\r\n"
    "     note erase <mask>\r\n";

  EText *et, *node, *nextnode, *temp;
  char **str, *p;
  size_t sz, totsz = 0;
  int n = 0;
  vmString dynstr;
  Editor *ed;

  skip_spaces(&argument);
  half_chop(argument, arg, argument);

  if (is_abbrev(arg, "list"))
  {
    vmStrInit(&dynstr);
    et = etext_load(ch);
    for (node = et; node; node = node->next) {
      if (node->type != etext_multiline)
	continue;
      if (node->name[0] != '@')
	continue;
      n++;
      totsz += node->length;
      first_line(node->value, buf1);
      sprintf(buf, "&g%-12s&n (%4d) %.58s&+n\r\n", node->name + 1, node->length, buf1);
      vmStrCat(&dynstr, buf);
    }
    if (n) {
      sprintf(buf, "\r\n   %5d bytes total, %5d bytes livres.\r\n", totsz, NOTES_MAX_TOTSZ - totsz);
      vmStrCat(&dynstr, buf);
      new_page_string(ch->desc, vmStrGet(&dynstr), ps_dynamic, "&WSuas anotações:&n\r\n");
    } else {
      ch_printf(ch, "Você não possui anotações gravadas.\r\n");
      ch_printf(ch, "%5d bytes livres.\r\n", NOTES_MAX_TOTSZ - totsz);
      vmStrFree(&dynstr);
    }
    etext_free(et);
  }
  else if (is_abbrev(arg, "read"))
  {
    arg[0] = '@';
    half_chop(argument, arg + 1, argument);

    if (!*arg) {
      ch_printf(ch, "Especifique o identificador.\r\n");
      return;
    }

    et = etext_load(ch);
    for (node = et; node; node = node->next) {
      if (node->type != etext_multiline)
	continue;
      if (node->name[0] != '@')
	continue;
      if (strcasecmp(node->name, arg))
	continue;

      sprintf(buf1, "&W[&g%s&W]&n\r\n", node->name + 1);
      new_page_string(ch->desc, node->value, ps_copy, buf1);
      break;
    }
    if (!node)
      ch_printf(ch, "Anotação não encontrada.\r\n");
    etext_free(et);
  }
  else if (is_abbrev(arg, "write"))
  {
    arg[0] = '@';
    half_chop(argument, arg + 1, argument);

    if (!arg[1]) {
      ch_printf(ch, "Especifique o identificador.\r\n");
      return;
    }

    for (p = arg; *p; p++) *p = LOWER(*p);	// Lowercase
    if (!etext_valid_name(arg)) {
      ch_printf(ch, "Identificador de anotação inválido.\r\n");
      return;
    }

    et = etext_load(ch);

    for (node = et; node; node = node->next) {
      if (node->type != etext_multiline)
	continue;
      if (node->name[0] != '@')
	continue;
      if (!strcasecmp(node->name, arg))
	continue;
      totsz += node->length;
    }

    if ((sz = MIN(ETEXT_VALUE_LENGTH, NOTES_MAX_TOTSZ - totsz)) < 16) {
      ch_printf(ch, "Não há espaço livre suficiente para mais anotações.\r\n");
      etext_free(et);
      return;
    }

    CREATE(str, char *, 1);
    *str = etext_get(et, arg, etext_multiline);

    etext_free(et);

    ed = create_editor(str, sz);
    set_editor_cb(ed, note_editor_cb, strdup(arg));
    editor_start(DESC(ch), ed);
  }
  else if (is_abbrev(arg, "erase"))
  {
    arg[0] = '@';
    half_chop(argument, arg + 1, argument);

    if (!arg[1]) {
      ch_printf(ch, "Especifique o identificador.\r\n");
      return;
    }

    for (p = arg; *p; p++) *p = LOWER(*p);	// Lowercase

    et = etext_load(ch);

    for (node = et; node; node = nextnode) {
      nextnode = node->next;

      if (node->type != etext_multiline)
	continue;
      if (node->name[0] != '@')
	continue;
      if (strmatch(arg, node->name))
	continue;

      n++;
      totsz += node->length;

      REMOVE_FROM_LIST(node, et, next);
      node->next = NULL;
      etext_free(node);
    }

    etext_save(ch, et);
    etext_free(et);

    if (n)
      ch_printf(ch, "%d anota%s apagada%s, %d bytes liberados.\r\n",
		n, n == 1 ? "ção" : "ções", n == 1 ? "" : "s", totsz);
    else
      ch_printf(ch, "Anotação não encontrada.\r\n");
  }
  else
    send_to_char(usage, ch);
}


static int note_editor_cb(Descriptor *d, int func, void *data) {
  char *note_name = data;
  EText *et;

  if (func == EDITOR_SAVE) {
    et = etext_load(d->character);
    smash_tilde(*d->editor->str);
    etext_set(&et, note_name, *d->editor->str, etext_multiline);
    etext_save(d->character, et);
    etext_free(et);
    d_printf(d, "Anotação gravada!\r\n");
  } else
    d_printf(d, "Anotação abortada.\r\n");

  if (*d->editor->str)
    free(*d->editor->str);

  free(d->editor->str);
  free(note_name);
  return (0);
}
