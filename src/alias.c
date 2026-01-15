/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: alias.c
 *  Usage: writing/reading player's aliases
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"

#include "interpreter.h"
#include "alias.h"

#define MAX_CMDS_PER_ALIAS 40

/* Command definitions ______________________________________________________ */
game_command_func do_alias;

Command cmd_alias = { POS_DEAD, 0, do_alias };


/* Functions ________________________________________________________________ */
static char **parse_alias_commands(char *line) {
  int i = 0;
  char *s;
  char **result;

  CREATE(result, char *, 1);

  while (line && *line && i < MAX_CMDS_PER_ALIAS) {
    while (*line == ALIAS_SEP_CHAR || *line == ' ')
      line++;
    if (!*line)
      break;

    s = line;
    while (*s && *s != ALIAS_SEP_CHAR)
      s++;

    if (*s)
      *(s++) = '\0';

    result[i++] = strdup(line);
    RECREATE(result, char *, i+1);
    line = s;
  }

  result[i] = NULL;
  return (result);
}


static vmReturn read_old_aliases(Character *ch) {
  FILE *fl;
  Alias *al;

  get_filename(GET_NAME(ch), buf2, ALIAS_FILE);

  if ((fl = fopen(buf2, "r")) == NULL)
    return (vmSkip);

  for (;;) {
    /* Read the aliased command. */
    getline(fl, buf, MAX_STRING_LENGTH, strip_nl | ig_empty);
    getline(fl, buf, MAX_STRING_LENGTH, strip_nl | ig_empty);
    getline(fl, buf1, MAX_STRING_LENGTH, strip_nl | ig_empty);
    getline(fl, buf1, MAX_STRING_LENGTH, strip_nl | ig_empty);

    if (feof(fl))
      break;

    CREATE(al, Alias, 1);
    INIT_SLIST_LINK(al);
    al->flags = 0;
    al->name = strdup(buf);
    al->cmds = parse_alias_commands(buf1);

    SLIST_APPEND(GET_ALIASES(ch), al);

    do {
      getline(fl, buf, MAX_STRING_LENGTH, strip_nl | ig_empty);
    } while (!feof(fl) && !*buf);

    if (feof(fl))
      break;
  }

  fclose(fl);
  return (vmOK);
}


vmReturn read_aliases(Character *ch) {
  bxParser *bx;
  bxBlock *root;
  bxEntry *ent = NULL;
  bxArgument *arg;
  Alias *al;
  int r, count;
  char *al_name;

  get_filename(GET_NAME(ch), buf2, ALIAS_FILE);

  /* Check for old format alias file */
  {
    FILE *fl;

    if ((fl = fopen(buf2, "r")) == NULL)
      return (vmSkip);
    getline(fl, buf, MAX_LINE_LENGTH, strip_nl);
    fclose(fl);
    if (!*buf)
      return (vmSkip);
    else if (is_number(buf))
      return (read_old_aliases(ch));
  }

  bx = bx_init_parser();
  bx_set_error_function(bx, bxlog);
  r = bx_parse_file(bx, buf2);

  if (r != BX_OK) {
    log(logError, 0, "Unable to read alias file %s due to bxRead() errors.",
	buf2);
    bx_destroy_parser(bx);
    return (vmError);
  }

  root = bx_get_root_block(bx);
  while ((ent = bx_get_entry(root, NULL, ent))) {
    if (strcmp(ent->name, "basic"))
      continue;

    al_name = NULL;
    if (bx_parse_entry(ent, "sa", &al_name, &arg) != 2) {
      if (al_name)
	free(al_name);
      continue;
    }

    count = bx_get_array_count(arg);
    if (arg->type != bx_Array || count == 0) {
      free(al_name);
      continue;
    }

    CREATE(al, Alias, 1);
    INIT_SLIST_LINK(al);
    al->flags = 0;
    al->name = al_name;

    CREATE(al->cmds, char *, count + 1);

    for (r = 0; r < count; ++r)
      al->cmds[r] = bx_get_string(bx_get_array(arg, r), true);

    al->cmds[r] = NULL;
    SLIST_APPEND(GET_ALIASES(ch), al);
  }

  bx_destroy_parser(bx);
  bx_destroy_block(root);
  return (vmOK);
}


