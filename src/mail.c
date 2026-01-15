/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: mail.c
 *  Usage: MudMail system and interface
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "object.h"
#include "editor.h"

#include "db.h"
#include "interpreter.h"
#include "special.h"
#include "handler.h"
#include "mail.h"
#include "email.h"
#include "mime.h"
#include "color.h"

#define MAIL_HEADER_SIZE	     128 /* approximated value */
#define STAMP_PRICE		     150
#define STAMP_PRICE_WIZ		    1500
#define MAX_RCPTS		      12
#define MAX_MAIL_SIZE		    4096
#define MAX_MAILFILE_SIZE	   65536
#define MAX_SUBJECT_LENGTH	      64


/* Command definitions ______________________________________________________ */
game_command_func do_mailer;

Command cmd_mailer	= { LVL_DEMIGOD, POS_DEAD, do_mailer };


/* Local defines ____________________________________________________________ */
typedef void mlrcmd(Descriptor *d, char *);


/* Local function prototypes ________________________________________________ */
static editor_callback_func mailer_editor_cb;
static editor_callback_func oldmail_editor_cb;
static mlrcmd mlr_quit, mlr_help, mlr_list, mlr_read, mlr_mail, mlr_reply;
static mlrcmd mlr_forward, mlr_delete, mlr_clear, mlr_digest;


/* External variables _______________________________________________________ */
extern Command cmd_mail, cmd_check, cmd_receive;
extern Command cmd_help;


/* Functions ________________________________________________________________ */
static int mailer_editor_cb(Descriptor *d, int func, void *data) {
  if (func == EDITOR_SAVE)
    mailerInput(d, "1");
  else
    mailerInput(d, NULL);

  if (*d->editor->str)
    free(*d->editor->str);

  free(d->editor->str);
  return (0);
}


static int oldmail_editor_cb(Descriptor *d, int func, void *data) {
  idnum_t *mail_to = data;

  if (func == EDITOR_SAVE && *d->editor->str) {
    Mail_store(*mail_to, GET_IDNUM(d->character), *d->editor->str);
    d_printf(d, "Mensagem enviada!\r\n");
  } else
    d_printf(d, "Envio abortado.\r\n");

  if (*d->editor->str)
    free(*d->editor->str);

  free(mail_to);
  return (0);
}


static vmReturn load_mail_file(Mailer *mlr) {
  FILE *fl;
  bxParser *bx;
  bxBlock *root, *blk;
  bxEntry *ent1 = NULL, *ent2;
  MailMsg *msg;
  int r;

  long v1;
  char *s1;

  if ((fl = fopen(mlr->filename, "r")) == NULL) {
    if (errno == ENOENT)
      return (vmSkip);
    else {
      log(logError, 0, "Couldn't open '%s' for reading: %s",
	  mlr->filename, strerror(errno));
      return (vmError);
    }
  }
  fclose(fl);

  bx = bx_init_parser();
  bx_set_error_function(bx, bxlog);
  r = bx_parse_file(bx, mlr->filename);

  if (r != BX_OK) {
    log(logError, 0, "Unable to read mail messages due to bx_parse_file() errors.");
    bx_destroy_parser(bx);
    return (vmError);
  }

  root = bx_get_root_block(bx);
  while ((ent1 = bx_get_entry(root, "message", ent1))) {
    if (bx_parse_entry(ent1, "b*", &blk) != 1)
      continue;

    CREATE(msg, MailMsg, 1);
    INIT_SLIST_LINK(msg);
    msg->time = time(0);

    if ((ent2 = bx_get_entry(blk, "time", NULL)) &&
	bx_parse_entry(ent2, "i", &v1) == 1)
      msg->time = v1;

    if ((ent2 = bx_get_entry(blk, "status", NULL)) &&
	bx_parse_entry(ent2, "i", &v1) == 1)
      msg->status = v1;

    if ((ent2 = bx_get_entry(blk, "from", NULL)) &&
	bx_parse_entry(ent2, "si", &s1, &v1) == 2) {
      msg->from_name = s1;
      msg->from_id = v1;
    }

    if ((ent2 = bx_get_entry(blk, "to", NULL)) &&
	bx_parse_entry(ent2, "s", &s1) == 1)
      msg->recipients = s1;

    if ((ent2 = bx_get_entry(blk, "subject", NULL)) &&
	bx_parse_entry(ent2, "s", &s1) == 1)
      msg->subject = s1;

    if ((ent2 = bx_get_entry(blk, "body", NULL)) &&
	bx_parse_entry(ent2, "s", &s1) == 1)
      msg->body = s1;

    SLIST_APPEND(mlr->msgs, msg);
  }

  mlr->changed = false;

  bx_destroy_parser(bx);
  bx_destroy_block(root);
  return (vmOK);
}


