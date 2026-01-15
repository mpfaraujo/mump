/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: descriptor.c
 *  Usage: Functions for descriptor manipulation
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define DESCRIPTOR_C
#include "common.h"

#include "socket.h"
#include "descriptor.h"
#include "player.h"
#include "room.h"
#include "editor.h"
#include "ban.h"
#include "ecma-48.h"

#include "mail.h"
#include "color.h"
#include "interpreter.h"
#include "db.h"
#include "plugin.h"

/* Local function prototypes ________________________________________________ */
static int perform_subst(Descriptor *t, char *orig, char *subst);
static void proc_ascii(char *s);

/* Local global variables ___________________________________________________ */
LIST_HEADER(Descriptor) descriptor_list	/* Global list of descriptors	*/
	= LIST_CONSTR;

struct txt_block *bufpool = 0;	/* pool of large output buffers		 */
int buf_largecount = 0;		/* # of large buffers which exist	 */
int buf_overflows = 0;		/* # of overflows of output		 */
int buf_switches = 0;		/* # of switches from small to large buf */
FILE *wtmp = NULL;		/* WTMP log file			 */
size_t this_wtmp = 0;		/* This session wtmp entry		 */

#ifdef HAVE_LIBADNS
adns_state adns = NULL;
LIST_HEADER(NSLookup) nslookup_list;
#endif

/* Global constants _________________________________________________________ */
const char *wtmp_types[] = {
  "Unknown",
  "Login",
  "Recon",
  "Usurp",
  "Quit",
  "Disconnect",
  "Idleout",
  "Error",
  "Shutdown",
  "Reboot",
  "Crash",
  "Playing",
  NULL
};

const char *wtmp_abbr_types[] = {
  "unkn",
  "login",
  "recon",
  "usurp",
  "quit",
  "discon",
  "idle",
  "error",
  "shtdwn",
  "reboot",
  "crash",
  "play",
  NULL
};

/* Local constants __________________________________________________________ */
static const char wtmp_header[WTMP_HEADER_SIZE] =
  { 'W', 'T', 'M', 'P', 0, 0,
    'V', 'i', 't', 'a', 'l', 'i', 'a', 0, 0, 0 };

/* Socket Accept Handlers ___________________________________________________ */
AcceptHnd mud_telnet = { "telnet", new_descriptor };

/* Functions ________________________________________________________________ */
/*
 * Send all of the output that we've accumulated for a player out to
 * the player's descriptor.
 */
int process_output(Descriptor *t)
{
  char i[MAX_SOCK_BUF];
  int written, result;

  if (t->has_prompt) {
    strcpy(i, "\r\n");
    strcat(i, t->output);
  } else
    strcpy(i, t->output);

  /* if we're in the overflow state, notify the user */
  if (t->bufptr < 0)
    strcat(i, "**OVERFLOW**\r\n");

  /* add the extra CRLF if the person isn't in compact mode */
  if (STATE(t) == CON_PLAYING && t->character &&
      (IS_NPC(t->character) || !PRF_FLAGGED(t->character, PRF_COMPACT)))
    strcat(i, "\r\n");

  /* add a prompt */
  strncat(i, make_prompt(t), MAX_PROMPT_LENGTH);

  /* -- jr - 10/05/99 * Process the colors before sending to the player. */
  ColorProcess(i, MAX_SOCK_BUF, COLOR_LEV_D(t), COLOR_MODE(t));

  /* now, send the output. */
  result = write_to_descriptor(t->descriptor, i, &t->err);
  written = result >= 0 ? result : -result;

  /* handle snooping */
  if (t->snoop_by)
  {
    char *tch_name, snbuf[MAX_SOCK_BUF];
    int j;

    tch_name = t->original ? GET_NAME(t->original) : t->character ?
      GET_NAME(t->character) : "unknown";

    d_printf(t->snoop_by, "&+B{&c%s&B} &+n&-m", tch_name);

    strcpy(snbuf, t->output);
    for (j = 0; snbuf[j]; j++) {	/* -- jr - Jun 11, 2000 */
      if (snbuf[j] == '\033')
	snbuf[j] = '*';
      else if (snbuf[j] == (char) IAC) {
	if (snbuf[j+1] == (char) IAC)
	  j++;
	else
	  snbuf[j] = '*';
      }
    }
    ColorProcess(snbuf, MAX_SOCK_BUF, clrOff, cpPreProc);
    SEND_TO_Q(snbuf, t->snoop_by);

    d_printf(t->snoop_by, "&+B{&c%s&B} -&+n\r\n", tch_name);
  }

  /*
   * if we were using a large buffer, put the large buffer on the buffer pool
   * and switch back to the small one
   */
  if (t->large_outbuf) {
    t->large_outbuf->next = bufpool;
    bufpool = t->large_outbuf;
    t->large_outbuf = NULL;
    t->output = t->small_outbuf;
  }
  /* reset total bufspace back to that of a small buffer */
  t->bufspace = SMALL_BUFSIZE - 1;
  t->bufptr = 0;
  *(t->output) = '\0';

  /* Error, cut off. */
  if (result == 0)
    return (-1);

  /* Normal case, wrote ok. */
  if (result > 0)
    return (1);

  /*
   * We blocked, restore the unwritten output. Known
   * bug in that the snooping immortal will see it twice
   * but details...
   */
  write_to_output(i + written, t, false);
  return (0);
}


/*
 * ASSUMPTION: There will be no newlines in the raw input buffer when this
 * function is called.  We must maintain that before returning.
 *
 * Ever wonder why 'tmp' had '+8' on it?  The crusty old code could write
 * MAX_INPUT_LENGTH+1 bytes to 'tmp' if there was a '$' as the final
 * character in the input buffer.  This would also cause 'space_left' to
 * drop to -1, which wasn't very happy in an unsigned variable.  Argh.
 * So to fix the above, 'tmp' lost the '+8' since it doesn't need it
 * and the code has been changed to reserve space by accepting one less
 * character. (Do you really need 256 characters on a line?)
 * -gg 1/21/2000
 */
#define NO_IAC   0
#define IAC_RCVD 1
#define IAC_WILL 2
#define IAC_SB   3
#define IAC_SE   4
int process_input(Descriptor *t)
{
  int buf_length, failed_subst, iac = NO_IAC;
  ssize_t bytes_read;
  size_t space_left;
  char *ptr, *read_point, *write_point, *nl_pos = NULL;
  char tmp[MAX_INPUT_LENGTH];

  /* first, find the point where we left off reading data */
  buf_length = strlen(t->inbuf);
  read_point = t->inbuf + buf_length;
  space_left = MAX_RAW_INPUT_LENGTH - buf_length - 1;

  do {
    if (space_left <= 0) {
      log(logWarn, 0, "process_input: about to close connection: input overflow");
      t->err = 0;
      return (-1);
    }

    bytes_read = perform_socket_read(t->descriptor, read_point, space_left, &t->err);

    if (bytes_read < 0)	/* Error, disconnect them. */
      return (-1);
    else if (bytes_read == 0)	/* Just blocking, no problems. */
      return (0);

    /* at this point, we know we got some data from the read */

    *(read_point + bytes_read) = '\0';	/* terminate the string */

    /* search for a newline in the data we just read */
    for (ptr = read_point; *ptr && !nl_pos; ptr++)
      if (ISNEWL(*ptr))
	nl_pos = ptr;

    read_point += bytes_read;
    space_left -= bytes_read;

/*
 * on some systems such as AIX, POSIX-standard nonblocking I/O is broken,
 * causing the MUD to hang when it encounters input not terminated by a
 * newline.  This was causing hangs at the Password: prompt, for example.
 * I attempt to compensate by always returning after the _first_ read, instead
 * of looping forever until a read returns -1.  This simulates non-blocking
 * I/O because the result is we never call read unless we know from select()
 * that data is ready (process_input is only called if select indicates that
 * this descriptor is in the read set).  JE 2/23/95.
 */
#if !defined(POSIX_NONBLOCK_BROKEN)
  } while (nl_pos == NULL);
#else
  } while (0);

  if (nl_pos == NULL)
    return (0);
