/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: email.c
 *  Usage: player email handling and validating
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define EMAIL_C

#include "common.h"
#include "descriptor.h"
#include "character.h"

#include "interpreter.h"
#include "handler.h"
#include "db.h"
#include "email.h"

/* Local variables __________________________________________________________ */
lh_Txt_t email_xusers = LIST_CONSTR;
lh_Txt_t email_xhosts = LIST_CONSTR;
int lastqueue = 0;

/* Functions ________________________________________________________________ */

/* -- jr - Apr 14, 2000
 * void EMail_ReadInvalid(void)
 * Reads xusers and xhosts files and stores it in proper variables
 */
void EMail_ReadInvalid(void)
{
  FILE *fp;
  char temp[MAX_LINE_LENGTH];
  Txt *item, *next;

  /* Invalid e-mail users */
  if ((fp = fopen(FILE_XUSERS, "r")) != NULL) {
    SLIST_FOR_SECURE(email_xusers, item, next) {
      SLIST_REMOVE(email_xusers, item);
      free(item->data);
      free(item);
    }
    while (getline(fp, temp, MAX_LINE_LENGTH, ig_empty | strip_nl)) {
      CREATE(item, Txt, 1);
      item->data = strdup(temp);
      SLIST_APPEND(email_xusers, item);
    }
    fclose(fp);
  } else
    log(logError, 0, "couldn't open '%s' for reading: %s",
	FILE_XUSERS, strerror(errno));

  /* Invalid e-mail hosts */
  if ((fp = fopen(FILE_XHOSTS, "r")) != NULL) {
    SLIST_FOR_SECURE(email_xhosts, item, next) {
      SLIST_REMOVE(email_xhosts, item);
      free(item->data);
      free(item);
    }
    while (getline(fp, temp, MAX_LINE_LENGTH, ig_empty | strip_nl)) {
      CREATE(item, Txt, 1);
      item->data = strdup(temp);
      SLIST_APPEND(email_xhosts, item);
    }
    fclose(fp);
  } else
    log(logError, 0, "couldn't open '%s' for reading: %s",
	 FILE_XHOSTS, strerror(errno));
}


/* -- jr - Dec 26, 2000
 * void EMail_WriteInvalid(void)
 * Writes xusers and xhosts files on disk
 */
void EMail_WriteInvalid(void)
{
  FILE *fp;
  Txt *item;

  /* Invalid e-mail users */
  if ((fp = fopen(FILE_XUSERS, "w")) != NULL) {
    SLIST_FOR(email_xusers, item)
      fprintf(fp, "%s\n", item->data);
    fclose(fp);
  } else
    log(logError, 0, "couldn't open '%s' for writing: %s",
	FILE_XUSERS, strerror(errno));

  /* Invalid e-mail hosts */
  if ((fp = fopen(FILE_XHOSTS, "w")) != NULL) {
    SLIST_FOR(email_xhosts, item)
      fprintf(fp, "%s\n", item->data);
    fclose(fp);
  } else
    log(logError, 0, "couldn't open '%s' for writing: %s",
	FILE_XHOSTS, strerror(errno));
}


/* -- jr - Apr 14, 2000
 * int EMail_Parse(char *arg, char *username, char *hostname)
 * Get string from arg, parse it as an e-mail and split it into username
 * and hostname.
 * Returns TRUE if e-mail is valid.
 */
int EMail_Parse(char *arg, char *username, char *hostname)
{
  int i;

  /* skip whitespaces */
  for (; isspace(*arg); arg++);

  /* find username */
  for (i = 0; (*arg && (*arg != '@')); arg++, i++, username++) {
    *username = *arg;

    if (!isalpha(*arg) && !isdigit(*arg) && *arg != '.' && *arg != '-'
	&& *arg != '_')
      return (FALSE);
  }

  *username = '\0';

  if (!i)
    return (FALSE);

  /* skip @ symbol */
  arg++;

  /* find hostname */
  for (i = 0; (*arg); arg++, i++, hostname++) {
    *hostname = *arg;

    if (isalpha(*arg) || isdigit(*arg))
      continue;

    if (i && (*arg == '.' || *arg == '-'))
      continue;

    return (FALSE);
  }

  *hostname = '\0';

  if (!i)
    return (FALSE);

  return (TRUE);
}


