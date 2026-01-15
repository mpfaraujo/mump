/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: boards.c
 *  Usage: Handling of bulletin boards
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"

#include "descriptor.h"
#include "player.h"
#include "object.h"
#include "room.h"
#include "db.h"
#include "constants.h"
#include "interpreter.h"
#include "special.h"
#include "handler.h"
#include "color.h"
#include "editor.h"
#include "clan.h"
#include "boards.h"

#define NEWEST_AT_TOP 0
#define MAX_MESSAGES 75


/* Structures _______________________________________________________________ */
struct board_edit_data {
  Board *board;
  BoardMsg *message;
};


/* Local global variables ___________________________________________________ */
LIST_HEADER(Board) boards;


/* Local function prototypes ________________________________________________ */
static Board *find_board(Object *);
static int load_board_msgs(Board *board);
static int Board_write_message(Character *, Object *, Board *, char *);
static int Board_show_board(Character *, Object *, Board *, char *);
static int Board_display_msg(Character *, Object *, Board *, char *);
static int Board_remove_msg(Character *, Object *, Board *, char *);
static editor_callback_func board_editor_cb;
specproc_func gen_board;


/* External _________________________________________________________________ */
extern Command cmd_write, cmd_read, cmd_examine, cmd_remove, cmd_look;


/* Functions ________________________________________________________________ */
static Board *find_board(Object *obj)
{
  Board *board;

  SLIST_FOR(boards, board)
    if (board->obj == GET_OBJ_PROTO(obj))
      return (board);

  return (NULL);
}


int init_boards(void)
{
  INIT_LIST_HEADER(boards);
  register_special("board", spAuto | spObject | spCmdDrv, gen_board);

  return (load_boards());
}


int load_boards(void)
{
  const char *indexfn = DIR_BOARD FILE_INDEX;
  Board *board;
  bxParser *bx;
  bxBlock *root, *blk;
  bxEntry *ent1, *ent2;
  SpecProc *board_special;
  ObjProto *obj;
  obj_vnum vnum;
  int v1, clan, read_lvl, write_lvl, remove_lvl;

  bx = bx_init_parser();
  bx_set_error_function(bx, bxlog);

  v1 = bx_parse_file(bx, indexfn);

  if (v1 != BX_OK) {
    if (v1 != BX_ERRNO || errno != ENOENT)
      log(logError, 0, "Unable to read board definition due to bx_parse_file() errors.");
    bx_destroy_parser(bx);
    return (FALSE);
  }

  if ((board_special = find_special("board", spAuto | spObject)) == NULL)
    log(logWarn, 0, "Board special not loaded!");

  root = bx_get_root_block(bx);
  ent1 = NULL;
  while ((ent1 = bx_get_entry(root, "board", ent1))) {
    if (bx_parse_entry(ent1, "ib*", &v1, &blk) < 2) {
      log(logError, 0, "Invalid 'board' entry on %s", indexfn);
      continue;
    }

    vnum = (obj_vnum) v1;

    if (!(obj = get_obj_by_vnum(vnum))) {
      log(logError, 0, "Obj #%d does not exist! Disabling board.", vnum);
      continue;
    } else if (obj->data.type != ITEM_TRASH) {
      log(logError, 0, "Obj #%d needs type of ITEM_TRASH (%d) to be initialized as a board! Disabling board.",
	  vnum, ITEM_TRASH);
      continue;
    }

    if ((ent2 = bx_get_entry(blk, "clan", NULL))) {
      if (bx_parse_entry(ent2, "i", &clan) < 1) {
	log(logError, 0, "Invalid 'clan' entry for board #%d on %s.",
	    vnum, indexfn);
	continue;
      }
    } else
      clan = 0;		/* no clan entry found, it is a public board */

    if ((ent2 = bx_get_entry(blk, "read-level", NULL)) == NULL ||
	bx_parse_entry(ent2, "i", &read_lvl) < 1) {
      log(logError, 0, "Invalid or unexistent 'read-level' entry for board #%d on %s.",
	  vnum, indexfn);
      continue;
    }

    if ((ent2 = bx_get_entry(blk, "write-level", NULL)) == NULL ||
	bx_parse_entry(ent2, "i", &write_lvl) < 1) {
      log(logError, 0, "Invalid or unexistent 'write-level' entry for board #%d on %s.",
	  vnum, indexfn);
      continue;
    }

    if ((ent2 = bx_get_entry(blk, "remove-level", NULL)) == NULL ||
	bx_parse_entry(ent2, "i", &remove_lvl) < 1) {
      log(logError, 0, "Invalid or unexistent 'remove-level' entry for board #%d on %s.",
	  vnum, indexfn);
      continue;
    }

    raw_assign_obj_special(obj, board_special);
    CREATE(board, Board, 1);
    INIT_SLIST_LINK(board);
    INIT_LIST_HEADER(board->msgs);
    board->obj = obj;
    board->clan = clan;
    board->read_lvl = read_lvl;
    board->write_lvl = write_lvl;
    board->remove_lvl = remove_lvl;
    SLIST_APPEND(boards, board);
    load_board_msgs(board);
  }

  bx_destroy_parser(bx);
  bx_destroy_block(root);
  return (TRUE);
}


