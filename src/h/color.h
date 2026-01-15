/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: color.h
 *  Usage: Header file for color manipulation functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef COLOR_H
#define COLOR_H

/* Macros ___________________________________________________________________ */
#define _clrlevel(ch) (IS_PC(ch) ?					  \
		       (PRF_FLAGGED((ch), PRF_COLOR_1)  ? 0x01 : 0) +	  \
		       (PRF_FLAGGED((ch), PRF_COLOR_2)  ? 0x02 : 0) : 0)

#define clr(ch, lvl) (_clrlevel(ch) >= (lvl))
#define COLOR_LEV(ch) ((ch) ? _clrlevel(ch) : clrOff)
#define COLOR_LEV_D(d) ((d->character) ? _clrlevel(d->character) : \
			DSC_FLAGGED(d, DSC_ANSI) ? clrNrm : clrOff)

#define _clrmode_d(d)							  \
  ((DSC_TERM_TYPE(d) == TERM_DOSANSI ? cpWeakANSI : 0))

#define _clrmode_ch(ch)							  \
  ((ch) && IS_PC(ch) ?							  \
   (PRF_FLAGGED((ch), PRF_NOUSRCLR) ? cpStripUsr : 0) : 0)

#define COLOR_MODE(d) (_clrmode_d(d) | _clrmode_ch(d->character))

/* Enums ____________________________________________________________________ */
typedef enum {
  clrOff,
  clrSpr,
  clrNrm,
  clrCmp,
}
clrMode;

typedef enum {
  cpPreProc	= 0x01,		/* doesn't translate && codes		 */
  cpWeakANSI	= 0x02,		/* workaround to zMud color bugs	 */
  cpStripUsr	= 0x04		/* strip user colors			 */
}
cpModes;

/* Variable prototypes ______________________________________________________ */
extern int color_overflows;

/* Function prototypes ______________________________________________________ */
int	ColorProcess(char *, size_t, clrMode, cpModes);
char *	ColorSkip(char *);
void	ColorStripSys(char *);
size_t	strlenr(const char *);
void	strcutr(char *, size_t);

#endif	/* COLOR_H */
