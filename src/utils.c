/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: utils.c
 *  Usage: various internal functions of a utility nature
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#define UTILS_C
#include "common.h"
#include "socket.h"
#include "descriptor.h"
#include "character.h"
#include "player.h"
#include "room.h"
#include "object.h"

#include "constants.h"
#include "spells.h"
#include "db.h"
#include "handler.h"
#include "interpreter.h"
#include "color.h"


/* External variable prototypes _____________________________________________ */
extern FILE *logfl;

/* Number utils _____________________________________________________________ */
/* creates a random number in interval [from;to] */
int number(int from, int to) {
  if (from > to) {
    int tmp = from;
    from = to;
    to = tmp;
  }

  return ((random() % (to - from + 1)) + from);
}

int dice(int number, int size) {
  int sum = 0;

  if (size <= 0 || number <= 0)
    return (0);

  while (number-- > 0)
    sum += ((random() % size) + 1);

  return (sum);
}


/*
 * Parse ip address & netmask.
 * Input forms:
 *	"127.0.0.1", "127.0.0.1/24", "127.0.0.1/255.255.255.0"
 *	"7f000001", "7f000001/24", "7f000001/ffffff00"
 */
int ip_addr(const char *txt, in_addr_t *addr, in_addr_t *mask) {
  char buf[MAX_INPUT_LENGTH];
  char *p;

  struct in_addr inaddr;
  in_addr_t myaddr;

  int is_dec(const char *s) {
    int parts = 1;

    if (*s == '\0')
      return (0);

    for (; *s; s++) {
      if (*s == '.') {
	if (++parts > 4)
	  return (0);
      } else if (!isdigit(*s))
	return (0);
    }

    return (parts);
  }

  int is_hex(const char *s) {
    int i;

    if (strlen(s) != 8)
      return (false);
    for (i = 0; s[i]; i++)
      if (!isxdigit(s[i]))
	return (false);
    return (true);
  }

  strcpy(buf, txt);
  if ((p = strchr(buf, '/')))
    *(p++) = '\0';

  if (is_hex(buf)) {
    if (sscanf(buf, "%8lx", (unsigned long *) &myaddr) == 0)
      return (0);
    *addr = myaddr;
    *mask = 0xFFFFFFFFul;
  } else if (is_dec(buf) == 4) {
    if (!SUCCESS(parse_ip(buf, &inaddr)))
      return (0);
    *addr = ntohl(inaddr.s_addr);
    *mask = 0xFFFFFFFFul;
  } else
    return (0);

  if (p == NULL || *p == '\0')
    return (1);

  if (is_hex(p)) {
    if (sscanf(p, "%8lx", (unsigned long *) &myaddr) == 0)
      return (0);
    *mask = myaddr;
  } else if (is_dec(p) == 4) {
    if (!SUCCESS(parse_ip(p, &inaddr)))
      return (0);
    *mask = ntohl(inaddr.s_addr);
  } else if (strlen(p) <= 2 && is_number(p)) {
    int dmask = atoi(p);

    if (dmask == 0)
      *mask = 0x0ul;
    else if (dmask >= 1 && dmask <= 32)
      *mask = 0xFFFFFFFFul << (32 - dmask);
    else
      return (0);
  } else
    return (0);

  return (2);
}

/*
 * Returns big values in abbreviated form (e.g. 2.0M).
 */
#define KILO  1024
#define MEGA  1048576
char *abbr_num(unsigned long long val) {
  static char r[64];
  const char *units[] = { " ", "K", "M", "G", "T", "P", "E", "Z", "Y" };

  int u = 0;
  double v;

  while (val >= MEGA) {
    val /= KILO;		// Low precision conversion, to fit v
    u++;
  }

  v = (double) val;

  while (v >= KILO) {
    v /= (float) KILO;		// High precision
    u++;
  }

  if (u == 0 || v >= 100)
    sprintf(r, "%4.0f", v);
  else if (v >= 10)
    sprintf(r, "%4.1f", v);
  else
    sprintf(r, "%4.2f", v);

  strcat(r, units[u]);

  return (r);
}


/* Parsing utilities ________________________________________________________ */
/*
 * searches an array of strings for a target string.  "exact" can be
 * 0 or non-0, depending on whether or not the match must be exact for
 * it to be returned.  Returns -1 if not found; 0..n otherwise.  Array
 * must be terminated with a NULL so it knows to stop searching.
 */
