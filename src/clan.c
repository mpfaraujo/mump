/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: clan.c
 *  Usage: Clan system
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define CLAN_C

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "room.h"
#include "object.h"
#include "clan.h"
#include "editor.h"
#include "mail.h"

#include "constants.h"
#include "interpreter.h"
#include "informative.h"
#include "special.h"
#include "handler.h"
#include "db.h"
#include "plugin.h"
#include "channels.h"

#define MAX_MAIL_SIZE	    4096
#define TABLE_GROW	      32


/* Structures _______________________________________________________________ */
typedef struct ClanCmd		ClanCmd;
typedef struct ClanCmdEntry	ClanCmdEntry;
typedef struct ClanCmdTable	ClanCmdTable;

struct ClanCmd {
  Command basic;	/* Inheritance, SHOULD BE THE FIRST!		 */
  clpos_t clpos;	/* Minimum clan position to use this command.	 */
  level_t cllvl;	/* Minimum level for non-member to use this cmd. */
};

struct ClanCmdEntry {
  const char *name;
  ClanCmd *cmd;
};

struct ClanCmdTable {
  ClanCmdEntry *table;
  int num_cmds;
  int num_alloc;
};

/* Command lists ____________________________________________________________ */
ClanCmdTable clancmd_table_en = { NULL, 0, TABLE_GROW };
ClanCmdTable clancmd_table_pt = { NULL, 0, TABLE_GROW };

/* Command definitions ______________________________________________________ */
game_command_func do_clan;
game_command_func do_clan_apply;
game_command_func do_clan_info;
game_command_func do_clan_history;
game_command_func do_clan_list;
game_command_func do_clan_resign;
game_command_func do_clan_who;
game_command_func do_clan_members;
game_command_func do_clan_say;
game_command_func do_clan_deposit;
game_command_func do_clan_balance;
game_command_func do_clan_withdraw;
game_command_func do_clan_donate;
game_command_func do_clan_enroll;
game_command_func do_clan_kick;
game_command_func do_clan_mail;
game_command_func do_clan_demote;
game_command_func do_clan_promote;
game_command_func do_clan_descript;
game_command_func do_clan_karma;
game_command_func do_clan_debit;
game_command_func do_clan_create;
game_command_func do_clan_delete;
game_command_func do_clan_edit;
game_command_func do_clan_set;
game_command_func do_clan_addrank;
game_command_func do_clan_delrank;
extern game_command_func do_int_ps;		/* cmd.info.c */

/*
 * A 132-character-wide screen or editor is needed to edit the following
 * table comfortably, sorry.
 */
Command cmd_clan		= { 1, POS_DEAD, do_clan };
ClanCmd cmd_clan_apply		= { { 1, POS_DEAD, do_clan_apply },		cl_nothing, 1 };
ClanCmd cmd_clan_info		= { { 1, POS_DEAD, do_clan_info },		cl_nothing, 1 };
ClanCmd cmd_clan_history	= { { 1, POS_DEAD, do_clan_history },		cl_nothing, 1 };
ClanCmd cmd_clan_list		= { { 1, POS_DEAD, do_clan_list },		cl_nothing, 1 };
ClanCmd cmd_clan_policy		= { { 1, POS_DEAD, do_int_ps },			cl_nothing, 1 };
ClanCmd cmd_clan_resign		= { { 1, POS_DEAD, do_clan_resign },		cl_apply, 0 };
ClanCmd cmd_clan_who		= { { 1, POS_DEAD, do_clan_who },		cl_apply, 0 };
ClanCmd cmd_clan_deposit	= { { 1, POS_STANDING, do_clan_deposit },	cl_novice, 0 };
ClanCmd cmd_clan_donate		= { { 1, POS_RESTING, do_clan_donate },		cl_novice, 0 };
ClanCmd cmd_clan_members	= { { 1, POS_DEAD, do_clan_members },		cl_novice, 0 };
ClanCmd cmd_clan_say		= { { 1, POS_SLEEPING, do_clan_say },		cl_novice, 0 };
ClanCmd cmd_clan_balance	= { { 1, POS_SLEEPING, do_clan_balance },	cl_member, 0 };
ClanCmd cmd_clan_withdraw	= { { 1, POS_SLEEPING, do_clan_withdraw },	cl_member, 0 };
ClanCmd cmd_clan_enroll		= { { 1, POS_DEAD, do_clan_enroll },		cl_master, LVL_GOD };
ClanCmd cmd_clan_kick		= { { 1, POS_DEAD, do_clan_kick },		cl_master, LVL_GOD };
ClanCmd cmd_clan_mail		= { { 1, POS_DEAD, do_clan_mail },		cl_master, LVL_GOD };
ClanCmd cmd_clan_demote		= { { 1, POS_DEAD, do_clan_demote },		cl_regent, LVL_GRGOD };
ClanCmd cmd_clan_promote	= { { 1, POS_DEAD, do_clan_promote },		cl_regent, LVL_GRGOD };
ClanCmd cmd_clan_descript	= { { 1, POS_DEAD, do_clan_descript },		cl_leader, 0 };
ClanCmd cmd_clan_karma		= { { LVL_GOD, POS_DEAD, do_clan_karma },	cl_nothing, LVL_GOD };
ClanCmd cmd_clan_debit		= { { LVL_GRGOD, POS_DEAD, do_clan_debit },	cl_nothing, LVL_GRGOD };
ClanCmd cmd_clan_create		= { { LVL_CREATOR, POS_DEAD, do_clan_create },	cl_nothing, LVL_CREATOR };
ClanCmd cmd_clan_delete		= { { LVL_CREATOR, POS_DEAD, do_clan_delete },	cl_nothing, LVL_CREATOR };
ClanCmd cmd_clan_edit		= { { LVL_CREATOR, POS_DEAD, do_clan_edit },	cl_nothing, LVL_CREATOR };
ClanCmd cmd_clan_set		= { { LVL_CREATOR, POS_DEAD, do_clan_set },	cl_nothing, LVL_CREATOR };
ClanCmd cmd_clan_addrank	= { { LVL_CREATOR, POS_DEAD, do_clan_addrank },	cl_nothing, LVL_CREATOR };
ClanCmd cmd_clan_delrank	= { { LVL_CREATOR, POS_DEAD, do_clan_delrank },	cl_nothing, LVL_CREATOR };


/* Global variables _________________________________________________________ */
LIST_HEADER(Clan) clans;


/* Local variables __________________________________________________________ */
const char *clan_bits[] = {
  "HOLY",
  "LOCKMEM",
  NULL
};
const char *clan_pos_names[] = {
  "nothing",
  "apply",
  "novice",
  "member",
  "master",
  "regent",
  "leader",
  NULL
};


/* External variables _______________________________________________________ */
extern SpecProc *bank_special;


/* External function prototypes _____________________________________________ */
int set_channel(Character *ch, bitvector16_t chan, int value);
int perform_drop(Character * ch, Object * obj, char mode, Room *RDR);
void perform_drop_gold(Character * ch, int amount, char mode, Room *RDR);


/* Local editor support _____________________________________________________ */
struct clanmail_edit_data {
  Clan *clan;
  clan_rank_num rank;
  char *msg;
};

static editor_callback_func clan_editor_cb;
static editor_callback_func clanmail_editor_cb;
static void send_clanmail(Descriptor *d, Clan *clan, int nrank, const char *msg);


/* Functions ________________________________________________________________ */
vmReturn
register_clan_command(ClanCmdTable *tbl, const char *name, ClanCmd *cmd) {
  tbl->table[tbl->num_cmds].name = name;
  tbl->table[tbl->num_cmds].cmd = cmd;

  if (++tbl->num_cmds == tbl->num_alloc) {
    tbl->num_alloc += TABLE_GROW;
    tbl->table = realloc(tbl->table, tbl->num_alloc * sizeof(ClanCmdEntry));
  }

  tbl->table[tbl->num_cmds].name = NULL;
  tbl->table[tbl->num_cmds].cmd = NULL;

  return (vmOK);
}

vmReturn
unregister_clan_command(ClanCmdTable *tbl, ClanCmd *cmd) {
  int i, j, found = 0;

  if (!tbl || !cmd)
    return (vmErrInvalidData);

  for (i = 0; i < tbl->num_cmds; i++)
    while (tbl->table[i].cmd == cmd) {
      /* shift following entries up */
      for (j = i; j < tbl->num_cmds; j++)
	tbl->table[j] = tbl->table[j + 1];

      found++;
      tbl->num_cmds--;
    }

  if (found)
    return (vmOK);
  else
    return (vmError);
}

static void __attribute__((constructor))
clancmd_table_constructor(void) {
  clancmd_table_en.table =
    calloc(clancmd_table_en.num_alloc, sizeof(ClanCmdEntry));
  clancmd_table_pt.table =
    calloc(clancmd_table_pt.num_alloc, sizeof(ClanCmdEntry));

#define CMDREG_EN(name, cmd) \
  register_clan_command(&clancmd_table_en, (name), &(cmd))
#define CMDREG_PT(name, cmd) \
  register_clan_command(&clancmd_table_pt, (name), &(cmd))
#define CMDREG_BOTH(name_en, name_pt, cmd) \
  CMDREG_EN((name_en), (cmd));\
  CMDREG_PT((name_pt), (cmd))

  /* Mortal commands */
  CMDREG_BOTH("apply",   "solicitar",	cmd_clan_apply);
  CMDREG_BOTH("info",    "info",	cmd_clan_info);
  CMDREG_BOTH("history", "historia",	cmd_clan_history);
  CMDREG_BOTH("list",    "lista",	cmd_clan_list);
  CMDREG_BOTH("policy",  "politica",	cmd_clan_policy);
  CMDREG_BOTH("resign",  "renunciar",	cmd_clan_resign);
  CMDREG_BOTH("who",     "quem",	cmd_clan_who);
  CMDREG_BOTH("deposit", "depositar",	cmd_clan_deposit);
  CMDREG_BOTH("donate",  "doar",	cmd_clan_donate);
  CMDREG_BOTH("members", "membros",	cmd_clan_members);
  CMDREG_BOTH("say",     "dizer",	cmd_clan_say);
  CMDREG_BOTH("balance", "saldo",	cmd_clan_balance);
  CMDREG_BOTH("withdraw","sacar",	cmd_clan_withdraw);
  CMDREG_BOTH("enroll",  "matricular",	cmd_clan_enroll);
  CMDREG_BOTH("kick",    "chutar",	cmd_clan_kick);
  CMDREG_PT("desmatricular",		cmd_clan_kick);
  CMDREG_BOTH("mail",    "correio",	cmd_clan_mail);
  CMDREG_BOTH("demote",  "rebaixar",	cmd_clan_demote);
  CMDREG_BOTH("promote", "promover",	cmd_clan_promote);
  CMDREG_BOTH("descript","descricao",	cmd_clan_descript);

  /* God commands */
  CMDREG_BOTH("karma",   "karma",	cmd_clan_karma);
  CMDREG_BOTH("debit",   "debitar",	cmd_clan_debit);
  CMDREG_BOTH("create",  "criar",	cmd_clan_create);
  CMDREG_BOTH("delete",  "apagar",	cmd_clan_delete);
  CMDREG_BOTH("edit",    "editar",	cmd_clan_edit);
  CMDREG_BOTH("set",     "ajustar",	cmd_clan_set);
  CMDREG_BOTH("addrank", "nivel-adic",	cmd_clan_addrank);
  CMDREG_BOTH("delrank", "nivel-rem",	cmd_clan_delrank);

#undef CMDREG_EN
#undef CMDREG_PT
#undef CMDREG_BOTH
}


void
list_clan_commands(Character *ch, ClanCmdTable *tbl) {
  int i, no = 0;

  *buf = '\0';

  for (i = 0; i < tbl->num_cmds; i++) {
    if (!(tbl->table[i].cmd->cllvl > 0 &&
	  GET_LEVEL(ch) >= tbl->table[i].cmd->cllvl) &&
	!(tbl->table[i].cmd->clpos != cl_nothing && GET_CLAN(ch) &&
	  GET_CLAN_POS(ch) >= tbl->table[i].cmd->clpos))
      continue;

    sprintf(END_OF(buf), "%-12s ", tbl->table[i].name);
    if (!(++no % 6))
      strcat(buf, "\r\n");
  }

  if (no % 6)
    strcat(buf, "\r\n");

  ch_print(ch, buf);
}


/* -- jr - Jun 14, 2000
 * CLAN command
 * Syntax: clan [command [args]]
 */
ACMD(do_clan)
{
  ClanCmdTable *tbl = &clancmd_table_en;
  ClanCmd *ccmd;
  char ccmdname[MAX_INPUT_LENGTH];
  int i, length;

  if (IS_NPC(ch)) {
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
    return;
  }

  skip_spaces(&argument);

  if (*argument == '-') {
    argument++;
    skip_spaces(&argument);
  } else if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_PT))
    tbl = &clancmd_table_pt;

  if (!*argument) {
    list_clan_commands(ch, tbl);
    return;
  }

  argument = any_one_arg(argument, arg);
  transl_name(arg);

  length = strlen(arg);
  for (i = 0; i < tbl->num_cmds; i++)
    if (!strncmp(arg, tbl->table[i].name, length)) {
      if (tbl->table[i].cmd->cllvl > 0 &&
	  GET_LEVEL(ch) >= tbl->table[i].cmd->cllvl)
	goto command_found;
      if (tbl->table[i].cmd->clpos == cl_nothing)
	continue;
      if (GET_CLAN(ch) && GET_CLAN_POS(ch) >= tbl->table[i].cmd->clpos)
	goto command_found;
    }

  ch_print(ch, "Comando não reconhecido.\r\n");
  return;

