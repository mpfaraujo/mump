/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: text.c
 *  Usage: Text manipulation functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "color.h"

/* Constants ________________________________________________________________ */
/* vmString constants */
#define STR_CLUSTER	     32
#define STR_BIGCLUSTER	   1024
/* columns constants */
#define MAX_COLUMNS	     12

/* Macros ___________________________________________________________________ */
#define is_point(c)	((c) == '.' || (c) == '!' || (c) == '?')
#define is_comma(c)	((c) == ',' || (c) == ';' || (c) == ':')
#define is_space(c)	((c) == ' ' || (c) == '\t')
#define is_newl(c)	((c) == '\n')
#define is_ccode(c)	((c) == '&')
#define is_ccodet(c)	((c) == '+' || (c) == '-')

/* Local enums ______________________________________________________________ */
typedef enum sfmt_states {
  sfmt_none,		// Normal character
  sfmt_space,		// Got a space: Ignore additional spaces
  sfmt_newline,		// Got a newline inside phrase: Maybe end of phrase?
  sfmt_point,		// Got a point (.!?): Cap next character
  sfmt_phrase,		// Space after point: End of phrase.
  sfmt_phrase_newl,	// Newline after point: End of phrase or paragraph.
  sfmt_paragraph,	// Two newlines: New paragraph.
  sfmt_begin		// Begin of text
} sfState;

typedef enum sfmt_colors {
  sfmt_nocolor,
  sfmt_color,
  sfmt_colortype
} sfColor;

/* Local function prototypes ________________________________________________ */
static size_t vmStrSize(size_t sz);
static void prtc(char c, int count);
static void prtstr(const char *str, int count);
static void linebreak(const char *newline);
static const char *rangematch(const char *p, char t);

/* Local constants __________________________________________________________ */
struct {
  int perc;
  const char *fwd;
  const char *rev;
  char clr;
  char clrmx;
} gauge_table[] = {
  { 95, ">>>>>>>>>>", "<<<<<<<<<<", 'B', 'R' },
  { 85, ">>>>>>>>>-", "-<<<<<<<<<", 'b', 'R' },
  { 75, ">>>>>>>>--", "--<<<<<<<<", 'G', 'r' },
  { 65, ">>>>>>>---", "---<<<<<<<", 'g', 'Y' },
  { 55, ">>>>>>----", "----<<<<<<", 'g', 'y' },
  { 45, ">>>>>-----", "-----<<<<<", 'y', 'y' },
  { 35, ">>>>------", "------<<<<", 'y', 'g' },
  { 25, ">>>-------", "-------<<<", 'Y', 'g' },
  { 15, ">>--------", "--------<<", 'r', 'G' },
  {  5, ">---------", "---------<", 'R', 'b' },
  {  0, "----------", "----------", 'R', 'B' },
  { -1, "    ??    ", "    ??    ", 'R', 'R' },
};

/* Local variables __________________________________________________________ */
static size_t cursz, bufsz, last_space;
static int col, sfmt_error;
static char *sfbuf;

/* Functions for vmString handling __________________________________________ */
static size_t vmStrSize(size_t sz)
{
  size_t r = 0;

  if (sz >= STR_BIGCLUSTER)
    while (r < sz)
      r += STR_BIGCLUSTER;
  else
    while (r < sz)
      r += STR_CLUSTER;

  return (r);
}

vmString *vmStrInit(vmString *dest)
{
  if (dest == NULL)
    CREATE(dest, vmString, 1);
  dest->data = NULL;
  dest->strlen = 0;
  dest->allocsp = 0;

  return (dest);
}

void vmStrCpy(vmString *dest, const char *src)
{
  size_t len = strlen(src);

  dest->allocsp = vmStrSize(len + 1);
  if (dest->data)
    RECREATE(dest->data, char, dest->allocsp);
  else
    CREATE(dest->data, char, dest->allocsp);

  strcpy(dest->data, src);
  dest->strlen = len;
}