static vmReturn save_mail_file(Mailer *mlr) {
  FILE *fl;
  int num = 0;

  bxBlock *root, *blk;
  MailMsg *msg;

  SLIST_FOR(mlr->msgs, msg)
    if (!IS_SET(msg->status, mDeleted))
      num++;

  if (!num) {
    /*
     * If there is no messages to save, just try to remove the mail file
     * (if it exists).
     */
    if (remove(mlr->filename))
      if (errno != ENOENT) {
	log(logError, 0, "Coudn't unlink '%s': %s", mlr->filename, strerror(errno));
	return (vmError);
      }
    return (vmOK);
  }

  if ((fl = fopen(mlr->filename, "w")) == NULL) {
    log(logError, 0, "Couldn't open '%s' for writing: %s", mlr->filename, strerror(errno));
    return (vmError);
  }

  fprintf(fl, "# VitaliaMUD - Copyright (C) 2000-2001 - Juliano Ravasi Ferraz\n");
  fprintf(fl, "#\n");

  root = bx_new_block();

  SLIST_FOR(mlr->msgs, msg) {
    if (IS_SET(msg->status, mDeleted))
      continue;
    blk = bx_new_block();
    bx_ez_entry(blk, "time", "d", msg->time);
    bx_ez_entry(blk, "status", "d", msg->status);
    bx_ez_entry(blk, "from", "sd", msg->from_name, msg->from_id);
    if (msg->recipients)
      bx_ez_entry(blk, "to", "s", msg->recipients);
    if (msg->subject)
      bx_ez_entry(blk, "subject", "s", msg->subject);
    if (msg->body)
      bx_ez_entry(blk, "body", "s", msg->body);
    bx_ez_entry(root, "message", "b", blk);
  }

  bx_print(fl, root);
  bx_destroy_block(root);

  fclose(fl);
  return (vmOK);
}


static char *read_message(MailMsg *msg) {
  char *tmstr;
  vmString str;

  vmStrInit(&str);

  tmstr = ctime(&msg->time);
  tmstr[strlen(tmstr) - 1] = '\0';

  vmStrCat(&str, "&+C-&G=&Y>&+W Serviço de Correios de Vitália &+C&Y<&G=&C-&+n\r\n");
  sprintf(buf, "&g%10s:&n %s\r\n", "Data", tmstr);
  vmStrCat(&str, buf);
  sprintf(buf, "&g%10s:&n %s\r\n", "De", msg->from_name);
  vmStrCat(&str, buf);
  if (msg->recipients) {
    sprintf(buf, "&g%10s:&n %s\r\n", "Para", msg->recipients);
    vmStrCat(&str, buf);
  }
  if (msg->subject) {
    sprintf(buf, "&g%10s:&n %s\r\n", "Assunto", msg->subject);
    vmStrCat(&str, buf);
  }
  if (msg->body) {
    vmStrCat(&str, "\n");
    vmStrCat(&str, msg->body);
  }

  return (vmStrGet(&str));
}


void add_recipient_list(char *buffer, long to) {
  const char *name;
  char tmp[MAX_INPUT_LENGTH];

  if ((name = get_name_by_id(to)) == NULL)
    return;

  strcpy(tmp, name);
  middle_case(tmp);

  if (*buffer)
    strcat(buffer, ", ");

  strcat(buffer, tmp);
}


MailMsg *dup_message(MailMsg *msg) {
  MailMsg *newmsg;

  CREATE(newmsg, MailMsg, 1);
  INIT_SLIST_LINK(newmsg);
  newmsg->time = msg->time;
  newmsg->status = msg->status;
  newmsg->from_id = msg->from_id;
  newmsg->from_name = strdup(msg->from_name);
  if (msg->recipients)
    newmsg->recipients = strdup(msg->recipients);
  if (msg->subject)
    newmsg->subject = strdup(msg->subject);
  if (msg->body)
    newmsg->body = strdup(msg->body);

  return (newmsg);
}


static Mailer *load_mailer(long owner) {
  const char *owner_name;
  char filename[256];
  Mailer *mlr;

  if ((owner_name = get_name_by_id(owner)) == NULL)
    return (NULL);
  if (!get_filename(owner_name, filename, MAIL_FILE))
    return (NULL);

  CREATE(mlr, Mailer, 1);
  INIT_LIST_HEADER(mlr->msgs);
  mlr->filename = strdup(filename);
  mlr->owner = owner;
  mlr->state = mlrOff;
  load_mail_file(mlr);

  return (mlr);
}


Mailer *load_mailer_ch(Character *ch) {
  Descriptor *d;

  if ((d = ch->desc) == NULL)
    return (NULL);
  if (d->mailer)
    return (d->mailer);
  if (IS_NPC(ch))
    return (NULL);
  if ((d->mailer = load_mailer(GET_IDNUM(ch))) == NULL)
    return (NULL);

  d->mailer->desc = d;
  return (d->mailer);
}


void unload_mailer(Mailer *mlr) {
  MailMsg *msg, *msg1;

  if (mlr->changed)
    save_mail_file(mlr);

  SLIST_FOR_SECURE(mlr->msgs, msg, msg1)
    erase_message(msg, mlr);

  free(mlr->filename);

  if (mlr->newmsg.to)
    free(mlr->newmsg.to);
  if (mlr->newmsg.subject)
    free(mlr->newmsg.subject);

  if (mlr->desc)
    mlr->desc->mailer = NULL;

  free(mlr);
}