command_found:
  skip_spaces(&argument);
  ccmd = tbl->table[i].cmd;

  if (ccmd->basic.level > GET_LEVEL(ch)) {
    ch_printf(ch, "Você não tem permissão para executar esse comando.\r\n");
    return;
  }
  if (ccmd->basic.position > GET_POS(ch)) {
    ch_printf(ch, "Você não está em uma posição adequada para isso.\r\n");
    return;
  }
  if (ccmd->basic.func == NULL) {
    ch_printf(ch, "Sinto, mas este comando ainda não foi implementado.\r\n");
    return;
  }

  sprintf(ccmdname, "%s %s", cmdname, tbl->table[i].name);
  ccmd->basic.func(ch, (Command *) ccmd, ccmdname, argument);
}


/* ------=> Support functions <=---------------------------------------- */

/*
 * Creates a new rank for clan.
 */
ClanRank *create_rank(Clan *clan, clpos_t pos, const char *male,
    const char *female)
{
  int i, j;

  if (clan->num_ranks == 0) {
    clan->num_ranks = 1;
    CREATE(clan->ranks, ClanRank, clan->num_ranks);
  } else {
    ++clan->num_ranks;
    RECREATE(clan->ranks, ClanRank, clan->num_ranks);
    memset(&clan->ranks[clan->num_ranks - 1], 0, sizeof(ClanRank));
  }

  pos = MIN(pos, cl_leader);			// To keep the sanity

  for (i = 0; i < clan->num_ranks - 1; i++)	// Find its position
    if (pos < clan->ranks[i].position)
      break;

  for (j = clan->num_ranks - 1; j > i; --j)	// Relocate following entries
    memcpy(&clan->ranks[j], &clan->ranks[j-1], sizeof(ClanRank));

  clan->ranks[i].position = pos;
  clan->ranks[i].title_m = strdup(male);
  clan->ranks[i].title_f = strdup(female);

  return (&clan->ranks[i]);
}

/*
 * Removes a existing rank from a clan.
 * Returns 0 on success, 1 on failure
 */
int delete_rank(Clan *clan, clan_rank_num rank)
{
  int r;

  if (rank < 0 || rank >= clan->num_ranks) {
    log(logError, 0,
	"Invalid rank %d for clan '%s' (%d) passed to remove_rank()",
	rank, clan->name, clan->number);
    return (1);
  }

  --clan->num_ranks;

  if (clan->ranks[rank].title_m)
    free(clan->ranks[rank].title_m);
  if (clan->ranks[rank].title_f)
    free(clan->ranks[rank].title_f);

  for (r = rank; r < clan->num_ranks; r++)
    memcpy(&clan->ranks[r], &clan->ranks[r+1], sizeof(ClanRank));

  return (0);
}

/*
 * Creates a new, blank, clan.
 */
Clan *create_clan(clan_vnum id, const char *name)
{
  Clan *clan;

  CREATE(clan, Clan, 1);
  INIT_LIST_HEADER(clan->log);

  clan->number = id;
  clan->name = strdup(name);
  clan->alias = transl_name(strdup(name));
  clan->title = strdup(name);
  clan->founder = strdup("Ninguem");
  clan->description = NULL;
  clan->history = NULL;
  clan->color = 'w';
  clan->creation = time(0);
  clan->flags = 0;
  clan->karma = 0;
  clan->room = NULL;
  clan->donate = NULL;
  clan->gold = 0;
  clan->members = 0;
  clan->visible = LVL_DEMIGOD;
  clan->enroll = LVL_DEMIGOD;
  clan->num_ranks = 0;
  clan->ranks = NULL;

  create_rank(clan, cl_apply, "Solicitante", "Solicitante");
  create_rank(clan, cl_novice, "Novato", "Novata");
  create_rank(clan, cl_member, "Membro", "Membro");
  create_rank(clan, cl_master, "Mestre", "Mestre");
  create_rank(clan, cl_regent, "Regente", "Regente");
  create_rank(clan, cl_leader, "Líder", "Líder");

  SLIST_APPEND(clans, clan);

  return (clan);
}


/* -- jr Dec 31, 2000
 * clear_char_clan(ch);
 * set_char_clan(ch, clan);
 * set_char_rank(ch, rank);
 * Functions that manipulates players in their clans.
 */
void clear_char_clan(Character *ch)
{
  if (IS_NPC(ch) || GET_CLAN(ch) == NULL)
    return;
  if (POS_MEMBER(GET_CLAN_POS(ch)))
    GET_CLAN(ch)->members--;
  GET_CLAN(ch) = NULL;
  GET_CLAN_NUM(ch) = 0;
  GET_CLAN_RANK(ch) = 0;
  player_table[GET_PFILEPOS(ch)].clan = 0;
  player_table[GET_PFILEPOS(ch)].clan_rank = 0;
}

void set_char_clan(Character *ch, Clan *clan)
{
  if (IS_NPC(ch))
    return;
  if (GET_CLAN(ch))
    clear_char_clan(ch);
  GET_CLAN(ch) = clan;
  GET_CLAN_NUM(ch) = clan->number;
  GET_CLAN_RANK(ch) = 0;
  player_table[GET_PFILEPOS(ch)].clan = clan->number;
  player_table[GET_PFILEPOS(ch)].clan_rank = 0;
}

void set_char_rank(Character *ch, clan_rank_num rank)
{
  if (IS_NPC(ch) || GET_CLAN(ch) == NULL || rank < 0
      || rank >= GET_CLAN(ch)->num_ranks)
    return;

  if (POS_MEMBER(GET_CLAN_POS(ch)) && !POS_MEMBER(GET_RANK_POS(GET_CLAN(ch), rank)))
    GET_CLAN(ch)->members--;
  else if (!POS_MEMBER(GET_CLAN_POS(ch)) && POS_MEMBER(GET_RANK_POS(GET_CLAN(ch), rank)))
    GET_CLAN(ch)->members++;

  GET_CLAN_RANK(ch) = rank;
  player_table[GET_PFILEPOS(ch)].clan = GET_CLAN(ch)->number;
  player_table[GET_PFILEPOS(ch)].clan_rank = rank;
}


/* -- jr - May 27, 2000
 * is_clan_room(room)
 * Function to check if 'room' is a clan start room.
 */
Clan *is_clan_room(Room *room)
{
  Clan *clan;

  if (!room)
    return (NULL);

  SLIST_FOR(clans, clan)
    if (room == clan->room)
      return (clan);

  return (NULL);
}


/* -- jr - May 27, 2000
 * is_clan_donate(room)
 * Function to check if 'room' is a clan donation room.
 */
Clan *is_clan_donate(Room *room)
{
  Clan *clan;

  if (!room)
    return (NULL);

  SLIST_FOR(clans, clan)
    if (room == clan->donate)
      return (clan);

  return (NULL);
}


/* -- jr - Jul 09, 2000
 * send_to_clan(clan, pos, msg)
 * Send 'msg' to all members of clan 'clan' that theyr ranks are greater than
 * or equal to 'rank'.
 */
void send_to_clan(Clan *clan, Character *exclude, clpos_t pos,
		  const char *messg)
{
  Descriptor *i;
  Character *tch;

  if (messg == NULL)
    return;

  SLIST_FOR(descriptor_list, i) {
    if (STATE(i) != CON_PLAYING)
      continue;

    tch = i->original ? i->original : i->character;

    if (!GET_CLAN(tch) || GET_CLAN(tch) != clan)
      continue;
    if (GET_CLAN_POS(tch) < pos)
      continue;
    if (exclude && tch == exclude)
      continue;

    if (i->editor)
      send_to_cache(messg, i);
    else
      SEND_TO_Q(messg, i);
  }
}


/* -- jr - Jun 25, 2001
 * clan_act(txt, clan, ch, tch, pos)
 */
void clan_act(const char *str, Clan *clan, Character *ch, Character *vict,
	      clpos_t pos)
{
  Descriptor *d;
  Character *to;

  if (!str || !*str)
    return;

  SLIST_FOR(descriptor_list, d) {
    if (STATE(d) != CON_PLAYING)
      continue;

    to = d->original ? d->original : d->character;

    if (to == ch || (vict && to == vict))
      continue;
    if (!GET_CLAN(to) || GET_CLAN(to) != clan)
      continue;
    if (!CAN_SEE(to, ch) || (vict && !CAN_SEE(to, vict)))
      continue;
    if (GET_CLAN_POS(to) < pos)
      continue;

    perform_act(str, ch, NULL, vict, to, NULL);
  }
}


/* -- jr - Dec 25, 2000
 * find_clan_name(name)
 */
Clan *find_clan_name(char *name)
{
  Clan *clan;

  if (*name == '\0')
    return (NULL);

  transl_name(name);

  SLIST_FOR(clans, clan)
    if (!strcmp(name, clan->alias))
      return (clan);

  return (NULL);
}


/* -- jr - Dec 25, 2000
 * find_clan_number(number)
 */
Clan *find_clan_number(clan_vnum number)
{
  Clan *clan;

  if (number <= 0)
    return (NULL);

  SLIST_FOR(clans, clan)
    if (number == clan->number)
      return (clan);

  return (NULL);
}


/* -- jr - Jul 06, 2000
 * find_clan(ch, arg)
 * Try to find that matches arg. Maybe a clan number or a clan name.
 * Returns a pointer to clan_data structure or NULL.
 */
Clan *find_clan(Character *ch, char *arg)
{
  Clan *clan;

  if (!*arg) {
    ch_printf(ch, "Especifique o nome ou número do clã.\r\n");
    return (NULL);
  }

  if (isdigit(*arg))
    clan = find_clan_number(atoi(arg));
  else
    clan = find_clan_name(arg);

  if (clan == NULL || clan->visible > GET_LEVEL(ch)) {
    ch_printf(ch, "Clã não encontrado.\r\n");
    return (NULL);
  }

  return (clan);
}


/* -- jr - Jun 14, 2000
 * show_clan_info(ch, clan)
 * Show info about clan 'clan' to 'ch'.
 */
void show_clan_info(Character *ch, Clan *clan)
{
  int i;
  vmString str;

  vmStrInit(&str);

  vmStrCat(&str, "&WInformações sobre o clã:&n\r\n");

  sprintf(buf, "   Número..: [&g%3d&n]             Nome....: [&%c%-12s&n]\r\n",
	  clan->number, clan->color, clan->name);
  vmStrCat(&str, buf);

  sprintf(buf, "   Título..: [&W%-40s&n]\r\n", clan->title);
  vmStrCat(&str, buf);

  sprintf(buf, "   Fundador: [%-12s]    Membros.: [%3d]    Nível...: [%3d]",
	  clan->founder, clan->members, clan->enroll);

  if (GET_LEVEL(ch) >= LVL_GRIMM)
    sprintf(END_OF(buf), "    (&Wi&G%d&n)\r\n", clan->visible);
  else
    strcat(buf, "\r\n");

  vmStrCat(&str, buf);

  if ((GET_CLAN(ch) == clan && GET_CLAN_POS(ch) >= cl_member) ||
      GET_LEVEL(ch) >= LVL_DEMIGOD) {
    sprintf(buf, "   Banco...: [%12lu]\r\n", clan->gold);
    vmStrCat(&str, buf);
  }

  if (GET_LEVEL(ch) >= LVL_DEMIGOD) {
    if (clan->room) {
      sprintf(buf, "   Sede....: [%5d: %-30s]\r\n", clan->room->vnum, clan->room->name);
      vmStrCat(&str, buf);
    }
    if (clan->donate) {
      sprintf(buf, "   Doações.: [%5d: %-30s]\r\n", clan->donate->vnum, clan->donate->name);
      vmStrCat(&str, buf);
    }
    sprintbit(CLAN_FLAGS(clan), clan_bits, buf2);
    sprintf(buf, "   Flags...: &g%s&n\r\n", buf2);
    vmStrCat(&str, buf);
    sprintf(buf, "   Criação.: %-24.24s\r\n", ctime(&clan->creation));
    vmStrCat(&str, buf);
  }

  if (clan->description) {
    vmStrCat(&str, "\n&WDescrição do clã:&n\r\n");
    vmStrCat(&str, clan->description);
    vmStrCat(&str, "&+n---\r\n");
  }

  vmStrCat(&str, "\n&WNíveis do clã:&n\r\n");
  for (i = 0; i < clan->num_ranks; i++) {
    if (GET_LEVEL(ch) >= LVL_DEMIGOD)
      sprintf(buf, "  &c%3d&n.  <%-6s>  %-14s  %s\r\n",
	      i, clan_pos_names[clan->ranks[i].position],
	      clan->ranks[i].title_m, clan->ranks[i].title_f);
    else
      sprintf(buf, "  &c%3d&n.  %-14s  %s\r\n",
	      i, clan->ranks[i].title_m, clan->ranks[i].title_f);
    vmStrCat(&str, buf);
  }

  page_string(ch->desc, vmStrGet(&str), ps_dynamic);
}


/*
 * Callback function for general clan string editing.
 */
static int clan_editor_cb(Descriptor *d, int func, void *data)
{
  Clan *clan = data;

  if (func == EDITOR_SAVE) {
    SEND_TO_Q(OK, d);
    save_clan(clan);
  } else
    d_printf(d, "Abortado.\r\n");

  return (0);
}


/* -- jr - Jul 06, 2000
 * edit_clan_desc(ch, clan);
 * Start editing description for clan 'clan' by 'ch', if possible.
 * Returns TRUE on success, FALSE on fail.
 */
int edit_clan_desc(Character *ch, Clan *clan)
{
  Descriptor *d;
  Editor *ed;

  SLIST_FOR(descriptor_list, d) {
    if (d->editor && d->editor->str && *d->editor->str == clan->description) {
      ch_printf(ch, "Já existe alguém escrevendo esta descrição.\r\n");
      return (FALSE);
    }
  }

  ed = create_editor(&clan->description, MAX_CLAN_DESC_LENGTH);
  set_editor_cb(ed, clan_editor_cb, clan);
  editor_start(DESC(ch), ed);
  return (TRUE);
}


