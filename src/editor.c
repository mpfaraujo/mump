/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: editor.c
 *  Usage: VitaliaMUD text editor
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "object.h"
#include "room.h"
#include "editor.h"
#include "boards.h"
#include "ban.h"
#include "clan.h"

#include "db.h"
#include "interpreter.h"
#include "mail.h"

/* Constants ________________________________________________________________ */
#define DEFAULT_EDIT		1
#define VERBOSE			0


/* Type definitions _________________________________________________________ */
typedef void editor_command_func(Descriptor *, char *);


/* Local function prototypes ________________________________________________ */
/* Editor commands and internals */
static int editor_cmd(Descriptor *d, char *string);
static editor_command_func cmd_abort;
static editor_command_func cmd_save;
static editor_command_func cmd_append;
static editor_command_func cmd_clear;
static editor_command_func cmd_delete;
static editor_command_func cmd_edit;
static editor_command_func cmd_format;
static editor_command_func cmd_goto;
static editor_command_func cmd_help;
static editor_command_func cmd_insert;
static editor_command_func cmd_list;
static editor_command_func cmd_lnum;
static editor_command_func cmd_space;
static editor_command_func cmd_repl;

/* Utility */
static void quit_editor(Descriptor *d);
static int count_lines(char *str);
static int replace(Editor *ed, char *src, char *repl);


/* Local constants __________________________________________________________ */
static const struct {
  const char *cmd;
  const char *help;
  editor_command_func *func;
} editor_cmd_list[] = {
  { "abort",	"Abandona o texto e cancela a edição",		cmd_abort },
  { "append",	"Anexa a linha no final do texto",		cmd_append },
  { "clear",	"Apaga todo o texto escrito",			cmd_clear },
  { "delete",	"Apaga a linha selecionada",			cmd_delete },
  { "edit",	"Altera o texto da linha selecionada",		cmd_edit },
  { "format",	"Formata todo o texto escrito",			cmd_format },
  { "goto",	"Seleciona linha",				cmd_goto },
  { "insert",	"Insere texto antes da linha selecionada",	cmd_insert },
  { "help",	"Mostra a ajuda do editor",			cmd_help },
  { "list",	"Mostra o texto escrito",			cmd_list },
  { "lnum",	"Mostra o texto escrito com os números de linhas", cmd_lnum },
  { "replace",	"Substitui determinada palavra no texto",	cmd_repl },
  { "save",	"Salva o texto e encerra a edição",		cmd_save },
  { "space",	"Mostra o espaço disponível para escrita",	cmd_space },
  { NULL, NULL, NULL }
};


/* Functions ________________________________________________________________ */
Editor *create_editor(char **str, size_t len) {
  Editor *ed;

  CREATE(ed, Editor, 1);

  if (str) {
    ed->str = str;
    if (*str)
      ed->backup = strdup(*str);
  } else {
    CREATE(ed->str, char *, 1);
    *ed->str = NULL;
    ed->dyna = true;
  }

  ed->length = len;
  ed->line = 0;
  ed->cbfunc = NULL;
  return (ed);
}

Editor *set_editor_cb(Editor *ed, editor_callback_func *func, void *data) {
  ed->cbfunc = func;
  ed->extra = data;
  return (ed);
}

vmReturn editor_start(Descriptor *d, Editor *ed) {
  if (d->editor) {
    log(logError, 0, "start_editor called with d->editor already set");
    core_dump();
    return (vmError);
  }

  d->editor = ed;

  d_printf(d, "\r\n&-W[&-GEDITOR&-W] Instruções:&n Digite \"&-g/s&-n\" para gravar, ou \"&-g/h&-n\" para obter ajuda.&n\r\n");
  d_printf(d, "------------------------------------------------------------------------------\r\n");

  if (*ed->str)
    page_string(d, *ed->str, ps_point);

  return (vmOK);
}

/*
 * Editor control
 */
vmReturn editor_stop(Descriptor *d, int save) {
  if (!d->editor)
    return (vmError);

  if (*d->editor->str && **d->editor->str == '\0') {
    free(*d->editor->str);
    *d->editor->str = NULL;
  }

  if (!save && *d->editor->str) {
    free(*d->editor->str);
    *d->editor->str = d->editor->backup;
    d->editor->backup = NULL;
  }

  if (d->editor->cbfunc)
    d->editor->cbfunc(d, save ? EDITOR_SAVE : EDITOR_ABORT, d->editor->extra);
  else {
    if (save)
      d_printf(d, "Texto salvo.\r\n");
    else
      d_printf(d, "Edição abortada.\r\n");
  }

  if (d->editor->backup)
    free(d->editor->backup);

  if (d->editor->dyna)
    free(d->editor->str);

  free(d->editor);
  d->editor = NULL;

  return (vmOK);
}


