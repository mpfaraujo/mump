/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: proccolor.c
 *  Usage: command-line color interpreter
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "ecma-48.h"

typedef enum colormode_t {
  clrOff,
  clrSpr,
  clrNrm,
  clrCmp
} colormode_t;

#define LOWER(c)   (((c) >= 'A' && (c) <= 'Z') ? ((c)+('a'-'A')) : (c))

/* Setup ____________________________________________________________________ *
 *
 * Change the the following #defines to configure proccolor.
 */
#define MAGIC_COLOR_CHAR	'&'
#define SPARSE_MODE_CHAR	'+'
#define COMPLETE_MODE_CHAR	'-'

/* Structures _______________________________________________________________ */
enum colors {
  color_none,
  color_black,
  color_red,
  color_green,
  color_brown,
  color_blue,
  color_magenta,
  color_cyan,
  color_white
};
struct color_attr {
  unsigned reset:1;
  unsigned high:1;
  unsigned under:1;
  unsigned flash:1;
  unsigned reverse:1;
  enum colors fg, bg;
};

/* Local constants __________________________________________________________ */
static struct {
  char fc;
  char bc;
  const char *fg;
  const char *bg;
} color_table[] = {
  { '\0', '\0', NULL          , NULL           },	/* color_none	 */
  { 'l' , '0' , SGR_FG_BLACK  , SGR_BG_BLACK   },	/* color_black	 */
  { 'r' , '1' , SGR_FG_RED    , SGR_BG_RED     },	/* color_red	 */
  { 'g' , '5' , SGR_FG_GREEN  , SGR_BG_GREEN   },	/* color_green	 */
  { 'y' , '6' , SGR_FG_BROWN  , SGR_BG_BROWN   },	/* color_brown	 */
  { 'b' , '3' , SGR_FG_BLUE   , SGR_BG_BLUE    },	/* color_blue	 */
  { 'm' , '2' , SGR_FG_MAGENTA, SGR_BG_MAGENTA },	/* color_magenta */
  { 'c' , '4' , SGR_FG_CYAN   , SGR_BG_CYAN    },	/* color_cyan	 */
  { 'w' , '7' , SGR_FG_WHITE  , SGR_BG_WHITE   }	/* color_white	 */
};

/* Local variables __________________________________________________________ */
static char *progname;
static struct color_attr last, curr;
static int debug_proccolor;

/* Functions ________________________________________________________________ */
/*
 * Returns a pointer to a staticaly allocated string containing CSI SGR
 * code corresponding to a given color.
 */
static char *Color_CreateCSISGR(void)
{
  static char data[64];
  int codes = 0;

  data[0] = '\0';

  if (debug_proccolor)
    strcat(data, "ESC[");
  else
    strcat(data, CSI);

  if (curr.reset) {
    if (!last.reset) {
      codes++;
      strcat(data, SGR_RESET);
    }
    if (curr.high) {
      if (codes++)
	strcat(data, CSI_SEP SGR_BOLD);
      else
	strcat(data, SGR_BOLD);
    }
    if (curr.under) {
      if (codes++)
	strcat(data, CSI_SEP SGR_UNDERSCORE);
      else
	strcat(data, SGR_UNDERSCORE);
    }
    if (curr.flash) {
      if (codes++)
	strcat(data, CSI_SEP SGR_BLINK);
      else
	strcat(data, SGR_BLINK);
    }
    if (curr.reverse) {
      if (codes++)
	strcat(data, CSI_SEP SGR_REVERSE);
      else
	strcat(data, SGR_REVERSE);
    }
    if (curr.fg) {
      if (codes++)
	strcat(data, CSI_SEP);
      strcat(data, color_table[curr.fg].fg);
    }
    if (curr.bg) {
      if (codes++)
	strcat(data, CSI_SEP);
      strcat(data, color_table[curr.bg].bg);
    }
  } else {
    if (curr.high != last.high) {
      codes++;
      strcat(data, curr.high ? SGR_BOLD : SGR_NORMAL);
    }
    if (curr.under != last.under) {
      if (codes++)
	strcat(data, CSI_SEP);
      strcat(data, curr.under ? SGR_UNDERSCORE : SGR_UNDERSCORE_OFF);
    }
    if (curr.flash != last.flash) {
      if (codes++)
	strcat(data, CSI_SEP);
      strcat(data, curr.flash ? SGR_BLINK : SGR_BLINK_OFF);
    }
    if (curr.reverse != last.reverse) {
      if (codes++)
	strcat(data, CSI_SEP);
      strcat(data, curr.reverse ? SGR_REVERSE : SGR_REVERSE_OFF);
    }
    if (curr.fg && curr.fg != last.fg) {
      if (codes++)
	strcat(data, CSI_SEP);
      strcat(data, color_table[curr.fg].fg);
    }
    if (curr.bg && curr.bg != last.bg) {
      if (codes++)
	strcat(data, CSI_SEP);
      strcat(data, color_table[curr.bg].bg);
    }
  }

  if (codes)
    strcat(data, CSI_SGR);
  else
    data[0] = '\0';

  return (data);
}

