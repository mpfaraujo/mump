/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: color.c
 *  Usage: parse inline color codes
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "color.h"
#include "ecma-48.h"

/* Setup ____________________________________________________________________ */
#define CLR_MAGIC		'&'
#define CLR_SPARSE		'+'
#define CLR_COMPLETE		'-'
#define CLR_NULL		':'
#define CLR_USER_OPEN		'['
#define CLR_USER_CLOSE		']'

#ifdef DEBUG_COLORS
# define OPEN_SEQ		CSI SGR_FG_BLUE CSI_SGR "<"
# define CLOSE_SEQ		">" CSI SGR_RESET CSI_SGR
#else
# define OPEN_SEQ		CSI
# define CLOSE_SEQ		CSI_SGR
#endif

/* Enums ____________________________________________________________________ */
typedef
enum {
  nocolor,
  black,
  red,
  green,
  brown,
  blue,
  magenta,
  cyan,
  white,
  color_first = black,
  color_last = white
}
color;

/* Structures _______________________________________________________________ */
typedef
struct {
  color fg, bg;
  unsigned high:1;
  unsigned under:1;
  unsigned flash:1;
  unsigned reverse:1;
}
color_attr;

/* Local constants __________________________________________________________ */
static const struct {
  char fc;
  char bc;
  const char *fg;
  const char *bg;
} color_table[] = {
  { '\0', '\0', NULL          , NULL           },	/* nocolor	 */
  { 'l' , '0' , SGR_FG_BLACK  , SGR_BG_BLACK   },	/* black	 */
  { 'r' , '1' , SGR_FG_RED    , SGR_BG_RED     },	/* red		 */
  { 'g' , '5' , SGR_FG_GREEN  , SGR_BG_GREEN   },	/* green	 */
  { 'y' , '6' , SGR_FG_BROWN  , SGR_BG_BROWN   },	/* brown	 */
  { 'b' , '3' , SGR_FG_BLUE   , SGR_BG_BLUE    },	/* blue		 */
  { 'm' , '2' , SGR_FG_MAGENTA, SGR_BG_MAGENTA },	/* magenta	 */
  { 'c' , '4' , SGR_FG_CYAN   , SGR_BG_CYAN    },	/* cyan		 */
  { 'w' , '7' , SGR_FG_WHITE  , SGR_BG_WHITE   }	/* white	 */
};

/* Local variables __________________________________________________________ */
static color_attr last, curr, save;
static int pending_codes, last_reset, curr_reset;
static char *src, *sp;			/* Read buffer			 */
static char *op, *olimit;		/* Write buffer			 */

/* Local global variables ___________________________________________________ */
int color_overflows = 0;

/* Functions ________________________________________________________________ */
#define color_init (color_attr) { nocolor, nocolor, false, false, false, false }

#define print_str(txt) ({						  \
  const char *_txt = (txt);						  \
  while (*_txt && op < olimit)						  \
    *(op++) = *(_txt++);						  \
})

#define print_c(ch) ({							  \
  if (op < olimit)							  \
    *(op++) = (ch);							  \
})

#define clrcmp(a, b) memcmp((a), (b), sizeof(color_attr))

static void dump_codes(cpModes mode) {
  int count = 0, was_reset = false;
  char *orig = op;

  print_str(OPEN_SEQ);			/* formally print_str(CSI) */

  if (curr_reset || last_reset) {
    if (!last_reset) {
      count++;
      print_str(SGR_RESET);
    }

    if (curr.high)
      print_str(count++ ? CSI_SEP SGR_BOLD : SGR_BOLD);

    if (curr.under)
      print_str(count++ ? CSI_SEP SGR_UNDERSCORE : SGR_UNDERSCORE);

    if (curr.flash)
      print_str(count++ ? CSI_SEP SGR_BLINK : SGR_BLINK);

    if (curr.reverse)
      print_str(count++ ? CSI_SEP SGR_REVERSE : SGR_REVERSE);

    if (curr.fg) {
      if (count++)
	print_str(CSI_SEP);
      print_str(color_table[curr.fg].fg);
    }

    if (curr.bg) {
      if (count++)
	print_str(CSI_SEP);
      print_str(color_table[curr.bg].bg);
    }
  } else if (mode & cpWeakANSI) {
    if ((last.high && !curr.high) ||
	(last.under && !curr.under) ||
	(last.flash && !curr.flash) ||
	(last.reverse && !curr.reverse)) {
      count++;
      print_str(SGR_RESET);
      was_reset = true;
    }

    if (curr.high && (!last.high || was_reset))
      print_str(count++ ? CSI_SEP SGR_BOLD : SGR_BOLD);

    if (curr.under && (!last.under || was_reset))
      print_str(count++ ? CSI_SEP SGR_UNDERSCORE : SGR_UNDERSCORE);

    if (curr.flash && (!last.flash || was_reset))
      print_str(count++ ? CSI_SEP SGR_BLINK : SGR_BLINK);

    if (curr.reverse && (!last.reverse || was_reset))
      print_str(count++ ? CSI_SEP SGR_REVERSE : SGR_REVERSE);

    if (curr.fg && (curr.fg != last.fg || was_reset)) {
      if (count++)
	print_str(CSI_SEP);
      print_str(color_table[curr.fg].fg);
    }

    if (curr.bg && (curr.bg != last.bg || was_reset)) {
      if (count++)
	print_str(CSI_SEP);
      print_str(color_table[curr.bg].bg);
    }
  } else {
    if (curr.high != last.high) {
      count++;
      print_str(curr.high ? SGR_BOLD : SGR_NORMAL);
    }
    if (curr.under != last.under) {
      if (count++)
	print_str(CSI_SEP);
      print_str(curr.under ? SGR_UNDERSCORE : SGR_UNDERSCORE_OFF);
    }
    if (curr.flash != last.flash) {
      if (count++)
	print_str(CSI_SEP);
      print_str(curr.flash ? SGR_BLINK : SGR_BLINK_OFF);
    }
    if (curr.reverse != last.reverse) {
      if (count++)
	print_str(CSI_SEP);
      print_str(curr.reverse ? SGR_REVERSE : SGR_REVERSE_OFF);
    }
    if (curr.fg && curr.fg != last.fg) {
      if (count++)
	print_str(CSI_SEP);
      print_str(color_table[curr.fg].fg);
    }
    if (curr.bg && curr.bg != last.bg) {
      if (count++)
	print_str(CSI_SEP);
      print_str(color_table[curr.bg].bg);
    }
  }

  if (count)
    print_str(CLOSE_SEQ);		/* formally print_str(CSI_SGR) */
  else
    op = orig;

  last_reset = (curr_reset && !curr.high && !curr.under && !curr.flash
		&& !curr.reverse && !curr.fg && !curr.bg);

  last = curr;

  curr_reset = false;
  pending_codes = false;
}