/*
 * Add user input to the 'current' string
 */
void editor_interface(Descriptor *d, char *str) {
  delete_doubledollar(str);

  if (d->editor->line > count_lines(*d->editor->str))
    d->editor->line = 0;

  if (editor_cmd(d, str))
    return;

  if (d->editor->line == 0) {
    editor_append(d, str);
  } else {
#if DEFAULT_EDIT
    editor_edit(d, str);
#else
    editor_insert(d, str);
#endif
  }
}


int editor_append(Descriptor *d, char *line) {
  size_t sz, esz;

  d->editor->line = 0;
  sz = strlen(line);

  if (*d->editor->str) {
    esz = strlen(*d->editor->str);

    if (esz + sz + 2 > d->editor->length) {			// \r\n
      d_printf(d, "Não há espaço suficiente para adicionar a linha.\r\n");
      return (false);
    }

    RECREATE(*d->editor->str, char, esz + sz + 3);		// \r\n\0
    strcat(*d->editor->str, line);
    strcat(*d->editor->str, "\r\n");
  } else {
    if (sz + 2 > d->editor->length) {				// \r\n
      d_printf(d, "Texto muito extenso, truncado.\r\n");
      strcpy(line + d->editor->length - 2, "\r\n");
      CREATE(*d->editor->str, char, d->editor->length + 1);	// \0
      strcpy(*d->editor->str, line);
    } else {
      CREATE(*d->editor->str, char, sz + 3);			// \r\n\0
      strcpy(*d->editor->str, line);
      strcat(*d->editor->str, "\r\n");
    }
  }
  return (true);
}

int editor_edit(Descriptor *d, char *line) {
  int i, j;
  char *s, *t, *tail = NULL;
  size_t newlen;

  if ((s = *d->editor->str) == NULL) {
    d_printf(d, "Não há texto.\r\n");
    return (false);
  }

  if (d->editor->line == 0) {
    d_printf(d, "Selecione uma linha antes.\r\n");
    return (false);
  }

  for (i = 1, j = 0; *s && (i < d->editor->line); s++, j++)
    if (*s == '\n')
      i++;

  if (!*s)
    return (editor_append(d, line));

  if ((t = strchr(s, '\n')) != NULL) {
    newlen = j + strlen(line) + 2 + strlen(++t);	// head+line+\r\n+tail
  } else
    newlen = j + strlen(line) + 2;			// head+line+\r\n

  if (newlen > d->editor->length) {
    d_printf(d, "Não há espaço suficiente para alterar a linha.\r\n");
    return (false);
  }

  if (t != NULL)
    tail = strdup(t);

  *s = '\0';

  RECREATE(*d->editor->str, char, newlen + 1);
  strcat(*d->editor->str, line);
  strcat(*d->editor->str, "\r\n");

  if (tail) {
    strcat(*d->editor->str, tail);
    free(tail);
  }

  if (++d->editor->line > count_lines(*d->editor->str))
    d->editor->line = 0;

  return (true);
}

int editor_insert(Descriptor *d, char *line) {
  int i, j;
  char *s, *tail = NULL;
  size_t newlen;

  if ((s = *d->editor->str) == NULL) {
    d_printf(d, "Não há texto.\r\n");
    return (false);
  }

  if (d->editor->line == 0) {
    d_printf(d, "Selecione uma linha antes.\r\n");
    return (false);
  }

  for (i = 1, j = 0; *s && (i < d->editor->line); s++, j++)
    if (*s == '\n')
      i++;

  if (!*s)
    return (editor_append(d, line));

  newlen = strlen(*d->editor->str) + strlen(line) + 2;

  if (newlen > d->editor->length) {
    d_printf(d, "Não há espaço suficiente para inserir a linha.\r\n");
    return (false);
  }

  tail = strdup(s);
  *s = '\0';

  RECREATE(*d->editor->str, char, newlen + 1);	// \0
  strcat(*d->editor->str, line);
  strcat(*d->editor->str, "\r\n");
  strcat(*d->editor->str, tail);
  free(tail);

  ++d->editor->line;
  return (true);
}


/*
 * Handlers for the various editor commands.
 */
