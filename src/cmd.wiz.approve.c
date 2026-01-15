/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmd.wiz.approve.c
 *  Usage: Commands for player approval, rejection and password changing,
 *         which requires e-mail interaction.
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"

#include "filepath.h"
#include "interpreter.h"
#include "email.h"
#include "mime.h"

#define FILE_REASON_LIST	DIR_TEXTEMAIL "reject-reasons"
#define LVL_INCOMERS		LVL_GRGOD


/* Command definitions ______________________________________________________ */
game_command_func do_incomers;
game_command_func do_approve;
game_command_func do_chpass;

Command	cmd_incomers	= { LVL_INCOMERS, POS_DEAD, do_incomers };
Command cmd_approve	= { LVL_INCOMERS, POS_DEAD, do_approve };
Command cmd_reject	= { LVL_INCOMERS, POS_DEAD, do_approve };
Command cmd_chpass	= { LVL_GRGOD, POS_DEAD, do_chpass };


/* Local variables __________________________________________________________ */
static const char pw_chars[] = "abcdefghijkmnopqrstuvwxyz23456789";

static lh_TxtHash_t reason_list = LIST_CONSTR;
static time_t reason_list_updated = 0;


/* Local functions __________________________________________________________ */
static void
update_reason_list(void) {
  char tmp[MAX_LINE_LENGTH], *s1, *s2;
  TxtHash *item;
  FILE *fp;
  struct stat st_data;

  if (stat(FILE_REASON_LIST, &st_data) == 0) {
    if (st_data.st_mtime <= reason_list_updated)
      return;

    reason_list_updated = st_data.st_mtime;
  } else
    reason_list_updated = time(NULL);

  if ((fp = fopen(FILE_REASON_LIST, "r")) == NULL) {
    log(logError, 0, "%s: %s", FILE_REASON_LIST, strerror(errno));
    return;
  }

  while ((item = LIST_HEAD(reason_list))) {
    SLIST_REMOVE(reason_list, item);
    free(item->name);
    free(item->data);
    free(item);
  }

  while (true) {
    s1 = s2 = NULL;

    if (!getline_l(fp, NULL, tmp, sizeof tmp, ig_empty | strip_nl))
      goto err_eof;
    if (tmp[0] == 'S')
      break;
    if (tmp[0] != '#')
      continue;

    if (!getstring_l(fp, NULL, &s1, NULL))
      goto err_eof;
    if (!getstring_l(fp, NULL, &s2, NULL))
      goto err_eof;

    CREATE(item, TxtHash, 1);
    SLIST_APPEND(reason_list, item);
    item->name = s1;
    item->data = s2;
  }

  goto end;

err_eof:
  log(logError, 0, "%s: Premature end-of-file, reason list may be incomplete.",
      FILE_REASON_LIST);

end:
  fclose(fp);
}

static void
add_subst_table(lh_TxtHash_t *tab, char *name, char *data) {
  TxtHash *txt;

  CREATE(txt, TxtHash, 1);
  SLIST_APPEND(*tab, txt);
  txt->name = name;
  txt->data = data;
}

static void
destroy_subst_table(lh_TxtHash_t *tab) {
  TxtHash *txt;

  while ((txt = LIST_HEAD(*tab))) {
    SLIST_REMOVE(*tab, txt);
    free(txt);
  }
}

static char *
perform_subst(const char *orig, lh_TxtHash_t *subst_table) {
  const char *or = orig;
  TxtHash *txt;
  vmString str;

  vmStrInit(&str);

  while (*orig) {
    if ((or = strchr(orig, '«'))) {
      vmStrnCat(&str, orig, or - orig);
      orig = or + 1;
      if ((or = strchr(orig, '»'))) {
	SLIST_FOR(*subst_table, txt)
	  if (strlen(txt->name) == or - orig &&
	      !strncasecmp(orig, txt->name, or - orig))
	    vmStrCat(&str, txt->data);
	orig = or + 1;
      } else
	break;
    } else {
      vmStrCat(&str, orig);
      break;
    }
  }

  return (vmStrGet(&str));
}