#endif /* POSIX_NONBLOCK_BROKEN */

  /*
   * okay, at this point we have at least one newline in the string; now we
   * can copy the formatted data to a new array for further processing.
   */

  read_point = t->inbuf;

  while (nl_pos != NULL) {
    write_point = tmp;
    space_left = MAX_INPUT_LENGTH - 1;

    /* The '> 1' reserves room for a '$ => $$' expansion. */
    for (ptr = read_point; (space_left > 1) && (ptr < nl_pos); ptr++) {
      if (*ptr == '\b' || *ptr == 127) { /* handle backspacing or delete key */
	if (write_point > tmp) {
	  if (*(--write_point) == '$') {
	    write_point--;
	    space_left += 2;
	  } else
	    space_left++;
	}
      } else {
	/* -- jr - Feb 16, 2000
	 * IAC processor. Splits normal typed chars from IAC control codes.
	 * At the moment, no IACs is interpreted, only ignored.
	 * TODO: Cleanup
	 */
	if (iac == NO_IAC) {		// no IACs until now
	  if (*ptr == (char) IAC) {	// if it's an IAC
	    iac = IAC_RCVD;
	  } else {			// it's not an IAC
	    if (isprint(*ptr) &&
		(isascii(*ptr) ||
		 ((STATE(t) == CON_PLAYING || STATE(t) == CON_EXDESC) &&
		  !(IS_PC(t->character) && PRF_FLAGGED(t->character, PRF_ASCII))))) {
	      if ((*(write_point++) = *ptr) == '$') { // copy one character
		*(write_point++) = '$';               // if it's a $, double it
		space_left -= 2;
	      } else {
		space_left--;
	      }
	    }
	  }
	} else if (iac == IAC_RCVD) {	// we received an IAC at last byte
	  if (*ptr == (char) IAC) {	// another IAC, it's a normal escape
	    *(write_point++) = 'ÿ';	// copy it two times
	    *(write_point++) = 'ÿ';
	    space_left -= 2;
	    iac = NO_IAC;
	  } else if ((*ptr == (char) DONT) || (*ptr == (char) DO) ||
		     (*ptr == (char) WONT) || (*ptr == (char) WILL)) {
	    iac = IAC_WILL;
	  } else if (*ptr == (char) SB) {	// subnegotiation, oh dear...
	    iac = IAC_SB;
	  } else {			// any command received will be
	    iac = NO_IAC;		// ignored, nothing to do
	  }
	} else if (iac == IAC_WILL) {	// ditto
	  iac = NO_IAC;
	} else if (iac == IAC_SB) {	// when in SB mode
	  if (*ptr == (char) IAC) {	// if is another IAC
	    iac = IAC_SE;		// may be an IAC SE, the end of SB
	  }				// anything else will be ignored
	} else if (iac == IAC_SE) {
	  if (*ptr == (char) SE) {	// we are especting an SE, if is it...
	    iac = NO_IAC;		// exit IAC mode, ignore anything
	  }
	} else {
	  log(logError, 0, "Received invalid %d IAC mode (%s, process_input)", iac, __FILE__);
	  iac = NO_IAC;
	}
      }
    }

    *write_point = '\0';

    if ((space_left <= 1) && (ptr < nl_pos)) {
      char buffer[MAX_INPUT_LENGTH + 64];

      sprintf(buffer, "---8<--- Comando muito extenso.  cortado em: ...%s(corte) --->8---\r\n",
	      tmp + strlen(tmp) - MIN(15, strlen(tmp)));
      if (write_to_descriptor(t->descriptor, buffer, &t->err) == 0)
	return (-1);
    }
    if (t->snoop_by && *tmp)
    {
      char *tch_name;
      char ibuf[MAX_INPUT_LENGTH + 64];

      tch_name = t->original ? GET_NAME(t->original) : t->character ?
	GET_NAME(t->character) : "unknown";

      sprintf(ibuf, "&B{&c%s&B} > &-M", tch_name);
      SEND_TO_Q(ibuf, t->snoop_by);

      if (DSC_FLAGGED(t, DSC_LOCK) || STATE(t) == CON_CHPWD_GETOLD ||
	  STATE(t) == CON_CHPWD_GETNEW || STATE(t) == CON_CHPWD_VRFY) {
	strcpy(ibuf, "******");
      } else {
	strcpy(ibuf, tmp);
	ColorProcess(ibuf, MAX_INPUT_LENGTH, clrOff, cpPreProc);
      }
      SEND_TO_Q(ibuf, t->snoop_by);

      SEND_TO_Q("&+n\r\n", t->snoop_by);
    }
    failed_subst = 0;

    if (STATE(t) == CON_PLAYING && !t->editor && !t->showstr_count && *tmp) {
      if (*tmp == '!' && !(*(tmp + 1)))	/* Redo last command. */
	strcpy(tmp, t->last_input);
      else if (*tmp == '!' && *(tmp + 1)) {
	char *commandln = (tmp + 1);
	int starting_pos = t->history_pos,
	    cnt = (t->history_pos == 0 ? HISTORY_SIZE - 1 : t->history_pos - 1);

	skip_spaces(&commandln);
	for (; cnt != starting_pos; cnt--) {
	  if (t->history[cnt] && is_abbrev(commandln, t->history[cnt])) {
	    strcpy(tmp, t->history[cnt]);
	    strcpy(t->last_input, tmp);
	    SEND_TO_Q(tmp, t); SEND_TO_Q("\r\n", t);
	    break;
	  }
	  if (cnt == 0)	/* At top, loop to bottom. */
	    cnt = HISTORY_SIZE;
	}
      } else if (*tmp == '^') {
	if (!(failed_subst = perform_subst(t, t->last_input, tmp)))
	  strcpy(t->last_input, tmp);
      } else {
	strcpy(t->last_input, tmp);
	if (t->history[t->history_pos])
	  free(t->history[t->history_pos]);	/* Clear the old line. */
	t->history[t->history_pos] = str_dup(tmp);	/* Save the new. */
	if (++t->history_pos >= HISTORY_SIZE)	/* Wrap to top. */
	  t->history_pos = 0;
      }
    }

    if (!failed_subst)
      write_to_q(tmp, &t->input, 0);

    /* find the end of this line */
    while (ISNEWL(*nl_pos))
      nl_pos++;

    /* see if there's another newline in the input buffer */
    read_point = ptr = nl_pos;
    for (nl_pos = NULL; *ptr && !nl_pos; ptr++)
      if (ISNEWL(*ptr))
	nl_pos = ptr;
  }

  /* now move the rest of the buffer up to the beginning for the next pass */
  write_point = t->inbuf;
  while (*read_point)
    *(write_point++) = *(read_point++);
  *write_point = '\0';

  return (1);
}



