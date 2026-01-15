/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: utils.h
 *  Usage: header file: utility macros and prototypes of utility funcs
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#ifndef UTILS_H
#define UTILS_H

#include "text.h"	/* Text utils */

/* Constants ________________________________________________________________ */
/* get_filename() */
#define CRASH_FILE	0
#define ETEXT_FILE	1
#define ALIAS_FILE	2
#define MAIL_FILE	3


/* Macros ___________________________________________________________________ */
#define core_dump()		core_dump_real(__FILE__, __LINE__)

/* string utils */
#define YESNO(a)		((a) ? "YES" : "NO")
#define ONOFF(a)		((a) ? "ON" : "OFF")
#define YESNO_C(a)		((a) ? "&-GSIM&-n" : "&-RNAO&-n")
#define ONOFF_C(a)		((a) ? "&-GLIG&-n" : "&-RDES&-n")
#define IS_UPPER(c)		((c) >= 'A' && (c) <= 'Z')
#define IS_LOWER(c)		((c) >= 'a' && (c) <= 'z')
#define LOWER(c)		(IS_UPPER(c) ? ((c)+('a'-'A')) : (c))
#define UPPER(c)		(IS_LOWER(c) ? ((c)+('A'-'a')) : (c))
#define ISNEWL(ch)		((ch) == '\n' || (ch) == '\r')
#define END_OF(buf)		((buf) + strlen(buf))
#define GWORD(ch, wm, wf)	(GET_SEX(ch) == SEX_FEMALE ? (wf) : (wm))
#define PLURAL(num, ws, wp)	(num == 1 ? ws : wp)

/* number utils */
#define MIN(a, b) ({			\
  int _a = (a), _b = (b);		\
  _a < _b ? _a : _b;			\
})
#define MAX(a, b) ({			\
  int _a = (a), _b = (b);		\
  _a > _b ? _a : _b;			\
})
#define RANGE(v, a, b) ({		\
  int _v = (v), _a = (a), _b = (b);	\
  _v < _a ? _a : _v > _b ? _b : _v;	\
})
#define BETWEEN(v, a, b) ({		\
  int _v = (v);				\
  _v >= (a) && _v <= (b);		\
})


/* Enums ____________________________________________________________________ */
enum getline_flags {
  ig_empty=	0x0001,		// Ignore empty lines
  ig_hashed=	0x0002,		// Ignore lines starting with #
  strip_nl=	0x0100,		// Strip newline codes
};


/* Function prototypes ______________________________________________________ */
/* Number utilities */
int number(int, int);
int dice(int, int);
int ip_addr(const char *, in_addr_t *, in_addr_t *);
char *abbr_num(unsigned long long);
/* Parsing utilities */
int search_block(char *, const char *[], int);
int is_number(const char *);
void skip_spaces(char **);
void next_word(char **);
char *delete_doubledollar(char *);
int fill_word(char *);
int reserved_word(char *);
char *one_argument(char *, char *);
char *one_word(char *, char *);
char *any_one_arg(char *, char *);
char *two_arguments(char *, char *, char *);
int is_abbrev(const char *, const char *);
int is_substr(const char *, const char *);
void half_chop(char *, char *, char *);
char *transl_name(char *);
int check_dbl_names(const char *);
/* Text utilities */
char *CAP(char *);
void prune_crlf(char *);
void middle_case(char *);
int first_line(const char *, char *);
const char *ordinal_suffix(int);
void parse_backslash(char *, const char *);
void smash_tilde(char *);
/* File utilities */
int touch(const char *);
int get_line(FILE *, char *);
int getline(FILE *, char *, size_t, int);
int getline_l(FILE *, int *, char *, size_t, int);
int getstring(FILE *, char **);
int getstring_l(FILE *, int *, char **, size_t *);
/* Type & bitvector utilities */
int checktype(int, const char *[]);
int checkbits(bitvector_t, const char *[]);
int checkbits_x(unsigned char *, size_t, const char *[]);
void sprintbit(bitvector_t, const char *[], char *);
void sprintbit_x(unsigned char *, size_t, const char *[], char *);
void sprintbits(bitvector_t, const char *[], char *);
void sprinttype(int, const char *[], char *);
/* Time utilities */
struct time_info_data *real_time_passed(time_t, time_t);
struct time_info_data *mud_time_passed(time_t, time_t);
struct time_info_data *age(Character *);
void timediff(struct timeval *, struct timeval *, struct timeval *);
void timeadd(struct timeval *, struct timeval *, struct timeval *);
/* Follow utilities */
bool circle_follow(Character *, Character *);
void stop_follower(Character *);
void die_follower(Character *);
void add_follower(Character *, Character *);
/* Misc utilitites */
int get_filename(const char *, char *, int);
void core_dump_real(const char *, int);
int is_important(Character *);
void auto_karma(Character *, int);
void do_newbie_equip(Character *, int);

/* in act.movmement.c */
int do_simple_move(Character *ch, int dir, int following);
int perform_move(Character *ch, int dir, int following);

/* in autotext.c */
char *txtRecall(const char *);
void txtRecallP(vmString *, const char *, char *, level_t);

/* in autowiz.c */
void build_immlists(void);

/* in limits.c */
int mana_gain(Character *ch);
int hit_gain(Character *ch);
int move_gain(Character *ch);
void set_title(Character *ch, char *title);
void gain_exp(Character *ch, int gain);
void gain_exp_regardless(Character *ch, int gain);
void gain_condition(Character *ch, int condition, int value);
void check_idling(Character *ch);
void point_update(void);
void update_pos(Character *victim);

#endif	/* UTILS_H */