vmReturn erase_message(MailMsg *msg, Mailer *mlr) {
  if (msg->from_name)
    free(msg->from_name);
  if (msg->recipients)
    free(msg->recipients);
  if (msg->subject)
    free(msg->subject);
  if (msg->body)
    free(msg->body);

  if (mlr) {
    SLIST_REMOVE(mlr->msgs, msg);
    mlr->changed = true;
  }

  free(msg);
  return (vmOK);
}


vmReturn store_message(MailMsg *msg, long to) {
  Descriptor *d;
  Mailer *mlr;

  MailMsg *mm;
  int mbox_sz = 0;

  if (msg->body && strlen(msg->body) > MAX_MAIL_SIZE) {
    log(logError, 0, "Mail: Couldn't send message: it's too big.");
    erase_message(msg, NULL);
    return (vmErrTooBig);
  }

  SLIST_FOR(descriptor_list, d)
    if (d->mailer && d->mailer->owner == to)
      break;

  if (d)
    mlr = d->mailer;
  else
    if ((mlr = load_mailer(to)) == NULL) {
      log(logError, 0, "Mail: Couldn't load Mailer object for id %ld.", to);
      erase_message(msg, NULL);
      return (vmError);
    }

  SLIST_FOR(mlr->msgs, mm) {
    if (IS_SET(msg->status, mDeleted))
      continue;
    mbox_sz += (mm->subject ? strlen(mm->subject) : 0) +
      (mm->body ? strlen(mm->body) : 0) + MAIL_HEADER_SIZE;
  }
  mbox_sz += (msg->subject ? strlen(msg->subject) : 0) +
    (msg->body ? strlen(msg->body) : 0) + MAIL_HEADER_SIZE;

  if (mbox_sz > MAX_MAILFILE_SIZE) {
    log(logError, 0, "Couldn't store message on '%s': mailbox full.",
	mlr->filename);
    erase_message(msg, NULL);
    if (!d)
      unload_mailer(mlr);
    return vmErrTooBig;
  }

  msg->status |= mUnread;
  middle_case(msg->from_name);

  SLIST_APPEND(mlr->msgs, msg);
  mlr->changed = true;

  if (d) {
    if (d->editor == NULL)
      d_printf(d, "Você recebeu uma nova mensagem!\r\n");
  } else {
    unload_mailer(mlr);
  }

  return (vmOK);
}


int count_mail_messages(Mailer *mlr, bitvector16_t st) {
  MailMsg *msg;
  int r = 0;

  SLIST_FOR(mlr->msgs, msg)
    if ((msg->status & st) == st)
      r++;

  return (r);
}


int extract_mail(Character *ch) {
  Descriptor *d;
  MailMsg *msg, *msg1;
  Object *obj;
  int count = 0;

  if ((d = ch->desc) == NULL)
    return (0);
  if (IS_NPC(ch))
    return (0);

  if (load_mailer_ch(ch) == NULL)
    return (0);

  SLIST_FOR_SECURE_REVERSE(d->mailer->msgs, msg, msg1) {
    obj = create_object(NULL);		/* no prototype */
    GET_OBJ_KEYWORD(obj) = strdup("carta");
    GET_OBJ_NAME(obj) = strdup("&ruma carta&n");
    GET_OBJ_ROOM_DESCR(obj) = strdup("Alguém deixou uma carta aqui.");

    GET_OBJ_TYPE(obj) = ITEM_NOTE;
    OBJ_WEAR(obj) = ITEM_WEAR_TAKE | ITEM_WEAR_HOLD;
    GET_OBJ_WEIGHT(obj) = 1;
    GET_OBJ_COST(obj) = 30;
    GET_OBJ_ACT_DESCR(obj) = read_message(msg);

    obj_to_char(obj, ch);
    erase_message(msg, d->mailer);
    count++;
  }

  unload_mailer(d->mailer);
  return (count);
}


/*
 * Functions for the new Mailer interface.
 */
static void list_messages(Descriptor *d) {
  static const char *header = "&WNum. St. Remetente    . Data/Hora    .. Assunto&n\r\n";

  char defclr;
  int n = 0, sn = 0, un = 0;
  int mbox_sz = 0;
  MailMsg *msg;
  vmString str;

  vmStrInit(&str);
  SLIST_FOR(d->mailer->msgs, msg) {
    n++;
    if (IS_SET(msg->status, mDeleted))
      continue;
    defclr = IS_SET(msg->status, mUnread) ? 'g' : 'w';
    strftime(buf1, 64, "%b %d %H:%M", localtime(&msg->time));
    sprintf(buf, "&c%3d&n&-%c. [%s&n&-%c] %-12s : %s :: %s&+n\r\n",
	    n, defclr, IS_SET(msg->status, mUnread) ? "&G*" : " ", defclr,
	    msg->from_name, buf1, msg->subject ? msg->subject : "(sem assunto)");
    mbox_sz += (msg->subject ? strlen(msg->subject) : 0) +
      (msg->body ? strlen(msg->body) : 0) + MAIL_HEADER_SIZE;

    sn++;
    un += (IS_SET(msg->status, mUnread) && 1);
    vmStrCat(&str, buf);
  }

  if (sn) {
    sprintf(buf, "\nTotal: %3d %s, %3d %s.\r\n",
	    sn, PLURAL(sn, "mensagem", "mensagens"),
	    un, PLURAL(un, "não lida", "não lidas"));
    vmStrCat(&str, buf);

    sprintf(buf, "       %5d bytes usados, ", mbox_sz);
    if (mbox_sz > MAX_MAILFILE_SIZE)
      strcat(buf, "espaço disponível excedido.\r\n");
    else
      sprintf(END_OF(buf), "%5d bytes livres.\r\n",
	      MAX_MAILFILE_SIZE - mbox_sz);
    vmStrCat(&str, buf);

    new_page_string(d, vmStrGet(&str), ps_dynamic, header);
  } else {
    d_printf(d, "Nenhuma mensagem.\r\n");
    vmStrFree(&str);
  }
}