int search_block(char *arg, const char *list[], int exact) {
  register int i, l;

  /*  We used to have \r as the first character on certain array items to
   *  prevent the explicit choice of that point.  It seems a bit silly to
   *  dump control characters into arrays to prevent that, so we'll just
   *  check in here to see if the first character of the argument is '!',
   *  and if so, just blindly return a '-1' for not found. - ae.
   *
   *  Changed to '*', to avoid conflict with flags like !MOB, !SUMMON, etc.
   *  -- jr
   */
  if (*arg == '*')
    return (-1);

  /* Make into lower case, and get length of string */
  for (l = 0; arg[l]; l++)
    arg[l] = LOWER(arg[l]);

  if (exact) {
    for (i = 0; list[i]; i++)
      if (!strcasecmp(arg, list[i]))
	return (i);
  } else {
    if (!l)
      l = 1;		// Avoid "" to match the first available string
    for (i = 0; list[i]; i++)
      if (!strncasecmp(arg, list[i], l))
	return (i);
  }

  return (-1);
}


int is_number(const char *str) {
  while (*str)
    if (!isdigit(*(str++)))
      return (0);

  return (1);
}


/*
 * Function to skip over the leading spaces of a string.
 */
void skip_spaces(char **string) {
  for (; **string && isspace(**string); (*string)++);
}

void next_word(char **string) {
  for (; **string && !isspace(**string); (*string)++);
  for (; **string && isspace(**string); (*string)++);
}


/*
 * Given a string, change all instances of double dollar signs ($$) to
 * single dollar signs ($).  When strings come in, all $'s are changed
 * to $$'s to avoid having users be able to crash the system if the
 * inputted string is eventually sent to act().  If you are using user
 * input to produce screen output AND YOU ARE SURE IT WILL NOT BE SENT
 * THROUGH THE act() FUNCTION (i.e., do_gecho, do_title, but NOT do_say),
 * you can call delete_doubledollar() to make the output look correct.
 *
 * Modifies the string in-place.
 */
char *delete_doubledollar(char *string) {
  char *read, *write;

  /* If the string has no dollar signs, return immediately */
  if ((write = strchr(string, '$')) == NULL)
    return (string);

  /* Start from the location of the first dollar sign */
  read = write;

  while (*read)	  /* Until we reach the end of the string... */
    if ((*(write++) = *(read++)) == '$') /* copy one char */
      if (*read == '$')
	read++; /* skip if we saw 2 $'s in a row */

  *write = '\0';

  return (string);
}


int fill_word(char *argument) {
  return (search_block(argument, fill, TRUE) >= 0);
}


int reserved_word(char *argument) {
  return (search_block(argument, reserved, TRUE) >= 0);
}


/*
 * copy the first non-fill-word, space-delimited argument of 'argument'
 * to 'first_arg'; return a pointer to the remainder of the string.
 */
char *one_argument(char *argument, char *first_arg) {
  char *begin = first_arg;

  if (!argument) {
    log(logError, 0, "one_argument received a NULL pointer!");
    *first_arg = '\0';
    return (NULL);
  }

  do {
    skip_spaces(&argument);

    first_arg = begin;
    while (*argument && !isspace(*argument)) {
      *(first_arg++) = LOWER(*argument);
      argument++;
    }

    *first_arg = '\0';
  } while (fill_word(begin));

  return (argument);
}


/*
 * one_word is like one_argument, except that words in quotes ("") are
 * considered one word.
 * XXX: Cleanup
 */
char *one_word(char *argument, char *first_arg) {
  char *begin = first_arg;

/*
  do {
 */
    skip_spaces(&argument);

    first_arg = begin;

    if (*argument == '\"') {
      argument++;
      while (*argument && *argument != '\"') {
        *(first_arg++) = LOWER(*argument);
        argument++;
      }
      argument++;
    } else {
      while (*argument && !isspace(*argument)) {
        *(first_arg++) = LOWER(*argument);
        argument++;
      }
    }

    *first_arg = '\0';
/*
  } while (fill_word(begin));
 */

  return (argument);
}