static int load_board_msgs(Board *board)
{
  char boardfn[256];
  BoardMsg *msg;
  bxParser *bx;
  bxBlock *root, *blk;
  bxEntry *ent1 = NULL, *ent2;
  obj_vnum vnum;
  int v1;
  char *s1;

  vnum = board->obj->vnum;
  sprintf(boardfn, "%s%d.%s", DIR_BOARD, vnum, SUF_BOARD);

  bx = bx_init_parser();
  bx_set_error_function(bx, bxlog);

  v1 = bx_parse_file(bx, boardfn);

  if (v1 != BX_OK) {
    if (v1 != BX_ERRNO || errno != ENOENT)
      log(logError, 0, "Unable to read board messages due to bx_parse_file() errors.");
    bx_destroy_parser(bx);
    return (FALSE);
  }

  root = bx_get_root_block(bx);
  while ((ent1 = bx_get_entry(root, "message", ent1))) {
    if (bx_parse_entry(ent1, "b*", &blk) < 1) {
      log(logError, 0, "Invalid 'message' entry for board #%d on %s",
	  vnum, boardfn);
      continue;
    }

    CREATE(msg, BoardMsg, 1);
    INIT_SLIST_LINK(msg);
    msg->type = 0;
    msg->author = 0;
    msg->author_name = NULL;
    msg->level = 0;
    msg->time = time(0);
    msg->subject = NULL;
    msg->body = NULL;

    if ((ent2 = bx_get_entry(blk, "type", NULL)) &&
	bx_parse_entry(ent2, "c*", &s1) == 1) {
      if (!strcasecmp(s1, "notice"))
	msg->type = 1;
    }

    if (!(ent2 = bx_get_entry(blk, "author", NULL)) ||
	bx_parse_entry(ent2, "is", &v1, &s1) < 2) {
      log(logError, 0, "Invalid or unexistent 'author' entry for message of board #%d on %s.", vnum, boardfn);
    } else {
      msg->author = v1;
      msg->author_name = s1;
    }

    if ((ent2 = bx_get_entry(blk, "level", NULL))) {
      if (bx_parse_entry(ent2, "i", &v1) < 1)
	log(logError, 0, "Invalid 'level' entry for message of board #%d on %s.", vnum, boardfn);
      else
	msg->level = v1;
    }

    if ((ent2 = bx_get_entry(blk, "time", NULL))) {
      if (bx_parse_entry(ent2, "i", &v1) < 1)
	log(logError, 0, "Invalid 'time' entry for message of board #%d on %s.", vnum, boardfn);
      else
	msg->time = v1;
    }

    if ((ent2 = bx_get_entry(blk, "subject", NULL)) &&
	bx_parse_entry(ent2, "s", &msg->subject) < 1)
      log(logError, 0, "Invalid 'subject' entry for message of board #%d on %s.", vnum, boardfn);

    if ((ent2 = bx_get_entry(blk, "body", NULL)) &&
	bx_parse_entry(ent2, "s", &msg->body) < 1)
      log(logError, 0, "Invalid 'body' entry for message of board #%d on %s.", vnum, boardfn);

    SLIST_APPEND(board->msgs, msg);
  }

  bx_destroy_parser(bx);
  bx_destroy_block(root);
  return (TRUE);
}