/* perform substitution for the '^..^' csh-esque syntax orig is the
 * orig string, i.e. the one being modified.  subst contains the
 * substition string, i.e. "^telm^tell"
 */
static
int perform_subst(Descriptor *t, char *orig, char *subst)
{
  char newsub[MAX_INPUT_LENGTH + 5];

  char *first, *second, *strpos;

  /*
   * first is the position of the beginning of the first string (the one
   * to be replaced
   */
  first = subst + 1;

  /* now find the second '^' */
  if (!(second = strchr(first, '^'))) {
    SEND_TO_Q("Substituição inválida.\r\n", t);
    return (1);
  }
  /* terminate "first" at the position of the '^' and make 'second' point
   * to the beginning of the second string */
  *(second++) = '\0';

  /* now, see if the contents of the first string appear in the original */
  if (!(strpos = strstr(orig, first))) {
    SEND_TO_Q("Substituição inválida.\r\n", t);
    return (1);
  }
  /* now, we construct the new string for output. */

  /* first, everything in the original, up to the string to be replaced */
  strncpy(newsub, orig, (strpos - orig));
  newsub[(strpos - orig)] = '\0';

  /* now, the replacement string */
  strncat(newsub, second, (MAX_INPUT_LENGTH - strlen(newsub) - 1));

  /* now, if there's anything left in the original after the string to
   * replaced, copy that too. */
  if (((strpos - orig) + strlen(first)) < strlen(orig))
    strncat(newsub, strpos + strlen(first), (MAX_INPUT_LENGTH - strlen(newsub) - 1));

  /* terminate the string in case of an overflow from strncat */
  newsub[MAX_INPUT_LENGTH - 1] = '\0';
  strcpy(subst, newsub);

  return (0);
}


char *make_prompt(Descriptor *d)
{
  static char prompt[MAX_PROMPT_LENGTH + 1];

  if (DSC_FLAGGED(d, DSC_PAUSE)) {
    *prompt = '\0';
    return (prompt);
  }

  /* Note, prompt is truncated at MAX_PROMPT_LENGTH chars */

  if (d->showstr_count) {
    sprintf(prompt, "&3&W[ (&G%d/%d&W) Enter para continuar, (&YS&W)air, (&YR&W)enovar, (&YV&W)oltar, ou núm página ]&n ",
	    d->showstr_page, d->showstr_count);
  } else if (d->editor) {
    if (d->editor->line)
      sprintf(prompt, "&g%2d&r] &n", d->editor->line);
    else
      strcpy(prompt, "&g  ] &n");
  } else if (d->mailer) {
    mailerPrompt(d, prompt);
  } else if (STATE(d) == CON_PLAYING) {
    if (IS_NPC(d->character)) {
      sprintf(prompt, "%s> ", GET_NAME(d->character));	// -- jr - May 05, 1999
    } else if (DSC_FLAGGED(d, DSC_AFK)) {
      if (DSC_FLAGGED(d, DSC_LOCK))
	sprintf(prompt, "&n<&B%s&n> &g(&ctravado&g)&n Digite senha: ",
		GET_NAME(d->character));
      else
	sprintf(prompt, "&n<&B%s&n> &g(&caway&g)&n ",
		GET_NAME(d->character));
    } else {
      *prompt = '\0';

      if (PRF_FLAGGED(d->character, PRF_HITBAR) && FIGHTING(d->character) &&
	  GET_POS(FIGHTING(d->character)) > POS_STUNNED)
	sprintf(prompt, "&W%s: %s\r\n",
		PERS(FIGHTING(d->character), d->character),
		gauge(NULL, 0, MAX(GET_HIT(FIGHTING(d->character)), 0), GET_MAX_HIT(FIGHTING(d->character))));
      else
	strcat(prompt, "&n");

      if (GET_INVIS_LEV(d->character) || PRF_FLAGGED(d->character, PRF_DISPHP) ||
	  PRF_FLAGGED(d->character, PRF_DISPMANA) || PRF_FLAGGED(d->character, PRF_DISPMOVE))
	strcat(prompt, "< ");

      if (GET_INVIS_LEV(d->character))
	sprintf(END_OF(prompt), "(%s&G%d&n) ",
		PRF_FLAGGED(d->character, PRF_APPEAR) ? "&Ra" : "&Wi",
		GET_INVIS_LEV(d->character));

      if (PRF_FLAGGED(d->character, PRF_DISPHP))
	sprintf(END_OF(prompt), "%s%d&gHp ",
		GET_HIT(d->character) < GET_MAX_HIT(d->character) / 5 ? "&R" : "&w",
		GET_HIT(d->character));

      if (PRF_FLAGGED(d->character, PRF_DISPMANA))
	sprintf(END_OF(prompt), "%s%d&gMn ",
		GET_MANA(d->character) < GET_MAX_MANA(d->character) / 5 ? "&R" : "&w",
		GET_MANA(d->character));

      if (PRF_FLAGGED(d->character, PRF_DISPMOVE))
	sprintf(END_OF(prompt), "%s%d&gMv ",
		GET_MOVE(d->character) < GET_MAX_MOVE(d->character) / 5 ? "&R" : "&w",
		GET_MOVE(d->character));

      strcat(prompt, "&n> ");
    }
  } else if (STATE(d) == CON_GET_NAME) {
    strcpy(prompt, "Nome do personagem: ");
  } else if (STATE(d) == CON_PASSWORD) {
    if (d->character && (GET_LEVEL(d->character) < 1))
      strcpy(prompt, "Senha inicial de acesso: ");
    else
      strcpy(prompt, "Senha de acesso: ");
  } else if (STATE(d) == CON_NEW_NAME) {
    strcpy(prompt, "Qual nome deseja para seu personagem? ");
  } else if (STATE(d) == CON_NAME_CNFRM) {
    sprintf(prompt, "Tem certeza que deseja ter este nome, %s (S/N)? ",
	    GET_PC_NAME(d->character));
  } else if (STATE(d) == CON_QSEX) {
    strcpy(prompt, "Qual sexo deseja para seu personagem (M/F)? ");
  } else if (STATE(d) == CON_QCLASS) {
    strcpy(prompt, "Qual classe deseja para seu personagem? ");
  } else if (STATE(d) == CON_QHOME||
	     STATE(d) == CON_RB_QHOME) {
    strcpy(prompt, "Em qual cidade você deseja nascer? ");
  } else if (STATE(d) == CON_EMAIL) {
    strcpy(prompt, "Por favor, forneca seu e-mail: ");
  } else if (STATE(d) == CON_EMAIL_CNFRM) {
    sprintf(prompt, "Confirmando, seu e-mail e' %s (S/N)? ", EMAIL(d->character));
  } else if (STATE(d) == CON_NEWPASSWD) {
    strcpy(prompt, "Digite sua senha de acesso: ");
  } else if (STATE(d) == CON_CHPWD_GETNEW) {
    strcpy(prompt, "Digite sua nova senha de acesso: ");
  } else if (STATE(d) == CON_CNFPASSWD ||
	     STATE(d) == CON_CHPWD_VRFY) {
    strcpy(prompt, "Digite novamente a senha: ");
  } else if (STATE(d) == CON_TERMINATE) {
    strcpy(prompt, "&C-&-G=&-Y> &WPressione ENTER para desconectar.&n");
  } else if (STATE(d) == CON_REROLL ||
	     STATE(d) == CON_RB_REROLL) {
    strcpy(prompt, "Deseja manter esses atributos? (S/[N])? ");
  } else if (STATE(d) == CON_PAUSE) {
    strcpy(prompt, "&C-&-G=&-Y> &WPressione ENTER: &n");
  } else if (STATE(d) == CON_MENU) {
    strcpy(prompt, "&C-&-G=&-Y> &WFaça sua escolha: &n");
  } else if (STATE(d) == CON_CHPWD_GETOLD) {
    strcpy(prompt, "Digite sua antiga senha de acesso: ");
  } else if (STATE(d) == CON_CHEMAIL) {
    strcpy(prompt, "Forneça seu novo e-mail: ");
  } else if (STATE(d) == CON_DELCNF1) {
    strcpy(prompt, "Digite sua senha para verificação: ");
  } else if (STATE(d) == CON_DELCNF2) {
    strcpy(prompt, "Digite \"sim\" para confirmar: ");
  } else if (STATE(d) == CON_RB_SKILL) {
    strcpy(prompt, "Qual habilidade deseja reter? ");
  } else if (STATE(d) == CON_RB_NEW_CLASS) {
    strcpy(prompt, "Qual será sua nova classe? ");
  } else if (STATE(d) == CON_IMM_CONF) {
    strcpy(prompt, "Deseja se elevar a Imortal (S/N)? ");
  } else
    *prompt = '\0';

  /* CON_REROLL */

  if (strlen(prompt) > MAX_PROMPT_LENGTH)
    log(logWarn, 0, "Prompt length overflow (%d bytes) - %s", strlen(prompt), prompt);

  return (prompt);
}