/* same as one_argument except that it doesn't ignore fill words */
char *any_one_arg(char *argument, char *first_arg) {
  skip_spaces(&argument);

  while (*argument && !isspace(*argument)) {
    *(first_arg++) = LOWER(*argument);
    argument++;
  }

  *first_arg = '\0';

  return (argument);
}


/*
 * Same as one_argument except that it takes two args and returns the rest;
 * ignores fill words
 */
char *two_arguments(char *argument, char *first_arg, char *second_arg) {
  return (one_argument(one_argument(argument, first_arg), second_arg)); /* :-) */
}


/*
 * determine if a given string is an abbreviation of another
 * (now works symmetrically -- JE 7/25/94)
 *
 * that was dumb.  it shouldn't be symmetrical.  JE 5/1/95
 *
 * returns 1 if arg1 is an abbreviation of arg2
 */
int is_abbrev(const char *arg1, const char *arg2) {
  if (!*arg1)
    return (0);

  for (; *arg1 && *arg2; arg1++, arg2++)
    if (LOWER(*arg1) != LOWER(*arg2))
      return (0);

  if (!*arg1)
    if (!*arg2)
      return (2);
    else
      return (1);
  else
    return (0);
}


/*
 * Determine if substr is part of src.
 * -- jr - May 16, 2001
 */
int is_substr(const char *substr, const char *src) {
  const char *s, *t;

  for (; *src; src++) {
    for (s = src, t = substr; *s && *t && LOWER(*s) == LOWER(*t); s++, t++);
    if (*t == '\0')
      return (true);
  }
  return (false);
}


/* return first space-delimited token in arg1; remainder of string in arg2 */
void half_chop(char *string, char *arg1, char *arg2) {
  char *temp;

  temp = any_one_arg(string, arg1);
  skip_spaces(&temp);
  strcpy(arg2, temp);
}


/*
 * Translates a namelist or a string to be used by isname().
 */
char *transl_name(char *string) {
  char *s = string;

  if (!string)			/* Handle NULL */
    return (string);

  for (; *s; s++) {
    if ((unsigned) *s < 0x80)
      *s = LOWER(*s);
    else
      *s =
	*s == 'à' || *s == 'á' || *s == 'â' || *s == 'ã' || *s == 'ä' || *s == 'å' ? 'a' :
	*s == 'À' || *s == 'Á' || *s == 'Â' || *s == 'Ã' || *s == 'Ä' || *s == 'Å' ? 'a' :
	*s == 'è' || *s == 'é' || *s == 'ê' || *s == 'ë' ? 'e' :
	*s == 'È' || *s == 'É' || *s == 'Ê' || *s == 'Ë' ? 'e' :
	*s == 'ì' || *s == 'í' || *s == 'î' || *s == 'ï' ? 'i' :
	*s == 'Ì' || *s == 'Í' || *s == 'Î' || *s == 'Ï' ? 'i' :
	*s == 'ò' || *s == 'ó' || *s == 'ô' || *s == 'õ' || *s == 'ö' ? 'o' :
	*s == 'Ò' || *s == 'Ó' || *s == 'Ô' || *s == 'Õ' || *s == 'Ö' ? 'o' :
	*s == 'ù' || *s == 'ú' || *s == 'û' || *s == 'ü' ? 'u' :
	*s == 'Ù' || *s == 'Ú' || *s == 'Û' || *s == 'Ü' ? 'u' :
	*s == 'ç' || *s == 'Ç' ? 'c' :
	*s == 'ñ' || *s == 'Ñ' ? 'n' : '?';
  }

  return (string);
}


/*
 * Check if the given namelist contains repeated names.
 */
int check_dbl_names(const char *string) {
  const char *this_word, *next_word, *s, *t;

  if (!string)
    return (0);

  for (this_word = string; ; this_word = next_word) {
    t = this_word;
    while (*t && !isspace(*t)) t++;
    while (*t && isspace(*t)) t++;

    if (*(next_word = t) == '\0')
      return (0);

    while (*t) {
      for (s = this_word; *t && !isspace(*t) && *s == *t; s++, t++);

      if (*t == '\0' || isspace(*t))
	if (isspace(*s))
	  return (1);

      while (*t && !isspace(*t)) t++;
      while (*t && isspace(*t)) t++;
    }
  }
}