int save_boards(void)
{
  const char *indexfn = DIR_BOARD FILE_INDEX;
  FILE *fl;
  Board *board;
  bxBlock *root, *blk;

  if (!(fl = fopen(indexfn, "w"))) {
    log(logFile | logError, 0, "Unable to write board definition file '%s': %s.",
	indexfn, strerror(errno));
    return (FALSE);
  }

  fprintf(fl, "# VitaliaMUD - Copyright (C) 2000-2001 - Juliano Ravasi Ferraz\n");
  fprintf(fl, "# Board definition file\n");
  fprintf(fl, "#\n");

  root = bx_new_block();

  SLIST_FOR(boards, board) {
    blk = bx_new_block();
    if (board->clan)
      bx_ez_entry(blk, "clan", "d", board->clan);
    bx_ez_entry(blk, "read-level", "d", board->read_lvl);
    bx_ez_entry(blk, "write-level", "d", board->write_lvl);
    bx_ez_entry(blk, "remove-level", "d", board->remove_lvl);
    bx_ez_entry(root, "board", "db", board->obj->vnum, blk);
    save_board_msgs(board);
  }

  bx_print(fl, root);
  bx_destroy_block(root);
  return (TRUE);
}


int save_board_msgs(Board *board)
{
  FILE *fl;
  char boardfn[256];
  BoardMsg *msg;
  bxBlock *root, *blk;

  sprintf(boardfn, "%s%d.%s", DIR_BOARD, board->obj->vnum, SUF_BOARD);

  if (!(fl = fopen(boardfn, "w"))) {
    log(logError, 0, "Unable to write board message file '%s': %s.",
	boardfn, strerror(errno));
    return (FALSE);
  }

  fprintf(fl, "# VitaliaMUD - Copyright (C) 2000-2001 - Juliano Ravasi Ferraz\n");
  fprintf(fl, "# Board messages file\n");
  fprintf(fl, "#\n");
  fprintf(fl, "# Board: #%d\n", board->obj->vnum);
  fprintf(fl, "#\n");

  root = bx_new_block();

  SLIST_FOR(board->msgs, msg) {
    blk = bx_new_block();
    if (msg->type)
      bx_ez_entry(blk, "type", "c", "notice");
    bx_ez_entry(blk, "author", "ds", msg->author, msg->author_name);
    bx_ez_entry(blk, "level", "d", msg->level);
    bx_ez_entry(blk, "time", "d", msg->time);
    bx_ez_entry(blk, "subject", "s", msg->subject);
    bx_ez_entry(blk, "body", "s", msg->body);
    bx_ez_entry(root, "message", "b", blk);
  }

  bx_print(fl, root);
  bx_destroy_block(root);

  fclose(fl);
  return (TRUE);
}


void destroy_boards(void)
{
  Board *board, *next_board;
  BoardMsg *msg, *next_msg;

  SLIST_FOR_SECURE(boards, board, next_board) {
    SLIST_FOR_SECURE(board->msgs, msg, next_msg) {
      if (msg->author_name)
	free(msg->author_name);
      if (msg->subject)
	free(msg->subject);
      if (msg->body)
	free(msg->body);
      SLIST_REMOVE(board->msgs, msg);
      free(msg);
    }

    SLIST_REMOVE(boards, board);
    free(board);
  }
}