/* -- jr - Jan 17, 2001
 * edit_clan_hist(ch, clan);
 * Start editing history for clan 'clan' by 'ch', if possible.
 * Returns TRUE on success, FALSE on fail.
 */
int edit_clan_hist(Character *ch, Clan *clan)
{
  Descriptor *d;
  Editor *ed;

  SLIST_FOR(descriptor_list, d) {
    if (d->editor && d->editor->str && *d->editor->str == clan->history) {
      ch_printf(ch, "Já existe alguém escrevendo esta história.\r\n");
      return (FALSE);
    }
  }

  ed = create_editor(&clan->history, MAX_CLAN_HIST_LENGTH);
  set_editor_cb(ed, clan_editor_cb, clan);
  editor_start(DESC(ch), ed);
  return (TRUE);
}


/* -- jr - May 29, 2001
 * log_clan_event(clan, type, ch, val);
 * Logs a clan event.
 */
void log_clan_event(Clan *clan, cllog_t type, Character *ch, int vals[4])
{
  int i;
  ClanLog *logent;

  if (!CLAN_FLAGGED(clan, CLAN_HOLY) && GET_LEVEL(ch) >= LVL_DEMIGOD)
    return;
  if (GET_LEVEL(ch) >= LVL_CREATOR)
    return;

  CREATE(logent, ClanLog, 1);
  INIT_SLIST_LINK(logent);
  logent->time = time(0);
  logent->type = type;
  logent->ch = GET_IDNUM(ch);
  for (i = 0; i < 4; i++)
    logent->v[i] = vals[i];

  SLIST_APPEND(clan->log, logent);
}


/* -- jr - Dec 19, 2000
 * free_clan(clan);
 * Dealocates and frees all structures used by clan data.
 */
void free_clan(Clan *clan)
{
  int i;

  if (clan->name)
    free(clan->name);

  if (clan->alias)
    free(clan->alias);

  if (clan->title)
    free(clan->title);

  if (clan->founder)
    free(clan->founder);

  if (clan->description)
    free(clan->description);

  if (clan->history)
    free(clan->history);

  for (i = 0; i < clan->num_ranks; i++) {
    if (clan->ranks[i].title_m)
      free(clan->ranks[i].title_m);
    if (clan->ranks[i].title_f)
      free(clan->ranks[i].title_f);
  }

  if (clan->ranks)
    free(clan->ranks);

  free(clan);
}


/* -- jr - Dec 18, 2000
 * save_clan(clan);
 * Saves clan 'clan'. Returns TRUE on success, FALSE on fail.
 */
int save_clan(Clan *clan)
{
  FILE *fl;
  bxBlock *root, *blk;
  char filename[256];
  int i;

  if (clan == NULL) {
    core_dump();
    return (FALSE);
  }

  sprintf(filename, "%s%d.%s", DIR_CLAN, clan->number, SUF_CLAN);

  if ((fl = fopen(filename, "w")) == NULL) {
    log(logError, 0, "Unable to write clan definition file '%s': %s.",
	filename, strerror(errno));
    return (FALSE);
  }

  fprintf(fl, "# VitaliaMUD - Copyright (C) 2000-2001 - Juliano Ravasi Ferraz\n");
  fprintf(fl, "# Clan definition file\n");
  fprintf(fl, "#\n");

  root = bx_new_block();
  blk = bx_new_block();

  sprintf(buf, "%c", clan->color);
  bx_ez_entry(blk, "name", "s", clan->name);
  bx_ez_entry(blk, "title", "s", clan->title);
  bx_ez_entry(blk, "founder", "s", clan->founder);
  if (clan->description)
    bx_ez_entry(blk, "descr", "s", clan->description);
  if (clan->history)
    bx_ez_entry(blk, "hist", "s", clan->history);
  bx_ez_entry(blk, "color", "c*", buf);
  bx_ez_entry(blk, "creation", "d", clan->creation);
  bx_ez_entry(blk, "flags", "d", clan->flags);
  bx_ez_entry(blk, "karma", "d", clan->karma);
  if (clan->room)
    bx_ez_entry(blk, "room", "d", clan->room->vnum);
  if (clan->donate)
    bx_ez_entry(blk, "donate", "d", clan->donate->vnum);
  bx_ez_entry(blk, "gold", "d", clan->gold);
  bx_ez_entry(blk, "visible", "d", clan->visible);
  bx_ez_entry(blk, "enroll", "d", clan->enroll);

  for (i = 0; i < clan->num_ranks; i++)
    bx_ez_entry(blk, "rank", "css", clan_pos_names[clan->ranks[i].position],
		 clan->ranks[i].title_m, clan->ranks[i].title_f);

  bx_ez_entry(root, "clan", "db", clan->number, blk);

  bx_print(fl, root);
  bx_destroy_block(root);

  fclose(fl);
  return (TRUE);
}


/* -- jr - Dec 18, 2000
 * save_all_clans();
 * Saves all clans defined. Returns TRUE on success, or FALSE if some failure
 * occours (appropriate syslog messages are generated).
 */
int save_all_clans(void)
{
  FILE *idx;
  Clan *clan;
  char filename[256];
  int ok = TRUE;

  sprintf(filename, "%s%s", DIR_CLAN, FILE_INDEX);

  if ((idx = fopen(filename, "w")) == NULL) {
    log(logError, 0, "Unable to write clan index file '%s': %s",
	filename, strerror(errno));
    return (FALSE);
  }

  fprintf(idx, "# VitaliaMUD - Copyright (C) 2000-2001 - Juliano Ravasi Ferraz\n");
  fprintf(idx, "# Clan index file\n");
  fprintf(idx, "#\n");

  SLIST_FOR(clans, clan) {
    fprintf(idx, "%d.%s\n", clan->number, SUF_CLAN);
    ok &= save_clan(clan);
  }

  fclose(idx);
  return (ok);
}


/* -- jr - Jan 17, 2001
 * load_clan_from_file(filename);
 * Loads a clan from file. Returns TRUE on success, FALSE on fail.
 */
static int load_clan_from_file(const char *fname)
{
  char filename[256];
  Clan *clan = NULL;
  int id, i;
  bxParser *bx = NULL;
  bxBlock *root = NULL, *blk;
  bxEntry *ent1, *ent2;
  int v1;
  long l1;
  char *s1, *s2, *s3;

  sprintf(filename, "%s%s", DIR_CLAN, fname);

  bx = bx_init_parser();
  bx_set_error_function(bx, bxlog);

  v1 = bx_parse_file(bx, filename);

  if (v1 != BX_OK) {
    log(logError, 0, "Unable to read clan definition due to bx_parse_file() errors.");
    bx_destroy_parser(bx);
    return (FALSE);
  }

  root = bx_get_root_block(bx);
  ent1 = NULL;
  while ((ent1 = bx_get_entry(root, "clan", ent1))) {
    if (bx_parse_entry(ent1, "ib*", &id, &blk) < 2) {
      log(logError, 0, "Invalid 'clan' entry on file '%s'.", filename);
      goto err_do_free;
    }

    if (id <= 0) {
      log(logError, 0, "Invalid clan number %d on file '%s'.", id, filename);
      goto err_do_free;
    } else if (find_clan_number(id)) {
      log(logError, 0, "Clan with number %d redefined on file '%s'.", id, filename);
      goto err_do_free;
    }

    CREATE(clan, Clan, 1);
    INIT_LIST_HEADER(clan->log);

    clan->number = id;
    clan->name = NULL;
    clan->alias = NULL;
    clan->title = NULL;
    clan->founder = NULL;
    clan->description = NULL;
    clan->history = NULL;
    clan->color = 'w';
    clan->creation = time(0);
    clan->flags = 0;
    clan->karma = 0;
    clan->room = NULL;
    clan->donate = NULL;
    clan->gold = 0;
    clan->members = 0;
    clan->visible = LVL_DEMIGOD;
    clan->enroll = LVL_DEMIGOD;
    clan->num_ranks = 0;
    clan->ranks = NULL;

    if ((ent2 = bx_get_entry(blk, "name", NULL)))
      if (bx_parse_entry(ent2, "s", &clan->name) < 1)
	goto err_ent_parse;
    clan->alias = transl_name(strdup(clan->name));

    if ((ent2 = bx_get_entry(blk, "title", NULL)))
      if (bx_parse_entry(ent2, "s", &clan->title) < 1)
	goto err_ent_parse;

    if ((ent2 = bx_get_entry(blk, "founder", NULL)))
      if (bx_parse_entry(ent2, "s", &clan->founder) < 1)
	goto err_ent_parse;

    if ((ent2 = bx_get_entry(blk, "descr", NULL)))
      if (bx_parse_entry(ent2, "s", &clan->description) < 1)
	goto err_ent_parse;

    if ((ent2 = bx_get_entry(blk, "hist", NULL)))
      if (bx_parse_entry(ent2, "s", &clan->history) < 1)
	goto err_ent_parse;

    if ((ent2 = bx_get_entry(blk, "color", NULL))) {
      if (bx_parse_entry(ent2, "c*", &s1) < 1)
	goto err_ent_parse;
      else
	clan->color = s1[0];
    }

    if ((ent2 = bx_get_entry(blk, "creation", NULL))) {
      if (bx_parse_entry(ent2, "i+", &l1) < 1)
	goto err_ent_parse;
      else
	clan->creation = l1;
    }

    if ((ent2 = bx_get_entry(blk, "flags", NULL))) {
      if (bx_parse_entry(ent2, "i+", &l1) < 1)
	goto err_ent_parse;
      else
	clan->flags = l1;
    }

    if ((ent2 = bx_get_entry(blk, "karma", NULL))) {
      if (bx_parse_entry(ent2, "i+", &l1) < 1)
	goto err_ent_parse;
      else
	clan->karma = l1;
    }

    if ((ent2 = bx_get_entry(blk, "room", NULL))) {
      if (bx_parse_entry(ent2, "i", &v1) < 1)
	goto err_ent_parse;
      clan->room = get_room_by_vnum(v1);
    }

    if ((ent2 = bx_get_entry(blk, "donate", NULL))) {
      if (bx_parse_entry(ent2, "i", &v1) < 1)
	goto err_ent_parse;
      clan->donate = get_room_by_vnum(v1);
    }

    if ((ent2 = bx_get_entry(blk, "gold", NULL))) {
      if (bx_parse_entry(ent2, "i+", &l1) < 1)
	goto err_ent_parse;
      else
	clan->gold = l1;
    }

    if ((ent2 = bx_get_entry(blk, "visible", NULL))) {
      if (bx_parse_entry(ent2, "i", &v1) < 1)
	goto err_ent_parse;
      else
	clan->visible = v1;
    }

    if ((ent2 = bx_get_entry(blk, "enroll", NULL))) {
      if (bx_parse_entry(ent2, "i", &v1) < 1)
	goto err_ent_parse;
      else
	clan->enroll = v1;
    }

    ent2 = NULL;
    while ((ent2 = bx_get_entry(blk, "rank", ent2))) {
      if (bx_parse_entry(ent2, "c*s*s*", &s1, &s2, &s3) < 3)
	goto err_ent_parse;

      if ((i = search_block(s1, clan_pos_names, TRUE)) < 0) {
	log(logError, 0, "Unknown clan position '%s' for rank on clan #%d.",
	     s1, clan->number);
	goto err_ent_parse;
      }

      create_rank(clan, i, s2, s3);
    }

    SLIST_APPEND(clans, clan);
    /*
    slog("   Clan '%s' (%d) loaded.", clan->name, clan->number);
    */
    clan = NULL;
  }

  bx_destroy_parser(bx);
  bx_destroy_block(root);
  return (TRUE);

err_ent_parse:
  log(logError, 0, "Invalid entry '%s' in definition of clan #%d from file '%s'.",
      ent2->name, clan->number, filename);

err_do_free:
  if (clan)
    free_clan(clan);
  if (bx)
    bx_destroy_parser(bx);
  if (root)
    bx_destroy_block(root);
  return (FALSE);

}


/* -- jr - Dec 18, 2000
 * load_clans();
 * Loads all clans to memory. Returns TRUE on success, or FALSE is some failure
 * occours (appropriate syslog messages are generated).
 */
static vmReturn load_all_clans(void) {
  FILE *idx;
  int r, ok = TRUE, count = 0;
  char filename[MAX_LINE_LENGTH];

  sprintf(filename, "%s%s", DIR_CLAN, FILE_INDEX);

  if ((idx = fopen(filename, "r")) == NULL) {
    if (errno == ENOENT) {
      log(logFile, 0, "   Clan control file '%s' does not exist.",
	  filename);
      return (vmSkip);
    } else {
      log(logError, 0, "Unable to read clan index file '%s': %s",
	  filename, strerror(errno));
      return (vmError);
    }
  }

  while (getline(idx, filename, MAX_LINE_LENGTH, ig_empty | ig_hashed | strip_nl)) {
    if ((r = load_clan_from_file(filename)))
      count++;
    ok &= r;
  }

  fclose(idx);

  slog("   %d clans loaded.", count);
  return (ok ? vmOK : vmError);
}


/* -- jr - Dec 24, 2000
 * count_clan_members();
 * Walk through playerfile and counts all clan members, storing its results on
 * each clan data structure.
 */
static void count_clan_members(void) {
  PlayerStore vbuf;
  Clan *clan;
  signed short clan_num;
  int i;

  for (i = 0; i <= top_of_p_table; i++) {
    if (load_char_raw(i, &vbuf) < 0)
      continue;

    if (IS_SET(vbuf.flags, PLR_DELETED))
      continue;

    if ((clan_num = vbuf.clan_num) == 0)
      continue;

    if ((clan = find_clan_number(clan_num)) == NULL)
      continue;

    if (!POS_MEMBER(GET_RANK_POS(clan, vbuf.clan_rank)))
      continue;

    clan->members++;
  }
}