/* Text utils _______________________________________________________________ */
/*
 * Capitalize first character in a string.
 */
char *CAP(char *txt) {
  char *s;

  if ((s = ColorSkip(txt)) != '\0')
    *s = UPPER(*s);
  return (s);
}

/*
 * Strips \r\n from end of string.
 */
void prune_crlf(char *txt) {
  int i;

  if ((i = strlen(txt)) <= 0)
    return;

  for (i-- ; txt[i] == '\n' || txt[i] == '\r'; i--)
    txt[i] = '\0';
}


/*
 * Middle-cases a string.
 * e.g: "MUD", "mud" or "mUd" will become "Mud".
 */
void middle_case(char *txt) {
  if (*txt == '\0')
    return;

  *txt = UPPER(*txt);

  while (*(++txt) != '\0')
    *txt = LOWER(*txt);
}


/* -- jr - Jun 22, 2000
 * first_line(src, dst)
 * Reads src and put the first '\r' or '\n'-terminated line on dst.
 * Returns the number of bytes on that line.
 */
int first_line(const char *src, char *dst) {
  int i;

  *dst = '\0';

  if (!src || !*src)
    return (0);

  for (i = 0; (dst[i] = src[i]); i++)
    if (ISNEWL(dst[i])) {
      dst[i] = '\0';
      break;
    }

  return (i);
}


const char *ordinal_suffix(int number) {
  const char *suf = "th";

  if (((number % 100) / 10) != 1) {
    switch (number % 10) {
      case 1:
	suf = "st";
	break;
      case 2:
	suf = "nd";
	break;
      case 3:
	suf = "rd";
	break;
    }
  }

  return (suf);
}


/* -- Jun 01, 2001 - jr
 * Parse backslash codes on a string.
 */
void parse_backslash(char *buf, const char *txt) {
  for (; *txt; txt++) {
    if (*txt == '\\') {
      txt++;

      if (*txt == '\0')
	break;
      else if (*txt == '\\')
	*(buf++) = '\\';
      else if (*txt == 'n') {
	*(buf++) = '\r';
	*(buf++) = '\n';
      } else if (*txt == 't')
	*(buf++) = '\t';
      else if (*txt == 'a')
	*(buf++) = '\a';
    } else
      *(buf++) = *txt;
  }

  *buf = '\0';
}


/*
 * Erase any ~'s inserted by people in the editor.  This prevents anyone
 * using online creation from causing parse errors in the world files.
 * Derived from an idea by Sammy <samedi@dhc.net> (who happens to like
 * his tildes thank you very much.), -gg 2/20/98
 */
void smash_tilde(char *str) {
  if (str)
    while ((str = strchr(str, '~')) != NULL)
      *str = ' ';
}


/* File utils________________________________________________________________ */
/*
 * the "touch" command, essentially.
 */
int touch(const char *path) {
  FILE *fl;

  if (!(fl = fopen(path, "a"))) {
    log(logError, 0, "%s: %s", path, strerror(errno));
    return (-1);
  } else {
    fclose(fl);
    return (0);
  }
}


/*
 * get_line reads the next non-blank line off of the input stream.
 * The newline character is removed from the input.  Lines which begin
 * with '*' are considered to be comments.
 *
 * Returns the number of lines advanced in the file.
 *
 * NOTE: This is deprecated by getline().
 */
int get_line(FILE * fl, char *buf) {
  char temp[256];
  int lines = 0;
  int sl;

  do {
    if (!fgets(temp, 256, fl))
      return (0);
    lines++;
  } while (*temp == '*' || *temp == '\n');

  /* Last line of file doesn't always have a \n, but it should. */
  sl = strlen(temp);
  if (sl > 0 && temp[sl - 1] == '\n')
    temp[sl - 1] = '\0';

  strcpy(buf, temp);
  return (lines);
}


int getline(FILE *fl, char *buf, size_t len, int flags) {
  *buf = '\0';

  while (true) {
    if (fgets(buf, len, fl) == NULL || feof(fl))
      return (false);
    if (IS_SET(flags, ig_empty) && ISNEWL(buf[0]))
      continue;
    if (IS_SET(flags, ig_hashed) && buf[0] == '#')
      continue;
    break;
  }

  if (IS_SET(flags, strip_nl)) {
    int i = strlen(buf) - 1;
    while (ISNEWL(buf[i]))
      buf[i--] = '\0';
  }

  return (true);
}