SPECIAL(gen_board)
{
  Object *obj = me;
  Board *board;
  Command *cmd;
  char *argument;

  if (IS_NPC(ch) || ch->desc == NULL || SPEC_EVENT != spEvCommand)
    return (0);

  if ((board = find_board(obj)) == NULL) {
    log(logError, 0, "Degenerate board #%d", GET_OBJ_VNUM(obj));
    return (0);
  }

  cmd = va_arg(ap, Command *);
  argument = va_arg(ap, char *);

  if (cmd == &cmd_write)
    return (Board_write_message(ch, obj, board, argument));
  else if (cmd == &cmd_look || cmd == &cmd_examine)
    return (Board_show_board(ch, obj, board, argument));
  else if (cmd == &cmd_read)
    return (Board_display_msg(ch, obj, board, argument));
  else if (cmd == &cmd_remove)
    return (Board_remove_msg(ch, obj, board, argument));
  else
    return (0);
}


static int Board_write_message(Character * ch, Object *obj, Board *board,
			       char *argument)
{
  BoardMsg *msg;
  Editor *ed;
  struct board_edit_data *edit_data;
  int count = 0, type = 0;
  char *tmp;

  argument = one_argument(argument, arg);
  transl_name(arg);

  if (!*arg || !isname(arg, GET_OBJ_KEYWORD(obj)))
    return (0);

  if (PLR_FLAGGED(ch, PLR_NOSHOUT) && !HAS_HOLYPOWER(ch, LVL_GOD)) {
    ch_printf(ch, "Você não pode escrever neste quadro.\r\n");
    return (1);
  }

  if (board->clan) {
    if (!HAS_HOLYPOWER(ch, LVL_DEMIGOD)
	&& (GET_CLAN_NUM(ch) != board->clan
	    || GET_CLAN_RANK(ch) < board->write_lvl)) {
      ch_printf(ch, "Você não pode escrever neste quadro.\r\n");
      return (1);
    }
  } else {
    if (GET_LEVEL(ch) < board->write_lvl) {
      ch_printf(ch, "Você não pode escrever neste quadro.\r\n");
      return (1);
    }
  }

  tmp = one_argument(argument, arg);
  if (!strcasecmp("{aviso}", arg)) {
    if (board->clan) {
      if (!HAS_HOLYPOWER(ch, LVL_GOD)
	  && (GET_CLAN_NUM(ch) != board->clan
	      || GET_CLAN_RANK(ch) < board->remove_lvl)) {
	ch_printf(ch, "Você não pode escrever avisos neste quadro.\r\n");
	return (1);
      }
    } else {
      if (GET_LEVEL(ch) < board->remove_lvl) {
	ch_printf(ch, "Você não pode escrever avisos neste quadro.\r\n");
	return (1);
      }
    }
    argument = tmp;
    type = 1;
  }

  if (!type && GET_LEVEL(ch) < LVL_GOD) {
    SLIST_FOR(board->msgs, msg)
      ++count;

    if (count >= MAX_MESSAGES) {
      ch_printf(ch, "Sinto muito, o quadro está cheio.\r\n");
      return (1);
    }
  }

  skip_spaces(&argument);
  delete_doubledollar(argument);

  strcpy(arg, argument);
  if (GET_LEVEL(ch) < LVL_DEMIGOD)
    ColorProcess(arg, MAX_INPUT_LENGTH, clrOff, cpPreProc);

  arg[64] = '\0';	/* Truncate at 64 chars */

  if (!*arg) {
    ch_printf(ch, "Você deve fornecer uma linha de título!\r\n");
    return (1);
  }

  CREATE(msg, BoardMsg, 1);
  msg->type = type;
  msg->author = GET_IDNUM(ch);
  msg->author_name = strdup(GET_NAME(ch));

  if (board->clan) {
    if (board->clan == GET_CLAN_NUM(ch))
      msg->level = GET_CLAN_RANK(ch);
    else
      msg->level = -1;			// He/she is writing using god privs
  } else
    msg->level = GET_LEVEL(ch);

  msg->time = time(0);
  msg->subject = strdup(arg);

  act("$n começa a escrever uma mensagem.", TRUE, ch, 0, 0, TO_ROOM);

  CREATE(edit_data, struct board_edit_data, 1);
  edit_data->board = board;
  edit_data->message = msg;

  ed = create_editor(&msg->body, MAX_MESSAGE_LENGTH);
  set_editor_cb(ed, board_editor_cb, edit_data);
  editor_start(DESC(ch), ed);
  return (1);
}