/* -- jr - Apr 21, 2001
 * Boots the clan system.
 */
vmReturn clanBoot(void)
{
  slog("Booting clan system.");

  INIT_LIST_HEADER(clans);
  if (!SUCCESS(load_all_clans()))
    return (vmError);

  slog("Clan member counting.");
  count_clan_members();

  return (vmOK);
}


/* -- jr - Jan 06, 2001
 * Clear the clan system.
 */
vmReturn clanClear(void)
{
  Clan *clan, *next;

  SLIST_FOR_SECURE(clans, clan, next) {
    SLIST_REMOVE(clans, clan);
    free_clan(clan);
  }

  return (vmOK);
}


/* ------=> Clan commands <=-------------------------------------------- */


/* -- jr - Jul 09, 2000
 * CLAN APPLY command
 * Syntax: clan apply [id|name]
 */
ACMD(do_clan_apply)
{
  Clan *clan;

  if (IS_NPC(ch)) {
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
    return;
  }

  argument = one_argument(argument, arg);

  if ((clan = find_clan(ch, arg)) == NULL)
    return;

  if (GET_CLAN(ch)) {
    if (GET_CLAN(ch) == clan) {
      if (GET_CLAN_POS(ch) > cl_apply)
	ch_printf(ch, "Você já pertence a esse clã... o que está tentando fazer?\r\n");
      else
	ch_printf(ch, "Você já solicitou sua inscrição neste clã...\r\n");
    } else {
      ch_printf(ch, "Você deverá deixar seu clã se quiser pertencer a outro.\r\n");
      return;
    }
  }

  if (GET_LEVEL(ch) < clan->enroll) {
    ch_printf(ch, "Você precisa atingir o nível %d para poder fazer parte deste clã.\r\n",
	      clan->enroll);
    return;
  } else if (GET_RANK_POS(clan, 0) != cl_apply) {
    ch_printf(ch, "Este clã não aceita inscrições.\r\n");
    return;
  }

  set_char_clan(ch, clan);
  set_char_rank(ch, 0);

  clan_act("$n solicita ingresso no clã.", clan, ch, NULL, cl_master);

  log(logNrm | logFile, MAX(GET_INVIS_LEV(ch), LVL_GOD),
      "(Clan) %s has self-applied to %s (%d).", GET_NAME(ch), clan->name,
      clan->number);

  ch_printf(ch, "Você agora solicita pelo seu ingresso no clã %s.\r\n", clan->title);
  save_char(ch);
}


/* -- jr - Jun 15, 2000
 * CLAN INFO command
 * Syntax: clan info [id|name]
 */
ACMD(do_clan_info)
{
  Clan *clan;

  argument = one_argument(argument, arg);

  if (!*arg) {
    if (GET_CLAN_EDIT(ch))
      show_clan_info(ch, GET_CLAN_EDIT(ch));
    else if (GET_CLAN(ch))
      show_clan_info(ch, GET_CLAN(ch));
    else
      ch_printf(ch, "Especifique o nome ou número do clã.\r\n");
  } else if ((clan = find_clan(ch, arg)) != NULL)
    show_clan_info(ch, clan);
}


/* -- jr - Jan 17, 2001
 * CLAN HISTORY command
 * Syntax: clan history <id|name>
 */
ACMD(do_clan_history)
{
  Clan *clan;

  if (!ch->desc)
    return;

  argument = one_argument(argument, arg);

  if (!*arg) {
    if ((clan = GET_CLAN(ch)) == NULL)
      ch_printf(ch, "Especifique o nome ou número do clã.\r\n");
    else if (clan->history == NULL || *clan->history == '\0')
      ch_printf(ch, "Este clã não possui história por enquanto.\r\n");
    else
      page_string(ch->desc, GET_CLAN(ch)->history, ps_copy);
  } else if ((clan = find_clan(ch, arg)) != NULL) {
    if (clan->history == NULL || *clan->history == '\0')
      ch_printf(ch, "Este clã não possui história por enquanto.\r\n");
    else
      page_string(ch->desc, clan->history, ps_copy);
  }
}


/* -- jr - Jun 14, 2000
 * CLAN LIST command
 * Syntax: clan list
 */
ACMD(do_clan_list)
{
  Clan *clan;
  vmString str;
  int count = 0;

  vmStrInit(&str);

  SLIST_FOR(clans, clan) {
    if (clan->visible > GET_LEVEL(ch))
      continue;
    sprintf(buf1, "(&%c%.12s&n)", clan->color, clan->name);
    sprintf(buf, "%3d. %-40s %-18s %-12s %3d\r\n",
	    clan->number, clan->title, buf1, clan->founder, clan->members);
    vmStrCat(&str, buf);
    count++;
  }

  if (count == 0) {
    ch_printf(ch, "Nenhum clã.\r\n");
    vmStrFree(&str);
  } else
    new_page_string(ch->desc, vmStrGet(&str), ps_dynamic,
      "&WNum. Título                                   Nome           Fundador     Mem&n\r\n");
}


/* -- jr Jul 09, 2000
 * CLAN RESIGN command
 * Syntax: clan resign
 */
ACMD(do_clan_resign)
{
  Clan *clan;

  if (IS_NPC(ch)) {
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
    return;
  }

  if ((clan = GET_CLAN(ch)) == NULL) {
    ch_printf(ch, "Você não faz parte de nenhum clã.\r\n");
    return;
  }

  if (POS_MEMBER(GET_CLAN_POS(ch))) {
    if (CLAN_FLAGGED(clan, CLAN_LOCKMEM) && GET_CLAN_POS(ch) != cl_leader) {
      ch_printf(ch, "Você não pode abandonar o clã sem a permissão de um superior.\r\n");
      return;
    }
    CONFIRM("Deseja realmente abandonar seu clã?\r\n", "");
    ch_printf(ch, "Você abandona o clã.\r\n");
    clan_act("$n abandona o clã.", clan, ch, NULL, cl_novice);
  } else {
    ch_printf(ch, "Você não solicita mais seu ingresso no clã.\r\n");
    clan_act("$n não deseja mais fazer parte do clã.", clan, ch, NULL, cl_master);
  }

  clear_char_clan(ch);

  log(logNrm | logFile, MAX(GET_INVIS_LEV(ch), LVL_GOD),
      "(Clan) %s resign %s subscription on %s (%d).", GET_NAME(ch),
      HSHR(ch), clan->name, clan->number);

  save_char(ch);
}


/* -- jr - Dec 10, 2000
 * CLAN WHO command
 * Syntax: clan who
 */
ACMD(do_clan_who)
{
  Descriptor *d;
  Character *tch;
  Clan *clan;
  signed short rank;
  int num_members = 0, num_requests = 0, num_total = 0;
  vmString str, str1;

  if (IS_NPC(ch)) {
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
    return;
  }

  if ((clan = GET_CLAN(ch)) == NULL || GET_CLAN_POS(ch) == cl_nothing) {
    ch_printf(ch, "Você não faz parte de nenhum clã.\r\n");
    return;
  } else if (clan->num_ranks <= 0) {
    ch_printf(ch, "Este clã não possui nenhuma posição ainda.\r\n");
    return;
  }

  vmStrInit(&str);
  sprintf(buf, "&%c%s&n: %s\r\n\n", GET_CLAN(ch)->color, GET_CLAN(ch)->name,
	  GET_CLAN(ch)->title);
  vmStrCat(&str, buf);

  vmStrInit(&str1);

  for (rank = clan->num_ranks - 1;
       GET_RANK_POS(clan, rank) > cl_apply; rank--) {

    SLIST_FOR(descriptor_list, d) {
      if (STATE(d) != CON_PLAYING)
	continue;

      if (d->original)
	tch = d->original;
      else if (d->character)
	tch = d->character;
      else
	continue;

      if (IS_NPC(tch))
	continue;
      if (!GET_CLAN(tch) || !CAN_SEE(ch, tch))
	continue;
      if (GET_LEVEL(ch) < LVL_IMMORT && PLR_FLAGGED(tch, PLR_FROZEN))
	continue;
      if (GET_CLAN(tch) != clan || GET_CLAN_RANK(tch) != rank)
	continue;

      num_members++;
      num_total++;

      sprintf(buf, "  [%-14s] [%3d %3s] &B%s &w%s&+n",
	      GET_RANK_TITLE(tch), GET_LEVEL(tch), CLASS_ABBR(tch),
	      GET_NAME(tch), GET_TITLE(tch));

      who_flags(ch, tch, d, END_OF(buf), 1);
      strcat(buf, "\r\n");

      vmStrCat(&str1, buf);
    }

  }

  if (num_members) {
    char *tx;

    sprintf(buf, "&+W---[&CMembros do Clã&W]----------------------------------------------------[&+y%3d&+W]---&+n\r\n",
	    num_members);
    vmStrCat(&str, buf);

    tx = vmStrGet(&str1);
    vmStrCat(&str, tx);
    free(tx);
  } else
    vmStrFree(&str1);

  if (POS_MEMBER(GET_CLAN_POS(ch))) {
    vmStrInit(&str1);

    for (; rank >= 0; rank--) {

      SLIST_FOR(descriptor_list, d) {
	if (STATE(d) != CON_PLAYING)
	  continue;

	if (d->original)
	  tch = d->original;
	else if (d->character)
	  tch = d->character;
	else
	  continue;

	if (IS_NPC(tch))
	  continue;
	if (!GET_CLAN(tch) || !CAN_SEE(ch, tch))
	  continue;
	if (GET_LEVEL(ch) < LVL_IMMORT && PLR_FLAGGED(tch, PLR_FROZEN))
	  continue;
	if (GET_CLAN(tch) != clan || GET_CLAN_RANK(tch) != rank)
	  continue;

	num_requests++;
	num_total++;

	sprintf(buf, "  [%-14s] [%3d %3s] &B%s &w%s&+n",
		GET_RANK_TITLE(tch), GET_LEVEL(tch), CLASS_ABBR(tch),
		GET_NAME(tch), GET_TITLE(tch));
	who_flags(ch, tch, d, END_OF(buf), 1);
	strcat(buf, "\r\n");

	vmStrCat(&str1, buf);
      }

    }

    if (num_requests) {
      char *tx;

      if (num_members)
	vmStrCat(&str, "\n");

      sprintf(buf, "&+W---[&CSolicitantes&W]------------------------------------------------------[&+y%3d&+W]---&+n\r\n",
	      num_requests);
      vmStrCat(&str, buf);

      tx = vmStrGet(&str1);
      vmStrCat(&str, tx);
      free(tx);
    } else
      vmStrFree(&str1);
  }

  if (num_total == 0) {
    ch_printf(ch, "Ninguém!\r\n");
    vmStrFree(&str);
  } else
    page_string(ch->desc, vmStrGet(&str), ps_dynamic);
}


ACMD(do_clan_members)
{
  PlayerStore vbuf;
  Character *tch;
  Clan *clan;
  int i, player_i;
  int num_members = 0, num_requests = 0, num_total = 0;
  signed short rank;
  vmString str;

  if (IS_NPC(ch)) {
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
    return;
  }

  if (GET_LEVEL(ch) >= LVL_DEMIGOD) {
    argument = one_argument(argument, arg);
    if (*arg) {
      if ((clan = find_clan(ch, arg)) == NULL)
	return;
    } else if (!(clan = GET_CLAN(ch)) || !GET_CLAN_RANK(ch)) {
      ch_printf(ch, "Você não faz parte de nenhum clã.\r\n");
      return;
    }
  } else if (!(clan = GET_CLAN(ch)) || GET_CLAN_POS(ch) == cl_nothing) {
    ch_printf(ch, "Você não faz parte de nenhum clã.\r\n");
    return;
  }

  vmStrInit(&str);

  for (rank = clan->num_ranks - 1; rank >= 0; rank--)
    for (i = 0; i <= top_of_p_table; i++) {
      if (player_table[i].clan != clan->number)
	continue;
      if (player_table[i].clan_rank != rank)
	continue;
      if ((player_i = load_char_raw(i, &vbuf)) < 0)
	continue;

      tch = create_player();
      store_to_char(&vbuf, tch);

      if (GET_CLAN(tch) != clan)
	log(logError, 0,
	    "Unexpected inconsistency: player_index points to a non-clan-member player.");
      else if (!PLR_FLAGGED(ch, PLR_DELETED)) {
	sprintf(buf, "%3d. [%-14s] [%3d %3s] &B%s &w%s&+n\r\n", ++num_total,
		GET_RANK_TITLE(tch), GET_LEVEL(tch), CLASS_ABBR(tch),
		GET_NAME(tch), GET_TITLE(tch));
	vmStrCat(&str, buf);
	if (POS_MEMBER(GET_CLAN_POS(tch)))
	  ++num_members;
	else
	  ++num_requests;
      }

      destroy_character(tch);
    }

  if (num_total) {
    sprintf(buf, "\n   Total: %d jogador%s (%d membro%s, %d solicitante%s)\r\n",
	    num_total, num_total == 1 ? "" : "es",
	    num_members, num_members == 1 ? "" : "s",
	    num_requests, num_requests == 1 ? "" : "s");
    vmStrCat(&str, buf);
    page_string(ch->desc, vmStrGet(&str), ps_dynamic);
  } else {
    vmStrFree(&str);
    ch_printf(ch, "Nenhum membro encontrado.\r\n");
  }
}


/* -- jr - Jan 17, 2001
 * CLAN DONATE command
 * Syntax: clan donate <obj>
 */