vmReturn write_aliases(Character *ch) {
  FILE *fl;
  bxBlock *root;
  bxArgument *arg1, *arg2;
  Alias *al;
  int i;

  if (!IS_PC(ch))
    return (vmError);

  get_filename(GET_NAME(ch), buf2, ALIAS_FILE);
  remove(buf2);

  if (LIST_EMPTY(GET_ALIASES(ch)))
    return (vmSkip);

  if ((fl = fopen(buf2, "w")) == NULL) {
    log(logError, 0, "Couldn't save aliases for %s in '%s': %s",
	 GET_NAME(ch), buf2, strerror(errno));
    return (vmError);
  }

  fprintf(fl, "# %s's aliases.\n", GET_NAME(ch));
  root = bx_new_block();

  SLIST_FOR(GET_ALIASES(ch), al) {
    arg1 = bx_new_argument(bx_Array, 0);
    for (i = 0; al->cmds[i]; ++i) {
      arg2 = bx_new_argument(bx_String, al->cmds[i], false);
      bx_array_add_argument(arg1, arg2);
    }
    bx_ez_entry(root, "basic", "sa", al->name, arg1);
  }
  bx_print(fl, root);
  bx_destroy_block(root);

  fclose(fl);
  return (vmOK);
}


void free_alias(Alias *al) {
  int i;

  if (al->name)
    free(al->name);

  if (al->cmds) {
    for (i = 0; al->cmds[i]; ++i)
      free(al->cmds[i]);
    free(al->cmds);
  }

  free(al);
}


void remove_alias(Character *ch, Alias *al) {
  SLIST_REMOVE(GET_ALIASES(ch), al);
  free_alias(al);
}


void clear_aliases(Character *ch) {
  Alias *al, *al1;
  SLIST_FOR_SECURE(GET_ALIASES(ch), al, al1)
    remove_alias(ch, al);
}


Alias *find_alias(Character *ch, const char *name) {
  Alias *al;

  if (!name || !*name)
    return (NULL);

  SLIST_FOR(GET_ALIASES(ch), al)
    if (!strcasecmp(name, al->name))
      return (al);

  return (NULL);
}


/* The interface to the outside world: do_alias */
ACMD(do_alias) {
  Alias *al;
  vmString str;
  int i;
  char *b1;

  if (IS_NPC(ch))
    return;

  argument = any_one_arg(argument, arg);
  skip_spaces(&argument);
  delete_doubledollar(argument);

  /* List aliases */
  if (!*arg) {
    if (LIST_EMPTY(GET_ALIASES(ch))) {
      ch_printf(ch, "Não há atalhos definidos.\r\n");
      return;
    }

    vmStrInit(&str);
    vmStrCpy(&str, "&WAtalhos definidos:\r\n");

    SLIST_FOR(GET_ALIASES(ch), al) {
      for (i = 0, b1 = buf1; al->cmds[i]; ++i) {
	if (i)
	  *(b1++) = ALIAS_SEP_CHAR;
	strcpy(b1, al->cmds[i]);
	b1 += strlen(al->cmds[i]);
      }

      *b1 = '\0';

      sprintf(buf, "&c%-15s&n %s&+n\r\n", al->name, buf1);
      vmStrCat(&str, buf);
    }

    new_page_string(ch->desc, vmStrGet(&str), ps_dynamic, NULL);
    return;
  }

  /* Existent alias, remove it. */
  if ((al = find_alias(ch, arg)))
    remove_alias(ch, al);

  /* No alias commands given */
  if (!*argument) {
    if (al)
      ch_printf(ch, "Atalho apagado.\r\n");
    else
      ch_printf(ch, "Não existe atalho com esse nome.\r\n");

    return;
  }

  /* Sanity check */
  if (!strcasecmp(arg, "alias")) {
    ch_printf(ch, "Você não pode criar atalho com o nome 'alias'.\r\n");
    return;
  }

  /* Create a new alias */
  CREATE(al, Alias, 1);
  al->name = strdup(arg);
  al->cmds = parse_alias_commands(argument);
  SLIST_APPEND(GET_ALIASES(ch), al);
  ch_printf(ch, "Atalho definido.\r\n");
}