static int board_editor_cb(Descriptor *d, int func, void *data) {
  struct board_edit_data *edit_data = data;

  if (func == EDITOR_SAVE) {
    SLIST_APPEND(edit_data->board->msgs, edit_data->message);
  } else {
    if (edit_data->message->author_name)
      free(edit_data->message->author_name);
    if (edit_data->message->subject)
      free(edit_data->message->subject);
    if (edit_data->message->body)
      free(edit_data->message->body);
    free(edit_data->message);
    d_printf(d, "Postagem abortada.\r\n");
  }

  save_board_msgs(edit_data->board);
  free(edit_data);
  return (0);
}


static int Board_show_board(Character *ch, Object *obj, Board *board,
			    char *argument)
{
  int count = 0, notices = 0, i = 0;
  BoardMsg *msg;
  vmString str;

  one_argument(argument, arg);
  transl_name(arg);

  if (!*arg || !isname(arg, GET_OBJ_KEYWORD(obj)))
    return (0);

  if (board->clan) {
    if (!HAS_HOLYPOWER(ch, LVL_DEMIGOD)
	&& (GET_CLAN_NUM(ch) != board->clan
	    || GET_CLAN_RANK(ch) < board->read_lvl)) {
      ch_printf(ch, "Você tenta, mas falha ao tentar entender as palavras aí escritas.\r\n");
      return (1);
    }
  } else {
    if (GET_LEVEL(ch) < board->read_lvl) {
      ch_printf(ch, "Você tenta, mas falha ao tentar entender as palavras aí escritas.\r\n");
      return (1);
    }
  }

  act("$n examina o quadro de mensagens.", TRUE, ch, 0, 0, TO_ROOM);

  vmStrInit(&str);
  vmStrCat(&str, "&+nEste é o quadro de mensagens.  Para uma mensagem, use &cREAD <número>&n.\r\n"
	 "Para obter mais informações sobre como usar o quadro, digite &cHELP QUADROS&n.\r\n");

  SLIST_FOR(board->msgs, msg) {
    if (msg->type)
      ++notices;
    else
      ++count;
  }

  if (count) {
    sprintf(buf, "Há &y%d&n %s no quadro:\r\n", count,
	    PLURAL(count, "mensagem", "mensagens"));
    vmStrCat(&str, buf);
    i = 0;

#if NEWEST_AT_TOP
    SLIST_FOR_REVERSE(board->msgs, msg)
#else
    SLIST_FOR(board->msgs, msg)
#endif
    {
      i++;
      if (msg->type)
	continue;
      strcpy(buf2, msg->subject);
      if (strlenr(buf2) > 47) {
	strcutr(buf2, 44);
	strcat(buf2, "&:&+n...");
      }

      strftime(buf1, 16, "%b %d", localtime(&msg->time));
      sprintf(buf, "&W%3d&n : %-6s : &B%-12s&n :: %s&:&+n\r\n",
	      i, buf1, msg->author_name, buf2);
      vmStrCat(&str, buf);
    }
  }

  if (notices) {
    vmStrCat(&str, "------------------------------------------------------------------------------\r\n");
    sprintf(buf, "&+WHá &Y%d&W %s:&+n\r\n", notices,
	    PLURAL(notices, "aviso importante", "avisos importantes"));
    vmStrCat(&str, buf);
    i = 0;

#if NEWEST_AT_TOP
    SLIST_FOR_REVERSE(board->msgs, msg)
#else
    SLIST_FOR(board->msgs, msg)
#endif
    {
      i++;
      if (!msg->type)
	continue;

      strcpy(buf2, msg->subject);
      if (strlenr(buf2) > 56) {
	strcutr(buf2, 53);
	strcat(buf2, "&:&+n...");
      }

      sprintf(buf, "&+W%3d&n : &Y%-12s&n :: &W%s&:&+n\r\n",
	      i, msg->author_name, buf2);
      vmStrCat(&str, buf);
    }
  }

  if (!count && !notices)
    vmStrCat(&str, "\nO quadro está vazio.\r\n");page_string(ch->desc, vmStrGet(&str), ps_dynamic);

  return (1);
}