void cancel_adns_query(Descriptor *d)
{
#ifdef HAVE_LIBADNS
  struct NSLookup *dns, *nextdns;

  SLIST_FOR_SECURE(nslookup_list, dns, nextdns)
    if (d == dns->desc) {
      adns_cancel(dns->query);
      SLIST_REMOVE(nslookup_list, dns);
      free(dns);
    }
#endif
}


void close_socket(Descriptor *d)
{
  Descriptor *temp;

  SLIST_REMOVE(descriptor_list, d);
  close(d->descriptor);
  cancel_adns_query(d);			/* Cancel adns query, if any */

  /* Forget snooping */
  SLIST_FOR(descriptor_list, temp)
    if (temp->snoop_by == d)
      temp->snoop_by = NULL;

  if (d->snoop_by)
    SEND_TO_Q("Sua vítima não está mais entre nós.\r\n", d->snoop_by);

  if (d->character) {
    if (STATE(d) == CON_PLAYING || STATE(d) == CON_DISCONNECT) {
      Character *link_challenged = d->original ? d->original : d->character;

      /* We are guaranteed to have a person. */
      if (d->character->desc == d)
	d->character->desc = NULL;
      on_player_linkless(link_challenged);
      wtmp_logout(link_challenged, wtmpDisconnect);
      if (d->err) {
	log(logNrm | logFile, MAX(LVL_DEMIGOD, GET_INVIS_LEV(link_challenged)),
	    "Closing link to: %s (%s).",
	    GET_NAME(link_challenged), strerror(d->err));
      } else {
	log(logNrm | logFile, MAX(LVL_DEMIGOD, GET_INVIS_LEV(link_challenged)),
	    "Closing link to: %s.", GET_NAME(link_challenged));
      }
    } else {
      if (STATE(d) != CON_REJECT)
	log(logCmp | logFile, MAX(LVL_DEMIGOD, GET_INVIS_LEV(d->character)),
	    "Losing player %s from %08lx [%s].", GET_NAME(d->character) ?
	    GET_NAME(d->character) : "<null>", (unsigned long) d->addr,
	    d->host);

      if (DSC_FLAGGED(d, DSC_LOGGED)) {
#ifdef PLUGIN_SUPPORT
	Plugin *plg;

	SLIST_FOR(loaded_plugins, plg)
	  if (plg->on_player_logout)
	    plg->on_player_logout(d->character);
#endif
	wtmp_logout(d->character, wtmpQuit);
      }

      destroy_character(d->character);
    }
  } else if (STATE(d) != CON_REJECT) {
    log(logCmp | logFile, LVL_DEMIGOD,
	"Losing descriptor without char from %08lx [%s]",
	(unsigned long) d->addr, d->host);
  }

  /* JE 2/22/95 -- part of my unending quest to make switch stable */
  if (d->original && d->original->desc)
    d->original->desc = NULL;

  /* Clear Descriptor data. */
  if (d->host)
    free(d->host);

  if (d->history) {
    int cnt;
    for (cnt = 0; cnt < HISTORY_SIZE; cnt++)
      if (d->history[cnt])
	free(d->history[cnt]);
    free(d->history);
  }

  if (d->editor)
    editor_stop(d, false);

  if (d->mailer)
    unload_mailer(d->mailer);

  if (d->showstr_head)
    free(d->showstr_head);
  if (d->showstr_count)
    free(d->showstr_vector);

  if (d->cached)	// -- jr - Jul 10, 2000
    free(d->cached);
  if (d->confirm_arg)
    free(d->confirm_arg);

  flush_queues(d);

  free(d);
}


void check_idle_conn(void)
{
  Descriptor *d;
  time_t idle_max;

  SLIST_FOR(descriptor_list, d) {
    switch (STATE(d)) {
      case CON_GET_NAME:
      case CON_PASSWORD:
	/* Timeout in one minute of idle time */
	idle_max = 1 * SECS_PER_REAL_MIN;
	break;
      case CON_NEW_NAME:
      case CON_NAME_CNFRM:
      case CON_QSEX:
      case CON_QCLASS:
      case CON_EMAIL:
      case CON_EMAIL_CNFRM:
      case CON_NEWPASSWD:
      case CON_CNFPASSWD:
      case CON_REROLL:
	/* Two minutes to timeout */
	idle_max = 2 * SECS_PER_REAL_MIN;
	break;
      case CON_TERMINATE:
      case CON_PAUSE:
      case CON_MENU:
      case CON_EXDESC:
      case CON_CHPWD_GETOLD:
      case CON_CHPWD_GETNEW:
      case CON_CHPWD_VRFY:
      case CON_CHEMAIL:
      case CON_CHEMAIL_NSLK:
      case CON_DELCNF1:
      case CON_DELCNF2:
      case CON_RB_SKILL:
      case CON_RB_NEW_CLASS:
      case CON_RB_REROLL:
      case CON_IMM_CONF:
	/* Five minutes to timeout */
	idle_max = 5 * SECS_PER_REAL_MIN;
	break;
      default:
	/*
	 * All other connection states should fell here and be ignored
	 * (with no timeout), including the CON_PLAYING state, that should
	 * NOT be handled in this function.
	 */
	continue;
    }

    if (time(0) - d->act_time >= idle_max) {
      echo_on(d);
      SEND_TO_Q("\r\nTempo esgotado... até mais.\r\n", d);
      STATE(d) = CON_CLOSE;
    }
  }
}