/* -- jr - Apr 14, 2000
 * int EMail_Validate(char *username, char *hostname)
 * Validates username and hostname of e-mail.
 * Returns:
 *  0: Valid e-mail.
 *  1: Invalid username.
 *  2: Invalid hostname.
 */
int EMail_Validate(const char *username, const char *hostname)
{
  int i;
  char temp[MAX_INPUT_LENGTH], *s;
  Txt *item;

  /* Check for valid username */
  for (i = 0; username[i]; i++)
    temp[i] = LOWER(username[i]);
  temp[i] = '\0';

  SLIST_FOR(email_xusers, item)
    if (!strcmp(temp, item->data))
      return (1);

  /* Check for valid hostname */
  for (i = 0; hostname[i]; i++)
    temp[i] = LOWER(hostname[i]);
  temp[i] = '\0';

  /*
   * The algorithm to check if the email hostname input is in exclude-list
   * is:
   *   - For each entry in host list, do:
   *     - If no part of the entry is found on the input, then skip;
   *     - (else) If the part found does not close the input, then skip;
   *     - (else) If the part found is not the beginning of the input and
   *       the preceding character is not dot (.), then skip;
   *     - else, reject.
   *
   * This avoids the entry 'yahoo.com' to hit input 'yahoo.com.br' or
   * 'myyahoo.com', but 'my.yahoo.com' stills affected. It is like if each
   * entry acted as two ban-like statements: 'yahoo.com' and '*.yahoo.com'.
   *
   *   -- jr - May 22, 2002
   */
  SLIST_FOR(email_xhosts, item) {
    if ((s = strstr(temp, item->data)) == NULL)
      continue;
    if (s[strlen(item->data)] != '\0')
      continue;
    if (s != &temp[0] && s[-1] != '.')
      continue;

    return (2);
  }

  for (i = 0; hostname[i]; i++)
    if (isalpha(hostname[i]))
      return (0);	// Hostname has at least one alpha character

  return (2);		// No alpha characters, probabily an IP address
}


/* -- jr - May 06, 2000
 * int EMail_Queue(const char *message, const char *recipient)
 * Stores new e-mail message on queue for sending.
 */
int EMail_Queue(const char *message, const char *recipient)
{
  static const char smtp_program[] = "vitalia-smtp";

  FILE *fl;
  char fname[256];
  int frk;

  sprintf(fname, "%sM-%lx.%04x", DIR_EMAIL, boot_time, lastqueue);
  if (!(fl = fopen(fname, "w"))) {
    log(logError, 0, "Can't create e-mail file '%s': %s", fname, strerror(errno));
    return (1);
  }
  fprintf(fl, "MSGID %lx.%04x@%s\r\n", boot_time, lastqueue, mud.host);
  fprintf(fl, "FROM  %s\r\n", mud.admin_mail ? mud.admin_mail : mud.mail);
  fprintf(fl, "TO    %s\r\n", recipient);
  fprintf(fl, "DATE  %ld\r\n\r\n", time(NULL));

  fprintf(fl, "From: \"%s\" <%s>\r\n", mud.name, mud.mail);

  if (mud.reply_mail && *mud.reply_mail)
    fprintf(fl, "Reply-To: \"%s\" <%s>\r\n", mud.name, mud.reply_mail);

  fputs(message, fl);
  fclose(fl);

  lastqueue++;

  frk = fork();
  if (frk < 0) {
    log(logError, 0, "Error sending message, couldn't fork: %s", strerror(errno));
    log(logError, 0, "E-mail message remains stored on %s.", fname);
    return (1);
  }

  if (frk == 0) {
    /* Child */
    execlp(smtp_program, smtp_program, fname, NULL);
    log(logError, 0, "Error running vitalia-smtp: %s", strerror(errno));
    log(logError, 0, "E-mail message remains stored on %s.", fname);
    exit(127);
  }

  return (0);
}