static void display_message(Descriptor *d, MailMsg *msg) {
  char *txt;

  txt = read_message(msg);

  if (d->mailer && IS_SET(msg->status, mUnread)) {
    REMOVE_BIT(msg->status, mUnread);
    d->mailer->changed = true;
  }

  page_string(d, txt, ps_dynamic);
}


struct mailer_command {
  const char *name;			/* Command name			 */
  mlrcmd *func;				/* Function to call		 */
};

static const struct mailer_command commands[] = {
  { "quit",	mlr_quit },
  { "help",	mlr_help },
  { "list",	mlr_list },
  { "read",	mlr_read },
  { "mail",	mlr_mail },
  { "reply",	mlr_reply },
  { "forward",	mlr_forward },
  { "delete",	mlr_delete },
  { "clear",	mlr_clear },
  { "digest",	mlr_digest },
  { NULL, NULL }
};

static void mlr_quit(Descriptor *d, char *line) {
  unload_mailer(d->mailer);

  if (d->cached) {
    page_string(d, d->cached, ps_dynamic);
    REMOVE_BIT(DSC_FLAGS(d), DSC_CACHEFULL);
    d->cached = NULL;
  }
}

static void mlr_help(Descriptor *d, char *line) {
  if (*line) {
    strcpy(buf, "mailer ");
    strcat(buf, line);
  } else
    strcpy(buf, "mailer menu");

  CALL_COMMAND(d->character, cmd_help, buf);
}

static void mlr_list(Descriptor *d, char *line) {
  list_messages(d);
}

static void mlr_read(Descriptor *d, char *line) {
  int msgn;
  MailMsg *msg;

  one_argument(line, arg);
  if (!*arg || !is_number(arg))
    d_printf(d, "Forneça o número da mensagem que você deseja ler.\r\n");
  else if ((msgn = atoi(arg)) <= 0)
    d_printf(d, "Número inválido.\r\n");
  else {
    SLIST_FOR(d->mailer->msgs, msg)
      if (--msgn <= 0)
	break;
    if (msg && !IS_SET(msg->status, mDeleted))
      display_message(d, msg);
    else
      d_printf(d, "Mensagem inexistente.\r\n");
  }
}

static void mlr_mail(Descriptor *d, char *line) {
  PlayerStore chdata;
  gold_t cost = 0;
  long rcpts[MAX_RCPTS+1];
  int i, num_rcpts = 0;

  if (GET_LEVEL(d->character) < mud.level.mail) {
    d_printf(d, "Você precisa alcançar o nível %d para poder enviar mensagens.\r\n", mud.level.mail);
    return;
  }

  while (num_rcpts < MAX_RCPTS) {
    line = one_argument(line, arg);
    if (!*arg)
      break;

    if (load_char(arg, &chdata) < 0 ||
	IS_SET(chdata.flags, PLR_DELETED | PLR_FROZEN)) {
      d_printf(d, "Não conheço nenhum '%s'.\r\n", arg);
      return;
    }

    if (GET_LEVEL(d->character) < LVL_DEMIGOD) {
      if (chdata.level >= LVL_DEMIGOD)
	cost += STAMP_PRICE_WIZ;
      else
	cost += STAMP_PRICE;
    }

    rcpts[num_rcpts++] = chdata.idnum;
    rcpts[num_rcpts] = -1;
  }

  if (!num_rcpts) {
    d_printf(d, "Enviar mensagem para quem?\r\n");
    return;
  }

  if (cost) {
    if (GET_GOLD(d->character) < cost) {
      d_printf(d, "São %lu moedas, mas você não pode pagar.\r\n", cost);
      return;
    } else {
      d_printf(d, "São %lu moedas.\r\n", cost);
      GET_GOLD(d->character) -= cost;
    }
  }

  CREATE(d->mailer->newmsg.to, long, num_rcpts+1);
  for (i = 0; i <= num_rcpts; i++)
    d->mailer->newmsg.to[i] = rcpts[i];
  d->mailer->newmsg.subject = NULL;
  d->mailer->state = mlrSubject;
}