void write_to_q(const char *txt, struct txt_q *queue, int aliased)
{
  struct txt_block *newt;

  CREATE(newt, struct txt_block, 1);
  newt->text = str_dup(txt);
  newt->aliased = aliased;

  /* queue empty? */
  if (!queue->head) {
    newt->next = NULL;
    queue->head = queue->tail = newt;
  } else {
    queue->tail->next = newt;
    queue->tail = newt;
    newt->next = NULL;
  }
}

int get_from_q(struct txt_q *queue, char *dest, int *aliased)
{
  struct txt_block *tmp;

  /* queue empty? */
  if (!queue->head)
    return (0);

  tmp = queue->head;
  strcpy(dest, queue->head->text);
  *aliased = queue->head->aliased;
  queue->head = queue->head->next;

  free(tmp->text);
  free(tmp);

  return (1);
}

/* Empty the queues before closing connection */
void flush_queues(Descriptor *d)
{
  int dummy;

  if (d->large_outbuf) {
    d->large_outbuf->next = bufpool;
    bufpool = d->large_outbuf;
  }
  while (get_from_q(&d->input, buf2, &dummy));
}

/*
 * Add a new string to a player's output queue
 * -- jr - Feb16/2000 * Added new 'raw' argument to control ascii processing
 */
void write_to_output(const char *txt, Descriptor *t, int raw)
{
  char newbuf[MAX_SOCK_BUF];
  int size;

  /* if we're in the overflow state already, ignore this new output */
  if (t->bufptr < 0)
    return;

  strcpy(newbuf, txt);
  if (!raw && t->character && (IS_NPC(t->character) || PRF_FLAGGED(t->character, PRF_ASCII)))
    proc_ascii(newbuf);

  size = strlen(newbuf);

  /* if we have enough space, just write to buffer and that's it! */
  if (t->bufspace >= size) {
    strcpy(t->output + t->bufptr, newbuf);
    t->bufspace -= size;
    t->bufptr += size;
    return;
  }
  /*
   * If the text is too big to fit into even a large buffer, chuck the
   * new text and switch to the overflow state.
   */
  if (size + t->bufptr > LARGE_BUFSIZE - 1) {
    t->bufptr = -1;
    buf_overflows++;
    return;
  }
  buf_switches++;

  /* if the pool has a buffer in it, grab it */
  if (bufpool != NULL) {
    t->large_outbuf = bufpool;
    bufpool = bufpool->next;
  } else {			/* else create a new one */
    CREATE(t->large_outbuf, struct txt_block, 1);
    CREATE(t->large_outbuf->text, char, LARGE_BUFSIZE);
    buf_largecount++;
  }

  strcpy(t->large_outbuf->text, t->output);	/* copy to big buffer */
  t->output = t->large_outbuf->text;	/* make big buffer primary */
  strcat(t->output, newbuf);	/* now add new text */

  /* set the pointer for the next write */
  t->bufptr = strlen(t->output);

  /* calculate how much space is left in the buffer */
  t->bufspace = LARGE_BUFSIZE - 1 - t->bufptr;
}


/* -- jr - Jul 10, 2000
 * send_to_cache(messg, d)
 * Store a new input on descriptor cache, while it are on editor.
 */
#define FULL_CACHE_MSG "\r\n   &W(...)&n\r\n"	/* Must be < GARBAGE_SPACE */
void send_to_cache(const char *messg, Descriptor *d)
{
  size_t sz, szn;

  if (messg == NULL || *messg == '\0' || DSC_FLAGGED(d, DSC_CACHEFULL))
    return;

  if (!d->cached) {
    if (d->mailer)
      d->cached = strdup("&WMensagens que apareceram enquanto você se correspondia:&n\r\n");
    else
      d->cached = strdup("&WMensagens que apareceram enquanto você escrevia:&n\r\n");
  }

  sz = strlen(d->cached);
  szn = strlen(messg);

  if (sz + szn + 1 > MAX_CACHE_LENGTH - GARBAGE_SPACE) {
    SET_BIT(DSC_FLAGS(d), DSC_CACHEFULL);
    szn = strlen(FULL_CACHE_MSG);
    RECREATE(d->cached, char, sz + szn + 1);
    strcat(d->cached, FULL_CACHE_MSG);
    return;
  }

  RECREATE(d->cached, char, sz + szn + 1);
  strcat(d->cached, messg);
}


/*
 * Turn off echoing (specific to telnet client)
 */
void echo_off(Descriptor *d)
{
  char off_string[] =
  {
    (char) IAC,
    (char) WILL,
    (char) TELOPT_ECHO,
    (char) 0,
  };

  RAW_SEND_TO_Q(off_string, d);
}


/*
 * Turn on echoing (specific to telnet client)
 */
void echo_on(Descriptor *d)
{
  char on_string[] =
  {
    (char) IAC,
    (char) WONT,
    (char) TELOPT_ECHO,
    (char) 0
  };

  RAW_SEND_TO_Q(on_string, d);
}


void d_printf(Descriptor *d, const char *format, ...)
{
  char buf[MAX_STRING_LENGTH];
  va_list args;

  if (format == NULL)
    return;

  va_start(args, format);

  if (vsnprintf(buf, MAX_STRING_LENGTH, format, args) == -1)
    buf[MAX_STRING_LENGTH - 1] = '\0';

  va_end(args);

  SEND_TO_Q(buf, d);
}


void send_to_all(const char *messg)
{
  Descriptor *i;

  if (messg == NULL)
    return;

  SLIST_FOR(descriptor_list, i)
    if (STATE(i) == CON_PLAYING)
      SEND_TO_Q(messg, i);
}