int ColorProcess(char *buffer, size_t max_size, clrMode level, cpModes mode) {
  int i, invalid, disable;
  clrMode clvl;
  char c;

  if (!buffer || !*buffer || !strchr(buffer, CLR_MAGIC))
    return (0);

  sp = src = strdup(buffer);
  op = buffer;
  olimit = buffer + max_size - 1;

  pending_codes	= false;
  disable	= false;

  last_reset	= curr_reset	= false;

  last = color_init;
  curr = color_init;
  save = color_init;

  while (true) {
    if (*sp == CLR_MAGIC) {
      if (!*(++sp))
	continue;

      if (*sp == CLR_SPARSE)
	clvl = clrSpr;
      else if (*sp == CLR_COMPLETE)
	clvl = clrCmp;
      else
	clvl = clrNrm;

      if (clvl != clrNrm)
	if (!*(++sp))
	  continue;

      if (*sp == CLR_MAGIC && *(sp+1) == CLR_NULL) {
	sp += 2;	/* Skip &: */
	continue;
      } else if (*sp == CLR_MAGIC) {
	/* BUG: should dump_codes() before print_c() */
	print_c(CLR_MAGIC);

	if (mode & cpPreProc)
	  print_c(CLR_MAGIC);
      } else if (*sp == '\r' || *sp == '\n') {
	print_c(*sp);
      } else if (*sp == CLR_USER_OPEN) {
	disable = true;
	save = curr;
      } else if (*sp == CLR_USER_CLOSE) {
	disable = false;
	if (clrcmp(&curr, &save)) {
	  curr_reset = true;
	  curr = save;
	  pending_codes = true;
	}
      } else {
	if (level >= clvl && !((mode & cpStripUsr) && disable)) {
	  c = LOWER(*sp);
	  invalid = false;

	  if (c == 'n') {
	    curr_reset   = true;
	    curr = color_init;
	  } else if (c == 'u') {
	    curr.under = !curr.under;
	  } else if (c == 'f') {
	    curr.flash = !curr.flash;
	  } else if (c == 'v') {
	    curr.reverse = !curr.reverse;
	  } else {
	    for (i = color_first; i <= color_last; i++) {
	      if (c == color_table[i].fc) {
		curr.fg = i;
		curr.high = IS_UPPER(*sp);
		break;
	      } else if (c == color_table[i].bc) {
		curr.bg = i;
		break;
	      }
	    }
	    invalid |= (i > color_last);
	  }
	  pending_codes |= !invalid;
	}
      }
    } else {
      if (pending_codes)
	dump_codes(mode);
      if (op >= olimit || *sp == '\0')
	break;
      print_c(*sp);
    }

    ++sp;
  }

  if (op > olimit)
    abort();
  else if (op == olimit)
    color_overflows++;

  *op = '\0';

  free(src);

  return (op >= olimit);
}

char *ColorSkip(char *s)
{
  while (*s == CLR_MAGIC) {
    if (*(++s) == '\0')
      break;
    if (*s == CLR_SPARSE || *s == CLR_COMPLETE)
      if (*(++s) == '\0')
	break;
    ++s;
  }

  return (s);
}

void ColorStripSys(char *s)
{
  for (; *s; ++s)
    if (*s == CLR_MAGIC) {
      if (*(++s) == '\0')
	break;
      if (*s == CLR_SPARSE || *s == CLR_COMPLETE)
	if (*(++s) == '\0')
	  break;
      if (*s == CLR_USER_OPEN || *s == CLR_USER_CLOSE)
	*s = CLR_NULL;
    }
}

size_t strlenr(const char *s)
{
  size_t r = 0;

  for (; *s; ++s) {
    if (*s == CLR_MAGIC) {
      if (*(++s) == '\0')
	break;
      if (*s == CLR_SPARSE || *s == CLR_COMPLETE)
	if (*(++s) == '\0')
	  break;
      if (*s == CLR_MAGIC && *(s+1) != CLR_NULL)
	++r;
    } else
      ++r;
  }

  return (r);
}

void strcutr(char *s, size_t sz)
{
  for (; *s && sz > 0; ++s) {
    if (*s == CLR_MAGIC) {
      if (*(++s) == '\0')
	break;
      if (*s == CLR_SPARSE || *s == CLR_COMPLETE)
	if (*(++s) == '\0')
	  break;
      if (*s == CLR_MAGIC && *(s+1) != CLR_NULL)
	--sz;
    } else
      --sz;
  }

  *s = '\0';
}