void vmStrCat(vmString *dest, const char *src)
{
  size_t len = strlen(src);

  if (dest->strlen + len + 1 > dest->allocsp) {
    dest->allocsp = vmStrSize(dest->strlen + len + 1);
    if (dest->data)
      RECREATE(dest->data, char, dest->allocsp);
    else
      CREATE(dest->data, char, dest->allocsp);
  }

  strcpy(dest->data + dest->strlen, src);
  dest->strlen += len;
}

void vmStrnCat(vmString *dest, const char *src, size_t len)
{
  if (dest->strlen + len + 1 > dest->allocsp) {
    dest->allocsp = vmStrSize(dest->strlen + len + 1);
    if (dest->data)
      RECREATE(dest->data, char, dest->allocsp);
    else
      CREATE(dest->data, char, dest->allocsp);
  }

  strncpy(dest->data + dest->strlen, src, len);
  dest->strlen += len;
  dest->data[dest->strlen] = '\0';
}

void vmStrFree(vmString *dest)
{
  if (dest->data)
    free(dest->data);
  dest->data = NULL;
  dest->strlen = 0;
  dest->allocsp = 0;
}

char *vmStrGet(vmString *src)
{
  char *r = src->data;

  if (r)
    RECREATE(r, char, src->strlen + 1);
  else
    r = strdup("");

  src->data = NULL;
  src->strlen = 0;
  src->allocsp = 0;

  return (r);
}


/* Functions for string formatting __________________________________________ */
/* -- jr - Jul 29, 2000
 * Formats the string at txt and stores it on sfbuf. Length MUST be the
 * REAL buffer length, including the terminating '\0'. Returns 0 on
 * success or 1 on error.
 */