vmReturn new_descriptor(Listen *sock)
{
  Descriptor *newd, *loopd;
  socket_t desc;
  struct sockaddr_in peer;
  socklen_t peer_len;
  int sockets_connected = 0;
  int same_ip = 0, multi_ok = FALSE;
  char host[HOST_LENGTH + 1];
  unsigned long addr;		/* XXX: should be struct in_addr */
  static int last_desc = 0;	/* last descriptor number */

#ifdef HAVE_LIBADNS
  NSLookup *dns;
#else
  struct hostent *from;
#endif

  /* accept the new connection */
  peer_len = sizeof(peer);
  if ((desc = accept(sock->desc, (struct sockaddr *) &peer, &peer_len)) == -1) {
    log(logError, 0, "couldn't accept connection: %s", strerror(errno));
    return (vmError);
  }

  /* keep it from blocking */
  sockNonBlock(desc);

  /* set the send buffer size */
  if (sockSetSendBuf(desc) == vmError) {
    close(desc);
    return (vmError);
  }

  /* extract ip address */
  addr = ntohl(peer.sin_addr.s_addr);
  strncpy(host, inet_ntoa(peer.sin_addr), HOST_LENGTH);
  host[HOST_LENGTH] = '\0';

  /* reject if our first player is not from localhost */
  if (top_of_p_table < 0 && (addr & 0xFF000000ul) != 0x7f000000ul) {
    log(logWarn, 0, "Rejecting connection from %08lx.", addr);
    log(logWarn, 0, "While your playerfile is empty, I will only accept connections from localhost.");
    close(desc);
    return (vmError);
  }

  /* make sure we have room for it */
  SLIST_FOR(descriptor_list, newd) {
    sockets_connected++;

    if (addr == newd->addr) {
      if (STATE(newd) == CON_PLAYING &&
	  newd->character && GET_LEVEL(newd->character) >= LVL_GOD)
	multi_ok = TRUE;

      same_ip++;
    }
  }

  if (sockets_connected >= max_players) {
    /*
     * TODO:
     * This will warn on each incomming connection while server is full.
     * A good idea is to warn once on each 10 minutes.
     */
    write_to_descriptor(desc, "Sinto, o VitaliaMUD esta' cheio neste momento... tente novamente mais tarde!\r\n", NULL);
    log(logWarn | logNrm, LVL_GOD,
	"Server full, rejecting new connection from IP %08lx.", addr);
    close(desc);
    return (vmError);
  }

  if (same_ip >= 5 && !multi_ok) {
    write_to_descriptor(desc, "Numero excessivo de conexoes vindas do seu endereco.\r\n", NULL);
    log(logWarn | logNrm | logFile, LVL_GOD,
	"Too many connections from IP %08lx.", addr);
    close(desc);
    return (vmError);
  }

  if (!allow_connect(addr, host)) {
    write_to_descriptor(desc, "*** Seu acesso foi negado a este MUD.\r\n", NULL);
    close(desc);
    return (vmOK);
  }

  // create a new descriptor
  CREATE(newd, Descriptor, 1);
  memset(newd, 0, sizeof(Descriptor));

  // fill address information
  newd->addr = addr;
  newd->host = strdup(host);

  // initialize descriptor data
  newd->descriptor = desc;
  newd->output = newd->small_outbuf;
  newd->bufspace = SMALL_BUFSIZE - 1;
  newd->cached = NULL;
  newd->login_time = time(0);
  newd->act_time = time(0);
  *newd->output = '\0';
  newd->bufptr = 0;
  newd->has_prompt = 0;
  newd->err = 0;
  STATE(newd) = CON_CONNECTING;
  DSC_FLAGS(newd) = 0;
  DSC_TERM_TYPE(newd) = TERM_ANSI;

  /*
   * This isn't exactly optimal but allows us to make a design choice.
   * Do we embed the history in descriptor_data or keep it dynamically
   * allocated and allow a user defined history size?
   */
  CREATE(newd->history, char *, HISTORY_SIZE);

  /*
   * Make sure we are not trying to assign an already-used descriptor
   * number to the new descriptor.
   *
   * This can lead to an infinite loop if we have 999 players connected,
   * but something tells me to not warm my head thinking about this...
   *
   *  -- jr - May 02, 2001
   */
  do {
    if (++last_desc == 1000)
      last_desc = 1;

    SLIST_FOR(descriptor_list, loopd)
      if (loopd->id == last_desc)
	break;
  } while (loopd);

  newd->id = last_desc;

  /* prepend to list */
  SLIST_INSERT(descriptor_list, newd);

  /* find the hostname */
  if (!mud.opt.slow_ns) {
#ifdef HAVE_LIBADNS		/* Asyncronous DNS lookup */
    SEND_TO_Q("*** Resolvendo seu endereço...", newd);
    echo_off(newd);

    CREATE(dns, NSLookup, 1);
    INIT_SLIST_LINK(dns);
    dns->desc = newd;

    if ((errno = adns_submit_reverse(adns, (struct sockaddr *) &peer,
	    adns_r_ptr, adns_qf_cname_loose, NULL, &dns->query))) {
      SEND_TO_Q(" ERRO\r\n", newd);
      log(logError, 0, "adns_submit: %s", strerror(errno));
      free(dns);
    } else {
      SLIST_APPEND(nslookup_list, dns);
      STATE(newd) = CON_NSLOOKUP;
      return (vmOK);
    }
#else				/* Syncronous DNS lookup */
    from = gethostbyaddr(&peer.sin_addr, sizeof(peer.sin_addr), AF_INET);

    if (from) {
      parse_nslookup(newd, from->h_name);
      return (vmOK);
    } else
      log(logError, 0, "gethostbyaddr: %s", strerror(errno));
#endif
  }

  parse_nslookup(newd, NULL);
  return (vmOK);
}


vmReturn parse_nslookup(Descriptor *d, const char *hostname)
{
  char *s;

  if (hostname) {
    /* received a hostname, update descriptor data */
    free(d->host);
    d->host = strdup(hostname);

    for (s = d->host; *s; s++)		/* make hostname lowercase */
      *s = LOWER(*s);

    /*
     * Check if site is banned, only if hostname has received, because it was
     * checked already in new_descriptor().
     */
    if (!allow_connect(d->addr, hostname)) {
      SEND_TO_Q("*** Seu acesso foi negado a este MUD.\r\n", d);
      STATE(d) = CON_REJECT;
      return (vmError);
    }
  }

#if 0
  /*
   * Log new connections - probably unnecessary, but you may want it.
   * Note that your immortals may wonder if they see a connection from
   * your site, but you are wizinvis upon login.
   */
  log(logCmp, LVL_CREATOR, "New connection from %08lx [%s]", d->addr, d->host);
#endif

  return (init_autoansi(d));
}


vmReturn init_autoansi(Descriptor *d)
{
#if 0
  /*
   * Not implemented yet.
   */
  const char detect_ansi[] = CSI "6" CSI_DSR;

  if (!mud.opt.use_autoansi)
    return (init_login(d));

  SEND_TO_Q("*** Detectando suporte a ANSI...", d);
  SEND_TO_Q(detect_ansi, d);
  STATE(d) = CON_DETANSI;
  return (vmOK);
#endif

  if (mud.opt.use_autoansi)
    SET_BIT(DSC_FLAGS(d), DSC_ANSI);

  return (init_login(d));
}


vmReturn parse_autoansi(Descriptor *d, const char *response)
{
#if 0
  /*
   * Not implemented yet.
   */
  if (response && strchr(response, '[')) {
    SET_BIT(DSC_FLAGS(d), DSC_ANSI);
    SEND_TO_Q(" SIM\r\n", d);
  } else
    SEND_TO_Q(" NAO\r\n", d);
#endif

  return (init_login(d));
}


vmReturn init_login(Descriptor *d)
{
  SEND_TO_Q("\r\n", d);
  SEND_TO_Q(txtRecall("GREETINGS"), d);
  STATE(d) = CON_GET_NAME;

  return (vmOK);
}


/*
 * Set xterm title where available.
 */
void set_term_title(Descriptor *d, const char *format, ...)
{
  char buf[MAX_STRING_LENGTH];
  va_list args;

  if (DSC_TERM_TYPE(d) != TERM_XTERM || format == NULL)
    return;

  va_start(args, format);

  if (vsnprintf(buf, MAX_STRING_LENGTH, format, args) == -1)
    buf[MAX_STRING_LENGTH - 1] = '\0';

  va_end(args);

  SEND_TO_Q("\x1B]0;", d);
  SEND_TO_Q(buf, d);
  SEND_TO_Q("\a", d);
}