ACMD(do_clan_donate)
{
  int multi, amount = 0, dotmode, found = 0;
  Object *obj, *next_obj;
  Room *dest;

  if (IS_NPC(ch)) {
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
    return;
  } else if (GET_CLAN_POS(ch) == cl_nothing) {
    ch_printf(ch, "Você não faz parte de nenhum clã.\r\n");
    return;
  } else if ((dest = GET_CLAN(ch)->donate) == NULL) {
    ch_printf(ch, "Sinto muito, você não pode doar nada para o seu clã nesse momento.\r\n");
    return;
  }

  argument = one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "O que você deseja doar?\r\n");
    return;
  }

  if (is_number(arg)) {

    multi = atoi(arg);
    one_argument(argument, arg);

    if (!strcasecmp("moeda", arg) || !strcasecmp("moedas", arg))
      perform_drop_gold(ch, multi, SCMD_DONATE, dest);
    else if (multi <= 0)
      ch_printf(ch, "Hum... isso faz muito sentido...\r\n");
    else if (!*arg)
      ch_printf(ch, "O que você deseja doar?\r\n");
    else {
      LIST_FOR_SECURE(ch->carrying, obj, next_obj, l_content) {
	if (!CAN_SEE_OBJ(ch, obj))
	  continue;
	if (!isname(arg, GET_OBJ_KEYWORD(obj)))
	  continue;

	found++;
	amount += perform_drop(ch, obj, SCMD_DONATE, dest);

	if (--multi <= 0)
	  break;
      }

      if (multi) {
	if (found)
	  ch_printf(ch, "Não há mais %s em seu inventário.\r\n", arg);
	else
	  ch_printf(ch, "Não há %s em seu inventário.\r\n", arg);
      }
    }

  } else {

    dotmode = find_all_dots(arg);

    if (dotmode == FIND_ALL) {
      ch_printf(ch, "Vá à sala de doações de seu clã para doar TUDO!\r\n");
      return;
    } else if (dotmode == FIND_ALLDOT) {
      if (!*arg) {
	ch_printf(ch, "Você deseja doar tudo de quê?\r\n");
	return;
      }

      LIST_FOR_SECURE(ch->carrying, obj, next_obj, l_content) {
	if (!CAN_SEE_OBJ(ch, obj))
	  continue;
	if (!isname(arg, GET_OBJ_KEYWORD(obj)))
	  continue;

	found++;
	amount += perform_drop(ch, obj, SCMD_DONATE, dest);
      }

      if (!found)
	ch_printf(ch, "Você não parece ter %s.\r\n", arg);
    } else {
      if ((obj = get_obj_in_list_vis(ch, arg, NULL, &ch->carrying)) == NULL)
	ch_printf(ch, "Você não parece ter %s.\r\n", arg);
      else
	amount += perform_drop(ch, obj, SCMD_DONATE, dest);
    }
  }
}


/* -- jr - Jun 14, 2000
 * CLAN SAY command
 * Syntax: clan say <text>
 *         , <text>
 */
ACMD(do_clan_say)
{
  Descriptor *d;
  Character *tch;

  /*
   * These checks are necessary because this function is called directely
   * from interpreter.c
   */
  if (IS_NPC(ch)) {
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
    return;
  }

  if (GET_CLAN_POS(ch) == cl_nothing) {
    ch_printf(ch, "Você não faz parte de nenhum clã.\r\n");
    return;
  }

  if (!POS_MEMBER(GET_CLAN_POS(ch))) {
    ch_printf(ch, "Você ainda não é membro do clã, não pode usar este canal.\r\n");
    return;
  }

  if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_SOUNDPROOF) &&
      !HAS_HOLYPOWER(ch, LVL_DEMIGOD)) {
    ch_printf(ch, "As paredes parecem absorver seus pensamentos.\r\n");
    return;
  }

  set_channel(ch, CHN_CLAN, TRUE);

  skip_spaces(&argument);

  if (!*argument) {
    ch_printf(ch, "Sim, mas O QUÊ você quer falar para seu clã?\r\n");
    return;
  }

  strcpy(arg, argument);

#ifdef PLUGIN_SUPPORT
  {
    Plugin *plg;

    SLIST_FOR(loaded_plugins, plg)
      if (plg->on_player_speech)
	if (plg->on_player_speech(ch, CHANNEL_CLAN, GET_CLAN(ch), arg))
	  return;
  }
#endif

  if (PRF_FLAGGED(ch, PRF_NOREPEAT))
    send_to_char(OK, ch);
  else
    ch_printf(ch, "&%c%s&n: &BVocê falou por telepatia com o clã, '&[%s&:&]'&n\r\n",
	      GET_CLAN(ch)->color, GET_CLAN(ch)->name, arg);

  SLIST_FOR(descriptor_list, d) {
    if (STATE(d) != CON_PLAYING || d == ch->desc)
      continue;

    if ((tch = d->original) && IS_PC(tch) && GET_CLAN(tch) == GET_CLAN(ch)
	&& POS_MEMBER(GET_CLAN_POS(tch))
	&& (GET_LEVEL(tch) >= LVL_DEMIGOD
	    || !ROOM_FLAGGED(IN_ROOM(tch), ROOM_SOUNDPROOF))
	&& CHN_FLAGGED(tch, CHN_CLAN))
      ch_printf(d->character, "{%s} &%c%s&n: &B%s falou por telepatia com o clã, '&[%s&:&]'&n\r\n",
		GET_NAME(tch), GET_CLAN(ch)->color, GET_CLAN(ch)->name,
		PERS(ch, tch), arg);

    if ((tch = d->character) && IS_PC(tch) && GET_CLAN(tch) == GET_CLAN(ch)
	&& POS_MEMBER(GET_CLAN_POS(tch))
	&& (GET_LEVEL(tch) >= LVL_DEMIGOD
	    || !ROOM_FLAGGED(IN_ROOM(tch), ROOM_SOUNDPROOF))
	&& CHN_FLAGGED(tch, CHN_CLAN))
      ch_printf(tch, "&%c%s&n: &B%s falou por telepatia com o clã, '&[%s&:&]'&n\r\n",
		GET_CLAN(ch)->color, GET_CLAN(ch)->name,
		PERS(ch, tch), arg);
  }
}


/* -- jr - Dec 24, 2000
 * find_bank(ch)
 * Checks for an atm or cashcard on ch's equipment, inventory or current room.
 * Returns TRUE if found, FALSE if not.
 */
static int find_bank(Character *ch)
{
  Object *i;
  int j;

  /*
   * Check if bank special was loaded.
   */
  if (bank_special == NULL)
    return (FALSE);

  for (j = 0; j < NUM_WEARS; j++)
    if (GET_EQ(ch, j) && GET_OBJ_SPEC(GET_EQ(ch, j)) != NULL)
      if (GET_OBJ_SPEC(GET_EQ(ch, j)) == bank_special)
	return (TRUE);

  LIST_FOR(ch->carrying, i, l_content)
    if (GET_OBJ_SPEC(i) != NULL)
      if (GET_OBJ_SPEC(i) == bank_special)
	return (TRUE);

  LIST_FOR(IN_ROOM(ch)->contents, i, l_content)
    if (GET_OBJ_SPEC(i) != NULL)
      if (GET_OBJ_SPEC(i) == bank_special)
	return (TRUE);

  return (FALSE);
}


/* -- jr - Dec 24, 2000
 * CLAN BALANCE command
 */
ACMD(do_clan_balance)
{
  if (IS_NPC(ch))
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
  else if (GET_CLAN_POS(ch) == cl_nothing)
    ch_printf(ch, "Você não faz parte de nenhum clã.\r\n");
  else if (!find_bank(ch))
    ch_printf(ch, "Desculpe, mas você não pode fazer isso aqui!\r\n");
  else if (GET_CLAN(ch)->gold == 0)
    ch_printf(ch, "O clã não possui dinheiro depositado.\r\n");
  else
    ch_printf(ch,
#ifdef USE_THOUSANDS_SEP
	      "O saldo atual do clã é de %'lu moedas.\r\n",
#else
	      "O saldo atual do clã é de %lu moedas.\r\n",
#endif
	      GET_CLAN(ch)->gold);
}


/* -- jr - Dec 24, 2000
 * CLAN DEPOSIT command
 */
ACMD(do_clan_deposit)
{
  gold_t amount;

  if (IS_NPC(ch))
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
  else if (GET_CLAN_POS(ch) == cl_nothing)
    ch_printf(ch, "Você não faz parte de nenhum clã.\r\n");
  else if (!find_bank(ch))
    ch_printf(ch, "Desculpe, mas você não pode fazer isso aqui!\r\n");
  else if ((amount = atoi(argument)) <= 0)
    ch_printf(ch, "Quanto você deseja depositar?\r\n");
  else if (GET_GOLD(ch) < amount)
    ch_printf(ch, "Você não tem tantas moedas!\r\n");
  else {
    GET_GOLD(ch) -= amount;
    GET_CLAN(ch)->gold += amount;
    ch_printf(ch,
#ifdef USE_THOUSANDS_SEP
	      "Você deposita %'lu moedas na conta do seu clã.\r\n",
#else
	      "Você deposita %lu moedas na conta do seu clã.\r\n",
#endif
	      amount);
    act("$n faz uma transação bancária.", TRUE, ch, 0, 0, TO_ROOM);
    save_clan(GET_CLAN(ch));
  }
}


/* -- jr - Dec 24, 2000
 * CLAN WITHDRAW command
 */
ACMD(do_clan_withdraw)
{
  gold_t amount;

  if (IS_NPC(ch))
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
  else if (GET_CLAN_POS(ch) == cl_nothing)
    ch_printf(ch, "Você não faz parte de nenhum clã.\r\n");
  else if (!find_bank(ch))
    ch_printf(ch, "Desculpe, mas você não pode fazer isso aqui!\r\n");
  else if ((amount = atoi(argument)) <= 0)
    ch_printf(ch, "Quanto você deseja sacar?\r\n");
  else if (GET_CLAN(ch)->gold < amount)
    ch_printf(ch, "Seu clã não possui tantas moedas depositadas!\r\n");
  else {
    GET_GOLD(ch) += amount;
    GET_CLAN(ch)->gold -= amount;
    ch_printf(ch,
#ifdef USE_THOUSANDS_SEP
	      "Você saca %'lu moedas da conta do seu clã.\r\n",
#else
	      "Você saca %lu moedas da conta do seu clã.\r\n",
#endif
	      amount);
    act("$n faz uma transação bancária.", TRUE, ch, 0, 0, TO_ROOM);
    save_clan(GET_CLAN(ch));
  }
}


/* -- jr - Jul 09, 2000
 * CLAN ENROLL command
 * Syntax: clan enroll <player>
 *
 * -- jr - Dec 12, 2001 - Offline enrolling
 */
ACMD(do_clan_enroll)
{
  Character *tch, *vict = NULL;
  Descriptor *d;
  Clan *clan;
  signed short novice_rank;
  bool modified = false;

  if (IS_NPC(ch)) {
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
    return;
  }

  /* Get player */
  argument = one_argument(argument, arg);
  if (!*arg) {
    ch_printf(ch, "Matricular quem?\r\n");
    return;
  }
  transl_name(arg);

  /* Try to find the victim on the game */
  LIST_FOR(character_list, tch, l_global) {
    if (IS_NPC(tch))
      continue;
    if (isname(arg, GET_KEYWORD(tch)) != 2)
      continue;

    vict = tch;
    break;
  }

  /* Try to load it from the store */
  if (!vict)
    vict = load_offline_char(arg);

  if (!vict || PLR_FLAGGED(vict, PLR_DELETED)) {
    ch_printf(ch, "Não conheço ninguém com esse nome.\r\n");
    ch_printf(ch, "Lembre-se que você não pode abreviar o nome do jogador.\r\n");
    goto end;
  }

  /* We have got the player */
  if ((clan = GET_CLAN(vict)) == NULL || GET_CLAN_POS(vict) == cl_nothing) {
    ch_printf(ch, "%s não faz parte de nenhum clã.\r\n", GET_NAME(vict));
    goto end;
  }
  if (POS_MEMBER(GET_CLAN_POS(vict))) {
    ch_printf(ch, "%s já é membro do clã.\r\n", GET_NAME(vict));
    goto end;
  }
  if (!PLR_FLAGGED(vict, PLR_INGAME)) {
    if (GET_LEVEL(vict) >= LVL_IMMORT && GET_LEVEL(vict) >= GET_LEVEL(ch))
      goto err_perm;
    SLIST_FOR(descriptor_list, d) {
      if ((tch = d->character) && GET_IDNUM(tch) == GET_IDNUM(vict))
	goto err_load;
      else if ((tch = d->original) && GET_IDNUM(tch) == GET_IDNUM(vict))
	goto err_load;
    }

    LIST_FOR(character_list, tch, l_global)
      if (IS_PC(tch) && GET_IDNUM(tch) == GET_IDNUM(vict))
	goto err_load;
  }

  /* Define novice rank */
  for (novice_rank = 0; novice_rank < clan->num_ranks; novice_rank++)
    if (clan->ranks[novice_rank].position == cl_novice)
      break;
  if (novice_rank >= clan->num_ranks) {
    ch_printf(ch, "Não é possível matricular membros no clã.\r\n");
    goto end;
  }

  if (GET_CLAN(ch) && GET_CLAN(ch) == clan && GET_CLAN_POS(ch) >= cl_master) {

    /* Normal clan-member enrollment */
    set_char_rank(vict, novice_rank);
    modified = true;

    act("Você aceita $N como membro do clã.", FALSE, ch, NULL, vict, TO_CHAR);
    act("Você foi aceit$R como membro do clã por $n!", FALSE, ch, NULL, vict, TO_VICT);
    clan_act("$n foi inscrit$r no clã por $N.", clan, vict, ch, cl_master);

    set_channel(vict, CHN_CLAN, TRUE);

    log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	"(Clan) %s has enrolled %s on %s (%d)%s.", GET_NAME(ch),
	GET_NAME(vict), clan->name, clan->number,
	!PLR_FLAGGED(vict, PLR_INGAME) ? " (offline)" : "");

  } else if (HAS_HOLYPOWER(ch, LVL_CREATOR) ||
	     (HAS_HOLYPOWER(ch, LVL_GOD) && !CLAN_FLAGGED(clan, CLAN_HOLY))) {

    /* God (forced) clan-member enrollment */
    set_char_rank(vict, novice_rank);
    modified = true;

    ch_print(ch, OK);
    act("Você foi aceit$R como membro do clã por um desejo divino!", FALSE, ch, NULL, vict, TO_VICT);
    clan_act("$n foi inscrit$r no clã por um desejo divino.", clan, vict, NULL, cl_master);

    set_channel(vict, CHN_CLAN, TRUE);

    log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	"(GC) (Clan) %s has force-enrolled %s on %s (%d)%s.", GET_NAME(ch),
	GET_NAME(vict), clan->name, clan->number,
	!PLR_FLAGGED(vict, PLR_INGAME) ? " (offline)" : "");

  } else
    goto err_perm;

  goto end;