static int Board_display_msg(Character *ch, Object *obj, Board *board,
			     char *argument)
{
  int n, i = 0;
  char *orig_argument = argument;
  BoardMsg *msg;
  vmString str;

  one_argument(argument, arg);
  transl_name(arg);

  if (!*arg)
    return (0);
  if (isname(arg, GET_OBJ_KEYWORD(obj)))
    return (Board_show_board(ch, obj, board, orig_argument));
  if (strchr(arg, '.') || !isdigit(*arg) || (n = atoi(arg)) == 0)
    return (0);

  if (board->clan) {
    if (!HAS_HOLYPOWER(ch, LVL_DEMIGOD)
	&& (GET_CLAN_NUM(ch) != board->clan
	    || GET_CLAN_RANK(ch) < board->read_lvl)) {
      ch_printf(ch, "Você tenta, mas falha ao tentar entender as palavras aí escritas.\r\n");
      return (1);
    }
  } else {
    if (GET_LEVEL(ch) < board->read_lvl) {
      ch_printf(ch, "Você tenta, mas falha ao tentar entender as palavras aí escritas.\r\n");
      return (1);
    }
  }

#if NEWEST_AT_TOP
  SLIST_FOR_REVERSE(board->msgs, msg)
#else
  SLIST_FOR(board->msgs, msg)
#endif
    if (++i == n)
      break;

  if (msg == NULL) {
    ch_printf(ch, "Essa mensagem só existe na sua imaginação.\r\n");
    return (1);
  }

  vmStrInit(&str);

  strftime(buf1, 16, "%b %d", localtime(&msg->time));
  if (msg->type)
    sprintf(buf, "&+WAviso &Y%3d&W : %-6s : %-12s :: %s&:&+n\r\n",
	    n, buf1, msg->author_name, msg->subject);
  else
    sprintf(buf, "Mensagem &W%3d&n : %-6s : %-12s :: %s&:&+n\r\n",
	    n, buf1, msg->author_name, msg->subject);

  vmStrCat(&str, buf);

  if (msg->body == NULL || *msg->body == '\0')
    vmStrCat(&str, "Mensagem vazia.\r\n");
  else {
    vmStrCat(&str, "\n");
    vmStrCat(&str, msg->body);
    vmStrCat(&str, "&:&+n");
  }

  page_string(ch->desc, vmStrGet(&str), ps_dynamic);
  return (1);
}