static void Color_DumpCode(FILE *out)
{
  const char *code;

  if ((code = Color_CreateCSISGR()) != NULL)
    fputs(code, out);

  last = curr;

  /*
   * If we have any code other than reset, then set reset to FALSE on 'last'
   * structure.
   */
  if (last.reset
      && (last.high || last.under || last.flash || last.reverse
	  || last.fg || last.bg))
    last.reset = FALSE;

  curr.reset = FALSE;
}

void Color_ProcColor(FILE *in, FILE *out, int level)
{
  int c, coding = FALSE;

  last.reset   = curr.reset   = FALSE;
  last.high    = curr.high    = FALSE;
  last.under   = curr.under   = FALSE;
  last.flash   = curr.flash   = FALSE;
  last.reverse = curr.reverse = FALSE;
  last.fg      = curr.fg      = 0;
  last.bg      = curr.bg      = 0;

  while (!feof(in)) {
    if ((c = fgetc(in)) == EOF)
      break;

    if ((char) c == MAGIC_COLOR_CHAR) {
      if ((c = fgetc(in)) == EOF)
	break;

      if ((char) c == MAGIC_COLOR_CHAR)
	fputc(c, out);
      else {
	int clev;

	if ((char) c == SPARSE_MODE_CHAR) {
	  clev = clrSpr;
	  if ((c = fgetc(in)) == EOF)
	    break;
	} else if ((char) c == COMPLETE_MODE_CHAR) {
	  clev = clrCmp;
	  if ((c = fgetc(in)) == EOF)
	    break;
	} else
	  clev = clrNrm;

	if (level >= clev) {
	  int i, invalid = FALSE;
	  char cl = LOWER((char) c);

	  if (cl == 'n') {
	    curr.reset = TRUE;
	    curr.high = FALSE;
	    curr.under = FALSE;
	    curr.flash = FALSE;
	    curr.reverse = FALSE;
	    curr.fg = color_none;
	    curr.bg = color_none;
	  } else if (cl == 'u')
	    curr.under = !curr.under;
	  else if (cl == 'f')
	    curr.flash = !curr.flash;
	  else if (cl == 'v')
	    curr.reverse = !curr.reverse;
	  else {
	    for (i = color_black; i <= color_white; i++) {
	      if (cl == color_table[i].fc) {
		curr.fg = i;
		curr.high = ((char) c >= 'A' && (char) c <= 'Z');
		break;
	      } else if (cl == color_table[i].bc) {
		curr.bg = i;
		break;
	      }
	    }
	    if (i > color_white)
	      invalid = TRUE;
	  }

	  if (!invalid)
	    coding = TRUE;
	}
      }
    } else {
      if (coding) {
	Color_DumpCode(out);
	coding = FALSE;
      }
      fputc(c, out);
    }
  }

  if (coding)
    Color_DumpCode(out);
}

/*
 * Syntax:
 *   proccolor [-d] [-l colorlevel] [-o filename] [filename]
 *
 *   Text will be read from filename and sent to stdout. If filename is
 *   omitted, text will be read from stdin.
 *   For default, it will output text using 'normal' mode. You can overwrite
 *   this by using -l followed by one of these numbers:
 *     0  -> color off
 *     1  -> sparse mode
 *     2  -> normal mode
 *     3  -> complete mode
 *
 * Examples:
 *   bin/proccolor -l3 lib/text/handbook
 *   bin/proccolor lib/text/credits
 *   cat lib/text/motd | bin/proccolor
 */

int main(int argc, char *argv[])
{
  FILE *input = NULL;
  FILE *output = NULL;
  int c, level = 2;

  debug_proccolor = FALSE;

  if ((progname = strrchr(*argv, '/')))
    progname++;
  else
    progname = *argv;

  while ((c = getopt(argc, argv, "dl:o:")) != -1)
    switch (c) {
      case 'd':
	debug_proccolor = TRUE;
	break;
      case 'l':
	level = atoi(optarg);
	if (level < clrOff || level > clrCmp) {
	  fprintf(stderr, "%s: Invalid level.\n", progname);
	  exit(1);
	}
	break;
      case 'o':
	if ((output = fopen(optarg, "wb")) == NULL) {
	  fprintf(stderr, "%s: %s: %s\n", progname, optarg, strerror(errno));
	  exit(1);
	}
	break;
      default:
	fprintf(stderr, "usage: %s [-d] [-l <color-level>] [-o <filename>] [filename]\n", progname);
	exit(1);
    }

  argc -= optind;
  argv += optind;

  if (argc == 0)
    input = stdin;
  else if ((input = fopen(argv[0], "rb")) == NULL) {
    fprintf(stderr, "%s: %s: %s\n", progname, argv[0], strerror(errno));
    exit(1);
  }

  if (output == NULL)
    output = stdout;

  Color_ProcColor(input, output, level);

  fclose(input);
  fclose(output);

  return (0);
}