err_perm:
  ch_printf(ch, "Você não pode fazer isso.\r\n");
  goto end;

err_load:
  ch_printf(ch, "Não é possível usar esse comando agora.\r\n");
  goto end;

end:
  if (vict) {
    if (modified)
      save_char(vict);
    if (!PLR_FLAGGED(vict, PLR_INGAME))
      destroy_character(vict);
  }
}


/* -- jr - Dec 03, 2000
 * CLAN KICK command
 * Syntax: clan kick <player>
 *
 * -- jr - Dec 12, 2001 - Offline kicking
 */
ACMD(do_clan_kick)
{
  Character *tch, *vict = NULL;
  Descriptor *d;
  Clan *clan;
  bool modified = false;

  if (IS_NPC(ch)) {
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
    return;
  }

  /* Get player */
  argument = one_argument(argument, arg);
  if (!*arg) {
    ch_printf(ch, "Retirar quem?\r\n");
    return;
  }
  transl_name(arg);

  /* Try to find the victim on the game */
  LIST_FOR(character_list, tch, l_global) {
    if (IS_NPC(tch))
      continue;
    if (isname(arg, GET_KEYWORD(tch)) != 2)
      continue;

    vict = tch;
    break;
  }

  /* Try to load it from the store */
  if (!vict)
    vict = load_offline_char(arg);

  if (!vict || PLR_FLAGGED(vict, PLR_DELETED)) {
    ch_printf(ch, "Não conheço ninguém com esse nome.\r\n");
    ch_printf(ch, "Lembre-se que você não pode abreviar o nome do jogador.\r\n");
    goto end;
  }

  /* We have got the player */
  if ((clan = GET_CLAN(vict)) == NULL || GET_CLAN_POS(vict) == cl_nothing) {
    ch_printf(ch, "%s não faz parte de nenhum clã.\r\n", GET_NAME(vict));
    goto end;
  }
  if (!PLR_FLAGGED(vict, PLR_INGAME)) {
    if (GET_LEVEL(vict) >= LVL_IMMORT && GET_LEVEL(vict) >= GET_LEVEL(ch))
      goto err_perm;
    SLIST_FOR(descriptor_list, d) {
      if ((tch = d->character) && GET_IDNUM(tch) == GET_IDNUM(vict))
	goto err_load;
      else if ((tch = d->original) && GET_IDNUM(tch) == GET_IDNUM(vict))
	goto err_load;
    }

    LIST_FOR(character_list, tch, l_global)
      if (IS_PC(tch) && GET_IDNUM(tch) == GET_IDNUM(vict))
	goto err_load;
  }

  if (GET_CLAN(ch) && GET_CLAN(ch) == clan && GET_CLAN_POS(ch) >= cl_master &&
      GET_CLAN_RANK(ch) > GET_CLAN_RANK(vict)) {

    /* Normal clan-member kick */
    if (POS_MEMBER(GET_CLAN_POS(vict))) {
      act("Você retira $N do clã.", FALSE, ch, NULL, vict, TO_CHAR);
      act("Você foi retirad$R do clã!", FALSE, ch, NULL, vict, TO_VICT);
      clan_act("$n foi retirad$r do clã por $N.", clan, vict, ch, cl_master);
    } else {
      act("Você rejeita a inscrição de $N no clã.", FALSE, ch, NULL, vict, TO_CHAR);
      act("Você foi rejeitad$R do clã!", FALSE, ch, NULL, vict, TO_VICT);
      clan_act("$n foi rejeitad$r do clã por $N.", clan, vict, ch, cl_master);
    }

    log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	"(Clan) %s has kicked %s from %s (%d)%s.", GET_NAME(ch),
	GET_NAME(vict), clan->name, clan->number,
	!PLR_FLAGGED(vict, PLR_INGAME) ? " (offline)" : "");

    clear_char_clan(vict);
    modified = true;

  } else if (HAS_HOLYPOWER(ch, LVL_CREATOR) ||
	     (HAS_HOLYPOWER(ch, LVL_GOD) && !CLAN_FLAGGED(clan, CLAN_HOLY))) {

    /* God (forced) clan-member kick */
    ch_print(ch, OK);
    if (POS_MEMBER(GET_CLAN_POS(vict))) {
      act("Você foi retirad$R do clã!", FALSE, ch, NULL, vict, TO_VICT);
      clan_act("$n foi retirad$r do clã por um desejo divino.", clan, vict, NULL, cl_master);
    } else {
      act("Você foi rejeitad$R do clã!", FALSE, ch, NULL, vict, TO_VICT);
      clan_act("$n foi rejeitad$r do clã por um desejo divino.", clan, vict, NULL, cl_master);
    }

    log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	"(GC) (Clan) %s has force-kicked %s from %s (%d)%s.", GET_NAME(ch),
	GET_NAME(vict), clan->name, clan->number,
	!PLR_FLAGGED(vict, PLR_INGAME) ? " (offline)" : "");

    clear_char_clan(vict);
    modified = true;

  } else
    goto err_perm;

  goto end;

err_perm:
  ch_printf(ch, "Você não pode fazer isso.\r\n");
  goto end;

err_load:
  ch_printf(ch, "Não é possível usar esse comando agora.\r\n");
  goto end;

end:
  if (vict) {
    if (modified)
      save_char(vict);
    if (!PLR_FLAGGED(vict, PLR_INGAME))
      destroy_character(vict);
  }
}


/* -- jr - May 25, 2000
 * CLAN MAIL command
 * Syntax: clan mail <minrank>
 *         clan mail clan:<clan> <minrank>    (gods only)
 */
ACMD(do_clan_mail)
{
  const char *usage = "Uso: clan mail <posto mínimo>\r\n";
  struct clanmail_edit_data *eddata;
  Editor *ed;
  Clan *clan;
  int nrank;

  if (IS_NPC(ch)) {
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
    return;
  }

  argument = one_argument(argument, arg);

  if (!*arg) {
    ch_print(ch, usage);
    return;
  } else if (!strncasecmp(arg, "clan:", 5) && GET_LEVEL(ch) >= LVL_GOD) {
    if ((clan = find_clan(ch, arg+5)) == NULL)
      return;
    if (CLAN_FLAGGED(clan, CLAN_HOLY) && GET_LEVEL(ch) < LVL_CREATOR) {
      ch_printf(ch, "Você não pode fazer isso.\r\n");
      return;
    }
    argument = one_argument(argument, arg);
    if (!*arg) {
      ch_print(ch, usage);
      return;
    }
  } else if ((clan = GET_CLAN(ch)) == NULL || GET_CLAN_POS(ch) == cl_nothing) {
    ch_printf(ch, "Você não pertence a nenhum clã.\r\n");
    return;
  }

  if (!(nrank = atoi(arg))) {
    ch_print(ch, usage);
    return;
  } else if (nrank >= clan->num_ranks) {
    ch_printf(ch, "Não existe tal posto.\r\n");
    return;
  }

  CREATE(eddata, struct clanmail_edit_data, 1);
  eddata->clan = clan;
  eddata->rank = nrank;
  eddata->msg = NULL;

  ed = create_editor(&eddata->msg, MAX_MAIL_SIZE);
  set_editor_cb(ed, clanmail_editor_cb, eddata);
  editor_start(DESC(ch), ed);
}


/*
 * Callback function for CLAN MAIL.
 */
static int clanmail_editor_cb(Descriptor *d, int func, void *data)
{
  struct clanmail_edit_data *eddata = data;

  if (func == EDITOR_SAVE && eddata->msg) {
    d_printf(d, "Enviando mensagens...\r\n");
    send_clanmail(d, eddata->clan, eddata->rank, eddata->msg);
  } else
    d_printf(d, "Envio abortado.\r\n");

  if (eddata->msg)
    free(eddata->msg);

  free(eddata);
  return (0);
}


static void send_clanmail(Descriptor *d, Clan *clan, int nrank, const char *msg)
{
  PlayerStore vbuf;
  Character *tch;
  int i, player_i, count = 0;
  char header_msg[MAX_INPUT_LENGTH];

  if (nrank >= clan->num_ranks) {
    d_printf(d, "Houve um erro ao enviar a mensagem.\r\n");
    return;
  }

  if (nrank == 1)
    sprintf(header_msg, "[ Mensagem para todos os membros do clã %s. ]\r\n\r\n",
	    clan->name);
  else
    sprintf(header_msg, "[ Mensagem para todos os membros de posto %s e superior do clã %s. ]\r\n\r\n",
	    clan->ranks[nrank].title_m, clan->name);

  for (i = 0; i <= top_of_p_table; i++) {
    if (player_table[i].clan != clan->number)
      continue;
    if (player_table[i].clan_rank < nrank)
      continue;
    if ((player_i = load_char_raw(i, &vbuf)) < 0)
      continue;

    tch = create_player();
    store_to_char(&vbuf, tch);

    if (!PLR_FLAGGED(tch, PLR_DELETED | PLR_FROZEN | PLR_JAILED)) {
      if (GET_CLAN(tch) != clan)
	log(logError, 0,
	    "Unexpected inconsistency: player_index points to a non-clan-member player.");
      else if (GET_CLAN_RANK(tch) < nrank)
	log(logError, 0,
	    "Unexpected inconsistency: different rank on player_index.");
      else if (GET_IDNUM(tch) != GET_IDNUM(d->character)) {
	vmString str;
	char *newmsg;

	vmStrInit(&str);
	vmStrCpy(&str, header_msg);
	vmStrCat(&str, msg);

	newmsg = vmStrGet(&str);
	Mail_store(GET_IDNUM(tch), GET_IDNUM(d->character), newmsg);
	free(newmsg);
	++count;
      }
    }

    destroy_character(tch);
  }

  d_printf(d, "Mensagem enviada para %d jogador%s.\r\n", count,
	   count == 1 ? "" : "es");
}


/* -- jr - Dec 10, 2000
 * CLAN DEMOTE command
 * Syntax: clan demote <player>
 */
ACMD(do_clan_demote)
{
  Character *vict;
  Clan *clan;

  if (IS_NPC(ch)) {
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
    return;
  }

  argument = one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "Rebaixar quem?\r\n");
    return;
  }
  if ((vict = get_player_vis(ch, arg, NULL, FIND_CHAR_WORLD)) == NULL) {
    ch_print(ch, NOPERSON);
    return;
  }
  if ((clan = GET_CLAN(vict)) == NULL || GET_CLAN_POS(vict) == cl_nothing) {
    ch_printf(ch, "%s não faz parte de nenhum clã.\r\n", GET_NAME(vict));
    return;
  }
  if (GET_CLAN_POS(vict) == cl_apply) {
    ch_printf(ch, "%s não faz parte do clã, está apenas solicitando a inscrição.\r\n",
	      GET_NAME(vict));
    return;
  }
  if (GET_RANK_POS(clan, GET_CLAN_RANK(vict) - 1) == cl_apply) {
    ch_printf(ch, "%s está no nível mais baixo do clã.\r\n", GET_NAME(vict));
    return;
  }

  if (GET_CLAN(ch) && GET_CLAN(ch) == clan && GET_CLAN_POS(ch) >= cl_regent &&
      (ch == vict || GET_CLAN_RANK(ch) > GET_CLAN_RANK(vict))) {

    /* Normal clan-member demotion */
    set_char_rank(vict, GET_CLAN_RANK(vict) - 1);
    save_char(vict);

    act("Você rebaixa $N no clã.", FALSE, ch, NULL, vict, TO_CHAR);
    act("Você foi rebaixad$R no clã!", FALSE, ch, NULL, vict, TO_VICT);
    clan_act("$n foi rebaixad$r no clã por $N.", clan, vict, ch, cl_regent);

    if (ch == vict)
      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	  "(Clan) %s has self-demoted to '%s' on %s (%d).", GET_NAME(vict),
	  GET_RANK_TITLE(vict), clan->name, clan->number);
    else
      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	  "(Clan) %s has demoted %s to '%s' on %s (%d).", GET_NAME(ch),
	  GET_NAME(vict), GET_RANK_TITLE(vict), clan->name, clan->number);

  } else if (HAS_HOLYPOWER(ch, LVL_CREATOR) ||
	     (HAS_HOLYPOWER(ch, LVL_GRGOD) && !CLAN_FLAGGED(clan, CLAN_HOLY))) {

    /* God (forced) clan-member demotion */
    set_char_rank(vict, GET_CLAN_RANK(vict) - 1);
    save_char(vict);

    send_to_char(OK, ch);
    act("Você foi rebaixad$R no clã!", FALSE, ch, NULL, vict, TO_VICT);
    clan_act("$n foi rebaixad$r no clã por um desejo divino.", clan, vict, NULL, cl_regent);

    if (ch == vict)
      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	   "(GC) (Clan) %s has self-demoted to '%s' on %s (%d).",
	   GET_NAME(vict), GET_RANK_TITLE(vict), clan->name, clan->number);
    else
      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	   "(GC) (Clan) %s has demoted %s to '%s' on %s (%d).", GET_NAME(ch),
	   GET_NAME(vict), GET_RANK_TITLE(vict), clan->name, clan->number);

  } else
    ch_printf(ch, "Você não pode fazer isso.\r\n");

}


