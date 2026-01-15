/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: clan.h
 *  Usage: Header file for the clan system
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef CLAN_H
#define CLAN_H

/* Defines __________________________________________________________________ */
#define MAX_CLAN_DESC_LENGTH	    2048
#define MAX_CLAN_HIST_LENGTH	    12288

/* ------=> Character structure macros <=------ */
#define GET_CLAN(ch)		(PLAYER(ch)->clan)
#define GET_CLAN_NUM(ch)	(PLAYER(ch)->clan_num)
#define GET_CLAN_RANK(ch)	(PLAYER(ch)->clan_rank)
#define GET_CLAN_EDIT(ch)	(PLAYER(ch)->clan_edit)

/* ------=> Clan structure macros <=------ */
#define CLAN_FLAGS(clan)		((clan)->flags)
#define CLAN_FLAGGED(clan, flag)	(IS_SET(CLAN_FLAGS(clan), (flag)))

#define GET_RANK_POS(clan, rank) (rank < 0 || rank >= clan->num_ranks ? \
      cl_nothing : clan->ranks[rank].position)
#define GET_CLAN_POS(ch)	(GET_CLAN(ch) ? (GET_CLAN_RANK(ch) < 0 ||  \
      GET_CLAN_RANK(ch) >= GET_CLAN(ch)->num_ranks ? cl_nothing :        \
      GET_CLAN(ch)->ranks[GET_CLAN_RANK(ch)].position) : cl_nothing)

#define GET_RANK_TITLE(ch)	\
	(GET_CLAN(ch) && GET_CLAN_RANK(ch) >= 0 && \
	 GET_CLAN_RANK(ch) < GET_CLAN(ch)->num_ranks ? \
	 GET_SEX(ch) == SEX_FEMALE ? \
	 GET_CLAN(ch)->ranks[GET_CLAN_RANK(ch)].title_f : \
	 GET_CLAN(ch)->ranks[GET_CLAN_RANK(ch)].title_m : "*unknown*")

#define POS_MEMBER(pos)			((pos) >= cl_novice)


/* Enums ____________________________________________________________________ */
enum {
  CLAN_HOLY		= BIT_16(0),	/* Holy clan (for gods)		 */
  CLAN_LOCKMEM		= BIT_16(1)	/* Lock members (deny resign)	 */
};

typedef
enum clan_pos {
  cl_nothing,
  cl_apply,
  cl_novice,
  cl_member,
  cl_master,
  cl_regent,
  cl_leader
}
clpos_t;

typedef
enum clan_log_type {
  cl_d_donate,
  cl_d_dongold,
  cl_d_drop,
  cl_d_dropgold,
  cl_d_putcont,
  cl_d_get,
  cl_d_getcont
}
cllog_t;


/* Structures _______________________________________________________________ */
struct clan_log_data {
  SLIST_LINK(ClanLog);		/* Double-linked-list link		 */
  time_t time;			/* Date of event			 */
  cllog_t type;			/* Type of event			 */
  idnum_t ch;			/* Character ID number			 */
  long v[4];			/* Extra information			 */
};
struct clan_rank_data {
  clpos_t position;		/* Rank privileges			 */
  char *title_m;		/* Title for male members		 */
  char *title_f;		/* Title for female members		 */
};
struct clan_data {
  SLIST_LINK(Clan);		/* Double-linked-list link		 */
  clan_vnum number;		/* ID Number				 */
  char *name;			/* Short name for clan			 */
  char *alias;			/* Same short name in isname() format	 */
  char *title;			/* Clan full name			 */
  char *founder;		/* Founder's name			 */
  char *description;		/* Clan description			 */
  char *history;		/* Clan history				 */
  char color;			/* Color letter for this clan		 */
  time_t creation;		/* Creation time for this clan		 */
  bitvector16_t flags;		/* Clan flags				 */
  point_t karma;		/* Global clan karma			 */
  Room *room;			/* Start room for members of this clan	 */
  Room *donate;			/* Donate room for this clan		 */
  gold_t gold;			/* Gold this clan own			 */
  short members;		/* Number of clan members		 */
  level_t visible;		/* Visibility level			 */
  level_t enroll;		/* Enrolling level			 */
  clan_rank_num num_ranks;	/* Number of ranks			 */
  ClanRank *ranks;		/* Array of ranks			 */
  LIST_HEADER(ClanLog) log;	/* Log of events			 */
};

struct clan_cmds {
  const char *cmd;
  clpos_t pos;
  level_t level;
  ACMD(*func);
  int subcmd;
};


/* Variable prototypes ______________________________________________________ */
#ifndef CLAN_C
extern LIST_HEADER(Clan) clans;
extern const char *clan_bits[];
extern const char *clan_pos_names[];
#endif

/* Function prototypes ______________________________________________________ */
ClanRank *create_rank(Clan *, clpos_t, const char *, const char *);
int	delete_rank(Clan *, clan_rank_num);
Clan *	create_clan(clan_vnum, const char *);
void	clear_char_clan(Character *);
void	set_char_clan(Character *, Clan *);
void	set_char_rank(Character *, clan_rank_num);
Clan *	is_clan_room(Room *);
Clan *	is_clan_donate(Room *);
void	send_to_clan(Clan *, Character *, clpos_t, const char *);
Clan *	find_clan_name(char *);
Clan *	find_clan_number(clan_vnum);
Clan *	find_clan(Character *, char *);
void	show_clan_info(Character *, Clan *);
int	edit_clan_desc(Character *, Clan *);
int	edit_clan_hist(Character *, Clan *);
void	log_clan_event(Clan *, cllog_t, Character *, int []);
void	free_clan(Clan *);
int	save_clan(Clan *);
int	save_all_clans(void);
vmReturn clanBoot(void);
vmReturn clanClear(void);

ACMD(do_clan);
ACMD(do_clan_say);


#endif /* CLAN_H */