static int Board_remove_msg(Character *ch, Object *obj, Board *board,
			    char *argument)
{
  int n, i = 0;
  BoardMsg *msg;
  Descriptor *d;

  one_argument(argument, arg);
  if (!*arg || strchr(arg, '.') || !isdigit(*arg) || (n = atoi(arg)) == 0)
    return (0);

  /*
   * If ch can't read the board, it can't proceed.
   */
  if (board->clan) {
    if (!HAS_HOLYPOWER(ch, LVL_DEMIGOD)
	&& (GET_CLAN_NUM(ch) != board->clan
	    || GET_CLAN_RANK(ch) < board->read_lvl)) {
      ch_printf(ch, "Você não consegue remover mensagens deste quadro.\r\n");
      return (1);
    }
  } else {
    if (GET_LEVEL(ch) < board->read_lvl) {
      ch_printf(ch, "Você não consegue remover mensagens deste quadro.\r\n");
      return (1);
    }
  }

#if NEWEST_AT_TOP
  SLIST_FOR_REVERSE(board->msgs, msg)
#else
  SLIST_FOR(board->msgs, msg)
#endif
    if (++i == n)
      break;

  if (msg == NULL) {
    ch_printf(ch, "Essa mensagem só existe na sua imaginação.\r\n");
    return (1);
  }

  if (GET_IDNUM(ch) != msg->author) {
    if (board->clan) {
      if (!HAS_HOLYPOWER(ch, LVL_GOD)) {
	if (GET_CLAN_RANK(ch) < board->remove_lvl) {
	  ch_printf(ch, "Você não tem poderes para remover as mensagens dos outros.\r\n");
	  return (1);
	} else if (GET_CLAN_RANK(ch) < msg->level) {
	  ch_printf(ch, "Você não pode remover uma mensagen de alguém superior a você.\r\n");
	  return (1);
	}
      }
    } else {
      if (GET_LEVEL(ch) < board->remove_lvl) {
	ch_printf(ch, "Você não tem poderes para remover as mensagens dos outros.\r\n");
	return (1);
      } else if (GET_LEVEL(ch) < msg->level) {
	ch_printf(ch, "Você não pode remover uma mensagen de alguém superior a você.\r\n");
	return (1);
      }
    }
  }

  SLIST_FOR(descriptor_list, d)
    if (d->editor && d->editor->str == &msg->body) {
      ch_printf(ch, "Pelo menos espere o autor acabar antes de remover a mensagem!\r\n");
      return (1);
    }

  if (msg->author_name)
    free(msg->author_name);
  if (msg->subject)
    free(msg->subject);
  if (msg->body)
    free(msg->body);

  SLIST_REMOVE(board->msgs, msg);
  free(msg);

  ch_printf(ch, "Mensagem removida.\r\n");
  sprintf(buf, "$n removeu a mensagem %d.", n);
  act(buf, TRUE, ch, 0, 0, TO_ROOM);
  save_board_msgs(board);

  return (1);
}


vmReturn show_boards(SHOWPRT)
{
  Board *board;
  BoardMsg *msg;
  int nboard = 0;
  int nmsg;

  SLIST_FOR(boards, board) {
    sprintf(buf, "%5d : ", board->obj->vnum);

    if (board->obj->load_count) {
      Object *obj;
      LIST_FOR(object_list, obj, l_global)
	if (GET_OBJ_PROTO(obj) == board->obj)
	  if (obj->in_room)
	    break;
      if (obj)
	sprintf(END_OF(buf), "%5d : ", obj->in_room->vnum);
      else
	strcat(buf, "  -   : ");
    } else
      strcat(buf, "  -   : ");

    if (board->clan)
      sprintf(END_OF(buf), "%3d : ", board->clan);
    else
      strcat(buf, " -  : ");
    sprintf(END_OF(buf), "&%c%3d&n : &%c%3d&n : &%c%3d&n : ",
	    !board->clan && board->read_lvl >= LVL_IMMORT ? imm_color[board->read_lvl - LVL_IMMORT] : 'n', board->read_lvl,
	    !board->clan && board->write_lvl >= LVL_IMMORT ? imm_color[board->write_lvl - LVL_IMMORT] : 'n', board->write_lvl,
	    !board->clan && board->remove_lvl >= LVL_IMMORT ? imm_color[board->remove_lvl - LVL_IMMORT] : 'n', board->remove_lvl);
    nmsg = 0;

    SLIST_FOR(board->msgs, msg)
      nmsg++;

    sprintf(END_OF(buf), "%4d", nmsg);
    strcat(buf, "\r\n");
    vmStrCat(str, buf);

    nboard++;
  }

  if (nboard)
    *header = "&WQuadr . Sala  . Clã . Ler . Esc . Rem . Mens&n\r\n";
  else
    vmStrCat(str, "Nenhum quadro definido.\r\n");

  return (vmOK);
}