static int editor_cmd(Descriptor *d, char *str) {
  char *line;
  int cmd, length;

  if (*str == '@') {	/* CircleMUD compatibility */
    cmd_save(d, NULL);
    return (TRUE);
  }

  if (*str == '/') {
    str++;

    if (*(line = any_one_arg(str, arg)))
      line++;		/* Skip first space after command */

    if (!*arg) {
      d_printf(d, "Comando desconhecido.\r\n");
      return (TRUE);
    }

    for (length = strlen(arg), cmd = 0; editor_cmd_list[cmd].cmd; cmd++)
      if (!strncasecmp(editor_cmd_list[cmd].cmd, arg, length))
	break;

    if (!editor_cmd_list[cmd].cmd || !editor_cmd_list[cmd].func)
      d_printf(d, "Comando desconhecido.\r\n");
    else
      editor_cmd_list[cmd].func(d, line);

    return (TRUE);
  }

  return (FALSE);
}


/*
 * This functions does things to finish the editor and return game to
 * previous operating mode.
 */
static void quit_editor(Descriptor *d) {
  if (!IS_PLAYING(d)) {
    /*
     * Player is not in game, assumes that it chose some option at main
     * menu that gave the editor. Then, it needs to return to main menu.
     */
    if (STATE(d) != CON_PAUSE && STATE(d) != CON_MENU)
      desc_menu(d, NULL);
  } else if (d->cached && !d->mailer) {
    /*
     * Player is in game, and there are cached output. Send it now.
     */
    page_string(d, d->cached, ps_dynamic);
    REMOVE_BIT(DSC_FLAGS(d), DSC_CACHEFULL);
    d->cached = NULL;
  }
}

/*
 * Editor commands
 */
static void cmd_abort(Descriptor *d, char *line) {
  editor_stop(d, false);
  quit_editor(d);
}

static void cmd_save(Descriptor *d, char *line) {
  editor_stop(d, true);
  quit_editor(d);
}

static void cmd_append(Descriptor *d, char *line) {
  if (editor_append(d, line))
    d_printf(d, "Linha anexada ao final do texto.\r\n");
}

static void cmd_edit(Descriptor *d, char *line) {
  if (editor_edit(d, line))
    d_printf(d, "Linha alterada.\r\n");
}

static void cmd_insert(Descriptor *d, char *line) {
  if (editor_insert(d, line))
    d_printf(d, "Linha inserida.\r\n");
}

static void cmd_clear(Descriptor *d, char *line) {
  if (*d->editor->str == NULL) {
    d_printf(d, "Não há nada escrito.\r\n");
    return;
  }

  free(*d->editor->str);
  *d->editor->str = NULL;
  d_printf(d, "Todo o texto foi apagado.\r\n");
}

static void cmd_delete(Descriptor *d, char *line) {
  int c = 0, i, low, high;
  char *s, *t;

  skip_spaces(&line);

  if (*line) {
    switch (sscanf(line, " %u - %u ", &low, &high)) {
      case 0:
	high = low = 0;
	break;
      case 1:
	if (low < 1) {
	  d_printf(d, "Intervalo inválido.\r\n");
	  return;
	}
	high = low;
	break;
      case 2:
	if (low < 1 || high < 1) {
	  d_printf(d, "Intervalo inválido.\r\n");
	  return;
	}
	break;
    }
  } else if (d->editor->line) {		// No arg given, delete current line
    high = low = d->editor->line;
  } else {
    d_printf(d, "Selecione uma linha, ou forneca o número.\r\n");
    return;
  }

  if (!*d->editor->str || !**d->editor->str) {
    d_printf(d, "Não há texto escrito.\r\n");
    return;
  }

  if (low > high) {
    d_printf(d, "Intervalo inválido.\r\n");
    return;
  }

  if (high > count_lines(*d->editor->str)) {
    d_printf(d, "O intervalo fornecido vai além do número de linhas do texto.\r\n");
    return;
  }

  for (i = 1, s = *d->editor->str; *s && (i < low); s++)
    if (*s == '\n')
      i++;

  if (!*s) {
    d_printf(d, "O intervalo fornecido vai além do número de linhas do texto.\r\n");
    return;
  }

  for (t = s; *t && (i <= high); t++)
    if (*t == '\n') {
      c++;
      i++;
    }

  if (*t != '\0') {
    char *tail;
    tail = strdup(t);
    strcpy(s, tail);
    free(tail);
  } else
    *s = '\0';

  RECREATE(*d->editor->str, char, strlen(*d->editor->str) + 1);

  if (c == 1)
    d_printf(d, "&R***&n Uma linha apagada.\r\n");
  else
    d_printf(d, "&R***&n &g%d&n linhas apagadas.\r\n", c);
}