/*
 * Function to convert strings with accents to strings with only ascii
 * chatacters.
 */
#define CH(a) ((a)&0x7F)
static char tr_table[128][4];

void build_ascii_tr_table(void) {
  int i;

  for (i = 0; i < 128; i++) {
    tr_table[i][0] = '?';
    tr_table[i][1] = '\0';
    tr_table[i][2] = '\0';
    tr_table[i][3] = '\0';
  }

  tr_table[CH('¡')][0] = '!';
  tr_table[CH('¦')][0] = '|';
  tr_table[CH('¨')][0] = '"';
  tr_table[CH('©')][0] = '('; tr_table[CH('©')][1] = 'C'; tr_table[CH('©')][2] = ')';
  tr_table[CH('ª')][0] = '.'; tr_table[CH('ª')][1] = 'a';
  tr_table[CH('«')][0] = '<'; tr_table[CH('«')][1] = '<';
  tr_table[CH('¬')][0] = '-';
  tr_table[CH('­')][0] = '-';
  tr_table[CH('®')][0] = '('; tr_table[CH('®')][1] = 'R'; tr_table[CH('®')][2] = ')';
  tr_table[CH('°')][0] = '^'; tr_table[CH('°')][1] = '0';
  tr_table[CH('±')][0] = '+'; tr_table[CH('±')][1] = '-';
  tr_table[CH('²')][0] = '^'; tr_table[CH('²')][1] = '2';
  tr_table[CH('³')][0] = '^'; tr_table[CH('³')][1] = '3';
  tr_table[CH('´')][0] = '\'';
  tr_table[CH('·')][0] = '.';
  tr_table[CH('¸')][0] = ',';
  tr_table[CH('¹')][0] = '^'; tr_table[CH('¹')][1] = '1';
  tr_table[CH('º')][0] = '.'; tr_table[CH('º')][1] = 'o';
  tr_table[CH('»')][0] = '>'; tr_table[CH('»')][1] = '>';
  tr_table[CH('¼')][0] = '1'; tr_table[CH('¼')][1] = '/'; tr_table[CH('¼')][2] = '4';
  tr_table[CH('½')][0] = '1'; tr_table[CH('½')][1] = '/'; tr_table[CH('½')][2] = '2';
  tr_table[CH('¾')][0] = '3'; tr_table[CH('¾')][1] = '/'; tr_table[CH('¾')][2] = '4';
  tr_table[CH('À')][0] = '`'; tr_table[CH('À')][1] = 'A';
  tr_table[CH('Á')][0] = 'A'; tr_table[CH('Á')][1] = '\'';
  tr_table[CH('Â')][0] = 'A';
  tr_table[CH('Ã')][0] = 'A';
  tr_table[CH('Ä')][0] = 'A';
  tr_table[CH('Å')][0] = 'A';
  tr_table[CH('Æ')][0] = 'A'; tr_table[CH('Æ')][1] = 'E';
  tr_table[CH('Ç')][0] = 'C';
  tr_table[CH('È')][0] = '`'; tr_table[CH('È')][1] = 'E';
  tr_table[CH('É')][0] = 'E'; tr_table[CH('É')][1] = '\'';
  tr_table[CH('Ê')][0] = 'E';
  tr_table[CH('Ë')][0] = 'E';
  tr_table[CH('Ì')][0] = '`'; tr_table[CH('Ì')][1] = 'I';
  tr_table[CH('Í')][0] = 'I'; tr_table[CH('Í')][1] = '\'';
  tr_table[CH('Î')][0] = 'I';
  tr_table[CH('Ï')][0] = 'I';
  tr_table[CH('Ñ')][0] = 'N';
  tr_table[CH('Ò')][0] = '`'; tr_table[CH('Ò')][1] = 'O';
  tr_table[CH('Ó')][0] = 'O'; tr_table[CH('Ó')][1] = '\'';
  tr_table[CH('Ô')][0] = 'O';
  tr_table[CH('Õ')][0] = 'O';
  tr_table[CH('Ö')][0] = 'O';
  tr_table[CH('×')][0] = '*';
  tr_table[CH('Ù')][0] = '`'; tr_table[CH('Ù')][1] = 'U';
  tr_table[CH('Ú')][0] = 'U'; tr_table[CH('Ú')][1] = '\'';
  tr_table[CH('Û')][0] = 'U';
  tr_table[CH('Ü')][0] = 'U';
  tr_table[CH('Ý')][0] = 'Y';
  tr_table[CH('à')][0] = '`'; tr_table[CH('à')][1] = 'a';
  tr_table[CH('á')][0] = 'a'; tr_table[CH('á')][1] = '\'';
  tr_table[CH('â')][0] = 'a';
  tr_table[CH('ã')][0] = 'a';
  tr_table[CH('ä')][0] = 'a';
  tr_table[CH('å')][0] = 'a';
  tr_table[CH('æ')][0] = 'a'; tr_table[CH('æ')][1] = 'e';
  tr_table[CH('ç')][0] = 'c';
  tr_table[CH('è')][0] = '`'; tr_table[CH('è')][1] = 'e';
  tr_table[CH('é')][0] = 'e'; tr_table[CH('é')][1] = '\'';
  tr_table[CH('ê')][0] = 'e';
  tr_table[CH('ë')][0] = 'e';
  tr_table[CH('ì')][0] = '`'; tr_table[CH('ì')][1] = 'i';
  tr_table[CH('í')][0] = 'i'; tr_table[CH('í')][1] = '\'';
  tr_table[CH('î')][0] = 'i';
  tr_table[CH('ï')][0] = 'i';
  tr_table[CH('ñ')][0] = 'n';
  tr_table[CH('ò')][0] = '`'; tr_table[CH('ò')][1] = 'o';
  tr_table[CH('ó')][0] = 'o'; tr_table[CH('ó')][1] = '\'';
  tr_table[CH('ô')][0] = 'o';
  tr_table[CH('õ')][0] = 'o';
  tr_table[CH('ö')][0] = 'o';
  tr_table[CH('÷')][0] = '/';
  tr_table[CH('ù')][0] = '`'; tr_table[CH('ù')][1] = 'u';
  tr_table[CH('ú')][0] = 'u'; tr_table[CH('ú')][1] = '\'';
  tr_table[CH('û')][0] = 'u';
  tr_table[CH('ü')][0] = 'u';
  tr_table[CH('ý')][0] = 'y'; tr_table[CH('ý')][0] = '\'';
  tr_table[CH('ÿ')][0] = 'y';
}
#undef CH

static void proc_ascii(char *s) {
  register int sp = 0, rp = 0, i;
  static char r[MAX_SOCK_BUF];

  if (!s || !*s)
    return;

  r[rp] = '\0';

  for (sp = 0; s[sp]; sp++) {
    if (isascii(s[sp])) {
      r[rp++] = s[sp];
      continue;
    }

    s[sp] &= 0x7F;

    for (i = 0; tr_table[(unsigned) s[sp]][i]; i++)
      r[rp++] = tr_table[(unsigned) s[sp]][i];

    if (r[rp-1] == '\'' && isalnum(s[sp+1]))
      rp--;

    if (rp > MAX_SOCK_BUF - GARBAGE_SPACE) {
      strcpy(r + MAX_SOCK_BUF - GARBAGE_SPACE, "**OVERFLOW**\r\n");
      goto end;
    }
  }

  r[rp] = '\0';

end:
  strcpy(s, r);
}