int strformat(char *buffer, size_t length, const char *txt, sfOpt opt)
{
  sfState state = sfmt_begin;
  sfColor stclr = sfmt_nocolor;
  const char *newline, *p;
  char c;

  last_space = cursz = 0;
  col = 0;

  sfmt_error = false;

  // Sanity check
  if (length <= 5)
    return (1);
  if (opt.blank < 0)
    opt.blank = 0;
  if (opt.indent < 0)
    opt.indent = 0;
  if (opt.blank > 2)
    opt.blank = 2;	// Max of 2 blank lines betwen paragraphs
  if (opt.indent > 16)
    opt.indent = 16;	// Max of 16 spaces to indent each paragraph
  if (opt.width < 32)
    opt.width = 32;	// Min of 32 chars for line width

  if (opt.dos_output)
    newline = "\r\n";
  else
    newline = "\n";

  *(sfbuf = buffer) = '\0';
  bufsz = length - 1;

  for (p = txt; *p; p++) {
    if (sfmt_error)
      break;

    if (*p == '\r')
      continue;

    /*
     * Skip blank lines, extra spaces, handle paragraphs, etc.
     */
    switch (state) {
      case sfmt_begin:
      case sfmt_paragraph:
	if (is_newl(*p) || is_space(*p))
	  continue;
	break;
      case sfmt_phrase_newl:
	if (is_newl(*p) || is_space(*p)) {
	  state = sfmt_paragraph;
	  continue;
	}
	break;
      case sfmt_phrase:
        if (is_newl(*p)) {
	  state = sfmt_phrase_newl;
	  continue;
	} else if (is_space(*p)) {
	  continue;
	}
	break;
      case sfmt_point:
	if (is_newl(*p)) {
	  state = sfmt_phrase_newl;
	  continue;
	} else if (is_space(*p)) {
	  state = sfmt_phrase;
	  continue;
	}
	break;
      case sfmt_newline:
	if (is_newl(*p) || is_space(*p)) {
	  state = sfmt_paragraph;
	  continue;
	}
	break;
      case sfmt_space:
	if (is_newl(*p)) {
	  state = sfmt_newline;
	  continue;
	} else if (is_space(*p)) {	// Ignore extra space
	  continue;
	}
	break;
      case sfmt_none:
	if (is_newl(*p)) {
	  state = sfmt_newline;
	  continue;
	} else if (is_space(*p)) {
	  state = sfmt_space;
	  continue;
	}
	break;
    }

    /*
     * Write next character according to the rules of each mode.
     */
    switch (state) {
      case sfmt_begin:
	prtc(' ', opt.indent);
	col += opt.indent;
	last_space = 0;
	c = (char) toupper(*p);
	break;
      case sfmt_paragraph:
	prtstr(newline, opt.blank + 1);
	prtc(' ', opt.indent);
	col = opt.indent;
	last_space = 0;
	c = (char) toupper(*p);
	break;
      case sfmt_phrase_newl:
      case sfmt_phrase:
	if (col + 3 > opt.width) {
	  prtstr(newline, 1);
	  col = 0;
	  last_space = 0;
	} else {
	  last_space = cursz;
	  prtc(' ', 2);
	  col += 2;
	}
	c = (char) toupper(*p);
	break;
      case sfmt_newline:
      case sfmt_space:
	if (col + 2 > opt.width) {
	  prtstr(newline, 1);
	  col = 0;
	  last_space = 0;
	} else {
	  last_space = cursz;
	  prtc(' ', 1);
	  col += 1;
	}
	c = (char) *p;
	break;
      default:
	c = (char) *p;
	break;
    }

    if (sfmt_error)
      break;

    if (opt.mud_colors) {
      switch (stclr) {
	case sfmt_nocolor:
	  if (is_ccode(*p)) {
	    stclr = sfmt_color;
	    prtc(*p, 1);
	    state = sfmt_none;
	    continue;
	  }
	  break;
	case sfmt_color:
	  if (is_newl(*p) || is_space(*p) || is_ccode(*p)) {
	    stclr = sfmt_nocolor;
	  } else if (is_ccodet(*p)) {
	    stclr = sfmt_colortype;
	    prtc(*p, 1);
	    continue;
	  } else {
	    stclr = sfmt_nocolor;
	    prtc(*p, 1);
	    continue;
	  }
	  break;
	case sfmt_colortype:
	  if (is_newl(*p) || is_space(*p)) {
	    stclr = sfmt_nocolor;
	  } else {
	    stclr = sfmt_nocolor;
	    prtc(*p, 1);
	    continue;
	  }
	  break;
      }

      if (sfmt_error)
	break;
    }

    if (col + 1 > opt.width)
      linebreak(newline);

    prtc(c, 1);
    col++;

    if (is_point(*p))
      state = sfmt_point;
    else if (is_comma(*p))
      state = sfmt_space;		// A space after comma
    else
      state = sfmt_none;
  }

  prtstr(newline, 1);

  if (sfmt_error) {
    cursz -= 3;
    prtstr(newline, 1);
    return (1);
  }

  return (0);
}

static void prtc(char c, int count)
{
  int i;

  if (sfmt_error || count <= 0)
    return;
  if (cursz + count > bufsz) {
    sfmt_error = true;
    return;
  }

  for (i = 0; i < count; i++)
    sfbuf[cursz++] = (c);

  sfbuf[cursz] = '\0';
}

static void prtstr(const char *str, int count)
{
  int i;
  size_t strsz = strlen(str);

  if (sfmt_error || count <= 0)
    return;
  if (cursz + (strsz * count) > bufsz) {
    sfmt_error = true;
    return;
  }

  for (i = 0; i < count; i++) {
    strcpy(sfbuf + cursz, str);
    cursz += strsz;
  }

  sfbuf[cursz] = '\0';
}