/* Functions ________________________________________________________________ */
/*
 * Usage: incomers [ -b ] [ -a ]
 * List players waiting for authorization to join the game.
 */
ACMD(do_incomers)
{
  const char *usage =
    "Uso: incomers [-a] [-b]\r\n";

  PlayerStore vbuf;
  Character *k;
  char mode;
  int i, brief = FALSE, all = FALSE, count = 0;
  vmString str;

  skip_spaces(&argument);
  strcpy(buf, argument);

  while (*buf) {
    half_chop(buf, arg, buf1);
    if (*arg == '-') {
      mode = *(arg + 1);
      switch (mode) {
	case 'a':
	  all = 1;
	  strcpy(buf, buf1);
	  break;
	case 'b':
	  brief = 1;
	  strcpy(buf, buf1);
	  break;
	default:
	  ch_print(ch, usage);
	  return;
      }
    } else {
      ch_print(ch, usage);
      return;
    }
  }

  vmStrInit(&str);
  for (i = 0; i <= top_of_p_table; i++) {
    if (load_char_raw(i, &vbuf) < 0)
      continue;

    if (vbuf.level > 0 || IS_SET(vbuf.flags, PLR_DELETED))
      continue;

    if (!all && *vbuf.passwd)
      continue;

    k = create_player();
    store_to_char(&vbuf, k);
    etext_load_char(k);

    count++;
    sprintf(buf, "[%s] &B%-12s&n %-30.30s %s\r\n", (*GET_PASSWD(k) ? "&gAp&n" :
	    "&Y--&n"), GET_NAME(k), vbuf.host, EMAIL(k));

    if (!brief)
      sprintf(END_OF(buf), "            [%3s] %-24.24s\r\n",
	      class_abbrevs[(int) GET_CLASS(k)], ctime(&PLAYER(k)->time.creation));

    vmStrCat(&str, buf);
    destroy_character(k);

  }
  sprintf(buf1, "&W%-4.4s %-12.12s %-30.30s %-30.30s&n\r\n",
	  "", "Nome", "Site", "E-mail");

  if (count)
    new_page_string(ch->desc, vmStrGet(&str), ps_dynamic, buf1);
  else {
    if (all)
      ch_printf(ch, "Ninguém ao todo!\r\n");
    else
      ch_printf(ch, "Ninguém esperando por aprovação!\r\n");
    vmStrFree(&str);
  }
}


/*
 * Usage: approve <name> ...
 *        reject [-m] [-i | <msg>] <name> ...
 */