int getline_l(FILE *fl, int *linenum, char *buf, size_t len, int flags) {
  *buf = '\0';

  while (true) {
    if (linenum)
      (*linenum)++;
    if (fgets(buf, len, fl) == NULL || feof(fl))
      return (false);
    if (IS_SET(flags, ig_empty) && ISNEWL(buf[0]))
      continue;
    if (IS_SET(flags, ig_hashed) && buf[0] == '#')
      continue;
    break;
  }

  if (IS_SET(flags, strip_nl)) {
    int i = strlen(buf) - 1;
    while (ISNEWL(buf[i]))
      buf[i--] = '\0';
  }

  return (true);
}


int getstring(FILE *fl, char **buf) {
  char *ptr, tmp[520];
  int done = 0;
  vmString str;

  vmStrInit(&str);

  while (!done) {
    if (fgets(tmp, 512, fl) == NULL) {
      vmStrFree(&str);
      return (false);
    }

    if ((ptr = strchr(tmp, '~'))) {
      *ptr = '\0';
      done = 1;
    } else if ((ptr = strchr(tmp, '\n'))) {
      *(ptr++) = '\r';
      *(ptr++) = '\n';
      *ptr = '\0';
    }

    vmStrCat(&str, tmp);
  }

  if (str.strlen)
    *buf = vmStrGet(&str);
  else {
    *buf = NULL;
    vmStrFree(&str);
  }

  return (true);
}


int getstring_l(FILE *fl, int *linenum, char **buf, size_t *len) {
  char *ptr, tmp[520];
  int done = 0;
  vmString str;

  vmStrInit(&str);

  while (!done) {
    if (linenum)
      (*linenum)++;
    if (fgets(tmp, 512, fl) == NULL) {
      vmStrFree(&str);
      return (false);
    }

    if ((ptr = strchr(tmp, '~'))) {
      *ptr = '\0';
      done = 1;
    } else if ((ptr = strchr(tmp, '\n'))) {
      *(ptr++) = '\r';
      *(ptr++) = '\n';
      *ptr = '\0';
    }

    vmStrCat(&str, tmp);
  }

  if (len)
    *len += str.strlen + 1;

  if (str.strlen)
    *buf = vmStrGet(&str);
  else {
    *buf = NULL;
    vmStrFree(&str);
  }

  return (true);
}


/* Type & bitvector utils ___________________________________________________ */
int checktype(int type, const char *list[]) {
  int nr = 0;

  while (type > 0 && list[nr]) {
    nr++;
    type--;
  }

  if (list[nr] && isalpha(*list[nr]))
    return (true);
  else
    return (false);
}


int checkbits(bitvector_t bitvector, const char *list[]) {
  int nr;

  for (nr = 0; bitvector; bitvector >>= 1) {
    if (IS_SET(bitvector, BIT(0)))
      if (!list[nr] || !isalpha(*list[nr]))
	return (false);
    if (list[nr])
      nr++;
  }

  return (true);
}


int checkbits_x(unsigned char *bitvector, size_t sz, const char *list[]) {
  int i, nr;

  for (i = 0, nr = 0; i < (sz * 8); i++) {
    if (CHK(bitvector, i))
      if (!list[nr] || !isalpha(*list[nr]))
	return (false);
    if (list[nr])
      nr++;
  }

  return (true);
}


void sprintbit(bitvector_t bitvector, const char *names[], char *result) {
  int nr, bnr;

  *result = '\0';

  for (nr = 0, bnr = 0; bitvector; bitvector >>= 1, bnr++) {
    if (IS_SET(bitvector, 1)) {
      if (names[nr]) {
	strcat(result, names[nr]);
	strcat(result, " ");
      } else
	sprintf(END_OF(result), "BIT%02d ", bnr);
    }
    if (names[nr])
      nr++;
  }

  if (!*result)
    strcpy(result, "-- ");
}


void sprintbit_x(unsigned char *bitvector, size_t sz, const char *names[],
		 char *result) {
  int i, nr;
  char *s = result;

  for (i = 0, nr = 0; i < (sz * 8); i++) {
    if (CHK(bitvector, i)) {
      if (names[nr])
	s += sprintf(s, "%s ", names[nr]);
      else
	s += sprintf(s, "BIT%02d ", i);
    }
    if (names[nr])
      nr++;
  }

  if (s == result)
    strcpy(result, "-- ");
}