static void linebreak(const char *newline)
{
  char *tail;

  if (last_space) {
    cursz = last_space;

    while (is_space(sfbuf[last_space]))
      last_space++;

    tail = strdup(sfbuf + last_space);
    prtstr(newline, 1);
    prtstr(tail, 1);
    col = strlen(tail);
    free(tail);
  } else {
    prtstr(newline, 1);
    col = 0;
  }

  last_space = 0;
}


void pad_buffer(char *buf, int s, char ch, int length)
{
  int i;

  for (i = 0; i < length; i++)
    buf[i + s] = ch;

  buf[i + s] = '\0';
}

/* Function to center a string */
char *strcen(char *buf, size_t width, char pad)
{
  char *orig;
  size_t p = 0, q = 0, spaces;

  if (strlen(buf) >= width) {
    buf[width] = '\0';
    return (buf);
  }

  orig = strdup(buf);
  spaces = (width - strlen(orig)) / 2;

  while (p < spaces)
    buf[p++] = pad;

  while (orig[q])
    buf[p++] = orig[q++];

  while (p < width)
    buf[p++] = pad;

  buf[p] = '\0';
  free(orig);

  return (buf);
}


/* -- jr - Jan  2, 2002
 * Returns a malloc()ed string with the first line on a buffer and moves the
 * pointer to the next line, for sucessive calls.
 */
char *get_next_line(const char **input) {
  const char *ptr = *input;
  char *result;
  int len;

  if (!*ptr)
    return NULL;

  for (; *ptr && *ptr != '\r' && *ptr != '\n'; ptr++);
  len = ptr - *input;

  result = malloc(len + 1);
  strncpy(result, *input, len);
  result[len] = '\0';

  if (*ptr == '\r' && *(ptr + 1) == '\n')
    *input = ptr + 2;
  else if (*ptr == '\n' || *ptr == '\r')
    *input = ptr + 1;
  else
    *input = ptr;

  return result;
}

/* -- jr - Jan  2, 2002
 * Returns a string placing it's arguments in columns.
 *  columns(output, (int) width, (char *) column, ...)
 * A width of 0 means the column is a separator, like " : ".
 * A width of -1 is used to end the argument list.
 */
char *columns(char *output, ...) {
  const char *null_string = "";

  va_list ap;

  struct {
    int width;
    const char *text;
  } col[MAX_COLUMNS];

  int numcols = 0, i, len, printed;
  char *p, *ln_start, *tmp;

  va_start(ap, output);
  for (; numcols < MAX_COLUMNS; numcols++) {
    col[numcols].width = va_arg(ap, int);

    if (col[numcols].width < 0)
      break;

    col[numcols].text = va_arg(ap, const char *);
  }
  va_end(ap);

  if (numcols == 0)
    goto end;

  p = output + strlen(output);

  for (;;) {
    ln_start = p;
    printed = 0;
    for (i = 0; i < numcols; i++) {
      if (col[i].width == 0) {
	strcpy(p, col[i].text);
	p += strlen(col[i].text);
      } else {
	tmp = get_next_line(&col[i].text);
	if (!tmp) {
	  p += sprintf(p, "%-*s", col[i].width, null_string);
	  continue;
	}

	printed++;
	len = strlenr(tmp);
	if (len > col[i].width)
	  strcutr(tmp, col[i].width);
	strcpy(p, tmp);
	p += strlen(tmp);
	free(tmp);
	if (len < col[i].width)
	  p += sprintf(p, "%-*s", col[i].width - len, null_string);
      }
    }
    if (!printed) {
      *ln_start = '\0';
      break;
    }
    while (p > ln_start && *(p - 1) == ' ')
      p--;
    *(p++) = '\r';
    *(p++) = '\n';
  }

end:
  return output;
}


/* Functions for pattern matching ___________________________________________ */
/* -- jr - Jan 05, 2001
 * strmatch(pattern, string)
 * Checks if 'string' matches 'pattern'.  Returns 0 if it matches, 1 if not.
 */