/*
 * Functions for WTMP-style login history records
 */
void wtmp_init(void)
{
  LastEnt lent;
  long size;

  if (!mud.sys.wtmp || wtmp)
    return;

  slog("Booting WTMP system.");

  if ((wtmp = fopen(FILE_WTMP, "r+b"))) {
    fread(buf, WTMP_HEADER_SIZE, 1, wtmp);
    fseek(wtmp, 0, SEEK_END);
    size = ftell(wtmp);
    fseek(wtmp, WTMP_HEADER_SIZE, SEEK_SET);

    if (memcmp(buf, wtmp_header, WTMP_HEADER_SIZE)
	|| (size - WTMP_HEADER_SIZE) % sizeof(LastEnt)) {
      log(logWarn, 0, "  Invalid WTMP file, creating a new one.");
      fclose(wtmp);
      if (!rename(FILE_WTMP, FILE_WTMP ".old")) {
	touch(FILE_WTMP);

	if ((wtmp = fopen(FILE_WTMP, "r+b")) == NULL)
	  goto wtmp_open_err;

	fwrite(wtmp_header, WTMP_HEADER_SIZE, 1, wtmp);
      } else
	goto wtmp_backup_err;
    } else {
      /*
       * Run through all entries in current database, looking for "playing"
       * entries and set them to "crash".
       */
      while (fread(&lent, sizeof(LastEnt), 1, wtmp))
	if (lent.disconnect.type == wtmpPlaying) {
	  lent.disconnect.type = wtmpCrash;
	  lent.disconnect.time = time(0);
	  if (fseek(wtmp, - sizeof(LastEnt), SEEK_CUR))
	    break;
	  if (fwrite(&lent, sizeof(LastEnt), 1, wtmp) == 0)
	    break;
	}

      if (ferror(wtmp))
	goto wtmp_write_err;
    }
  } else if (errno == ENOENT) {		/* File doesn't exists */
    slog("  No WTMP file, creating a new one.");
    touch(FILE_WTMP);

    if ((wtmp = fopen(FILE_WTMP, "r+b")) == NULL)
      goto wtmp_open_err;

    fwrite(wtmp_header, WTMP_HEADER_SIZE, 1, wtmp);
  } else
    goto wtmp_open_err;

  if (fseek(wtmp, 0, SEEK_END))
    goto wtmp_write_err;

  lent.ch = 0;
  lent.level = 0;
  lent.addr = 0;
  snprintf(lent.host, HOST_LENGTH, "VitaliaMUD %d.%d.%d",
	   VERSION_MAJOR, VERSION_MINOR, VERSION_REVISION);
  lent.connect.type = wtmpUnknown;
  lent.connect.time = time(0);
  lent.disconnect.type = wtmpPlaying;
  lent.disconnect.time = 0;

  this_wtmp = ftell(wtmp);

  if (fwrite(&lent, sizeof(LastEnt), 1, wtmp) == 0)
    goto wtmp_write_err;

  return;

wtmp_open_err:
  log(logError, 0, "  Couldn't open WTMP file '" FILE_WTMP "': %s", strerror(errno));
  log(logError, 0, "  Disabling WTMP system.");
  mud.sys.wtmp = 0;
  return;

wtmp_backup_err:
  log(logError, 0, "  Couldn't backup current WTMP file '" FILE_WTMP "': %s", strerror(errno));
  exit(EXIT_FAILURE);

wtmp_write_err:
  log(logError, 0, "  Error writing to WTMP file '" FILE_WTMP "': %s", strerror(errno));
  log(logError, 0, "  Disabling WTMP system.");
  fclose(wtmp);
  wtmp = NULL;
  mud.sys.wtmp = 0;
  return;

}


void wtmp_login(Character *ch, enum wtmp_type conntype)
{
  LastEnt lent;

  if (!mud.sys.wtmp || wtmp == NULL)
    return;
  if (ch == NULL || IS_NPC(ch) || ch->desc == NULL)
    return;

  if (!fseek(wtmp, 0, SEEK_END)) {
    lent.ch = GET_IDNUM(ch);
    lent.level = GET_LEVEL(ch);
    lent.addr = ch->desc->addr;
    strncpy(lent.host, ch->desc->host, HOST_LENGTH);
    lent.host[HOST_LENGTH] = '\0';
    lent.connect.type = conntype;
    lent.connect.time = time(0);
    lent.disconnect.type = wtmpPlaying;
    lent.disconnect.time = 0;
    fwrite(&lent, sizeof(LastEnt), 1, wtmp);
  }

  if (ferror(wtmp)) {
    log(logError, 0, "Error writing to WTMP file '" FILE_WTMP "': %s", strerror(errno));
    log(logError, 0, "Disabling WTMP system.");
    fclose(wtmp);
    wtmp = NULL;
    mud.sys.wtmp = 0;
  }
}


void wtmp_logout(Character *ch, enum wtmp_type disctype)
{
  LastEnt lent;

  if (!mud.sys.wtmp || wtmp == NULL)
    return;
  if (ch == NULL)
    return;

  if (IS_NPC(ch)) {
    if (ch->desc && ch->desc->original && IS_PC(ch->desc->original))
      ch = ch->desc->original;
    else
      return;
  }

  if (GET_IDNUM(ch) == 0)
    return;

  if (!fseek(wtmp, this_wtmp, SEEK_SET))
    while (fread(&lent, sizeof(LastEnt), 1, wtmp))
      if (lent.ch == GET_IDNUM(ch) && lent.disconnect.type == wtmpPlaying) {
	lent.disconnect.type = disctype;
	lent.disconnect.time = time(0);
	if (fseek(wtmp, - sizeof(LastEnt), SEEK_CUR))
	  break;
	if (fwrite(&lent, sizeof(LastEnt), 1, wtmp) == 0)
	  break;
      }

  if (ferror(wtmp)) {
    log(logError, 0, "Error reading or writing to WTMP file '" FILE_WTMP "': %s", strerror(errno));
    log(logError, 0, "Disabling WTMP system.");
    fclose(wtmp);
    wtmp = NULL;
    mud.sys.wtmp = 0;
  }
}


void wtmp_finish(enum wtmp_type disctype)
{
  LastEnt lent;

  if (!mud.sys.wtmp || wtmp == NULL)
    return;

  if (!fseek(wtmp, this_wtmp, SEEK_SET))
    while (fread(&lent, sizeof(LastEnt), 1, wtmp))
      if (lent.disconnect.type == wtmpPlaying) {
	lent.disconnect.type = disctype;
	lent.disconnect.time = time(0);
	if (fseek(wtmp, - sizeof(LastEnt), SEEK_CUR))
	  break;
	if (fwrite(&lent, sizeof(LastEnt), 1, wtmp) == 0)
	  break;
      }

  if (ferror(wtmp))
    log(logError, 0, "Error reading or writing to WTMP file '" FILE_WTMP "': %s", strerror(errno));

  fclose(wtmp);
  wtmp = NULL;
  mud.sys.wtmp = 0;
}