void sprintbits(bitvector_t value, const char *list[], char *result) {
  int i;

  for (i = 0; list[i]; i++) {
    if (!isalpha(*list[i]) && !isdigit(*list[i]))	/* reserved values */
      continue;

    if (value & (1 << i))
      *result = *list[i];
    else
      *result = '-';
    result++;
  }

  *result = '\0';
}


void sprinttype(int type, const char *names[], char *result) {
  int nr = 0;
  int tnr = type;

  while (tnr > 0 && names[nr]) {
    tnr--;
    nr++;
  }

  if (names[nr])
    strcpy(result, names[nr]);
  else
    sprintf(result, "TYPE%02d", type);
}


/* Time utils _______________________________________________________________ */
/*
 * Calculate the REAL time passed over the last t2-t1 centuries (secs)
 */
struct time_info_data *real_time_passed(time_t t2, time_t t1)
{
  long secs;
  static struct time_info_data now;

  secs = (long) (t2 - t1);

  now.hours = (secs / SECS_PER_REAL_HOUR) % 24;	/* 0..23 hours */
  secs -= SECS_PER_REAL_HOUR * now.hours;

  now.day = (secs / SECS_PER_REAL_DAY);	/* 0..34 days  */
  /* secs -= SECS_PER_REAL_DAY * now.day; - Not used. */

  now.month = -1;
  now.year = -1;

  return (&now);
}


/*
 * Calculate the MUD time passed over the last t2-t1 centuries (secs)
 */
struct time_info_data *mud_time_passed(time_t t2, time_t t1)
{
  long secs;
  static struct time_info_data now;

  secs = (long) (t2 - t1);

  now.hours = (secs / SECS_PER_MUD_HOUR) % 24;	/* 0..23 hours */
  secs -= SECS_PER_MUD_HOUR * now.hours;

  now.day = (secs / SECS_PER_MUD_DAY) % 35;	/* 0..34 days  */
  secs -= SECS_PER_MUD_DAY * now.day;

  now.month = (secs / SECS_PER_MUD_MONTH) % 17;	/* 0..16 months */
  secs -= SECS_PER_MUD_MONTH * now.month;

  now.year = (secs / SECS_PER_MUD_YEAR);	/* 0..XX? years */

  return (&now);
}


struct time_info_data *age(Character *ch)
{
  static struct time_info_data player_age;

  if (IS_PC(ch))
    player_age = *mud_time_passed(time(NULL), PLAYER(ch)->time.birth);
  else {
    player_age.hours = 0;
    player_age.day = 0;
    player_age.month = 0;
    player_age.year = 0;
  }

  player_age.year += 17;	/* All players start at 17 */

  return (&player_age);
}


/*
 * code to return the time difference between a and b (a-b).
 * always returns a nonnegative value (floors at 0).
 */
void timediff(struct timeval *rslt, struct timeval *a, struct timeval *b)
{
  if (a->tv_sec < b->tv_sec)
    *rslt = null_time;
  else if (a->tv_sec == b->tv_sec) {
    if (a->tv_usec < b->tv_usec)
      *rslt = null_time;
    else {
      rslt->tv_sec = 0;
      rslt->tv_usec = a->tv_usec - b->tv_usec;
    }
  } else {			/* a->tv_sec > b->tv_sec */
    rslt->tv_sec = a->tv_sec - b->tv_sec;
    if (a->tv_usec < b->tv_usec) {
      rslt->tv_usec = a->tv_usec + 1000000 - b->tv_usec;
      rslt->tv_sec--;
    } else
      rslt->tv_usec = a->tv_usec - b->tv_usec;
  }
}


/*
 * Add 2 time values.
 *
 * Patch sent by "d. hall" <dhall@OOI.NET> to fix 'static' usage.
 */
void timeadd(struct timeval *rslt, struct timeval *a, struct timeval *b)
{
  rslt->tv_sec = a->tv_sec + b->tv_sec;
  rslt->tv_usec = a->tv_usec + b->tv_usec;

  while (rslt->tv_usec >= 1000000) {
    rslt->tv_usec -= 1000000;
    rslt->tv_sec++;
  }
}


