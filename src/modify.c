/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: modify.c
 *  Usage: Run-time modification of game variables
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "character.h"
#include "object.h"
#include "room.h"

#include "interpreter.h"
#include "handler.h"
#include "db.h"
#include "spells.h"

/* Local function prototypes ________________________________________________ */
void show_string(Descriptor *d, char *input);
void smash_tilde(char *str);
ACMD(do_skillset);
char *next_page(char *str);
int count_pages(char *str);
void paginate_string(char *str, Descriptor *d);

/* Functions ________________________________________________________________ */
/* ************************************************************************
*  modification of malloc'ed strings                                      *
************************************************************************ */

/*********************************************************************
* New Pagination Code
* Michael Buselli submitted the following code for an enhanced pager
* for CircleMUD.  All functions below are his.  --JE 8 Mar 96
*********************************************************************/

/* Traverse down the string until the begining of the next page has been
 * reached.  Return NULL if this is the last page of the string.
 */
char *next_page(char *str)
{
  int col = 1, line = 1, spec_code = FALSE, color_code = 0;

  for (;; str++) {
    /* If end of string, return NULL. */
    if (*str == '\0')
      return (NULL);

    /* If we're at the start of the next page, return this fact. */
    else if (line > PAGE_LENGTH)
      return (str);

    /* -- jr - 16/08/99 * Check for an color control code. */
    else if (color_code == 0 && *str == '&')
      color_code = 1;
    else if (color_code == 1 && (*str == '+' || *str == '-'))
      color_code = 2;
    else if ((color_code == 1 && *str != '&') || color_code == 2)
      color_code = 0;

    else if (*str == '\x0C' && *(str + 1) != '\0') /* Form feed */
      return (str + 1);

    /* Check for the begining of an ANSI color code block. */
    else if (*str == '\x1B' && !spec_code)
      spec_code = TRUE;

    /* Check for the end of an ANSI color code block. */
    else if (*str == 'm' && spec_code)
      spec_code = FALSE;

    /* Check for everything else. */
    else if (!spec_code) {
      color_code = 0;	/* -- jr - 16/08/99 */

      /* Carriage return puts us in column one. */
      if (*str == '\r')
	col = 1;
      /* Newline puts us on the next line. */
      else if (*str == '\n')
	line++;

      /* We need to check here and see if we are over the page width,
       * and if so, compensate by going to the begining of the next line.
       */
      else if (col++ > PAGE_WIDTH) {
	col = 1;
	line++;
      }
    }
  }
}


/* Function that returns the number of pages in the string. */
int count_pages(char *str)
{
  int pages;

  for (pages = 1; (str = next_page(str)); pages++);
  return (pages);
}


/* This function assigns all the pointers for showstr_vector for the
 * page_string function, after showstr_vector has been allocated and
 * showstr_count set.
 */
void paginate_string(char *str, Descriptor *d)
{
  int i;

  if (d->showstr_count)
    d->showstr_vector[0] = str;

  for (i = 1; i < d->showstr_count && str; i++)
    str = d->showstr_vector[i] = next_page(str);

  d->showstr_page = 0;
}


/* The call that gets the paging ball rolling... */
void new_page_string(Descriptor *d, char *str, enum ps_keep keep,
                     const char *header)
{
  if (!d)
    return;

  if (!str || !*str) {
    SEND_TO_Q("", d);
    return;
  }

  if (d->showstr_count) {
    free(d->showstr_vector);
    d->showstr_count = 0;
    if (d->showstr_head) {
      free(d->showstr_head);
      d->showstr_head = 0;
    }
    if (d->showstr_header) {
      free(d->showstr_header);
      d->showstr_header = 0;
    }
  }

  // Changes for using dinamicaly-allocated paging header -- jr - May 03, 2000
  if (header && strlen(header))
    d->showstr_header = strdup(header);

  d->showstr_count = count_pages(str);
  CREATE(d->showstr_vector, char *, d->showstr_count);

  if (keep == ps_dynamic) {
    d->showstr_head = str;
    paginate_string(d->showstr_head, d);
  } else if (keep == ps_copy) {
    d->showstr_head = str_dup(str);
    paginate_string(d->showstr_head, d);
  } else {
    d->showstr_head = NULL;
    paginate_string(str, d);
  }

  show_string(d, "");
}


/* The call that displays the next page. */
void show_string(Descriptor *d, char *input)
{
  char buffer[MAX_STRING_LENGTH], *sb;
  int diff;

  any_one_arg(input, buf);

  /* S is for quit. :) */
  if (LOWER(*buf) == 's') {
    free(d->showstr_vector);
    d->showstr_count = 0;
    if (d->showstr_head) {
      free(d->showstr_head);
      d->showstr_head = 0;
    }
    if (d->showstr_header) {
      free(d->showstr_header);
      d->showstr_header = 0;
    }
    return;
  }
  /* R is for refresh, so back up one page internally so we can display
   * it again.
   */
  else if (LOWER(*buf) == 'r')
    d->showstr_page = MAX(0, d->showstr_page - 1);

  /* V is for back, so back up two pages internally so we can display the
   * correct page here.
   */
  else if (LOWER(*buf) == 'v')
    d->showstr_page = MAX(0, d->showstr_page - 2);

  /* Feature to 'goto' a page.  Just type the number of the page and you
   * are there!
   */
  else if (isdigit(*buf))
    d->showstr_page = MAX(0, MIN(atoi(buf) - 1, d->showstr_count - 1));

  else if (*buf) {
    d_printf(d, "Comandos válidos para folhear são ENTER, S, R, V, ou um valor numérico.\r\n");
    return;
  }

  /* If we have header, display it.
   */
  if (d->showstr_header)
    d_printf(d, "%s", d->showstr_header);

  /* If we're displaying the last page, just send it to the character, and
   * then free up the space we used.
   */
  if (d->showstr_page + 1 >= d->showstr_count) {
    SEND_TO_Q(d->showstr_vector[d->showstr_page], d);
    free(d->showstr_vector);
    d->showstr_count = 0;
    if (d->showstr_head) {
      free(d->showstr_head);
      d->showstr_head = NULL;
    }
    if (d->showstr_header) {
      free(d->showstr_header);
      d->showstr_header = NULL;
    }
  }
  /* Or if we have more to show.... */
  else {
    diff = d->showstr_vector[d->showstr_page + 1] - d->showstr_vector[d->showstr_page];
    if (diff >= MAX_STRING_LENGTH)
      diff = MAX_STRING_LENGTH - 1;
    strncpy(buffer, d->showstr_vector[d->showstr_page], diff);
    buffer[diff] = '\0';

    for (sb = buffer; *sb; sb++)
      if (*sb == '\x0C')
	*sb = ' ';	/* clear formfeed codes */

    SEND_TO_Q(buffer, d);
    d->showstr_page++;
  }
}