ACMD(do_approve)
{
  const char *usage[] = {
    "Uso: approve <nome> [<nome> ...]\r\n",
    "Uso: reject [-m] [-i | <msg>] <nome> [<nome> ...]\r\n"
  };
  const char *msg_subject = "Registro de personagem";

  PlayerStore vbuf;
  Character *k = NULL;
  TxtHash *reason = NULL;
  lh_Txt_t list = LIST_CONSTR;
  Txt *txt;
  char name[MAX_INPUT_LENGTH], passwd[MAX_INPUT_LENGTH];
  char mode;
  int player_i, approve, reject, ignore = FALSE, showmsg = FALSE, ablen;
  int subcmd, i, msgn = 0;

  /* sanity check */
  if (cmd != &cmd_approve && cmd != &cmd_reject) {
    core_dump();
    return;
  }

  /* init */
  reject = !(approve = (cmd == &cmd_approve));
  subcmd = (cmd == &cmd_reject);
  ablen = strlen(pw_chars) - 1;

  /* parse args */
  skip_spaces(&argument);
  strcpy(buf, argument);

  while (*buf) {
    half_chop(buf, arg, buf1);
    if (*arg == '-') {
      mode = *(arg + 1);
      switch (mode) {
	case 'i':
	  if (approve) {
	    ch_print(ch, usage[subcmd]);
	    return;
	  }
	  ignore = TRUE;
	  strcpy(buf, buf1);
	  break;
	case 'm':
	  if (approve) {
	    ch_print(ch, usage[subcmd]);
	    return;
	  }
	  showmsg = TRUE;
	  strcpy(buf, buf1);
	  break;
	default:
	  ch_print(ch, usage[subcmd]);
	  return;
      }
    } else
      break;
  }

  update_reason_list();

  if (!*buf) {
    if (reject && showmsg) {
      ch_printf(ch, "As mensagens disponíveis para rejeição são:\r\n");
      i = 0;
      SLIST_FOR(reason_list, reason)
	ch_printf(ch, "%3d. %s\r\n", ++i, reason->name);
      if (i == 0)
	ch_printf(ch, "  (nenhuma)\r\n");
    } else
      ch_print(ch, usage[subcmd]);
    return;
  }

  if (reject && isdigit(*buf)) {
    half_chop(buf, arg, buf);
    msgn = atoi(arg);
    SLIST_FOR(reason_list, reason)
      if (--msgn == 0)
	break;

    if (!reason || msgn) {
      ch_printf(ch, "Número de mensagem inválido.\r\n");
      return;
    }

    if (showmsg) {
      ch_print(ch, reason->data);
      if (!*buf)
	return;
    }
  }

  if (!*buf) {
    ch_print(ch, usage[subcmd]);
    return;
  }

  while (*buf) {
    /*
     * Free the last character loaded on k.
     */
    if (k) {
      destroy_character(k);
      k = NULL;
    }

    half_chop(buf, name, buf);
    if ((player_i = load_char(name, &vbuf)) < 0) {
      ch_printf(ch, "%s não foi encontrado.\r\n", CAP(name));
      continue;
    }

    k = create_player();
    GET_PFILEPOS(k) = player_i;
    store_to_char(&vbuf, k);
    etext_load_char(k);

    if (GET_LEVEL(k) > 0) {
      ch_printf(ch, "%s não espera por autorização.\r\n", GET_NAME(k));
      continue;
    }

    if (PLR_FLAGGED(k, PLR_DELETED) && reject) {
      ch_printf(ch, "%s já foi rejeitado.\r\n", GET_NAME(k));
      continue;
    }

    if (GET_PASSWD(k) && *GET_PASSWD(k) && approve) {
      ch_printf(ch, "%s já foi aprovado.\r\n", GET_NAME(k));
      continue;
    }

    if ((!EMAIL(k) || !*EMAIL(k)) && !ignore) {
      ch_printf(ch, "%s não possui e-mail. Use 'reject -i'.\r\n", GET_NAME(k));
      continue;
    }

    CREATE(txt, Txt, 1);
    SLIST_APPEND(list, txt);
    txt->data = strdup(GET_NAME(k));

    if (approve) {
      /*
       * Create a random password for the player and stores it on the
       * playerfile.  Also undelete it.
       */
      for (i = 0; i < 6; i++)
	passwd[i] = pw_chars[number(0, ablen)];
      passwd[i] = '\0';
      set_passwd(k, passwd);
      set_title(k, NULL);
      REMOVE_BIT(PLR_FLAGS(k), PLR_DELETED);
      ch_printf(ch, "Inscrição de %s aprovada.\r\n", GET_NAME(k));
    } else {
      /*
       * Set deleted flag for the player in the playerfile.  Also set title
       * with the reject reason.
       */
      set_passwd(k, NULL);			/* erase password */
      SET_BIT(PLR_FLAGS(k), PLR_DELETED);	/* delete */

      if (!ignore && reason) {
	sprintf(buf1, "(rejeição: %s)", reason->name);
	set_title(k, buf1);
      }
      ch_printf(ch, "Inscrição de %s rejeitada.\r\n", GET_NAME(k));
    }

    if (!ignore) {
      lh_TxtHash_t subst_table = LIST_CONSTR;
      char *mailmsg, port[32], date[64];
      MIMEPart *message, *body, *attachment;

      sprintf(port, "%d", mud.dflt_port->port);
      strftime(date, sizeof date, "%a, %d %b %Y %T", localtime(&PLAYER(k)->time.creation));
      add_subst_table(&subst_table, "NAME", GET_NAME(k));
      add_subst_table(&subst_table, "TO", EMAIL(k));
      add_subst_table(&subst_table, "HOST", mud.host);
      add_subst_table(&subst_table, "PORT", port);
      add_subst_table(&subst_table, "SENDER", mud.mail);
      add_subst_table(&subst_table, "REPLY", mud.reply_mail ? mud.reply_mail : mud.mail);
      add_subst_table(&subst_table, "ORIGIN", vbuf.host);
      add_subst_table(&subst_table, "DATE", date);
      if (approve)
	add_subst_table(&subst_table, "PASSWORD", passwd);
      if (reason)
	add_subst_table(&subst_table, "REASON", reason->data);

      if (approve)
	mailmsg = txtRecall("EMAIL-APPROVE");
      else
	mailmsg = txtRecall("EMAIL-REJECT");

      mailmsg = perform_subst(mailmsg, &subst_table);
      destroy_subst_table(&subst_table);

      message = create_mime();
      if (approve)
	body = create_mime();
      else
	body = message;

      sprintf(buf1, "%s <%s>", GET_NAME(k), EMAIL(k));
      mime_set_header(message, "MIME-Version", "1.0", NULL);
      mime_set_header(message, "Subject", msg_subject, NULL);
      mime_set_header(message, "To", buf1, NULL);
      mime_set_header(body, "Content-Type", "text/plain", "charset=\"iso-8859-1\"", NULL);
      mime_add_data(body, MM_Enc_8bit, mailmsg, strlen(mailmsg));
      free(mailmsg);

      if (approve) {
	/* The attachment */
	mailmsg = txtRecall("EMAIL-FILE1");
	attachment = create_mime();
	mime_set_header(attachment, "Content-Type", "text/plain",
			"charset=\"iso-8859-1\"",
			"name=\"comandos.txt\"", NULL);
	mime_set_header(attachment, "Content-Disposition", "attachment",
			"filename=\"comandos.txt\"", NULL);
	mime_add_data(attachment, MM_Enc_8bit, mailmsg, strlen(mailmsg));

	/* The message */
	mime_multipart(message, "multipart/mixed", body, attachment, NULL);
      }

      mailmsg = mime_output(message);

      /* Send e-mail to queue */
      EMail_Queue(mailmsg, EMAIL(k));
      free(mailmsg);

      /* Set email-r etext entry for character */
      {
	EText *et = etext_load(k);

	etext_set(&et, "email-r", EMAIL(k), etext_oneline);
	etext_save(k, et);
	etext_free(et);
      }
    }
    save_char(k);
  }

  if (k != NULL)
    destroy_character(k);

  if (!LIST_EMPTY(list)) {
    sprintf(buf, "(GC) %s %s subscription for ", GET_NAME(ch),
	    approve ? "approves" : "rejects");
    i = 0;
    while ((txt = LIST_HEAD(list))) {
      strcat(buf, txt->data);
      if (ITEM_NEXT(txt, _link)) {
	if (ITEM_NEXT(ITEM_NEXT(txt, _link), _link))
	  strcat(buf, ", ");
	else
	  strcat(buf, " and ");
      } else
	strcat(buf, ".");
      SLIST_REMOVE(list, txt);
      free(txt->data);
      free(txt);
      i++;
    }
    log(logNrm | logFile, MAX(LVL_INCOMERS, GET_INVIS_LEV(ch)), "%s", buf);
    ch_printf(ch, "\nTotal: %d %s.\r\n",
	      i, approve ? "aprovações" : "rejeições");
  } else {
    ch_printf(ch, "\nNenhuma %s foi realizada.\r\n",
	      approve ? "aprovação" : "rejeição");
  }
}