static void mlr_reply(Descriptor *d, char *line) {
  static const char *you_wrote_msg = "Você escreveu:\r\n";

  PlayerStore chdata;
  char **cptr = NULL;
  gold_t cost = 0;
  int msgn;
  MailMsg *msg;
  Editor *ed;

  if (GET_LEVEL(d->character) < mud.level.mail) {
    d_printf(d, "Você precisa alcançar o nível %d para poder enviar mensagens.\r\n", mud.level.mail);
    return;
  }

  one_argument(line, arg);
  if (!*arg || !is_number(arg))
    d_printf(d, "Forneça o número da mensagem que você deseja responder.\r\n");
  else if ((msgn = atoi(arg)) <= 0)
    d_printf(d, "Número inválido.\r\n");
  else {
    SLIST_FOR(d->mailer->msgs, msg)
      if (--msgn <= 0)
	break;
    if (msg && !IS_SET(msg->status, mDeleted)) {
      if (load_char_by_id(msg->from_id, &chdata) < 0 ||
	  IS_SET(chdata.flags, PLR_DELETED | PLR_FROZEN)) {
	d_printf(d, "O remetente dessa mensagem não está mais registrado aqui.\r\n");
	return;
      }

      if (GET_LEVEL(d->character) < LVL_DEMIGOD) {
	if (chdata.level >= LVL_DEMIGOD)
	  cost += STAMP_PRICE_WIZ;
	else
	  cost += STAMP_PRICE;
      }

      if (cost) {
	if (GET_GOLD(d->character) < cost) {
	  d_printf(d, "São %lu moedas, mas você não pode pagar.\r\n", cost);
	  return;
	} else {
	  d_printf(d, "São %lu moedas.\r\n", cost);
	  GET_GOLD(d->character) -= cost;
	}
      }

      CREATE(d->mailer->newmsg.to, long, 2);
      d->mailer->newmsg.to[0] = msg->from_id;
      d->mailer->newmsg.to[1] = -1;

      if (msg->subject) {
	if (!strncasecmp(msg->subject, "Re:", 3))
	  d->mailer->newmsg.subject = strdup(msg->subject);
	else {
	  strcpy(buf, "Re: ");
	  strcat(buf, msg->subject);
	  d->mailer->newmsg.subject = strdup(buf);
	}
	d_printf(d, "&gAssunto:&n %s\r\n", d->mailer->newmsg.subject);
      }

      if (msg->body) {
	const char *sb, *sc;
	vmString str;

	vmStrInit(&str);
	vmStrCpy(&str, you_wrote_msg);

	for (sc = sb = msg->body; *sb; sb = sc) {
	  while (*sc && *sc != '\n')
	    sc++;
	  strncpy(buf1, sb, (++sc) - sb);
	  buf1[sc-sb] = '\0';
	  if (*buf1 == '>' || *buf1 == '\r' || !strcmp(buf1, you_wrote_msg))
	    continue;
	  sprintf(buf, "> %s", buf1);
	  vmStrCat(&str, buf);
	}
	vmStrCat(&str, "\r\n");

	CREATE(cptr, char *, 1);
	*cptr = vmStrGet(&str);
      }

      d->mailer->state = mlrBody;

      ed = create_editor(cptr, MAX_MAIL_SIZE);
      set_editor_cb(ed, mailer_editor_cb, NULL);
      editor_start(d, ed);
    } else
      d_printf(d, "Mensagem inexistente.\r\n");
  }
}