/* "follow" utils ___________________________ (possibly movement.c) _________ */
/*
 * Check if making CH follow VICTIM will create an illegal
 * Follow "Loop/circle"
 */
bool circle_follow(Character *ch, Character *victim)
{
  Character *k;

  for (k = victim; k; k = k->master) {
    if (k == ch)
      return (TRUE);
  }

  return (FALSE);
}


/*
 * Called when stop following persons, or stopping charm
 * This will NOT do if a character quits/dies!!
 */
void stop_follower(Character *ch)
{
  Follower *j, *k;

  if (ch->master == NULL) {
    core_dump();
    return;
  }

  if (AFF_FLAGGED(ch, AFF_CHARM)) {
    act("Você percebe que $N é $X(um,uma) estúpid$R!", FALSE, ch, 0, ch->master, TO_CHAR);
    act("$n percebe que $N é $X(um,uma) estúpid$R!", FALSE, ch, 0, ch->master, TO_NOTVICT);
    if (CAN_SEE(ch->master, ch))
      act("$n não gosta de você!", FALSE, ch, 0, ch->master, TO_VICT);
    if (affected_by_spell(ch, SPELL_CHARM))
      affect_from_char(ch, SPELL_CHARM);
  } else {
    act("Você deixa de seguir $N.", FALSE, ch, 0, ch->master, TO_CHAR);
    act("$n deixa de seguir $N.", TRUE, ch, 0, ch->master, TO_NOTVICT);
    if (CAN_SEE(ch->master, ch))
      act("$n deixa de seguir você.", TRUE, ch, 0, ch->master, TO_VICT);
  }

  if (ch->master->followers->follower == ch) {	/* Head of follower-list? */
    k = ch->master->followers;
    ch->master->followers = k->next;
    free(k);
  } else {			/* locate follower who is not head of list */
    for (k = ch->master->followers; k->next->follower != ch; k = k->next);

    j = k->next;
    k->next = j->next;
    free(j);
  }

  ch->master = NULL;
  CLR(AFF_FLAGS(ch), AFF_CHARM);
  CLR(AFF_FLAGS(ch), AFF_GROUP);
}


/*
 * Called when a character that follows/is followed dies
 */
void die_follower(Character *ch)
{
  Follower *j, *k;

  if (ch->master)
    stop_follower(ch);

  for (k = ch->followers; k; k = j) {
    j = k->next;
    stop_follower(k->follower);
  }
}


/*
 * Do NOT call this before having checked if a circle of followers
 * will arise. CH will follow leader
 */
void add_follower(Character *ch, Character *leader)
{
  Follower *k;

  if (ch->master) {
    core_dump();
    return;
  }

  ch->master = leader;

  CREATE(k, Follower, 1);

  k->follower = ch;
  k->next = leader->followers;
  leader->followers = k;

  act("Você agora irá seguir $N.", FALSE, ch, 0, leader, TO_CHAR);
  if (CAN_SEE(leader, ch))
    act("$n começa a seguir você.", TRUE, ch, 0, leader, TO_VICT);
  act("$n começa a seguir $N.", TRUE, ch, 0, leader, TO_NOTVICT);
}


/* Misc utils _______________________________________________________________ */
int get_filename(const char *orig_name, char *filename, int mode)
{
  const char *prefix, *middle, *suffix;
  char name[64], *ptr;

  if (orig_name == NULL || *orig_name == '\0' || filename == NULL) {
    log(logError, 0, "NULL pointer or empty string passed to get_filename(), %p or %p.",
	orig_name, filename);
    return (0);
  }

  switch (mode) {
    case CRASH_FILE:
      prefix = DIR_PLROBJS;
      suffix = SUF_OBJS;
      break;
    case ALIAS_FILE:
      prefix = DIR_PLRALIAS;
      suffix = SUF_ALIAS;
      break;
    case ETEXT_FILE:
      prefix = DIR_PLRTEXT;
      suffix = SUF_TEXT;
      break;
    case MAIL_FILE:
      prefix = DIR_PLRMAIL;
      suffix = SUF_MAIL;
      break;
    default:
      return (0);
  }

  strcpy(name, orig_name);
  for (ptr = name; *ptr; ptr++)
    *ptr = LOWER(*ptr);

  switch (LOWER(*name)) {
    case 'a':  case 'b':  case 'c':  case 'd':  case 'e':
      middle = "A-E";
      break;
    case 'f':  case 'g':  case 'h':  case 'i':  case 'j':
      middle = "F-J";
      break;
    case 'k':  case 'l':  case 'm':  case 'n':  case 'o':
      middle = "K-O";
      break;
    case 'p':  case 'q':  case 'r':  case 's':  case 't':
      middle = "P-T";
      break;
    case 'u':  case 'v':  case 'w':  case 'x':  case 'y':  case 'z':
      middle = "U-Z";
      break;
    default:
      middle = "ZZZ";
      break;
  }

  sprintf(filename, "%s%s/%s.%s", prefix, middle, name, suffix);
  return (1);
}