/*
 * Usage: chpass <name>
 */
ACMD(do_chpass)
{
  const char *usage = "Uso: chpass <nome>\r\n";
  const char *msg_subject = "Mudança de senha";

  PlayerStore vbuf;
  Character *k;
  char name[MAX_INPUT_LENGTH], passwd[MAX_INPUT_LENGTH];
  int i, player_i, ablen;

  ablen = strlen(pw_chars) - 1;

  skip_spaces(&argument);
  half_chop(argument, name, argument);

  if (!*name) {
    ch_print(ch, usage);
    return;
  }

  /* Load raw data */
  if ((player_i = load_char(name, &vbuf)) < 0) {
    ch_printf(ch, "%s não foi encontrado.\r\n", name);
    return;
  }

  /* Load char */
  k = create_player();
  GET_PFILEPOS(k) = player_i;
  store_to_char(&vbuf, k);
  etext_load_char(k);

  if (PLR_FLAGGED(k, PLR_DELETED))
    ch_printf(ch, "O personagem %s foi apagado. Não há como mudar a senha.\r\n", GET_NAME(k));
  else if (GET_LEVEL(ch) < LVL_IMPL && GET_LEVEL(k) >= GET_LEVEL(ch))
    ch_printf(ch, "Você não pode mudar a senha de %s.\r\n", GET_NAME(k));
  else if (!EMAIL(k) || !*EMAIL(k))
    ch_printf(ch, "%s não possui e-mail cadastrado no sistema.\r\n", GET_NAME(k));
  else {
    lh_TxtHash_t subst_table = LIST_CONSTR;
    char *mailmsg, port[32];
    MIMEPart *message;

    /* Change password */
    for (i = 0; i < 6; i++)
      passwd[i] = pw_chars[number(0, ablen)];
    passwd[i] = '\0';
    set_passwd(k, passwd);
    save_char(k);

    sprintf(port, "%d", mud.dflt_port->port);
    add_subst_table(&subst_table, "NAME", GET_NAME(k));
    add_subst_table(&subst_table, "TO", EMAIL(k));
    add_subst_table(&subst_table, "HOST", mud.host);
    add_subst_table(&subst_table, "PORT", port);
    add_subst_table(&subst_table, "SENDER", mud.mail);
    add_subst_table(&subst_table, "REPLY", mud.reply_mail ? mud.reply_mail : mud.mail);
    add_subst_table(&subst_table, "PASSWORD", passwd);

    mailmsg = txtRecall("EMAIL-CHPASS");
    mailmsg = perform_subst(mailmsg, &subst_table);
    destroy_subst_table(&subst_table);

    message = create_mime();
    sprintf(buf1, "%s <%s>", GET_NAME(k), EMAIL(k));
    mime_set_header(message, "MIME-Version", "1.0", NULL);
    mime_set_header(message, "Subject", msg_subject, NULL);
    mime_set_header(message, "To", buf1, NULL);
    mime_set_header(message, "Content-Type", "text/plain", "charset=\"iso-8859-1\"", NULL);
    mime_add_data(message, MM_Enc_8bit, mailmsg, strlen(mailmsg));
    free(mailmsg);

    mailmsg = mime_output(message);

    /* Send e-mail to queue */
    EMail_Queue(mailmsg, EMAIL(k));
    free(mailmsg);

    ch_printf(ch, "A senha de %s foi alterada.\r\n", GET_NAME(k));
    ch_printf(ch, "Um e-mail foi enviado para %s com a nova senha.\r\n", EMAIL(k));

    log(logNrm | logFile, MAX(LVL_GRGOD, GET_INVIS_LEV(ch)),
	"(GC) %s has changed the password for %s.", GET_NAME(ch), GET_NAME(k));
  }

  destroy_character(k);
}
