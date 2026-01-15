/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: ecma-48.h
 *  Usage: Codes defined on ECMA-48 standard
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef ECMA_48_H
#define ECMA_48_H

/*
 * This is incomplete. It's just to enable color on messages.
 */

/* Control characters
 *     A  character is a control character if (before transforma-
 *     tion according to the mapping table) it has one of the  14
 *     codes  00  (NUL),  07 (BEL), 08 (BS), 09 (HT), 0a (LF), 0b
 *     (VT), 0c (FF), 0d (CR), 0e (SO), 0f  (SI),  18  (CAN),  1a
 *     (SUB), 1b (ESC), 7f (DEL).  One can set a `display control
 *     characters' mode (see below), and allow 07,  09,  0b,  18,
 *     1a,  7f  to be displayed as glyphs.  On the other hand, in
 *     UTF-8 mode all codes 00-1f are regarded as control charac-
 *     ters, regardless of any `display control characters' mode.
 *
 *     If we have a control character, it is acted  upon  immedi-
 *     ately  and then discarded (even in the middle of an escape
 *     sequence) and the escape sequence continues with the  next
 *     character.   (However,  ESC  starts a new escape sequence,
 *     possibly aborting a previous unfinished one, and  CAN  and
 *     SUB  abort  any  escape sequence.)  The recognized control
 *     characters are BEL, BS, HT, LF, VT, FF, CR, SO,  SI,  CAN,
 *     SUB, ESC, DEL, CSI. They do what one would expect:
 */
#define BEL	"\x07"	/* beeps */
#define BS	"\x08"	/* backspaces one column */
#define HT	"\x09"	/* goes to the next tab stop */
#define LF	"\x0A"	/* gives a linefeed */
#define VT	"\x0B"	/* gives a linefeed */
#define FF	"\x0C"	/* gives a linefeed */
#define CR	"\x0D"	/* gives a carriage return */
#define SO	"\x0E"  /* activates the G1 character set */
#define SI	"\x0F"	/* activates the G0 character set */
#define CAN	"\x18"	/* interrupt escape sequence */
#define SUB	"\x1A"	/* interrupt escape sequence */
#define ESC	"\x1B"  /* starts an escape sequence */
#define DEL	"\x7F"	/* ignored */

#define CSI	ESC "["	/* Control sequence introducer */

/* ECMA-48 CSI sequences
 *     CSI (or ESC [) is followed by a sequence of parameters, at
 *     most  NPAR  (16),  that  are  decimal numbers separated by
 *     semicolons. An empty or absent parameter is taken to be 0.
 *     The  sequence  of  parameters  may be preceded by a single
 *     question mark.
 *
 *     However, after CSI [ (or ESC [ [) a  single  character  is
 *     read  and this entire sequence is ignored. (The idea is to
 *     ignore an echoed function key.)
 *
 *     The action of a CSI sequence is determined  by  its  final
 *     character.
 */
#define CSI_SEP		";"	/* Separator */
#define CSI_ICH		"@"	/* Insert the indicated # of blank characters. */
#define CSI_CUU		"A"	/* Move cursor up the indicated # of rows. */
#define CSI_CUD		"B"	/* Move cursor down the indicated # of rows. */
#define CSI_CUF		"C"	/* Move cursor right the indicated # of columns. */
#define CSI_CUB		"D"	/* Move cursor left the indicated # of columns. */
#define CSI_CNL		"E"	/* Move cursor down the indicated # of rows, to column 1. */
#define CSI_CPL		"F"	/* Move cursor up the indicated # of rows, to column 1. */
#define CSI_CHA		"G"	/* Move cursor to indicated column in current row. */
#define CSI_CUP		"H"	/* Move cursor to the indicated row, column (origin at 1,1). */
#define CSI_ED		"J"	/* Erase display (default: from cursor to end of display). */
#define CSI_EL		"K"	/* Erase line (default: from cursor to end of line). */
#define CSI_IL		"L"	/* Insert the indicated # of blank lines. */
#define CSI_DL		"M"	/* Delete the indicated # of lines. */
#define CSI_DCH		"P"	/* Delete the indicated # of characters on the current line. */
#define CSI_ECH		"X"	/* Erase the indicated # of characters on the current line. */
#define CSI_HPR		"a"	/* Move cursor right the indicated # of columns. */
#define CSI_DA		"c"	/* Answer ESC [ ? 6 c: `I am a VT102'. */
#define CSI_VPA		"d"	/* Move cursor to the indicated row, current column. */
#define CSI_VPR		"e"	/* Move cursor down the indicated # of rows. */
#define CSI_HVP		"f"	/* Move cursor to the indicated row, column. */
#define CSI_TBC		"g"	/* Without parameter: clear tab stop at the current position. */
#define CSI_SM		"h"	/* Set Mode. */
#define CSI_RM		"l"	/* Reset Mode. */
#define CSI_SGR		"m"	/* Set attributes. */
#define CSI_DSR		"n"	/* Status report. */
#define CSI_DECLL	"q"	/* Set keyboard LEDs. */
#define CSI_DECSTBM	"r"	/* Set scrolling region; parameters are top and bottom row. */
#define CSI__SCL	"s"	/* Save cursor location. */
#define CSI__RCL	"u"	/* Restore cursor location. */
#define CSI_HPA		"`"	/* Move cursor to indicated column in current row. */

/* ECMA-48 Set Graphics Rendition
 *     The ECMA-48 SGR sequence ESC [ <parameters> m sets display
 *     attributes.  Several attributes can be  set  in  the  same
 *     sequence.
 */
#define SGR_RESET		"0"
#define SGR_BOLD		"1"
#define SGR_HALF		"2"
#define SGR_UNDERSCORE		"4"
#define SGR_BLINK		"5"
#define SGR_REVERSE		"7"
#define SGR_NORMAL		"22"
#define SGR_UNDERSCORE_OFF	"24"
#define SGR_BLINK_OFF		"25"
#define SGR_REVERSE_OFF		"27"
#define SGR_FG_BLACK		"30"
#define SGR_FG_RED		"31"
#define SGR_FG_GREEN		"32"
#define SGR_FG_BROWN		"33"
#define SGR_FG_BLUE		"34"
#define SGR_FG_MAGENTA		"35"
#define SGR_FG_CYAN		"36"
#define SGR_FG_WHITE		"37"
#define SGR_FG_DEFAULT		"39"
#define SGR_BG_BLACK		"40"
#define SGR_BG_RED		"41"
#define SGR_BG_GREEN		"42"
#define SGR_BG_BROWN		"43"
#define SGR_BG_BLUE		"44"
#define SGR_BG_MAGENTA		"45"
#define SGR_BG_CYAN		"46"
#define SGR_BG_WHITE		"47"
#define SGR_BG_DEFAULT		"49"

#endif /* ECMA_48_H */