static void cmd_goto(Descriptor *d, char *line) {
  int ln;

  any_one_arg(line, arg);

  if (!*arg) {
    d->editor->line = 0;
    d_printf(d, "As próximas linhas escritas serão anexadas ao final do texto.\r\n");
    return;
  }

  ln = atoi(arg);

  if (ln <= 0) {
    d_printf(d, "Número de linha inválido.\r\n");
    return;
  }

  if (ln > count_lines(*d->editor->str)) {
    d_printf(d, "Esta linha não existe.\r\n");
    return;
  }

  d->editor->line = ln;
#if DEFAULT_EDIT
  d_printf(d, "Linha %d selecionada.\r\n", d->editor->line);
#else
  d_printf(d, "Linha %d selecionada. As próximas linhas escritas serão inseridas antes desta.\r\n",
	   d->editor->line);
#endif
}

static void cmd_help(Descriptor *d, char *line) {
  int i;

  d_printf(d, "&WComandos de edição de texto:&n\r\n");
  d_printf(d, "&b~~~~~~~~~~~~~~~~~~~~~~~~~~~~&n\r\n");

  for (i = 0; editor_cmd_list[i].cmd; i++)
    d_printf(d, "&g/%-12s &n:: %s\r\n", editor_cmd_list[i].cmd,
	     editor_cmd_list[i].help);
}

static void cmd_list(Descriptor *d, char *line) {
  int i, j, low = 0, high = 0;
  char *s, *t;
  vmString str;

  skip_spaces(&line);

  if (*line) {
    switch (sscanf(line, " %u - %u ", &low, &high)) {
      case 0:
	high = low = 0;
	break;
      case 1:
	if (low < 1) {
	  d_printf(d, "Intervalo inválido.\r\n");
	  return;
	}
	high = low;
	break;
      case 2:
	if (low < 1 || high < 1) {
	  d_printf(d, "Intervalo inválido.\r\n");
	  return;
	}
	break;
    }
  }

  if (!*d->editor->str || !**d->editor->str) {
    d_printf(d, "Não há texto escrito.\r\n");
    return;
  }

  if (low == 0) {
    /*
     * There is no range, simply show the current editor buffer through
     * page_string().
     */
    page_string(d, *d->editor->str, ps_point);
    return;
  }

  high = MIN(high, count_lines(*d->editor->str));

  if (low > high) {
    d_printf(d, "Intervalo inválido.\r\n");
    return;
  }

  for (i = 1, s = *d->editor->str; *s && low && (i < low); s++)
    if (*s == '\n')
      i++;

  if (!*s) {
    d_printf(d, "O intervalo fornecido vai além do número de linhas do texto.\r\n");
    return;
  }

  vmStrInit(&str);

  while (!high || i <= high) {
    for (t = s, j = 0; *s && *s != '\n'; j++, s++);

    if (!*s)
      break;

    s++;

    vmStrnCat(&str, t, j + 1);
    i++;
  }

  page_string(d, vmStrGet(&str), ps_dynamic);
}

static void cmd_lnum(Descriptor *d, char *line) {
  int i, j, low = 0, high = 0;
  char *s, *t;
  vmString str;

  skip_spaces(&line);

  if (*line) {
    switch (sscanf(line, " %u - %u ", &low, &high)) {
      case 0:
	high = low = 0;
	break;
      case 1:
	if (low < 1) {
	  d_printf(d, "Intervalo inválido.\r\n");
	  return;
	}
	high = low;
	break;
      case 2:
	if (low < 1 || high < 1) {
	  d_printf(d, "Intervalo inválido.\r\n");
	  return;
	}
	break;
    }
  }

  if (!*d->editor->str || !**d->editor->str) {
    d_printf(d, "Não há texto escrito.\r\n");
    return;
  }

  if (low && high) {
    high = MIN(high, count_lines(*d->editor->str));

    if (low > high) {
      d_printf(d, "Intervalo inválido.\r\n");
      return;
    }
  }

  for (i = 1, s = *d->editor->str; *s && low && (i < low); s++)
    if (*s == '\n')
      i++;

  if (!*s) {
    d_printf(d, "O intervalo fornecido vai além do número de linhas do texto.\r\n");
    return;
  }

  vmStrInit(&str);
  vmStrCpy(&str, "___\r\n");

  while (!high || i <= high) {
    for (t = s, j = 0; *s && *s != '\n'; j++, s++);

    if (!*s)
      break;

    s++;

    if (i == d->editor->line)
      sprintf(buf, "&g%2d&r]&n ", i);
    else
      sprintf(buf, "&g%2d&w:&n ", i);
    vmStrCat(&str, buf);
    vmStrnCat(&str, t, j + 1);
    i++;
  }

  page_string(d, vmStrGet(&str), ps_dynamic);
}