/*
 * This function (derived from basic fork(); abort(); idea by Erwin S.
 * Andreasen) causes your MUD to dump core (assuming you can) but
 * continue running.  The core dump will allow post-mortem debugging
 * that is less severe than assert();  Don't call this directly as
 * core_dump_unix() but as simply 'core_dump()'.
 */
void core_dump_real(const char *who, int line)
{
  log(logError, 0, "Assertion failed at %s:%d!", who, line);
  sleep(1);

#if 1
  /* These would be duplicated otherwise...make very sure. */
  fflush(stdout);
  fflush(stderr);
  fflush(logfl);
  fflush(player_fl);

  fflush(NULL);

  /*
   * Kill the child so the debugger or script doesn't think the MUD
   * crashed.  The 'autorun' script would otherwise run it again.
   */
  if (fork() == 0)
    abort();
#endif
}


int is_important(Character *ch)
{
  return (GET_IDNUM(ch) >= 1 && GET_IDNUM(ch) <= 4);
}


/* -- jr - 11/08/99 */
void auto_karma(Character *ch, int kp)
{
  if (GET_LEVEL(ch) >= LVL_DEMIGOD)
    return;

  if (kp == 0) {
    log(logError, 0, "Invalid kp passed to auto_karma()");
    return;
  }

  GET_KARMA(ch) += kp;
  GET_KARMA(ch) = MAX(-100, MIN(100, GET_KARMA(ch)));
  save_char(ch);

  if (kp > 0)
    log(logBrf | logFile, LVL_DEMIGOD, "Karma: %s (lev %d) wins %d points.",
	GET_NAME(ch), GET_LEVEL(ch), kp);
  else
    log(logBrf | logFile, LVL_DEMIGOD, "Karma: %s (lev %d) loses %d points.",
	GET_NAME(ch), GET_LEVEL(ch), -kp);
}

/* -- jr - 24/08/99 * Some small changes */
void do_newbie_equip(Character *ch, int give_msg)
{
  ObjProto *opr;
  Object *obj;

  int i;

  const int initgold = 1000;
  const obj_vnum initeq[] = {
     3043,	// a leather jacket
     3076,	// a leather cap
     3081,	// a pair of leather pants
     3103,	// a bottle
     3010,	// a bread
     3500,	// a small sword
    NOTHING
  };

  for (i = 0; initeq[i] != NOTHING; i++) {
    if (!(opr = get_obj_by_vnum(initeq[i])))
      continue;
    obj = create_object(opr);
    obj_to_char(obj, ch);
    if (give_msg)
      act("Os Deuses lhe dão $p.", FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
  }

  if (initgold) {
    GET_GOLD(ch) += initgold;
    if (give_msg)
      ch_printf(ch, "Os Deuses lhe dão %d moedas de ouro.", initgold);
  }
}


 /*
int can_see_obj(Character *ch, Object *obj)
{
  if (AFF_FLAGGED(ch, AFF_BLIND))
    return (FALSE);
  if (!PRF_FLAGGED(ch, PRF_HOLYLIGHT)) {
    if (IS_DARK(IN_ROOM(ch)) && !AFF_FLAGGED(ch, AFF_INFRAVISION))
      return (FALSE);
    if (OBJ_FLAGGED(obj, ITEM_INVISIBLE) && !AFF_FLAGGED(ch, AFF_DETECT_INVIS))
      return (FALSE);
  }
  // TODO: Recurse
}
 */