/* -- jr - Dec 10, 2000
 * CLAN PROMOTE command
 * Syntax: clan promote <player>
 */
ACMD(do_clan_promote)
{
  Character *vict;
  Clan *clan;

  if (IS_NPC(ch)) {
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
    return;
  }

  argument = one_argument(argument, arg);

  if (!*arg) {
    ch_printf(ch, "Promover quem?\r\n");
    return;
  }
  if ((vict = get_player_vis(ch, arg, NULL, FIND_CHAR_WORLD)) == NULL) {
    ch_print(ch, NOPERSON);
    return;
  }
  if ((clan = GET_CLAN(vict)) == NULL || GET_CLAN_POS(vict) == cl_nothing) {
    ch_printf(ch, "%s não faz parte de nenhum clã.\r\n", GET_NAME(vict));
    return;
  }
  if (GET_CLAN_POS(vict) == cl_apply) {
    ch_printf(ch, "%s ainda não faz parte do clã, use CLAN ENROLL primeiro.\r\n",
	      GET_NAME(vict));
    return;
  }
  if (GET_CLAN_RANK(vict) == clan->num_ranks - 1) {
    ch_printf(ch, "%s está no nível mais alto no clã.\r\n", GET_NAME(vict));
    return;
  }

  if (GET_CLAN(ch) && GET_CLAN(ch) == clan && GET_CLAN_POS(ch) >= cl_regent &&
      GET_CLAN_RANK(ch) > GET_CLAN_RANK(vict)) {

    /* Normal clan-member promotion */
    act("Você promove $N no clã.", FALSE, ch, NULL, vict, TO_CHAR);
    act("Você foi promovid$R no clã!", FALSE, ch, NULL, vict, TO_VICT);
    clan_act("$n foi promovid$r no clã por $N.", clan, vict, ch, cl_regent);

    set_char_rank(vict, GET_CLAN_RANK(vict) + 1);
    save_char(vict);

    log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	 "(Clan) %s has promoted %s to '%s' on %s (%d).", GET_NAME(ch),
	 GET_NAME(vict), GET_RANK_TITLE(vict), clan->name, clan->number);

  } else if (HAS_HOLYPOWER(ch, LVL_CREATOR) ||
	     (HAS_HOLYPOWER(ch, LVL_GRGOD) && !CLAN_FLAGGED(clan, CLAN_HOLY))) {

    /* God (forced) clan-member promotion */
    send_to_char(OK, ch);
    act("Você foi promovid$R no clã!", FALSE, ch, NULL, vict, TO_VICT);
    clan_act("$n foi promovid$r no clã por um desejo divino.", clan, vict, NULL, cl_regent);

    set_char_rank(vict, GET_CLAN_RANK(vict) + 1);
    save_char(vict);

    if (ch == vict)
      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	   "(GC) (Clan) %s has self-promoted to '%s' on %s (%d).",
	   GET_NAME(vict), GET_RANK_TITLE(vict), clan->name, clan->number);
    else
      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	   "(GC) (Clan) %s has promoted %s to '%s' on %s (%d).", GET_NAME(ch),
	   GET_NAME(vict), GET_RANK_TITLE(vict), clan->name, clan->number);

  } else
    ch_printf(ch, "Você não pode fazer isso.\r\n");

}


/* -- jr - Jul 06, 2000
 * CLAN DESCRIPT command
 * Syntax: clan descript
 */
ACMD(do_clan_descript)
{
  Clan *clan;

  if (IS_NPC(ch)) {
    ch_printf(ch, "Huh?!? Monstros não podem fazer parte de clãs!!\r\n");
    return;
  }

  if ((clan = GET_CLAN(ch)) == NULL || GET_CLAN_POS(ch) == cl_nothing) {
    ch_printf(ch, "Você não faz parte de nenhum clã.\r\n");
    return;
  }

  if (GET_CLAN_POS(ch) != cl_leader) {
    ch_printf(ch, "Você não pode fazer isso.\r\n");
    return;
  }

  edit_clan_desc(ch, clan);
}


/* -- jr - Apr 21, 2001
 * CLAN KARMA command (Gods only)
 * Syntax: clan karma [<clan> [<value>]]
 */
ACMD(do_clan_karma)
{
  Clan *clan;
  int kpoints, oldk;

  argument = one_argument(argument, arg);

  if (!*arg) {
    vmString str;
    int count = 0;

    vmStrInit(&str);

    SLIST_FOR(clans, clan) {
      if (clan->visible > GET_LEVEL(ch))
	continue;
      if (CLAN_FLAGGED(clan, CLAN_HOLY))
	continue;
      sprintf(buf1, "(&%c%.12s&n)", clan->color, clan->name);
      sprintf(buf, "%3d. %-40s %-18s &%c%+5d&n\r\n",
	      clan->number, clan->title, buf1,
	      clan->karma > 0 ? 'B' : clan->karma < 0 ? 'R' : 'w',
	      clan->karma);
      vmStrCat(&str, buf);
      count++;
    }

    if (count == 0) {
      ch_printf(ch, "Nenhum clã.\r\n");
      vmStrFree(&str);
    } else
      new_page_string(ch->desc, vmStrGet(&str), ps_dynamic,
	"&WNum. Título                                   Nome           Karma&n\r\n");

    return;
  }

  if ((clan = find_clan(ch, arg)) == NULL)
    return;

  if (CLAN_FLAGGED(clan, CLAN_HOLY)) {
    ch_printf(ch, "Não há Karma para este clã (flag HOLY).\r\n");
    return;
  }

  argument = one_argument(argument, arg);

  if (*arg) {
    if ((kpoints = atoi(arg)) == 0) {
      ch_printf(ch, "Que mudança você deseja fazer???\r\n");
      return;
    }

    oldk = clan->karma;
    clan->karma += kpoints;
    clan->karma = MAX(-100, MIN(100, clan->karma));
    save_clan(clan);

    kpoints = clan->karma - oldk;
    if (kpoints > 0) {
      ch_printf(ch, "O clã %s ganhou %d pontos de Karma, ficando com %+d.\r\n",
		clan->name, kpoints, clan->karma);
      log(logBrf | logFile, MAX(LVL_GRGOD, GET_INVIS_LEV(ch)),
	  "(GC) (Clan) %s has increased the Karma of %s (%d) from %+d to %+d.",
	  GET_NAME(ch), clan->name, clan->number, oldk, clan->karma);
    } else if (kpoints < 0) {
      ch_printf(ch, "O clã %s perdeu %d pontos de Karma, ficando com %+d.\r\n",
		clan->name, -kpoints, clan->karma);
      log(logBrf | logFile, MAX(LVL_GRGOD, GET_INVIS_LEV(ch)),
	  "(GC) (Clan) %s has decreased the Karma of %s (%d) from %+d to %+d.",
	  GET_NAME(ch), clan->name, clan->number, oldk, clan->karma);
    } else {
      ch_printf(ch, "O Karma do clã %s está no limite.\r\n", clan->name);
    }
  } else {
    sprintf(buf, "(&%c%.12s&n)", clan->color, clan->name);
    ch_printf(ch, "%3d. %-40s %-18s    Karma: &%c%+5d&n\r\n",
	      clan->number, clan->title, buf,
	      clan->karma > 0 ? 'B' : clan->karma < 0 ? 'R' : 'w',
	      clan->karma);
  }
}


/* -- jr - Jun 20, 2001
 * CLAN DEBIT (Gods only)
 * Syntax: clan debit <id> <value>
 * Debits some amount from the clan bank account.
 */
ACMD(do_clan_debit)
{
  Clan *clan;
  gold_t amount;

  argument = one_argument(argument, arg);

  if ((clan = find_clan(ch, arg)) == NULL)
    return;

  if (CLAN_FLAGGED(clan, CLAN_HOLY)) {
    ch_printf(ch, "Não é possível debitar da conta deste clã (flag HOLY).\r\n");
    return;
  }

  argument = one_argument(argument, arg);

  if ((amount = atoi(arg)) <= 0)
    ch_printf(ch, "Quanto você deseja debitar?\r\n");
  else if (clan->gold < amount)
    ch_printf(ch, "O clã não possui tantas moedas depositadas!\r\n");
  else {
    GET_GOLD(ch) += amount;
    clan->gold -= amount;

    ch_printf(ch,
#ifdef USE_THOUSANDS_SEP
	      "Você debita %'lu moedas da conta do clã.\r\n",
#else
	      "Você debita %lu moedas da conta do clã.\r\n",
#endif
	      amount);

    log(logFile | logNrm, MAX(LVL_GOD, GET_INVIS_LEV(ch)),
	"(GC) (Clan) %s debited %lu coins from %s (%d) bank account.",
	GET_NAME(ch), amount, clan->name, clan->number);

    save_clan(GET_CLAN(ch));
  }
}


/* -- jr - Jun 14, 2000
 * CLAN CREATE command (Creators only)
 * Syntax: clan create <id> <name>
 */
#define CLAN_CREATE_USAGE "Uso: CLAN CREATE id nome\r\n"
ACMD(do_clan_create)
{
  Clan *clan;
  int id, i;

  argument = any_one_arg(argument, arg);

  if (!*arg || !*argument) {
    ch_printf(ch, CLAN_CREATE_USAGE);
    return;
  }

  if (!isdigit(*arg) || (id = atoi(arg)) <= 0) {
    ch_printf(ch, "Número identificador inválido.\r\n");
    return;
  }

  skip_spaces(&argument);
  for (i = 0; argument[i]; i++)
    if (argument[i] == ' ') {
      argument[i] = '\0';
      break;
    }

  if (isdigit(argument[0])) {
    ch_printf(ch, "Nome de clã inválido.\r\n");
    return;
  }

  if (strlen(argument) < 3) {
    ch_printf(ch, "Nome de clã muito curto.\r\n");
    return;
  } else if (strlen(argument) > 12) {
    ch_printf(ch, "Nome de clã muito extenso.\r\n");
    return;
  }

  *argument = UPPER(*argument);

  if (find_clan_number(id)) {
    ch_printf(ch, "Já existe clã com este número.\r\n");
    return;
  }

  clan = create_clan(id, argument);
  save_all_clans();

  ch_printf(ch, "Clã registrado... boa sorte! :-)\r\n");
  log(logFile | logBrf, MAX(GET_INVIS_LEV(ch), LVL_GOD),
      "(GC) %s created new clan '%s' (%d).", GET_NAME(ch), clan->name,
      clan->number);
}


/* -- jr - Dec 24, 2000
 * CLAN DELETE command
 * Syntax: clan delete [id|name]
 */
ACMD(do_clan_delete)
{
  PlayerStore vbuf;
  Character *tch;
  Descriptor *d;
  Clan *clan;
  int errors = 0;
  int i, player_i;
  char filename[256];

  argument = one_argument(argument, arg);

  if ((clan = find_clan(ch, arg)) == NULL)
    return;

  sprintf(buf, "Tem certeza que deseja apagar o clã %d?\r\n", clan->number);
  CONFIRM(buf, arg);

  /* Check for people editing this clan */
  LIST_FOR(character_list, tch, l_global) {
    if (IS_NPC(tch))
      continue;
    if (GET_CLAN_EDIT(tch) == clan) {
      ch_printf(ch, "%s está editando este clã no momento.\r\n", PERS(tch, ch));
      errors++;
    }
  }

  SLIST_FOR(descriptor_list, d) {
    if (d->editor && d->editor->str && *d->editor->str == clan->description) {
      ch_printf(ch, "%s está editando a descrição deste clã no momento.\r\n",
		PERS(d->original ? d->original : d->character, ch));
      errors++;
    }
  }

  SLIST_FOR(descriptor_list, d) {
    if (d->editor && d->editor->str && *d->editor->str == clan->history) {
      ch_printf(ch, "%s está editando a história deste clã no momento.\r\n",
		PERS(d->original ? d->original : d->character, ch));
      errors++;
    }
  }

  if (errors) {
    ch_printf(ch, "Não é possível apagar este clã neste momento.\r\n");
    return;
  }

  // Kick out online clan members from this clan
  LIST_FOR(character_list, tch, l_global) {
    if (IS_NPC(tch))
      continue;
    if (GET_CLAN(tch) != clan)
      continue;

    if (POS_MEMBER(GET_CLAN_POS(tch)))
      ch_printf(tch, "O seu clã foi desfeito!!\r\n");

    clear_char_clan(tch);
    save_char(tch);
  }

  // Kick out offline clan members from this clan
  for (i = 0; i <= top_of_p_table; i++) {
    if ((player_i = load_char_raw(i, &vbuf)) < 0)
      continue;
    if (vbuf.clan_num == 0)
      continue;
    if (vbuf.clan_num != clan->number)
      continue;

    vbuf.clan_num = 0;
    vbuf.clan_rank = 0;
    fseek(player_fl, (player_i) * sizeof(PlayerStore), SEEK_SET);
    fwrite(&vbuf, sizeof(PlayerStore), 1, player_fl);
    player_table[i].clan = 0;
    player_table[i].clan_rank = 0;
  }

  log(logFile | logBrf, MAX(GET_INVIS_LEV(ch), LVL_GOD),
      "(GC) %s deleted clan '%s' (%d).", GET_NAME(ch), clan->name,
      clan->number);

  sprintf(filename, "%s%d.%s", DIR_CLAN, clan->number, SUF_CLAN);

  if (remove(filename) < 0)
    log(logError, 0, "Couldn't remove %s clan definition file '%s': %s",
	clan->name, filename, strerror(errno));

  SLIST_REMOVE(clans, clan);
  free_clan(clan);
  save_all_clans();

  ch_printf(ch, "Pronto!  Clã apagado.\r\n");
}


/* -- jr - Jun 15, 2000
 * CLAN EDIT command
 * Syntax: clan edit [id|name]
 */