static void cmd_space(Descriptor *d, char *line) {
  size_t cur_len;

  if (!*d->editor->str)
    cur_len = 0;
  else
    cur_len = strlen(*d->editor->str);

  d_printf(d, "    Espaço total: &g%5d&n caracteres.\r\n", d->editor->length);
  d_printf(d, "Espaço utilizado: &g%5d&n caracteres.\r\n", cur_len);
  d_printf(d, "                  %s\r\n",
	   gauge(NULL, gg_warnmax, cur_len, d->editor->length));
}

static void cmd_format(Descriptor *d, char *line) {
  sfOpt opt;
  char *tmpbuf;

  if (!*d->editor->str || !**d->editor->str) {
    d_printf(d, "Não há texto escrito.\r\n");
    return;
  }

  CREATE(tmpbuf, char, d->editor->length + 1);
  opt.blank = 1;
  opt.indent = 3;
  opt.width = 75;
  opt.dos_output = true;
  opt.mud_colors = true;

  if (strformat(tmpbuf, d->editor->length + 1, *d->editor->str, opt)) {
    d_printf(d, "O texto é extenso demais para ser formatado.\r\n");
  } else {
    RECREATE(*d->editor->str, char, strlen(tmpbuf) + 1);
    strcpy(*d->editor->str, tmpbuf);
    d_printf(d, "O texto foi formatado.\r\n");
  }

  free(tmpbuf);
}

static void cmd_repl(Descriptor *d, char *line) {
  char *src, *repl, *t;
  int r;

  if (!*d->editor->str || !**d->editor->str) {
    d_printf(d, "Não há texto escrito.\r\n");
    return;
  }

  skip_spaces(&line);

  if (*line == '\0') {
    d_printf(d, "Substituir o quê? E pelo quê?\r\n");
    return;
  } else if (*line == '\'') {
    if (*(src = line+1) == '\0') {
      d_printf(d, "Substituir o quê? E pelo quê?\r\n");
      return;
    } else if ((t = strchr(src, '\'')) == NULL) {
      d_printf(d, "O texto deve estar entre aspas simples: '\r\n");
      return;
    }

    *t = '\0';
    for (t++; *t == ' '; t++);

    if (*t == '\0') {
      d_printf(d, "Substituir pelo quê?\r\n");
      return;
    } else if (*t != '\'') {
      d_printf(d, "O texto deve estar entre aspas simples: '\r\n");
      return;
    }

    if (*(repl = t+1) == '\0') {
      d_printf(d, "Substituir pelo quê?\r\n");
      return;
    } else if ((t = strchr(repl, '\'')) == NULL) {
      d_printf(d, "O texto deve estar entre aspas simples: '\r\n");
      return;
    }

    *t = '\0';
  } else {
    src = line;

    for (t = src; *t && *t != ' '; t++);

    if (*t == '\0') {
      repl = t;
    } else {
      *t = '\0';
      for (t++; *t == ' '; t++);
      repl = t;
      for (t++; *t && *t != ' '; t++);
      *t = '\0';
    }
  }

  r = replace(d->editor, src, repl);

  if (r > 0) {
    d_printf(d, "%d ocorrências de '%s' trocadas por '%s'.\r\n", r, src, repl);
  } else if (r == 0) {
    d_printf(d, "O texto '%s' não foi encontrado.\r\n", src);
  } else
    d_printf(d, "Não foi possível substituir o texto: Não há espaço suficiente.\r\n");
}

/*
 * Utilitary
 */
static int count_lines(char *str) {
  int i = 0;

  if (!str)
    return (0);

  while ((str = strchr(str, '\n'))) {
    i++;
    str++;
  }

  return (i);
}

static int replace(Editor *ed, char *src, char *repl) {
  int r = 0;
  size_t srclen, repllen, newlen, slen;
  char *s, *tail;

  srclen = strlen(src);
  repllen = strlen(repl);

  if (strlen(*ed->str) - srclen + repllen > ed->length)
    return (-1);

  s = *ed->str;
  while ((s = strstr(s, src)) != NULL) {
    if ((newlen = strlen(*ed->str) - srclen + repllen) > ed->length)
      return (r);

    tail = strdup(s + srclen);
    slen = s - *ed->str;
    RECREATE(*ed->str, char, newlen + 1);
    s = *ed->str + slen;
    strcpy(s, repl);
    strcpy((s += repllen), tail);
    free(tail);
    r++;
  }

  return (r);
}