static void mlr_forward(Descriptor *d, char *line) {
  PlayerStore chdata;
  char **cptr = NULL;
  gold_t cost = 0;
  int msgn;
  MailMsg *msg;
  Editor *ed;
  long rcpts[MAX_RCPTS+1];
  int i, num_rcpts = 0;

  if (GET_LEVEL(d->character) < mud.level.mail) {
    d_printf(d, "Você precisa alcançar o nível %d para poder enviar mensagens.\r\n", mud.level.mail);
    return;
  }

  line = one_argument(line, arg);
  if (!*arg || !is_number(arg))
    d_printf(d, "Forneça o número da mensagem que você deseja encaminhar.\r\n");
  else if ((msgn = atoi(arg)) <= 0)
    d_printf(d, "Número inválido.\r\n");
  else {
    SLIST_FOR(d->mailer->msgs, msg)
      if (--msgn <= 0)
	break;

    if (!msg || IS_SET(msg->status, mDeleted)) {
      d_printf(d, "Mensagem inexistente.\r\n");
      return;
    }

    while (num_rcpts < MAX_RCPTS) {
      line = one_argument(line, arg);
      if (!*arg)
	break;

      if (load_char(arg, &chdata) < 0 ||
	  IS_SET(chdata.flags, PLR_DELETED | PLR_FROZEN)) {
	d_printf(d, "Não conheço nenhum '%s'.\r\n", arg);
	return;
      }

      if (GET_LEVEL(d->character) < LVL_DEMIGOD) {
	if (chdata.level >= LVL_DEMIGOD)
	  cost += STAMP_PRICE_WIZ;
	else
	  cost += STAMP_PRICE;
      }

      rcpts[num_rcpts++] = chdata.idnum;
      rcpts[num_rcpts] = -1;
    }

    if (!num_rcpts) {
      d_printf(d, "Enviar mensagem para quem?\r\n");
      return;
    }

    if (cost) {
      if (GET_GOLD(d->character) < cost) {
	d_printf(d, "São %lu moedas, mas você não pode pagar.\r\n", cost);
	return;
      } else {
	d_printf(d, "São %lu moedas.\r\n", cost);
	GET_GOLD(d->character) -= cost;
      }
    }

    CREATE(d->mailer->newmsg.to, long, num_rcpts+1);
    for (i = 0; i <= num_rcpts; i++)
      d->mailer->newmsg.to[i] = rcpts[i];

    if (msg->subject) {
      if (!strncasecmp(msg->subject, "Fwd:", 4))
	d->mailer->newmsg.subject = strdup(msg->subject);
      else {
	strcpy(buf, "Fwd: ");
	strcat(buf, msg->subject);
	d->mailer->newmsg.subject = strdup(buf);
      }
      d_printf(d, "&gAssunto:&n %s\r\n", d->mailer->newmsg.subject);
    }

    CREATE(cptr, char *, 1);
    *cptr = NULL;

    if (msg->body) {
      const char *sb, *sc;
      vmString str;

      vmStrInit(&str);
      sprintf(buf, "%s escreveu:\r\n", msg->from_name);
      vmStrCpy(&str, buf);

      for (sc = sb = msg->body; *sb; sb = sc) {
	while (*sc && *sc != '\n')
	  sc++;
	strncpy(buf1, sb, (++sc) - sb);
	buf1[sc-sb] = '\0';
	sprintf(buf, "|%s", buf1);
	vmStrCat(&str, buf);
      }
      vmStrCat(&str, "\r\n");

      *cptr = vmStrGet(&str);
    }

    d->mailer->state = mlrBody;

    ed = create_editor(cptr, MAX_MAIL_SIZE);
    set_editor_cb(ed, mailer_editor_cb, NULL);
    editor_start(d, ed);
  }
}

static void mlr_delete(Descriptor *d, char *line) {
  int msgn;
  MailMsg *msg;

  one_argument(line, arg);
  if (!*arg || !is_number(arg))
    d_printf(d, "Forneça o número da mensagem que você deseja ler.\r\n");
  else if ((msgn = atoi(arg)) <= 0)
    d_printf(d, "Número inválido.\r\n");
  else {
    SLIST_FOR(d->mailer->msgs, msg)
      if (--msgn <= 0)
	break;
    if (msg && !IS_SET(msg->status, mDeleted)) {
      SET_BIT(msg->status, mDeleted);
      d->mailer->changed = true;
      d_printf(d, "Mensagem apagada.\r\n");
    } else
      d_printf(d, "Mensagem inexistente.\r\n");
  }
}

static void mlr_clear(Descriptor *d, char *line) {
  MailMsg *msg;

  d->mailer->changed = true;
  SLIST_FOR(d->mailer->msgs, msg)
    SET_BIT(msg->status, mDeleted);

  d_printf(d, "Todas as mensagens foram apagadas.\r\n");
}

static void mlr_digest(Descriptor *d, char *line) {
  const char *msg_subject = "Seus MudMails";

  vmString str;
  MailMsg *msg;
  MIMEPart *message;
  char *mpt;
  int num = 0;

  if (!EMAIL(d->character) || !*EMAIL(d->character)) {
    d_printf(d, "Para usar este comando, você deve cadastrar seu e-mail no MUD.\r\n");
    return;
  }

  SLIST_FOR(d->mailer->msgs, msg)
    if (!IS_SET(msg->status, mDeleted))
      num++;

  if (!num) {
    d_printf(d, "Não há nenhuma mensagem.\r\n");
    return;
  }

  vmStrInit(&str);
  SLIST_FOR(d->mailer->msgs, msg) {
    if (IS_SET(msg->status, mDeleted))
      continue;
    mpt = read_message(msg);
    ColorProcess(mpt, strlen(mpt) + 1, clrOff, 0);
    vmStrCat(&str, mpt);
    vmStrCat(&str, "\r\n\r\n");
    free(mpt);
  }
  vmStrCat(&str, "--\r\n");
  sprintf(buf, "%s (telnet://%s:%d)\r\n", mud.name, mud.host, mud.dflt_port->port);
  vmStrCat(&str, buf);

  mpt = vmStrGet(&str);

  message = create_mime();
  sprintf(buf1, "%s <%s>", GET_NAME(d->character), EMAIL(d->character));
  mime_set_header(message, "MIME-Version", "1.0", NULL);
  mime_set_header(message, "Subject", msg_subject, NULL);
  mime_set_header(message, "To", buf1, NULL);
  mime_set_header(message, "Content-Type", "text/plain", "charset=\"iso-8859-1\"", NULL);
  mime_add_data(message, MM_Enc_8bit, mpt, strlen(mpt));
  free(mpt);

  mpt = mime_output(message);
  EMail_Queue(mpt, EMAIL(d->character));
  free(mpt);

  d_printf(d, "Uma mensagem de e-mail foi enviada para %s com seus MudMails.\r\n", EMAIL(d->character));
}