ACMD(do_clan_edit)
{
  Clan *clan;
  int finish = FALSE;

  argument = one_argument(argument, arg);

  if (GET_CLAN_EDIT(ch)) {
    ch_printf(ch, "Encerrando edição do clã %d (%s).\r\n",
	      GET_CLAN_EDIT(ch)->number, GET_CLAN_EDIT(ch)->name);
    save_clan(GET_CLAN_EDIT(ch));
    GET_CLAN_EDIT(ch) = NULL;
    finish = TRUE;
  }

  if (!*arg) {
    if (!finish)
      ch_printf(ch, "Editar o quê?\r\n");
  } else {
    if ((clan = find_clan(ch, arg)) == NULL)
      return;
    GET_CLAN_EDIT(ch) = clan;
    ch_printf(ch, "Iniciando edição do clã '%s' (%d).\r\n",
	      clan->name, clan->number);
    show_clan_info(ch, clan);
  }
}


/* -- jr - Jun 15, 2000
 * CLAN SET command
 * Syntax: clan set <field> <value>
 */
#define CLAN_SET_USAGE "Uso: CLAN SET campo [valor]\r\n"

#define TEXT	0
#define EXTEXT	1
#define BINARY	2
#define NUMBER	3

#define SET_OR_REMOVE(flags) { \
  if (value) SET_BIT(CLAN_FLAGS(clan), flags); \
  else REMOVE_BIT(CLAN_FLAGS(clan), flags); \
}

struct clan_set_struct {
  const char *cmd;
  const char type;
  const char *desc;
} fields[] = {
  { "name"	    , TEXT    , "Nome curto (uma palavra, máximo de 12 letras)" },
  { "title"	    , TEXT    , "Título (várias palavras, máximo de 40 letras)" },
  { "founder"	    , TEXT    , "Fundador (máximo de 12 letras)" },
  { "descript"	    , EXTEXT  , "Descrição (texto livre, vários parágrafos)" },
  { "history"	    , EXTEXT  , "História (texto livre, vários parágrafos)" },
  { "color"	    , TEXT    , "Cor do nome (uma letra: lrmbcgywLRMBCGYW)" },
  { "room"	    , NUMBER  , "Sala de início (vnum)" },
  { "donate"	    , NUMBER  , "Sala de doações (vnum)" },
  { "gold"	    , NUMBER  , "Número de moedas de ouro em banco" },
  { "visible"	    , NUMBER  , "Nível de visibilidade do clã" },
  { "enroll"	    , NUMBER  , "Nível de cadastramento no clã" },
  { "holy"	    , BINARY  , "Clã sagrado (para Deuses)" },
  { "lockmem"	    , BINARY  , "Trancar membros (impedir resign)" },
  { NULL	    , TEXT    , NULL }
};

ACMD(do_clan_set)
{
  Clan *clan;
  Room *room;
  const char *valid_colors = "lrmbcgywLRMBCGYW";
  int i, no, value = 0;

  if ((clan = GET_CLAN_EDIT(ch)) == NULL) {
    ch_printf(ch, "Utilize o comando CLAN EDIT para iniciar a edição de clã.\r\n");
    return;
  }

  argument = one_argument(argument, arg);

  if (!*arg)
  {
    *buf = '\0';

    for (no = 0; fields[no].cmd; no++) {
      sprintf(END_OF(buf), "&G%12s&n (%6s) :: &c%s&n\r\n",
	      fields[no].cmd, fields[no].type == TEXT ? " text " :
	      fields[no].type == EXTEXT ? "extext" :
	      fields[no].type == BINARY ? "binary" : "number", fields[no].desc);
    }

    new_page_string(ch->desc, buf, TRUE, "&WCampo        Tipo        Descrição&n\r\n");
    return;
  }

  for (no = 0; fields[no].cmd; no++)
    if (!strncmp(arg, fields[no].cmd, strlen(arg)))
      break;

  if (fields[no].type == NUMBER) {
    argument = any_one_arg(argument, arg);
    value = atoi(arg);
  } else if (fields[no].type == BINARY) {
    argument = any_one_arg(argument, arg);
    if (!strcasecmp(arg, "on") || !strcasecmp(arg, "yes"))
      value = TRUE;
    else if (!strcasecmp(arg, "off") || !strcasecmp(arg, "no"))
      value = FALSE;
    else {
      ch_printf(ch, "O valor deve ser 'on' ou 'off'.\r\n");
      return;
    }
  } else if (fields[no].type == TEXT) {
    skip_spaces(&argument);
    strcpy(arg, argument);
  }

  switch (no) {
    case 0:	// Name
      for (i = 0; arg[i]; i++)
	if (arg[i] == ' ') {
	  arg[i] = '\0';
	  break;
	}

      if (isdigit(arg[0])) {
	ch_printf(ch, "Nome de clã inválido.\r\n");
	return;
      }

      if (strlen(arg) < 3) {
	ch_printf(ch, "Nome de clã muito curto.\r\n");
	return;
      } else if (strlen(arg) > 12) {
	ch_printf(ch, "Nome de clã muito extenso.\r\n");
	return;
      }
      *arg = UPPER(*arg);

      if (clan->name)
	free(clan->name);
      if (clan->alias)
	free(clan->alias);
      clan->name = strdup(arg);
      clan->alias = transl_name(strdup(arg));

      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	  "(GC) %s changed name for clan %d to '%s'.", GET_NAME(ch),
	  clan->number, clan->name);
      break;
    case 1:	// Title
      if (strlen(arg) < 1) {
	ch_printf(ch, "Título muito curto.\r\n");
	return;
      } else if (strlen(arg) > 40) {
	ch_printf(ch, "Título muito extenso.\r\n");
	return;
      }
      *arg = UPPER(*arg);

      if (clan->title)
	free(clan->title);
      clan->title = strdup(arg);

      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	  "(GC) %s changed title for clan %d to '%s'.", GET_NAME(ch),
	  clan->number, clan->title);
      break;
    case 2:	// Founder
      for (i = 0; arg[i]; i++) {
	if (arg[i] == ' ') {
	  arg[i] = '\0';
	  break;
	} else if (!isalpha(arg[i]) || !isascii(arg[i])) {
	  ch_printf(ch, "Nome de fundador inválido.\r\n");
	  return;
	}
      }

      if (strlen(arg) < 2) {
	ch_printf(ch, "Nome de fundador muito curto.\r\n");
	return;
      } else if (strlen(arg) > 12) {
	ch_printf(ch, "Nome de fundador muito extenso.\r\n");
	return;
      }
      *arg = UPPER(*arg);

      if (clan->founder)
	free(clan->founder);
      clan->founder = strdup(arg);

      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	  "(GC) %s changed founder for clan %d to '%s'.", GET_NAME(ch),
	  clan->number, clan->founder);
      break;
    case 3:	// Descript
      edit_clan_desc(ch, clan);
      return;		// Don't call show_clan_info()
    case 4:	// History
      edit_clan_hist(ch, clan);
      return;		// Don't call show_clan_info()
    case 5:	// Color
      if (!strchr(valid_colors, *arg)) {
	ch_printf(ch, "Cor inválida.\r\n");
	return;
      }
      clan->color = *arg;

      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	  "(GC) %s changed color for clan %d to '%c'.", GET_NAME(ch),
	  clan->number, clan->color);
      break;
    case 6:	// Room
      if (!strcasecmp(arg, "nowhere")) {
	room = NULL;
      } else if ((room = get_room_by_vnum(value)) == NULL) {
	ch_printf(ch, "Não existe sala com este número.\r\n");
	return;
      }
      clan->room = room;

      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	  "(GC) %s changed start room for clan %d to '%d'.", GET_NAME(ch),
	  clan->number, clan->room->vnum);
      break;
    case 7:	// Donate
      if (!strcasecmp(arg, "nowhere")) {
	room = NULL;
      } else if ((room = get_room_by_vnum(value)) == NULL) {
	ch_printf(ch, "Não existe sala com este número.\r\n");
	return;
      }
      clan->donate = room;

      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	  "(GC) %s changed donate room for clan %d to '%d'.", GET_NAME(ch),
	  clan->number, clan->donate->vnum);
      break;
    case 8:	// Gold
      value = MAX(0, MIN(value, 100000000));
      value = MAX(0, MIN(value, 100000000));
      clan->gold = value;

      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	  "(GC) %s changed gold for clan %d to '%lu'.", GET_NAME(ch),
	  clan->number, clan->gold);
      break;
    case 9:	// Visible
      value = MAX(0, MIN(value, LVL_DEMIGOD));
      clan->visible = value;

      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	  "(GC) %s changed visibility level for clan %d to '%d'.", GET_NAME(ch),
	  clan->number, clan->visible);
      break;
    case 10:	// Enroll
      value = MAX(0, MIN(value, LVL_CREATOR));
      clan->enroll = value;

      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	  "(GC) %s changed enroll level for clan %d to '%d'.", GET_NAME(ch),
	  clan->number, clan->enroll);
      break;
    case 11:	// Holy
      SET_OR_REMOVE(CLAN_HOLY);
      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	  "(GC) %s changed HOLY flag for clan %d to '%s'.", GET_NAME(ch),
	  clan->number, ONOFF(value));
      break;
    case 12:	// Lock Members
      SET_OR_REMOVE(CLAN_LOCKMEM);
      log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	  "(GC) %s changed LOCKMEM flag for clan %d to '%s'.", GET_NAME(ch),
	  clan->number, ONOFF(value));
      break;
    default:
      ch_printf(ch, "Campo de clã não-reconhecido.\r\n");
      return;
  }
}


/* -- jr - Jan 04, 2001
 * CLAN ADDRANK command
 * Syntax: clan addrank <level> <male-title> <female-title>
 */
#define CLAN_ADDRANK_USAGE "Uso: CLAN ADDRANK <nível> <título masculino> <título feminino>\r\n"
ACMD(do_clan_addrank)
{
  Clan *clan;
  ClanRank *rank;
  int i, j;

  if ((clan = GET_CLAN_EDIT(ch)) == NULL) {
    ch_printf(ch, "Utilize o comando CLAN EDIT para iniciar a edição de clã.\r\n");
    return;
  }

  argument = one_argument(argument, arg);

  if ((i = search_block(arg, clan_pos_names, FALSE)) < 0) {
    ch_printf(ch, "Nível inválido.  Os níveis válidos são:\r\n");
    for (i = cl_apply; clan_pos_names[i]; i++)
      ch_printf(ch, "  - %s\r\n", clan_pos_names[i]);
    return;
  }

  skip_spaces(&argument);
  for (j = 0; *argument && !isspace(*argument); j++, argument++)
    buf1[j] = *argument;
  buf1[j] = '\0';

  skip_spaces(&argument);
  for (j = 0; *argument && !isspace(*argument); j++, argument++)
    buf2[j] = *argument;
  buf2[j] = '\0';

  if (!*buf1 || !*buf2) {
    ch_printf(ch, CLAN_ADDRANK_USAGE);
    return;
  }

  rank = create_rank(clan, i, buf1, buf2);
  ch_printf(ch, "Novo posto criado.\r\n");
  log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
      "(GC) %s created new rank { %s, \"%s\", \"%s\" } for clan '%s' (%d).",
      GET_NAME(ch), clan_pos_names[rank->position], rank->title_m,
      rank->title_f, clan->name, clan->number);
}


/* -- jr - Jan 04, 2001
 * CLAN DELRANK command
 * Syntax: clan delrank <rank>
 */
#define CLAN_DELRANK_USAGE "Uso: CLAN DELRANK <posto>\r\n"
ACMD(do_clan_delrank)
{
  Clan *clan;
  int i;

  if ((clan = GET_CLAN_EDIT(ch)) == NULL) {
    ch_printf(ch, "Utilize o comando CLAN EDIT para iniciar a edição de clã.\r\n");
    return;
  }

  argument = one_argument(argument, arg);

  if (!isdigit(*arg))
    ch_printf(ch, "Número de posto inválido.\r\n");
  else if ((i = atoi(arg)) < 0 || i >= clan->num_ranks)
    ch_printf(ch, "Posto inexistente.\r\n");
  else if (delete_rank(clan, i))
    ch_printf(ch, "Não foi possível apagar o posto indicado.\r\n");
  else {
    ch_printf(ch, "Posto apagado.\r\n");
    log(logFile | logNrm, MAX(GET_INVIS_LEV(ch), LVL_GOD),
	"(GC) %s deleted rank %d of clan '%s' (%d).", GET_NAME(ch),
	i, clan->name, clan->number);
  }
}


/* ------=> Special procedures <=--------------------------------------- */

SPECIAL(clan_guard)
{
  int dir;
  Room *dest_room;
  Clan *clan;
  Character *guard = (Character *) me;
  const char *msg1 = "$n bloqueia a sua passagem.";
  const char *msg2 = "$n bloqueia a passagem de $N.";

  if (SPEC_EVENT != spEvDepart)
    return (FALSE);

  if (AFF_FLAGGED(guard, AFF_BLIND))
    return (FALSE);

  if (GET_LEVEL(ch) >= LVL_IMMORT)
    return (FALSE);

  dir = va_arg(ap, int);

  if (!EXIT(ch, dir) || !EXIT(ch, dir)->room ||
      EXIT_FLAGGED(EXIT(ch, dir), EX_CLOSED))
    return (FALSE);

  dest_room = EXIT(ch, dir)->room;

  SLIST_FOR(clans, clan)
    if (dest_room == clan->room) {
      if (IS_NPC(ch) || GET_CLAN(ch) != clan || GET_CLAN_POS(ch) < cl_novice) {
	act(msg1, FALSE, guard, NULL, ch, TO_VICT);
	act(msg2, FALSE, guard, NULL, ch, TO_NOTVICT);
	return (TRUE);
      } else
	return (FALSE);
    }

  return (FALSE);
}