/*
 * Valid numeric replacements are only $1 .. $9 (makes parsing a little
 * easier, and it's not that much of a limitation anyway.)  Also valid
 * is "$*", which stands for the entire original line after the alias.
 * ";" is used to delimit commands.
 */
#define NUM_TOKENS       9

void perform_complex_alias(Descriptor *d, char *orig, Alias *al) {
  txt_q temp_queue;
  char *tokens[NUM_TOKENS], *temp, *write_point;
  int num_of_tokens = 0, num;
  int i;

  /* First, parse the original string */
  strcpy(buf2, orig);
  temp = strtok(buf2, " ");
  while (temp != NULL && num_of_tokens < NUM_TOKENS) {
    tokens[num_of_tokens++] = temp;
    temp = strtok(NULL, " ");
  }

  /* initialize */
  temp_queue.head = temp_queue.tail = NULL;

  /* now parse the alias */
  for (i = 0; al->cmds[i]; i++) {
    write_point = buf;
    for (temp = al->cmds[i]; *temp; temp++) {
      if (*temp == ALIAS_VAR_CHAR) {
	temp++;
	if ((num = *temp - '1') < num_of_tokens && num >= 0) {
	  strcpy(write_point, tokens[num]);
	  write_point += strlen(tokens[num]);
	} else if (*temp == ALIAS_GLOB_CHAR) {
	  strcpy(write_point, orig);
	  write_point += strlen(orig);
	} else if ((*(write_point++) = *temp) == '$')	/* redouble $ for act safety */
	  *(write_point++) = '$';
      } else
	*(write_point++) = *temp;
    }
    *write_point = '\0';
    buf[MAX_INPUT_LENGTH - 1] = '\0';
    write_to_q(buf, &temp_queue, 1);
  }

  if (temp_queue.head == NULL) {
    log(logError, 0, "No substitution made for alias '%s' of '%s'.",
	al->name, GET_NAME(d->character));
    return;
  }

  /* push our temp_queue on to the _front_ of the input queue */
  if (d->input.head == NULL)
    d->input = temp_queue;
  else {
    temp_queue.tail->next = d->input.head;
    d->input.head = temp_queue.head;
  }
}


/*
 * Given a character and a string, perform alias replacement on it.
 *
 * Return values:
 *   0: Alias not found, resume to normal command processing.
 *   1: Alias found, the expanded aliases have been placed at the front of
 *      the character's input queue.
 */
int perform_alias(Descriptor *d, char *orig) {
  Character *ch = d->character;

  char *line;
  Alias *al;

  /* Mobs don't have alaises. */
  if (!IS_PC(ch))
    return (0);

  /* No aliases */
  if (LIST_EMPTY(GET_ALIASES(ch)))
    return (0);

  /* Find the alias */
  line = any_one_arg(orig, arg);

  if (!*arg)
    return (0);

  if ((al = find_alias(ch, arg)) == NULL)
    return (0);

  /* Run it */
  skip_spaces(&line);
  perform_complex_alias(d, line, al);
  return (1);
}


void delete_aliases(Character *ch) {
  if (!IS_PC(ch))
    return;

  if (!get_filename(GET_NAME(ch), buf2, ALIAS_FILE))
    return;

  if (remove(buf2) < 0 && errno != ENOENT)
    log(logError, 0, "Couldn't remove %s's alias file '%s': %s",
	GET_NAME(ch), buf2, strerror(errno));
}