void mailerStart(Descriptor *d) {
  if (d->mailer)
    return;
  if (!d->character)
    return;

  d->mailer = load_mailer_ch(d->character);
  d->mailer->state = mlrMenu;
  list_messages(d);
}

void mailerInput(Descriptor *d, char *line) {
  char *argument, **cptr;
  int length, cmd;
  Editor *ed;

  switch (d->mailer->state) {
    case mlrOff:
      log(logError, 0, "mailerInput received input for a non-interface Mailer object.");
      log(logError, 0, "mailerInput: d: %s, line: %s", d->character ? GET_NAME(d->character) : "(null)", line);
      unload_mailer(d->mailer);
      break;

    case mlrMenu:
      skip_spaces(&line);

      if (!*line)
	return;

      argument = any_one_arg(line, arg);
      skip_spaces(&argument);

      for (length = strlen(arg), cmd = 0; commands[cmd].name; cmd++)
	if (!strncmp(commands[cmd].name, arg, length))
	  break;

      if (commands[cmd].name == NULL)
	d_printf(d, "Comando inválido. Use HELP para ver uma lista de comandos.\r\n");
      else if (commands[cmd].func == NULL)
	d_printf(d, "Esse comando ainda não foi implementado.\r\n");
      else
	((*commands[cmd].func) (d, argument));
      break;

    case mlrSubject:
      skip_spaces(&line);

      if (*line) {
	line[MAX_SUBJECT_LENGTH] = '\0';

	d->mailer->newmsg.subject = strdup(line);
      }

      d->mailer->state = mlrBody;

      CREATE(cptr, char *, 1);
      *cptr = NULL;

      ed = create_editor(cptr, MAX_MAIL_SIZE);
      set_editor_cb(ed, mailer_editor_cb, NULL);
      editor_start(d, ed);
      break;

    case mlrBody:
      /* Called from finish_mailer() */
      if (line) {
	int i, r, success = 0;
	MailMsg *msg, *msg1;

	CREATE(msg, MailMsg, 1);
	INIT_SLIST_LINK(msg);

	msg->time = time(0);
	msg->from_name = strdup(GET_NAME(d->character));
	msg->from_id = GET_IDNUM(d->character);
	msg->subject = d->mailer->newmsg.subject;
	msg->body = *d->editor->str;
	*d->editor->str = NULL;

	buf[0] = '\0';
	for (i = 0; d->mailer->newmsg.to[i] >= 0; i++)
	  add_recipient_list(buf, d->mailer->newmsg.to[i]);
	msg->recipients = strdup(buf);

	for (i = 0; d->mailer->newmsg.to[i] >= 0; i++) {
	  msg1 = dup_message(msg);
	  if (SUCCESS((r = store_message(msg1, d->mailer->newmsg.to[i]))))
	    success++;
	  else {
	    const char *dest = get_name_by_id(d->mailer->newmsg.to[i]);
	    if (!dest)
	      dest = "(desconhecido)";
	    d_printf(d, "Erro ao enviar a mensagem para %s.\r\n", dest);
	  }
	}
	erase_message(msg, NULL);

	d_printf(d, "Mensagem enviada com sucesso para %d %s.\r\n",
		 success, PLURAL(success, "pessoa", "pessoas"));
      } else {
	if (d->mailer->newmsg.subject)
	  free(d->mailer->newmsg.subject);
	d_printf(d, "Envio abortado.\r\n");
      }
      free(d->mailer->newmsg.to);
      d->mailer->newmsg.to = NULL;
      d->mailer->newmsg.subject = NULL;
      d->mailer->state = mlrMenu;
      break;
  }
}


void mailerPrompt(Descriptor *d, char *buffer) {
  switch (d->mailer->state) {
    case mlrOff:
      log(logError, 0, "mailerPrompt received input for a non-interface Mailer object.");
      log(logError, 0, "mailerPrompt: descriptor: %s", d->character ? GET_NAME(d->character) : "(null)");
      unload_mailer(d->mailer);
      strcpy(buffer, "ERRO! Por favor, reporte!> ");
      break;
    case mlrMenu:
      strcpy(buffer, "&gMailer&W>&n ");
      break;
    case mlrSubject:
      strcpy(buffer, "&gAssunto:&n ");
      break;
    default:
      strcpy(buffer, "&R?&W>&n ");
      break;
  }
}


ACMD(do_mailer) {
  if (!ch->desc || IS_NPC(ch))
    return;

  mailerStart(ch->desc);
}