int strmatch(const char *pattern, const char *string)
{
  const char *p = pattern, *n = string;
  char c;

  while ((c = *p++) != '\0') {
    c = tolower(c);
    switch (c) {
      case '?':
	if (*n == '\0')
	  return (1);
	break;

      case '\\':
	c = *p++;
	if (c == '\0')
	  return (1);
	c = tolower(c);
	if (tolower(*n) != c)
	  return (1);
	break;

      case '*':
	for (c = *p++; c == '?' || c == '*'; c = *p++) {
	  if (c == '?') {
	    if (*n == '\0')
	      return (1);
	    else
	      ++n;
	  }
	}

	if (c == '\0')
	  return (0);

	if (c == '[') {
	  for (--p; *n != '\0'; ++n)
	    if (strmatch(p, n) == 0)
	      return (0);
	} else {
	  if (c == '\\')
	    c = *p;
	  c = tolower(c);
	  for (--p; *n != '\0'; ++n)
	    if (tolower(*n) == c &&
		strmatch(p, n) == 0)
	      return (0);
	}

	return (1);

      case '[':
	if (*n == '\0')
	  return (1);
	if ((p = rangematch(p, *n)) == NULL)
	  return (1);
	break;

      default:
	if (c != tolower(*n))
	  return (1);
    }

    ++n;
  }

  if (*n == '\0')
    return (0);

  return (1);
}

static const char *rangematch(const char *p, char t)
{
  int neg, ok = 0;
  char c, c2;

  if ((neg = (*p == '!' || *p == '^')))
    ++p;

  t = tolower(t);

  while ((c = *p++) != ']') {
    if (c == '\0')
      return NULL;

    if (c == '\\')
      c = *p++;

    c = tolower(c);

    if (p[0] == '-' && p[1] != '\0' && p[1] != ']') {
      c2 = p[1];
      p += 2;

      if (c2 == '\\')
	c2 = *p++;

      if (c2 == '\0')
	return NULL;

      c2 = tolower(c2);

      if (c <= t && t <= c2)
	ok = 1;
    } else if (c == t)
      ok = 1;
  }

  return (ok == neg ? NULL : p);
}


/* Functions for creating gauges (meterbars) ________________________________ */
/* -- jr - Feb 01, 2001
 * gauge(buf, type, pos, total)
 * align_gauge(buf, align)
 * Gauge functions.
 */
const char *gauge(char *buf, gauge_t type, float pos, float total)
{
  static char data[64];
  float perc;
  int i;

  if (buf == NULL)
    buf = data;

  perc = pos / total * 100.0;

  for (i = 0; gauge_table[i].perc > 0; i++)
    if (perc >= gauge_table[i].perc)
      break;

  sprintf(buf, "&W[&%c%s&W]&n",
	  type & gg_nowarn ? 'g' :
	  type & gg_warnmax ? gauge_table[i].clrmx : gauge_table[i].clr,
	  type & gg_rev ? gauge_table[i].rev : gauge_table[i].fwd);

  return (buf);
}


const char *align_gauge(int align)
{
  if (align >=  450) return ("&W[&R-----&G|&B>>>>>&W]&n");
  if (align >=  350) return ("&W[&R-----&G|&B>>>>-&W]&n");
  if (align >=  250) return ("&W[&R-----&G|>>>&B--&W]&n");
  if (align >=  150) return ("&W[&R-----&G|>>&B---&W]&n");
  if (align >=   50) return ("&W[&R-----&G|>&B----&W]&n");
  if (align <= -450) return ("&W[&R<<<<<&G|&B-----&W]&n");
  if (align <= -350) return ("&W[&R-<<<<&G|&B-----&W]&n");
  if (align <= -250) return ("&W[&R--&G<<<|&B-----&W]&n");
  if (align <= -150) return ("&W[&R---&G<<|&B-----&W]&n");
  if (align <=  -50) return ("&W[&R----&G<|&B-----&W]&n");

  return ("&W[&R-----&G|&B-----&W]&n");
}
