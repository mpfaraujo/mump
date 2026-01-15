/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: text.h
 *  Usage: Header file for text manipulation functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef UTILS_H
# error "Do not include text.h directely; include utils.h instead."
#endif

/* Structures _______________________________________________________________ */
struct Txt {
  SLIST_LINK(Txt);
  char *data;
};

struct TxtHash {
  SLIST_LINK(TxtHash);
  char *name;
  char *data;
};

struct vmString {
  char *data;
  size_t strlen;
  size_t allocsp;
};

typedef struct sfmt_options {
  short int blank;		/* Blank lines betwen paragraphs	 */
  short int indent;		/* Number of spaces to indent paragraphs */
  short int width;		/* Line width				 */
  unsigned dos_output:1;	/* Include a \r before each \n		 */
  unsigned mud_colors:1;	/* Skip mud color codes			 */
} sfOpt;

typedef bitvector_t gauge_t;
enum {
  gg_rev	= BIT(0),
  gg_nowarn	= BIT(1),
  gg_warnmax	= BIT(2)
};

/* Function prototypes ______________________________________________________ */
vmString *vmStrInit(vmString *);
void vmStrCpy(vmString *, const char *);
void vmStrCat(vmString *, const char *);
void vmStrnCat(vmString *, const char *, size_t);
void vmStrFree(vmString *);
char *vmStrGet(vmString *);
int strformat(char *, size_t, const char *, sfOpt);
char *strcen(char *, size_t, char);
char *get_next_line(const char **);
char *columns(char *, ...);
int strmatch(const char *, const char *);
const char *gauge(char *, gauge_t, float, float);
const char *align_gauge(int);