/* XXX: Compatibility */
/* XXX: Where is the asteroid to kill this dinossaur? */
void Mail_store(long to, long from, const char *txt) {
  MailMsg *msg;
  const char *from_name;
  int r;

  if (from < 0 || to < 0) {
    log(logError, 0, "Mail: can't send mail (from: %ld, to: %ld)", from, to);
    return;
  }

  if (!txt || !*txt) {
    log(logError, 0, "Mail: can't send mail (null msg pointer)");
    return;
  }

  if ((from_name = get_name_by_id(from)) == NULL) {
    log(logError, 0, "Mail: can't find mail source (id: %ld)", from);
    return;
  }

  CREATE(msg, MailMsg, 1);
  INIT_SLIST_LINK(msg);

  msg->time = time(0);
  msg->from_name = strdup(from_name);
  msg->from_id = from;
  msg->body = strdup(txt);

  buf[0] = '\0';
  add_recipient_list(buf, to);
  msg->recipients = strdup(buf);

  r = store_message(msg, to);
}


/*
 * Postmaster spec proc.
 */
static void pm_send_mail(Character *ch, Character *mailman, char *arg) {
  idnum_t recipient, *mail_to;
  char buf[MAX_INPUT_LENGTH];
  Editor *ed;

  if (GET_LEVEL(ch) < mud.level.mail) {
    sprintf(buf, "$n lhe diz, 'Sinto muito. Você precisa estar no nível %d para poder enviar correspondências!'",
	    mud.level.mail);
    act(buf, FALSE, mailman, 0, ch, TO_VICT);
    return;
  }
  one_argument(arg, buf);

  if (!*buf) {			/* you'll get no argument from me! */
    act("$n lhe diz, 'Você precisa especificar um endereço!'",
	FALSE, mailman, 0, ch, TO_VICT);
    return;
  }
  if ((GET_GOLD(ch) < STAMP_PRICE) && (GET_LEVEL(ch) < LVL_DEMIGOD) ) {
    sprintf(buf, "$n lhe diz, 'Um selo custa %d moedas.'\r\n"
	    "$n lhe diz, '...que eu vejo que você não pode pagar.'", STAMP_PRICE);
    act(buf, FALSE, mailman, 0, ch, TO_VICT);
    return;
  }
  if ((recipient = get_id_by_name(buf)) < 0) {
    act("$n lhe diz, 'Ninguém com este nome está registrado aqui!'",
	FALSE, mailman, 0, ch, TO_VICT);
    return;
  }
  act("$n começa a escrever uma carta.", TRUE, ch, 0, 0, TO_ROOM);

  if (GET_LEVEL(ch) < LVL_DEMIGOD) {
    sprintf(buf, "$n lhe diz, 'Eu ficarei com %d moedas pelo selo.'",
	    STAMP_PRICE);
    GET_GOLD(ch) -= STAMP_PRICE;
  } else {
    strcpy(buf, "$n lhe diz, 'Você é um cliente especial, não cobrarei de você.'");
  }

  act(buf, FALSE, mailman, 0, ch, TO_VICT);

  /* Start writing! */
  CREATE(mail_to, idnum_t, 1);
  *mail_to = recipient;

  ed = create_editor(NULL, MAX_MAIL_SIZE);
  set_editor_cb(ed, oldmail_editor_cb, mail_to);
  editor_start(DESC(ch), ed);
}


static void pm_check_mail(Character *ch, Character *mailman) {
  Mailer *mlr;
  int n1 = 0, n2 = 0;

  if (ch->desc && (mlr = load_mailer_ch(ch))) {
    n1 = count_mail_messages(mlr, 0);
    n2 = count_mail_messages(mlr, mUnread);
    unload_mailer(mlr);
  }

  if (n1 == 0)
    act("$n lhe diz, 'Sinto muito, Você não tem nenhuma carta.'", FALSE, mailman, 0, ch, TO_VICT);
  else if (n2 != n1) {
    sprintf(buf, "$n lhe diz, 'Você tem %d carta%s, %d sem ler.'", n1, n1 != 1 ? "s" : "", n2);
    act(buf, FALSE, mailman, 0, ch, TO_VICT);
  } else {
    sprintf(buf, "$n lhe diz, 'Você tem %d carta%s a receber.'", n1, n1 != 1 ? "s" : "");
    act(buf, FALSE, mailman, 0, ch, TO_VICT);
  }
}


static void pm_receive_mail(Character *ch, Character *mailman) {
  int r;

  if ((r = extract_mail(ch))) {
    sprintf(buf, "$n lhe entrega %d carta%s.", r, r != 1 ? "s" : "");
    act(buf, FALSE, mailman, 0, ch, TO_VICT);
  } else
    act("$n lhe diz, 'Sinto muito, Você não tem nenhuma carta.'", FALSE, mailman, 0, ch, TO_VICT);
}


SPECIAL(postmaster) {
  Command *cmd = va_arg(ap, Command *);
  char *argument = va_arg(ap, char *);

  if (!DESC(ch) || IS_NPC(ch))
    return (0);			/* so mobs don't get caught here */

  if (cmd == &cmd_mail) {
    pm_send_mail(ch, (Character *) me, argument);
    return (1);
  } else if (cmd == &cmd_check) {
    pm_check_mail(ch, (Character *) me);
    return (1);
  } else if (cmd == &cmd_receive) {
    pm_receive_mail(ch, (Character *) me);
    return (1);
  } else
    return (0);
}
