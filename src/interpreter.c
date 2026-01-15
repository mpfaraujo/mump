/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: interpreter.c
 *  Usage: parse user commands, search for specials, call ACMD functions
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#define INTERPRETER_C

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "object.h"
#include "zone.h"
#include "room.h"
#include "editor.h"
#include "clan.h"
#include "ban.h"

#include "interpreter.h"
#include "special.h"
#include "db.h"
#include "spells.h"
#include "handler.h"
#include "mail.h"
#include "class.h"
#include "constants.h"
#include "email.h"
#include "alias.h"
#include "informative.h"
#include "plugin.h"

#define TABLE_GROW	128


/* Local global variables ___________________________________________________ */
CommandTable command_table_en = { NULL, 0, TABLE_GROW, NULL, 0 };
CommandTable command_table_pt = { NULL, 0, TABLE_GROW, NULL, 0 };


/* External variables _______________________________________________________ */
extern char *WELC_MESSG;
extern char *START_MESSG;
extern int max_bad_pws;
extern int spell_sort_info[];
extern struct spell_info_type spell_info[];


/* Command definitions ______________________________________________________ */
/* local */
game_command_func do_commands;
game_command_func do_confirm;

Command cmd_commands	= { 0, POS_DEAD, do_commands };
Command cmd_socials	= { 0, POS_DEAD, do_commands };
Command cmd_wizhelp	= { LVL_IMMORT, POS_DEAD, do_commands };
Command cmd_confirm	= { 0, POS_DEAD, do_confirm };

/* alias.c */
extern Command cmd_alias;

/* autowiz.c */
extern Command cmd_immlist, cmd_wizlist;

/* ban.c */
extern Command cmd_ban, cmd_unban;

/* clan.c */
/*
 * cmd_clan_say is, in fact, a ClanCmd. It is secure to prototype it as a
 * Command here, due to the inheritance: The *first* member of a ClanCmd is
 * a Command structure, so, is have the same address as the ClanCmd itself.
 */
extern Command cmd_clan, cmd_clan_say;

/* cmd.comm.c */
extern Command cmd_channel, cmd_say, cmd_emote, cmd_gsay, cmd_tell, cmd_reply;
extern Command cmd_ask, cmd_whisper, cmd_write, cmd_auction, cmd_gossip;
extern Command cmd_grats, cmd_shout, cmd_qsay, cmd_qecho, cmd_pray;

/* cmd.fight.c */
extern Command cmd_assist, cmd_gassist, cmd_hit, cmd_murder, cmd_kill;
extern Command cmd_backstab, cmd_backflip, cmd_order, cmd_flee, cmd_escape;
extern Command cmd_bash, cmd_combo, cmd_rescue, cmd_kick;

/* cmd.info.c */
extern Command cmd_exits, cmd_look, cmd_read, cmd_examine, cmd_gold, cmd_score;
extern Command cmd_inventory, cmd_equipment, cmd_time, cmd_weather, cmd_help;
extern Command cmd_who, cmd_info, cmd_news, cmd_policy, cmd_handbook;
extern Command cmd_credits, cmd_imotd, cmd_motd, cmd_clear, cmd_version;
extern Command cmd_whoami, cmd_where, cmd_levels, cmd_consider, cmd_diagnose;
extern Command cmd_color, cmd_term, cmd_toggle, cmd_skill, cmd_spell;

/* cmd.item.c */
extern Command cmd_donate, cmd_drink, cmd_drop, cmd_eat, cmd_fill, cmd_get;
extern Command cmd_give, cmd_hold, cmd_junk, cmd_put, cmd_pour, cmd_remove;
extern Command cmd_sip, cmd_taste, cmd_wear, cmd_wield;

/* cmd.move.c */
extern Command cmd_north, cmd_east, cmd_south, cmd_west, cmd_up, cmd_down;
extern Command cmd_northwest, cmd_northeast, cmd_southeast, cmd_southwest;
extern Command cmd_open, cmd_close, cmd_lock, cmd_unlock, cmd_pick, cmd_knock;
extern Command cmd_enter, cmd_leave, cmd_stand, cmd_sit, cmd_rest;
extern Command cmd_meditate, cmd_sleep, cmd_wake, cmd_follow, cmd_fly, cmd_land;

/* cmd.other.c */
extern Command cmd_ascii, cmd_autoexit, cmd_away, cmd_bandage, cmd_balance;
extern Command cmd_brief, cmd_buy, cmd_bug, cmd_check, cmd_compact, cmd_deposit;
extern Command cmd_display, cmd_envenom, cmd_group, cmd_hide, cmd_hitbar;
extern Command cmd_holylight, cmd_holypower, cmd_idea, cmd_list, cmd_mount;
extern Command cmd_mail, cmd_nohassle, cmd_norepeat, cmd_nosummon;
extern Command cmd_practice, cmd_prompt, cmd_quaff, cmd_qui, cmd_quit;
extern Command cmd_recite, cmd_recall, cmd_receive, cmd_report, cmd_roomflags;
extern Command cmd_save, cmd_seize, cmd_sell, cmd_slowns, cmd_sneak, cmd_split;
extern Command cmd_spy, cmd_steal, cmd_stripclr, cmd_title, cmd_trackthru;
extern Command cmd_typo, cmd_ungroup, cmd_unmount, cmd_use, cmd_value;
extern Command cmd_visible, cmd_wimpy, cmd_withdraw, cmd_lang;

/* cmd.wiz.approve.c */
extern Command cmd_incomers, cmd_approve, cmd_reject, cmd_chpass;

/* cmd.wiz.comm.c */
extern Command cmd_echo, cmd_gecho, cmd_page, cmd_send, cmd_wiznet;

/* cmd.wiz.creation.c */
extern Command cmd_create, cmd_destroy, cmd_crset;

/* cmd.wiz.info.c */
extern Command cmd_last, cmd_multiconn, cmd_omni, cmd_owhere, cmd_plrlist;
extern Command cmd_stat, cmd_users, cmd_vnum, cmd_vstat, cmd_wwho;

/* cmd.wiz.modify.c */
extern Command cmd_load, cmd_peace, cmd_plrload, cmd_portal, cmd_purge;
extern Command cmd_return, cmd_set, cmd_skillset, cmd_switch;

/* cmd.wiz.player.c */
extern Command cmd_advance, cmd_catch, cmd_debit, cmd_force, cmd_free;
extern Command cmd_freeze, cmd_heretic, cmd_jail, cmd_karma, cmd_mute;
extern Command cmd_notitle, cmd_pardon, cmd_reroll, cmd_ressurect;
extern Command cmd_restore, cmd_snoop, cmd_stransfer, cmd_teleport, cmd_thaw;
extern Command cmd_transfer, cmd_unaffect;

/* cmd.wiz.show.c */
extern Command cmd_show;

/* cmd.wiz.system.c */
extern Command cmd_coredump, cmd_date, cmd_dc, cmd_reload, cmd_saveall;
extern Command cmd_shutdown, cmd_uptime, cmd_wizupd, cmd_wizlock, cmd_xhosts;
extern Command cmd_xnames, cmd_xusers, cmd_zreset;

/* cmd.wiz.util.c */
extern Command cmd_at, cmd_align, cmd_appear, cmd_cmdtimer, cmd_goto;
extern Command cmd_invis, cmd_ip, cmd_log, cmd_note, cmd_poofin, cmd_poofout;
extern Command cmd_sgoto, cmd_syslog;

/* gen-list.c */
extern Command cmd_rlist, cmd_mlist, cmd_olist;

/* graph.c */
extern Command cmd_track;

/* house.c */
extern Command cmd_hcontrol, cmd_house;

/* mail.c */
extern Command cmd_mailer;

/* plugin.c */
#ifdef PLUGIN_SUPPORT
extern Command cmd_pload, cmd_punload;
#endif

/* quest.c */
extern Command cmd_qcontrol, cmd_quest;

/* spell_parser.c */
extern Command cmd_cast;


/* Local function prototypes ________________________________________________ */
static editor_callback_func exdesc_editor_cb;


/* Functions ________________________________________________________________ */
vmReturn
register_command(CommandTable *tbl, cmd_priority_t prior, const char *name,
		 Command *cmd) {
  int i, j, dyn = 0;
  char *newname = NULL;
  const char *testname = name;

check_matching_name:
  for (i = 0; i < tbl->num_cmds; i++)
    if (!strcmp(testname, tbl->table[i].name)) {
      if (tbl->table[i].cmd == cmd) {		/* already registered */
	if (newname)
	  free(newname);
	return (vmErrAlreadySet);
      }
      if (newname == NULL)
	newname = malloc(strlen(name) + 4);	/* ".nn\0" */
      /*
       * I hope no one will register more than 99 commands with the same name.
       *  -- jr - Feb 12, 2002
       */
      sprintf(newname, "%s.%d", name, ++dyn);
      testname = newname;
      goto check_matching_name;
    }

  for (i = 0; i < tbl->num_cmds; i++)
    if (tbl->table[i].prior > prior)
      break;

  if (++tbl->num_cmds == tbl->num_alloc) {
    tbl->num_alloc += TABLE_GROW;
    tbl->table = realloc(tbl->table, tbl->num_alloc * sizeof(CommandEntry));
  }

  for (j = tbl->num_cmds; j > i; j--)
    tbl->table[j] = tbl->table[j - 1];

  tbl->table[i].name	= testname;
  tbl->table[i].prior	= prior;
  tbl->table[i].dyna	= (testname != name);
  tbl->table[i].cmd	= cmd;
  tbl->sorted		= 0;
  return (vmOK);
}


vmReturn
unregister_command(CommandTable *tbl, Command *cmd) {
  int i, j, found = 0;
  Descriptor *d;

  if (!tbl || !cmd)
    return (vmErrInvalidData);

  SLIST_FOR(descriptor_list, d)
    if (d->confirm_cmd == cmd) {
      if (d->confirm_arg)
	free(d->confirm_arg);
      d->confirm_arg = NULL;
      d->confirm_cmd = NULL;
    }

  for (i = 0; i < tbl->num_cmds; i++)
    while (tbl->table[i].cmd == cmd) {
      if (tbl->table[i].dyna)
	free((char *) tbl->table[i].name);

      /* shift following entries up */
      for (j = i; j < tbl->num_cmds; j++)
	tbl->table[j] = tbl->table[j + 1];

      found++;
      tbl->num_cmds--;
    }

  if (found) {
    tbl->sorted = 0;
    return (vmOK);
  } else
    return (vmError);
}


void
sort_command_table(CommandTable *tbl) {
  int i, j, tmp;

  if (tbl->sorted)
    return;

  if (tbl->sort)
    free(tbl->sort);

  CREATE(tbl->sort, int, tbl->num_cmds);

  for (i = 0; i < tbl->num_cmds; i++)
    tbl->sort[i] = i;

  for (i = 0; i < tbl->num_cmds - 1; i++)
    for (j = i + 1; j < tbl->num_cmds; j++)
      if (strcmp(tbl->table[tbl->sort[i]].name,
		 tbl->table[tbl->sort[j]].name) > 0) {
	tmp = tbl->sort[i];
	tbl->sort[i] = tbl->sort[j];
	tbl->sort[j] = tmp;
      }

  tbl->sorted = true;
}


void
build_command_tables(void) {
  command_table_en.table =
    calloc(command_table_en.num_alloc, sizeof(CommandEntry));
  command_table_pt.table =
    calloc(command_table_pt.num_alloc, sizeof(CommandEntry));

#define CMDREG_EN(prior, name, cmd) \
  register_command(&command_table_en, (prior), (name), &(cmd))
#define CMDREG_PT(prior, name, cmd) \
  register_command(&command_table_pt, (prior), (name), &(cmd))
#define CMDREG_BOTH(prior, name_en, name_pt, cmd) \
  CMDREG_EN((prior), (name_en), (cmd));\
  CMDREG_PT((prior), (name_pt), (cmd))

  /* Mortal commands */
  CMDREG_BOTH(CP_MOVE,	"n",		"n",		cmd_north);
  CMDREG_BOTH(CP_MOVE,	"e",		"l",		cmd_east);
  CMDREG_BOTH(CP_MOVE,	"s",		"s",		cmd_south);
  CMDREG_BOTH(CP_MOVE,	"w",		"o",		cmd_west);
  CMDREG_BOTH(CP_MOVE,	"u",		"c",		cmd_up);
  CMDREG_BOTH(CP_MOVE,	"d",		"b",		cmd_down);
  CMDREG_BOTH(CP_MOVE,	"nw",		"no",		cmd_northwest);
  CMDREG_BOTH(CP_MOVE,	"ne",		"ne",		cmd_northeast);
  CMDREG_BOTH(CP_MOVE,	"se",		"se",		cmd_southeast);
  CMDREG_BOTH(CP_MOVE,	"sw",		"so",		cmd_southwest);
  CMDREG_BOTH(CP_MOVE,	"north",	"norte",	cmd_north);
  CMDREG_BOTH(CP_MOVE,	"east",		"leste",	cmd_east);
  CMDREG_BOTH(CP_MOVE,	"south",	"sul",		cmd_south);
  CMDREG_BOTH(CP_MOVE,	"west",		"oeste",	cmd_west);
  CMDREG_BOTH(CP_MOVE,	"up",		"cima",		cmd_up);
  CMDREG_BOTH(CP_MOVE,	"down",		"baixo",	cmd_down);
  CMDREG_BOTH(CP_MOVE,	"northwest",	"noroeste",	cmd_northwest);
  CMDREG_BOTH(CP_MOVE,	"northeast",	"nordeste",	cmd_northeast);
  CMDREG_BOTH(CP_MOVE,	"southeast",	"sudeste",	cmd_southeast);
  CMDREG_BOTH(CP_MOVE,	"southwest",	"sudoeste",	cmd_southwest);

  CMDREG_BOTH(CP_BASI,	"cast",		"lancar",	cmd_cast);
  CMDREG_BOTH(CP_BASI,	"close",	"fechar",	cmd_close);
  CMDREG_BOTH(CP_BASI,	"drop",		"soltar",	cmd_drop);
  CMDREG_BOTH(CP_BASI,	"equipment",	"equipamento",	cmd_equipment);
  CMDREG_BOTH(CP_BASI,	"exits",	"saidas",	cmd_exits);
  CMDREG_BOTH(CP_BASI,	"flee",		"fugir",	cmd_flee);
  CMDREG_BOTH(CP_BASI,	"get",		"pegar",	cmd_get);
  CMDREG_BOTH(CP_BASI,	"hit",		"bater",	cmd_hit);
  CMDREG_BOTH(CP_BASI,	"inventory",	"inventario",	cmd_inventory);
  CMDREG_BOTH(CP_BASI,	"kill",		"matar",	cmd_kill);
  CMDREG_BOTH(CP_BASI,	"look",		"ver",		cmd_look);
  CMDREG_PT  (CP_BASI,			"olhar",	cmd_look);
  CMDREG_BOTH(CP_BASI,	"open",		"abrir",	cmd_open);
  CMDREG_BOTH(CP_BASI,	"put",		"colocar",	cmd_put);
  CMDREG_BOTH(CP_BASI,	"reply",	"responder",	cmd_reply);
  CMDREG_BOTH(CP_BASI,	"score",	"pontuacao",	cmd_score);
  CMDREG_BOTH(CP_BASI,	"tell",		"telepatia",	cmd_tell);
  CMDREG_BOTH(CP_BASI,	"who",		"quem",		cmd_who);

  CMDREG_BOTH(CP_ALFA,	"ask",		"perguntar",	cmd_ask);
  CMDREG_BOTH(CP_ALFA,	"assist",	"assistir",	cmd_assist);
  CMDREG_BOTH(CP_ALFA,	"auction",	"leiloar",	cmd_auction);
  CMDREG_BOTH(CP_ALFA,	"donate",	"doar",		cmd_donate);
  CMDREG_BOTH(CP_ALFA,	"drink",	"beber",	cmd_drink);
  CMDREG_BOTH(CP_ALFA,	"eat",		"comer",	cmd_eat);
  CMDREG_BOTH(CP_ALFA,	"emote",	"emote",	cmd_emote);
  CMDREG_BOTH(CP_ALFA,	"examine",	"examinar",	cmd_examine);
  CMDREG_BOTH(CP_ALFA,	"fill",		"encher",	cmd_fill);
  CMDREG_BOTH(CP_ALFA,	"follow",	"seguir",	cmd_follow);
  CMDREG_BOTH(CP_ALFA,	"gassist",	"gassistir",	cmd_gassist);
  CMDREG_BOTH(CP_ALFA,	"give",		"entregar",	cmd_give);
  CMDREG_BOTH(CP_ALFA,	"gossip",	"tagarelar",	cmd_gossip);
  CMDREG_EN  (CP_ALFA,	"grab",				cmd_hold);
  CMDREG_BOTH(CP_ALFA,	"grats",	"parabens",	cmd_grats);
  CMDREG_BOTH(CP_ALFA,	"gsay",		"gdizer",	cmd_gsay);
  CMDREG_BOTH(CP_ALFA,	"gtell",	"gfalar",	cmd_gsay);
  CMDREG_BOTH(CP_ALFA,	"hold",		"segurar",	cmd_hold);
  CMDREG_BOTH(CP_ALFA,	"junk",		"descartar",	cmd_junk);
  CMDREG_BOTH(CP_ALFA,	"lock",		"trancar",	cmd_lock);
  CMDREG_BOTH(CP_ALFA,	"order",	"ordenar",	cmd_order);
  CMDREG_BOTH(CP_ALFA,	"qsay",		"qdizer",	cmd_qsay);
  CMDREG_PT  (CP_ALFA,			"qfalar",	cmd_qsay);
  CMDREG_BOTH(CP_ALFA,	"quaff",	"tomar",	cmd_quaff);
  CMDREG_BOTH(CP_ALFA,	"pour",		"derramar",	cmd_pour);
  CMDREG_BOTH(CP_ALFA,	"read",		"ler",		cmd_read);
  CMDREG_BOTH(CP_ALFA,	"recite",	"recitar",	cmd_recite);
  CMDREG_BOTH(CP_ALFA,	"remove",	"remover",	cmd_remove);
  CMDREG_BOTH(CP_ALFA,	"rest",		"descansar",	cmd_rest);
  CMDREG_BOTH(CP_ALFA,	"say",		"dizer",	cmd_say);
  CMDREG_PT  (CP_ALFA,			"falar",	cmd_say);
  CMDREG_BOTH(CP_ALFA,	"shout",	"gritar",	cmd_shout);
  CMDREG_BOTH(CP_ALFA,	"sit",		"sentar",	cmd_sit);
  CMDREG_BOTH(CP_ALFA,	"sleep",	"dormir",	cmd_sleep);
  CMDREG_BOTH(CP_ALFA,	"stand",	"levantar",	cmd_stand);
  CMDREG_EN  (CP_ALFA,	"take",				cmd_get);
  CMDREG_BOTH(CP_ALFA,	"title",	"titulo",	cmd_title);
  CMDREG_BOTH(CP_ALFA,	"unlock",	"destrancar",	cmd_unlock);
  CMDREG_BOTH(CP_ALFA,	"use",		"usar",		cmd_use);
  CMDREG_BOTH(CP_ALFA,	"wake",		"acordar",	cmd_wake);
  CMDREG_BOTH(CP_ALFA,	"wear",		"vestir",	cmd_wear);
  CMDREG_BOTH(CP_ALFA,	"whisper",	"sussurrar",	cmd_whisper);
  CMDREG_BOTH(CP_ALFA,	"wield",	"empunhar",	cmd_wield);
  CMDREG_BOTH(CP_ALFA,	",",		",",		cmd_clan_say);
  CMDREG_BOTH(CP_ALFA,	".",		".",		cmd_gossip);
  CMDREG_BOTH(CP_ALFA,	"'",		"'",		cmd_say);
  CMDREG_BOTH(CP_ALFA,	":",		":",		cmd_emote);

  CMDREG_BOTH(CP_BETA,	"alias",	"atalho",	cmd_alias);
  CMDREG_BOTH(CP_BETA,	"ascii",	"ascii",	cmd_ascii);
  CMDREG_BOTH(CP_BETA,	"autoexit",	"autosaidas",	cmd_autoexit);
  CMDREG_BOTH(CP_BETA,	"away",		"ausente",	cmd_away);
  CMDREG_BOTH(CP_BETA,	"bandage",	"curativos",	cmd_bandage);
  CMDREG_BOTH(CP_BETA,	"balance",	"saldo",	cmd_balance);
  CMDREG_BOTH(CP_BETA,	"brief",	"breve",	cmd_brief);
  CMDREG_BOTH(CP_BETA,	"buy",		"comprar",	cmd_buy);
  CMDREG_BOTH(CP_BETA,	"bug",		"bug",		cmd_bug);
  CMDREG_BOTH(CP_BETA,	"channel",	"canal",	cmd_channel);
  CMDREG_BOTH(CP_BETA,	"check",	"verificar",	cmd_check);
  CMDREG_BOTH(CP_BETA,	"clan",		"cla",		cmd_clan);
  CMDREG_BOTH(CP_BETA,	"compact",	"compacto",	cmd_compact);
  CMDREG_BOTH(CP_BETA,	"deposit",	"depositar",	cmd_deposit);
  CMDREG_BOTH(CP_BETA,	"display",	"display",	cmd_display);
  CMDREG_BOTH(CP_BETA,	"enter",	"entrar",	cmd_enter);
  CMDREG_BOTH(CP_BETA,	"gold",		"ouro",		cmd_gold);
  CMDREG_BOTH(CP_BETA,	"group",	"grupo",	cmd_group);
  CMDREG_PT  (CP_BETA,			"agrupar",	cmd_group);
  CMDREG_BOTH(CP_BETA,	"hitbar",	"hitbar",	cmd_hitbar);
  CMDREG_BOTH(CP_BETA,	"house",	"casa",		cmd_house);
  CMDREG_BOTH(CP_BETA,	"idea",		"ideia",	cmd_idea);
  CMDREG_BOTH(CP_BETA,	"knock",	"toc",		cmd_knock);
  CMDREG_BOTH(CP_BETA,	"leave",	"deixar",	cmd_leave);
  CMDREG_BOTH(CP_BETA,	"list",		"listar",	cmd_list);
  CMDREG_BOTH(CP_BETA,	"mail",		"correio",	cmd_mail);
  CMDREG_BOTH(CP_BETA,	"murder",	"assassinar",	cmd_murder);
  CMDREG_BOTH(CP_BETA,	"norepeat",	"semrepetir",	cmd_norepeat);
  CMDREG_BOTH(CP_BETA,	"nosummon",	"semconvocar",	cmd_nosummon);
  CMDREG_BOTH(CP_BETA,	"practice",	"praticar",	cmd_practice);
  CMDREG_BOTH(CP_BETA,	"prompt",	"prompt",	cmd_prompt);
  CMDREG_BOTH(CP_BETA,	"pray",		"rezar",	cmd_pray);
  CMDREG_BOTH(CP_BETA,	"quest",	"quest",	cmd_quest);
  CMDREG_BOTH(CP_BETA,	"recall",	"voltar",	cmd_recall);
  CMDREG_BOTH(CP_BETA,	"receive",	"receber",	cmd_receive);
  CMDREG_BOTH(CP_BETA,	"report",	"relatar",	cmd_report);
  CMDREG_BOTH(CP_BETA,	"save",		"salvar",	cmd_save);
  CMDREG_BOTH(CP_BETA,	"sell",		"vender",	cmd_sell);
  CMDREG_BOTH(CP_BETA,	"sip",		"tragar",	cmd_sip);
  CMDREG_BOTH(CP_BETA,	"split",	"dividir",	cmd_split);
  CMDREG_BOTH(CP_BETA,	"taste",	"experimentar",	cmd_taste);
  CMDREG_BOTH(CP_BETA,	"stripclr",	"tirarcor",	cmd_stripclr);
  CMDREG_BOTH(CP_BETA,	"typo",		"typo",		cmd_typo);
  CMDREG_BOTH(CP_BETA,	"ungroup",	"desagrupar",	cmd_ungroup);
  CMDREG_BOTH(CP_BETA,	"value",	"valor",	cmd_value);
  CMDREG_BOTH(CP_BETA,	"visible",	"visivel",	cmd_visible);
  CMDREG_BOTH(CP_BETA,	"wimpy",	"autofuga",	cmd_wimpy);
  CMDREG_BOTH(CP_BETA,	"withdraw",	"sacar",	cmd_withdraw);
  CMDREG_BOTH(CP_BETA,	"write",	"escrever",	cmd_write);

  CMDREG_BOTH(CP_INFO,	"clear",	"limpar",	cmd_clear);
  CMDREG_BOTH(CP_INFO,	"cls",		"cls",		cmd_clear);
  CMDREG_BOTH(CP_INFO,	"color",	"cor",		cmd_color);
  CMDREG_BOTH(CP_INFO,	"commands",	"comandos",	cmd_commands);
  CMDREG_BOTH(CP_INFO,	"consider",	"avaliar",	cmd_consider);
  CMDREG_BOTH(CP_INFO,	"credits",	"creditos",	cmd_credits);
  CMDREG_BOTH(CP_INFO,	"diagnose",	"diagnosticar",	cmd_diagnose);
  CMDREG_BOTH(CP_INFO,	"help",		"ajuda",	cmd_help);
  CMDREG_BOTH(CP_INFO,	"immlist",	"listaimort",	cmd_immlist);
  CMDREG_BOTH(CP_INFO,	"info",		"info",		cmd_info);
  CMDREG_BOTH(CP_INFO,	"levels",	"niveis",	cmd_levels);
  CMDREG_BOTH(CP_INFO,	"motd",		"motd",		cmd_motd);
  CMDREG_BOTH(CP_INFO,	"news",		"novidades",	cmd_news);
  CMDREG_BOTH(CP_INFO,	"policy",	"politicas",	cmd_policy);
  CMDREG_BOTH(CP_INFO,	"skill",	"habilidades",	cmd_skill);
  CMDREG_BOTH(CP_INFO,	"socials",	"sociais",	cmd_socials);
  CMDREG_BOTH(CP_INFO,	"spell",	"magias",	cmd_spell);
  CMDREG_BOTH(CP_INFO,	"term",		"term",		cmd_term);
  CMDREG_BOTH(CP_INFO,	"time",		"hora",		cmd_time);
  CMDREG_BOTH(CP_INFO,	"toggle",	"opcoes",	cmd_toggle);
  CMDREG_BOTH(CP_INFO,	"version",	"versao",	cmd_version);
  CMDREG_BOTH(CP_INFO,	"weather",	"tempo",	cmd_weather);
  CMDREG_BOTH(CP_INFO,	"where",	"onde",		cmd_where);
  CMDREG_BOTH(CP_INFO,	"whoami",	"quemsoueu",	cmd_whoami);
  CMDREG_BOTH(CP_INFO,	"wizlist",	"listadeuses",	cmd_wizlist);

  CMDREG_BOTH(CP_SKIL,	"backflip",	"cambalhota",	cmd_backflip);
  CMDREG_BOTH(CP_SKIL,	"backstab",	"apunhalar",	cmd_backstab);
  CMDREG_BOTH(CP_SKIL,	"bash",		"derrubar",	cmd_bash);
  CMDREG_BOTH(CP_SKIL,	"combo",	"combo",	cmd_combo);
  CMDREG_BOTH(CP_SKIL,	"envenom",	"envenenar",	cmd_envenom);
  CMDREG_BOTH(CP_SKIL,	"escape",	"escapar",	cmd_escape);
  CMDREG_BOTH(CP_SKIL,	"fly",		"voar",		cmd_fly);
  CMDREG_BOTH(CP_SKIL,	"hide",		"esconder",	cmd_hide);
  CMDREG_BOTH(CP_SKIL,	"kick",		"chutar",	cmd_kick);
  CMDREG_BOTH(CP_SKIL,	"land",		"aterrissar",	cmd_land);
  CMDREG_BOTH(CP_SKIL,	"meditate",	"meditar",	cmd_meditate);
/*CMDREG_BOTH(CP_SKIL,	"mount",	"montar",	cmd_mount);*/
  CMDREG_BOTH(CP_SKIL,	"pick",		"pick",		cmd_pick);
  CMDREG_BOTH(CP_SKIL,	"rescue",	"resgatar",	cmd_rescue);
  CMDREG_BOTH(CP_SKIL,	"seize",	"agarrar",	cmd_seize);
  CMDREG_BOTH(CP_SKIL,	"sneak",	"sorrateiro",	cmd_sneak);
  CMDREG_BOTH(CP_SKIL,	"spy",		"espiar",	cmd_spy);
  CMDREG_BOTH(CP_SKIL,	"steal",	"roubar",	cmd_steal);
  CMDREG_BOTH(CP_SKIL,	"track",	"rastrear",	cmd_track);
/*CMDREG_BOTH(CP_SKIL,	"unmount",	"desmontar",	cmd_unmount);*/

  CMDREG_BOTH(CP_LOWP,	"confirm",	"confirmar",	cmd_confirm);
  CMDREG_BOTH(CP_LOWP,	"lang",		"lang",		cmd_lang);
  CMDREG_BOTH(CP_LOWP,	"qui",		"sai",		cmd_qui);
  CMDREG_BOTH(CP_LOWP,	"quit",		"sair",		cmd_quit);

  /* Immortal commands */
  CMDREG_BOTH(CP_BASI,	"goto",		"irpara",	cmd_goto);
  CMDREG_BOTH(CP_BASI,	"invis",	"invis",	cmd_invis);
  CMDREG_BOTH(CP_BASI,	"mlist",	"mlista",	cmd_mlist);
  CMDREG_BOTH(CP_BASI,	"olist",	"olista",	cmd_olist);
  CMDREG_BOTH(CP_BASI,	"rlist",	"rlista",	cmd_rlist);
  CMDREG_BOTH(CP_ALFA,	"appear",	"aparecer",	cmd_appear);
  CMDREG_BOTH(CP_ALFA,	"approve",	"aprovar",	cmd_approve);
  CMDREG_BOTH(CP_ALFA,	"at",		"at",		cmd_at);
  CMDREG_BOTH(CP_ALFA,	"dc",		"dc",		cmd_dc);
  CMDREG_BOTH(CP_ALFA,	"echo",		"eco",		cmd_echo);
  CMDREG_BOTH(CP_ALFA,	"gecho",	"geco",		cmd_gecho);
  CMDREG_BOTH(CP_ALFA,	"incomers",	"chegantes",	cmd_incomers);
  CMDREG_BOTH(CP_ALFA,	"last",		"ultimo",	cmd_last);
  CMDREG_BOTH(CP_ALFA,	"load",		"carregar",	cmd_load);
  CMDREG_BOTH(CP_ALFA,	"multiconn",	"multicon",	cmd_multiconn);
  CMDREG_BOTH(CP_ALFA,	"note",		"anotacao",	cmd_note);
  CMDREG_BOTH(CP_ALFA,	"omni",		"omni",		cmd_omni);
  CMDREG_BOTH(CP_ALFA,	"owhere",	"oonde",	cmd_owhere);
  CMDREG_BOTH(CP_ALFA,	"purge",	"purgar",	cmd_purge);
  CMDREG_BOTH(CP_ALFA,	"qecho",	"qeco",		cmd_qecho);
  CMDREG_BOTH(CP_ALFA,	"reject",	"rejeitar",	cmd_reject);
  CMDREG_BOTH(CP_ALFA,	"set",		"ajustar",	cmd_set);
  CMDREG_BOTH(CP_ALFA,	"stat",		"stat",		cmd_stat);
  CMDREG_BOTH(CP_ALFA,	"syslog",	"syslog",	cmd_syslog);
  CMDREG_BOTH(CP_ALFA,	"teleport",	"teleportar",	cmd_teleport);
  CMDREG_BOTH(CP_ALFA,	"transfer",	"transferir",	cmd_transfer);
  CMDREG_BOTH(CP_ALFA,	"wiznet",	"wiznet",	cmd_wiznet);
  CMDREG_BOTH(CP_ALFA,	"wwho",		"wquem",	cmd_wwho);
  CMDREG_BOTH(CP_ALFA,	"align",	"alinh",	cmd_align);
  CMDREG_BOTH(CP_ALFA,	";",		";",		cmd_wiznet);
  CMDREG_BOTH(CP_BETA,	"ban",		"banir",	cmd_ban);
  CMDREG_BOTH(CP_BETA,	"catch",	"capturar",	cmd_catch);
  CMDREG_BOTH(CP_BETA,	"chpass",	"mudarsenha",	cmd_chpass);
  CMDREG_BOTH(CP_BETA,	"create",	"criar",	cmd_create);
  CMDREG_BOTH(CP_BETA,	"crset",	"crajustar",	cmd_crset);
  CMDREG_BOTH(CP_BETA,	"debit",	"debitar",	cmd_debit);
  CMDREG_BOTH(CP_BETA,	"destroy",	"destruir",	cmd_destroy);
  CMDREG_BOTH(CP_BETA,	"force",	"forcar",	cmd_force);
  CMDREG_BOTH(CP_BETA,	"free",		"libertar",	cmd_free);
  CMDREG_BOTH(CP_BETA,	"freeze",	"congelar",	cmd_freeze);
  CMDREG_BOTH(CP_BETA,	"heretic",	"herege",	cmd_heretic);
  CMDREG_BOTH(CP_BETA,	"hcontrol",	"hcontrol",	cmd_hcontrol);
  CMDREG_BOTH(CP_BETA,	"holylight",	"luzsagrada",	cmd_holylight);
  CMDREG_BOTH(CP_BETA,	"holypower",	"podersagrado",	cmd_holypower);
  CMDREG_BOTH(CP_BETA,	"jail",		"encarcerar",	cmd_jail);
  CMDREG_BOTH(CP_BETA,	"karma",	"karma",	cmd_karma);
  CMDREG_BOTH(CP_BETA,	"log",		"log",		cmd_log);
  CMDREG_BOTH(CP_BETA,	"mailer",	"mailer",	cmd_mailer);
  CMDREG_BOTH(CP_BETA,	"mute",		"calar",	cmd_mute);
  CMDREG_BOTH(CP_BETA,	"nohassle",	"sembriga",	cmd_nohassle);
  CMDREG_BOTH(CP_BETA,	"notitle",	"semtitulo",	cmd_notitle);
  CMDREG_BOTH(CP_BETA,	"page",		"chamar",	cmd_page);
  CMDREG_BOTH(CP_BETA,	"pardon",	"perdoar",	cmd_pardon);
  CMDREG_BOTH(CP_BETA,	"peace",	"paz",		cmd_peace);
  CMDREG_BOTH(CP_BETA,	"poofin",	"poofin",	cmd_poofin);
  CMDREG_BOTH(CP_BETA,	"poofout",	"poofout",	cmd_poofout);
  CMDREG_BOTH(CP_BETA,	"portal",	"portal",	cmd_portal);
  CMDREG_BOTH(CP_BETA,	"qcontrol",	"qcontrol",	cmd_qcontrol);
  CMDREG_BOTH(CP_BETA,	"reload",	"recarregar",	cmd_reload);
  CMDREG_BOTH(CP_BETA,	"reroll",	"resortear",	cmd_reroll);
  CMDREG_BOTH(CP_BETA,	"ressurect",	"ressucitar",	cmd_ressurect);
  CMDREG_BOTH(CP_BETA,	"restore",	"restaurar",	cmd_restore);
  CMDREG_BOTH(CP_BETA,	"roomflags",	"flagsala",	cmd_roomflags);
  CMDREG_BOTH(CP_BETA,	"saveall",	"salvartudo",	cmd_saveall);
  CMDREG_BOTH(CP_BETA,	"send",		"enviar",	cmd_send);
  CMDREG_BOTH(CP_BETA,	"sgoto",	"sirpara",	cmd_sgoto);
  CMDREG_BOTH(CP_BETA,	"skillset",	"ajustahab",	cmd_skillset);
  CMDREG_BOTH(CP_BETA,	"slowns",	"slowns",	cmd_slowns);
  CMDREG_BOTH(CP_BETA,	"snoop",	"bisbilhotar",	cmd_snoop);
  CMDREG_BOTH(CP_BETA,	"stransfer",	"stransferir",	cmd_stransfer);
  CMDREG_BOTH(CP_BETA,	"switch",	"encarnar",	cmd_switch);
  CMDREG_BOTH(CP_BETA,	"thaw",		"descongelar",	cmd_thaw);
  CMDREG_BOTH(CP_BETA,	"trackthru",	"trackthru",	cmd_trackthru);
  CMDREG_BOTH(CP_BETA,	"unaffect",	"desafetar",	cmd_unaffect);
  CMDREG_BOTH(CP_BETA,	"unban",	"desbanir",	cmd_unban);
  CMDREG_BOTH(CP_BETA,	"xhosts",	"xhosts",	cmd_xhosts);
  CMDREG_BOTH(CP_BETA,	"xnames",	"xnames",	cmd_xnames);
  CMDREG_BOTH(CP_BETA,	"xusers",	"xusers",	cmd_xusers);
  CMDREG_BOTH(CP_BETA,	"zreset",	"zreset",	cmd_zreset);
  CMDREG_BOTH(CP_INFO,	"cmdtimer",	"cmdtimer",	cmd_cmdtimer);
  CMDREG_BOTH(CP_INFO,	"date",		"data",		cmd_date);
  CMDREG_BOTH(CP_INFO,	"handbook",	"handbook",	cmd_handbook);
  CMDREG_BOTH(CP_INFO,	"imotd",	"imotd",	cmd_imotd);
  CMDREG_BOTH(CP_INFO,	"ip",		"ip",		cmd_ip);
  CMDREG_BOTH(CP_INFO,	"plrlist",	"listajog",	cmd_plrlist);
  CMDREG_BOTH(CP_INFO,	"show",		"mostrar",	cmd_show);
  CMDREG_BOTH(CP_INFO,	"uptime",	"uptime",	cmd_uptime);
  CMDREG_BOTH(CP_INFO,	"users",	"usuarios",	cmd_users);
  CMDREG_BOTH(CP_INFO,	"vnum",		"vnum",		cmd_vnum);
  CMDREG_BOTH(CP_INFO,	"vstat",	"vstat",	cmd_vstat);
  CMDREG_BOTH(CP_INFO,	"wizhelp",	"ajudawiz",	cmd_wizhelp);
  CMDREG_BOTH(CP_LOWP,	"advance",	"avancar",	cmd_advance);
  CMDREG_BOTH(CP_LOWP,	"coredump",	"coredump",	cmd_coredump);
  CMDREG_BOTH(CP_LOWP,	"plrload",	"carregajog",	cmd_plrload);
  CMDREG_BOTH(CP_LOWP,	"return",	"retornar",	cmd_return);
  CMDREG_BOTH(CP_LOWP,	"shutdown",	"shutdown",	cmd_shutdown);
  CMDREG_BOTH(CP_LOWP,	"wizlock",	"wizlock",	cmd_wizlock);
  CMDREG_BOTH(CP_LOWP,	"wizupd",	"wizupd",	cmd_wizupd);
#ifdef PLUGIN_SUPPORT
  CMDREG_BOTH(CP_BETA,	"pload",	"pload",	cmd_pload);
  CMDREG_BOTH(CP_BETA,	"punload",	"punload",	cmd_punload);
#endif

#undef CMDREG_EN
#undef CMDREG_PT
#undef CMDREG_BOTH

  sort_command_table(&command_table_en);
  sort_command_table(&command_table_pt);
}


/*
 * This is the actual command interpreter called from game_loop() in comm.c
 * It makes sure you are the proper level and position to execute the command,
 * then calls the appropriate function.
 */
void command_interpreter(Character *ch, char *argument)
{
  CommandTable *tbl = &command_table_en;
  Command *cmd;

  int i, length;
  char *line;

  CLR(AFF_FLAGS(ch), AFF_HIDE);

  if (ch->desc && DSC_FLAGGED(ch->desc, DSC_AFK)) {
    if (DSC_FLAGGED(ch->desc, DSC_LOCK)) {
      ch_printf(ch, "\r\n");

      if (!check_passwd(ch, argument)) {
	GET_BAD_PWS(ch)++;
	ch_printf(ch, "Senha incorreta!\r\n");
	return;
      }

      if (GET_BAD_PWS(ch) > 0)
	ch_printf(ch, "Houve %d tentativa%s sem sucesso de destravar sua conexão.\r\n",
		  GET_BAD_PWS(ch), GET_BAD_PWS(ch) == 1 ? "" : "s");
      else
	ch_printf(ch, "Destravado.\r\n");

      GET_BAD_PWS(ch) = 0;
      REMOVE_BIT(DSC_FLAGS(ch->desc), DSC_AFK | DSC_LOCK);
      echo_on(ch->desc);
      return;
    }

    REMOVE_BIT(DSC_FLAGS(ch->desc), DSC_AFK);
  }

  /* just drop to next line for hitting CR */
  skip_spaces(&argument);
  if (!*argument)
    return;

  /* Frozen player, can't do anything */
  if (PLR_FLAGGED(ch, PLR_FROZEN) && GET_LEVEL(ch) < LVL_IMPL) {
    ch_printf(ch, "Você tenta, mas o gelo impede...\r\n");
    return;
  }

  /*
   * Select which command table to use. Mobiles uses default (english)
   * command table. If player prefixed the command with '-', then use
   * default command table also.
   */
  if (*argument == '-') {
    argument++;
    skip_spaces(&argument);
    if (!*argument)
      return;
  } else if (IS_PC(ch) && PRF_FLAGGED(ch, PRF_PT))
    tbl = &command_table_pt;

  /*
   * special case to handle one-character, non-alphanumeric commands;
   * requested by many people so "'hi" or ";godnet test" is possible.
   * Patch sent by Eric Green and Stefan Wasilewski.
   */
  if (!isalpha(*argument)) {
    arg[0] = argument[0];
    arg[1] = '\0';
    line = argument + 1;
  } else
    line = any_one_arg(argument, arg);

  transl_name(arg);

  /* otherwise, find the command */
  for (i = 0; i < tbl->num_cmds; i++)
    if (!strcmp(arg, tbl->table[i].name))
      if (GET_LEVEL(ch) >= tbl->table[i].cmd->level)
	goto command_found;

  length = strlen(arg);
  for (i = 0; i < tbl->num_cmds; i++)
    if (!strncmp(arg, tbl->table[i].name, length))
      if (GET_LEVEL(ch) >= tbl->table[i].cmd->level)
	goto command_found;

  ch_print(ch, "Ouch!!\r\n");
  return;

command_found:
  cmd = tbl->table[i].cmd;

  if (cmd->func == NULL) {
    ch_printf(ch, "Sinto, mas este comando ainda não foi implementado.\r\n");
    return;
  }
  if (IS_NPC(ch) && cmd->level >= LVL_IMMORT) {
    ch_printf(ch, "Você não pode usar comandos de imortais enquanto incorporado.\r\n");
    return;
  }
  if (GET_POS(ch) < cmd->position) {
    switch (GET_POS(ch)) {
      case POS_DEAD:
	act("Não dá... você está mort$r!!! :-(", FALSE, ch, NULL, NULL, TO_CHAR);
	break;
      case POS_INCAP:
      case POS_MORTALLYW:
	ch_printf(ch, "Você está em uma condição muito ruim, impossível fazer qualquer coisa!\r\n");
	break;
      case POS_STUNNED:
	ch_printf(ch, "Tudo o que você pode fazer agora é pensar em estrelas!\r\n");
	break;
      case POS_MEDITATING:
	ch_printf(ch, "Nem pensar! Você está meditando profundamente.\r\n");
	break;
      case POS_SLEEPING:
	ch_printf(ch, "Em seus sonhos ou o que?\r\n");
	break;
      case POS_RESTING:
	ch_printf(ch, "Não... Você está em repouso agora...\r\n");
	break;
      case POS_SITTING:
	ch_printf(ch, "Você pode ficar em pé antes?\r\n");
	break;
      case POS_FIGHTING:
	ch_printf(ch, "Sem chances!  Você está lutando pela sua vida!\r\n");
	break;
    }
    return;
  }

#ifdef PLUGIN_SUPPORT
  if (IS_PC(ch)) {
    Plugin *plg;

    SLIST_FOR(loaded_plugins, plg)
      if (plg->on_player_command)
	if (plg->on_player_command(ch, cmd, tbl->table[i].name, line))
	  return;
  }
#endif

  if (cmd != &cmd_confirm) {
    if (!no_specials && cmd_special(ch, cmd, line))
      return;

    if (DESC(ch) && DESC(ch)->confirm_cmd) {
      if (DESC(ch)->confirm_arg)
	free(DESC(ch)->confirm_arg);
      DESC(ch)->confirm_cmd = NULL;
      DESC(ch)->confirm_arg = NULL;
    }
  }

#ifdef USE_GLOBAL_DEBUG
  sprintf(debug, "player: '%s' command: '%s'", GET_NAME(ch), argument);
#endif

  CALL_COMMAND_F(ch, *cmd, tbl->table[i].name, line);

  if (cmd != &cmd_backflip && IS_BFLIPPING(ch))
    chUnLink(ch);
}


const char *find_command_name(Character *ch, Command *cmd)
{
  CommandTable *tbl;
  int i;

  tbl = GET_CMD_TABLE(ch);

  for (i = 0; i < tbl->num_cmds; i++)
    while (tbl->table[i].cmd == cmd)
      return (tbl->table[i].name);

  return (NULL);
}


ACMD(do_commands)
{
  int i, cmdn, no = 0;
  int wizhelp = 0, socials = 0;
  Character *vict;
  CommandTable *tbl;
  vmString str;

  if (!DESC(ch) || IS_NPC(ch))
    return;

  one_argument(argument, arg);


  if (*arg) {
    if (!(vict = get_player_vis(ch, arg, NULL, FIND_CHAR_WORLD)) || IS_NPC(vict)) {
      ch_print(ch, NOPERSON);
      return;
    }
    if (GET_LEVEL(ch) < GET_LEVEL(vict)) {
      ch_printf(ch, "Você não pode ver os comandos das pessoas acima do seu nivel.\r\n");
      return;
    }
  } else
    vict = ch;

  if (cmd == &cmd_socials)
    socials = 1;
  else if (cmd == &cmd_wizhelp)
    wizhelp = 1;

  tbl = GET_CMD_TABLE(vict);
  sort_command_table(tbl);

  vmStrInit(&str);

  sprintf(buf, "Os seguintes %s%s estão disponíveis para %s:\r\n",
	  socials ? "sociais" : "comandos",
	  wizhelp ? " privilegiados" : "",
	  vict == ch ? "você" : GET_NAME(vict));
  vmStrCat(&str, buf);

  buf[0] = '\0';
  for (i = 0; i < tbl->num_cmds; i++) {
    cmdn = tbl->sort[i];
    if (GET_LEVEL(vict) < tbl->table[cmdn].cmd->level)
      continue;
    if (wizhelp != (tbl->table[cmdn].cmd->level >= LVL_IMMORT))
      continue;
    if (!wizhelp && socials != (tbl->table[cmdn].prior == CP_SOCI))
      continue;

    sprintf(END_OF(buf), "%-12s ", tbl->table[cmdn].name);
    if (!(++no % 6)) {
      vmStrCat(&str, strcat(buf, "\r\n"));
      buf[0] = '\0';
    }
  }

  if (*buf)
    vmStrCat(&str, strcat(buf, "\r\n"));

  page_string(DESC(ch), vmStrGet(&str), ps_dynamic);
}


ACMD(do_confirm)
{
  if (IS_NPC(ch) || !DESC(ch))
    return;

  if (!DESC(ch)->confirm_cmd) {
    ch_printf(ch, "Não há nenhum comando a ser confirmado!\r\n");
    return;
  }

  /*
   * NOTE:
   *   Clan commands and any other command not directely registered into
   *   command tables will not be found by find_command_name(), and the
   *   third argument will be NULL.
   */
  CALL_COMMAND_F(ch, *DESC(ch)->confirm_cmd,
		 find_command_name(ch, DESC(ch)->confirm_cmd),
		 DESC(ch)->confirm_arg);

  if (DESC(ch)->confirm_arg)
    free(DESC(ch)->confirm_arg);

  DESC(ch)->confirm_cmd = NULL;
  DESC(ch)->confirm_arg = NULL;
}



/* *************************************************************************
*  Stuff for controlling the non-playing sockets (get name, pwd etc)       *
************************************************************************* */

int _parse_name(char *arg, char *name)
{
  int i;

  /* skip whitespaces */
  for (; isspace(*arg); arg++);

  for (i = 0; (*name = *arg); arg++, i++, name++)
    if (!isalpha(*arg))
      return (1);

  if (!i)
    return (1);

  return (0);
}


#define RECON		1
#define USURP		2
#define UNSWITCH	3

/*
 * XXX: Make immortals 'return' instead of being disconnected when switched
 *      into person returns.  This function seems a bit over-extended too.
 */
int perform_dupe_check(Descriptor *d)
{
  Descriptor *k, *next_k, *snoop_k = NULL;
  Character *target = NULL, *ch, *next_ch, *snoop_ch;
  int mode = 0;

  int id = GET_IDNUM(d->character);

  /*
   * Now that this descriptor has successfully logged in, disconnect all
   * other descriptors controlling a character with the same ID number.
   */

  SLIST_FOR_SECURE(descriptor_list, k, next_k) {
    if (k == d)
      continue;

    if (k->original && (GET_IDNUM(k->original) == id)) {    /* switched char */
      SEND_TO_Q("\r\nMultiplo login detectado -- desconectando.\r\n", k);
      STATE(k) = CON_CLOSE;
      if (!target) {
	target = k->original;
	mode = UNSWITCH;
      }
      if (k->character)
	k->character->desc = NULL;
      k->character = NULL;
      k->original = NULL;
    } else if (k->character && (GET_IDNUM(k->character) == id)) {
      if (!target && STATE(k) == CON_PLAYING) {
	SEND_TO_Q("\r\nEste corpo foi usurpado!\r\n", k);
	target = k->character;
	mode = USURP;
      }
      k->character->desc = NULL;
      k->character = NULL;

      if (k->original) {
	on_player_linkless(k->original);
	k->original = NULL;
      }

      if (!snoop_k && k->snoop_by) {
	snoop_k = k->snoop_by;
	k->snoop_by = NULL;
      }
      SEND_TO_Q("\r\nMultiplo login detectado -- desconectando.\r\n", k);
      STATE(k) = CON_CLOSE;
    }
  }

 /*
  * now, go through the character list, deleting all characters that
  * are not already marked for deletion from the above step (i.e., in the
  * CON_HANGUP state), and have not already been selected as a target for
  * switching into.  In addition, if we haven't already found a target,
  * choose one if one is available (while still deleting the other
  * duplicates, though theoretically none should be able to exist).
  */

  LIST_FOR_SECURE(character_list, ch, next_ch, l_global) {
    if (IS_NPC(ch))
      continue;
    if (GET_IDNUM(ch) != id)
      continue;

    /* ignore chars with descriptors (already handled by above step) */
    if (ch->desc)
      continue;

    /* don't extract the target char we've found one already */
    if (ch == target)
      continue;

    /* we don't already have a target and found a candidate for switching */
    if (!target) {
      target = ch;
      mode = RECON;
      continue;
    }

    /* we've found a duplicate - blow him away, dumping his eq in limbo. */
    if (IN_ROOM(ch))
      char_from_room(ch);
    char_to_room(ch, r_limbo);
    extract_char(ch);
  }

  /* no target for swicthing into was found - allow login to continue */
  if (!target)
    return (0);

  /* Okay, we've found a target.  Connect d to target. */
  destroy_character(d->character); /* get rid of the old char */
  d->character = target;
  d->character->desc = d;
  d->original = NULL;
  d->character->specials.timer = 0;
  CLR(AFF_FLAGS(d->character), AFF_GROUP);
  CLR(AFF_FLAGS(d->character), AFF_FLYING);
  SET_BIT(PLR_FLAGS(d->character), PLR_INGAME);
  SET_BIT(DSC_FLAGS(d), DSC_LOGGED);
  STATE(d) = CON_PLAYING;

  /* Preserve snoop upon victim reconection -- jr - Jun 09, 2000 */
  if (snoop_k) {
    snoop_ch = snoop_k->original ? snoop_k->original : snoop_k->character;

    if (GET_LEVEL(snoop_ch) > GET_LEVEL(d->character))
      d->snoop_by = snoop_k;
  }

  switch (mode) {
    case RECON:
      on_player_relink(d->character);
      wtmp_login(d->character, wtmpRecon);
      SEND_TO_Q("Reconectando.\r\n", d);
      log(logNrm | logFile,  MAX(LVL_DEMIGOD, GET_INVIS_LEV(d->character)),
	  "%s [%s] has reconnected.", GET_NAME(d->character), d->host);
      break;
    case USURP:
      wtmp_logout(d->character, wtmpUsurp);
      wtmp_login(d->character, wtmpUsurp);
      SEND_TO_Q("Você toma o seu próprio corpo, que já estava em uso!\r\n", d);
      act("$n repentinamente se dobra de dor, contornad$r por uma aura branca...\r\n"
	  "O corpo de $n é tomado por um novo espírito!",
	  TRUE, d->character, 0, 0, TO_ROOM);
      log(logNrm | logFile, MAX(LVL_DEMIGOD, GET_INVIS_LEV(d->character)),
	  "%s [%s] has re-logged in... disconnecting old socket.",
	  GET_NAME(d->character), d->host);
      break;
    case UNSWITCH:
      wtmp_logout(d->character, wtmpDisconnect);
      wtmp_login(d->character, wtmpRecon);
      SEND_TO_Q("Reconectando o personagem.\r\n", d);
      log(logNrm | logFile, MAX(LVL_DEMIGOD, GET_INVIS_LEV(d->character)),
	  "%s [%s] has reconnected.", GET_NAME(d->character), d->host);
      break;
  }

  DSC_TERM_TYPE(d) = GET_TERM_TYPE(d->character);

  return (1);
}


/* -- jr - Apr 15, 2000
 * void goodbye(Descriptor *d)
 * A very nice way to goodbye players. :-)
 */
static void goodbye(Descriptor *d)
{
  char buf[128];
  time_t ct = time(0);
  struct tm *t = localtime(&ct);

  sprintf(buf, "Tenha um%s! :-)\r\n\r\n",
	  (t->tm_hour < 6) ? "a boa madrugada" :
	  (t->tm_hour < 12) ? " bom dia" :
	  (t->tm_hour < 18) ? "a boa tarde" : "a boa noite");
  SEND_TO_Q(buf, d);
}


void desc_title(Descriptor *d, const char *title)
{
  CLS(d);
  d_printf(d, "\r\n&3   &C-&G=&Y> &W%s &Y<&G=&C-   &+G%s\e[K&n\r\n\n",
	   mud.title, title);
}


void desc_menu(Descriptor *d, const char *msg)
{

#ifdef PLUGIN_SUPPORT
  if (STATE(d) == CON_PLAYING) {
    Plugin *plg;

    SLIST_FOR(loaded_plugins, plg)
      if (plg->on_player_quit)
	plg->on_player_quit(d->character);
  }
#endif

  if (DSC_FLAGGED(d, DSC_PAUSE)) {
    d_printf(d, "\r\n");
    REMOVE_BIT(DSC_FLAGS(d), DSC_PAUSE);
    STATE(d) = CON_PAUSE;
    return;
  }

  CLS(d);
  set_term_title(d, "%s - %s", GET_NAME(d->character), mud.title);

  strcpy(buf1, "\n");

  strcen(strcpy(buf, mud.title), 44, ' ');
  sprintf(END_OF(buf1), "&+3   &+C-&G=&Y> &W%s&+C&Y <&G=&C-&w   &+n\n", buf);

  strcen(strcpy(buf, "Menu Principal"), 52, ' ');
  sprintf(END_OF(buf1), "&+3   &+G%s&+w   &+n\n", buf);

  if (d->character) {
    if (EMAIL(d->character) && *EMAIL(d->character)) {
      if (strlen(EMAIL(d->character)) > 33)
	sprintf(buf, "<%-30.30s...>", EMAIL(d->character));
      else
	sprintf(buf, "<%s>", EMAIL(d->character));
    } else
      strcpy(buf, "(sem e-mail)");

    sprintf(END_OF(buf1), "&+5&+l[%3d %3s] %-12.12s %35.35s&+n\n",
	    GET_LEVEL(d->character), CLASS_ABBR(d->character),
	    GET_NAME(d->character), buf);
  }

  if (msg) {
    strcen(strcpy(buf, msg), 54, ' ');
    strcat(buf1, "\n");
    strcat(buf1, "&W----------------------------------------------------------&n\n");
    sprintf(END_OF(buf1), "  %s  \n", buf);
    strcat(buf1, "&W----------------------------------------------------------&n\n");
  }

  strcat(buf1, "\n");

  sprintf(END_OF(buf1), " &0&C[&G%c&C]&n &W %s&n\r\n", '1', "Entrar no jogo");
  sprintf(END_OF(buf1), " &0&C[&G%c&C]&n &w %s&n\r\n", '2', "Ler a história deste mundo");
  sprintf(END_OF(buf1), " &0&C[&G%c&C]&n &w %s&n\r\n", '3', "Ajustar sua descrição");
  sprintf(END_OF(buf1), " &0&C[&G%c&C]&n &w %s&n\r\n", '4', "Mudar seu e-mail");
  sprintf(END_OF(buf1), " &0&C[&G%c&C]&n &w %s&n\r\n", '5', "Mudar sua senha de acesso");

  if (d->character && can_rebegin(d->character))
    sprintf(END_OF(buf1), " &0&C[&G%c&C]&n &w %s&n\r\n", 'R', "Renascer");
  if (d->character && can_elevate(d->character))
    sprintf(END_OF(buf1), " &0&C[&G%c&C]&n &w %s&n\r\n", 'E', "Elevar-se");

  strcat(buf1, "\n");
  sprintf(END_OF(buf1), " &0&C[&G%c&C]&n &w %s&n\r\n", '9', "Apagar seu personagem");
  sprintf(END_OF(buf1), " &0&C[&G%c&C]&n &w %s&n\r\n", '0', "Deixar este mundo");

  *buf = '\0';
  columns(buf, 20, txtRecall("MENU"), 0, " ", 58, buf1, -1);
  SEND_TO_Q(buf, d);

  STATE(d) = CON_MENU;
}


static void reroll_abils(Descriptor *d, int start) {
  const char *gauge = ">>>>>>>>>>>>>>>>>>>>>>>>>";
  const char *space = "                         ";

  desc_title(d, "Sorteio de Atributos");

  if (start) {
    d_printf(d, "Os atributos do seu personagem (força, inteligência, etc) serão sorteados\r\n");
    d_printf(d, "pelo jogo.  Se eles não estiverem satisfatórios, você poderá sorteá-los\r\n");
    d_printf(d, "novamente pressionando ENTER.  Você tem 9 créditos para fazer novos\r\n");
    d_printf(d, "sorteios.  Quando os atributos estiverem satisfatórios, digite \"S\" e\r\n");
    d_printf(d, "pressione ENTER para confirmar.\r\n\n");
    STATE(d) = CON_REROLL;
  } else if (GET_CREDITS(d->character) > 0) {
    GET_CREDITS(d->character)--;
    roll_real_abils(d->character);
  }

#define SHOW_ABIL(name, val) \
  d_printf(d, "%15s: (%2d) [%.*s%.*s]\r\n", (name), (val), (val), gauge, \
	   18 - (val), space);

  SHOW_ABIL("Força", d->character->real_abils.str);
  SHOW_ABIL("Inteligência", d->character->real_abils.intel);
  SHOW_ABIL("Sabedoria", d->character->real_abils.wis);
  SHOW_ABIL("Destreza", d->character->real_abils.dex);
  SHOW_ABIL("Constituição", d->character->real_abils.con);
  SHOW_ABIL("Carisma", d->character->real_abils.cha);

#undef SHOW_ABIL

  if (GET_CREDITS(d->character))
    d_printf(d, "\nVocê ainda tem %d crédito%s.\r\n", GET_CREDITS(d->character),
	     GET_CREDITS(d->character) != 1 ? "s" : "");
  else
    d_printf(d, "\nVocê não possui mais créditos.\r\n");
}


void choose_hometown(Descriptor *d, Hometown *ht)
{
  desc_title(d, "Escolha da Cidade-lar");

  if (ht) {
    d_printf(d, "%s:\r\n", ht->name);
    d_printf(d, "%s\r\n", ht->desc);
  } else {
    d_printf(d, "Agora você deverá escolher uma cidade-lar.  Seu personagem irá nascer na\r\n");
    d_printf(d, "cidade que você escolher, e também será o seu ponto-de-partida no jogo.\r\n\n");
  }

  d_printf(d, "Escolha uma cidade para nascer:\r\n");
  d_printf(d, "(digite INFO seguido do número da cidade para saber mais sobre ela)\r\n");

  SLIST_FOR(hometowns, ht)
    d_printf(d, "  [%3d] %s\r\n", ht->vnum, ht->name);

  d_printf(d, "\r\n");
}


/* deal with newcomers and other non-playing sockets */
/* -- jr - Apr 12, 2000 * New player creation method */
void nanny(Descriptor *d, char *arg)
{
  int player_i, load_result;
  char tmp_name[MAX_INPUT_LENGTH];
  char email_usr[MAX_INPUT_LENGTH], email_hst[MAX_INPUT_LENGTH];
  PlayerStore tmp_store;
  Room *load_room = NULL;

#ifdef HAVE_LIBADNS
  NSLookup *dns;
#endif

  skip_spaces(&arg);

  switch (STATE(d)) {
  case CON_GET_NAME:		// wait for input of name or "NOVO"
    if (!*arg) {
      STATE(d) = CON_CLOSE;
      return;
    }
    if (d->character == NULL) {
      d->character = create_player();
      DESC(d->character) = d;
    }
    if (!strcasecmp(arg, "NOVO")) {
      if (!allow_new(d)) {
	STATE(d) = CON_REJECT;
	return;
      }
      CLS(d);
      SEND_TO_Q(txtRecall("INTR-GET-NAME"), d);
      SEND_TO_Q("\r\n", d);
      STATE(d) = CON_NEW_NAME;
    } else {
      if (_parse_name(arg, tmp_name) || strlen(tmp_name) < 2 ||
	  strlen(tmp_name) > MAX_NAME_LENGTH) {
	SEND_TO_Q("Nome invalido.\r\n", d);
	return;
      }
      if ((player_i = load_char(tmp_name, &tmp_store)) > -1) {	// found in db
	store_to_char(&tmp_store, d->character);
	GET_PFILEPOS(d->character) = player_i;

	if (!PLR_FLAGGED(d->character, PLR_DELETED)) {
	  /* undo it just in case they are set */
	  /*
	   * If adding more flags to the following lines, check for
	   * cmd.wiz.modify.c:do_plrload too.
	   *
	   * TODO: create single function.
	   */
	  REMOVE_BIT(PLR_FLAGS(d->character), PLR_QUESTOP | PLR_CRYO);
	  REMOVE_BIT(PRF_FLAGS(d->character), PRF_APPEAR | PRF_QUEST);
	  CLR(AFF_FLAGS(d->character), AFF_GROUP);
	  CLR(AFF_FLAGS(d->character), AFF_FLYING);

	  if (!*GET_PASSWD(d->character)) {
	    SEND_TO_Q("Este personagem ainda nao possui permissao para conectar.\r\n", d);
	    log(logNrm | logFile, LVL_DEMIGOD,
		"Unauthorized connection attempt for %s from %08lx [%s].",
		GET_PC_NAME(d->character), (unsigned long) d->addr, d->host);
	    destroy_character(d->character);
	    d->character = NULL;
	    STATE(d) = CON_REJECT;
	    return;
	  }

	  if (PLR_FLAGGED(d->character, PLR_INVSTART))
	    GET_INVIS_LEV(d->character) = GET_LEVEL(d->character);

	  echo_off(d);
	  DSC_TERM_TYPE(d) = GET_TERM_TYPE(d->character);
	  STATE(d) = CON_PASSWORD;
	} else {
	  destroy_character(d->character);
	  d->character = NULL;
	  SEND_TO_Q("Personagem inexistente. Use \"NOVO\" para criar um novo personagem.\r\n", d);
	}
      } else {
	SEND_TO_Q("Personagem inexistente. Use \"NOVO\" para criar um novo personagem.\r\n", d);
      }
    }
    break;

  case CON_PASSWORD:		// get pwd for known player
    /*
     * To really prevent duping correctly, the player's record should
     * be reloaded from disk at this point (after the password has been
     * typed).  However I'm afraid that trying to load a character over
     * an already loaded character is going to cause some problem down the
     * road that I can't see at the moment.  So to compensate, I'm going to
     * (1) add a 15 or 20-second time limit for entering a password, and (2)
     * re-add the code to cut off duplicates when a player quits.  JE 6 Feb 96
     */

    echo_on(d);    /* turn echo back on */

    /* New echo_on() eats the return on telnet. Extra space better than none. */
    SEND_TO_Q("\r\n", d);

    if (!*arg)
      STATE(d) = CON_CLOSE;
    else {
      if (!check_passwd(d->character, arg)) {
	log(logBrf | logFile, MAX(LVL_GOD, GET_INVIS_LEV(d->character)),
	    "Bad PW for %s from %08lx [%s]",
	    GET_PC_NAME(d->character), (unsigned long) d->addr, d->host);
	GET_BAD_PWS(d->character)++;
	save_char(d->character);
	if (++(d->bad_pws) >= max_bad_pws) {	/* 3 strikes and you're out. */
          SEND_TO_Q("Senha incorreta... ate' mais.\r\n", d);
	  STATE(d) = CON_CLOSE;
	} else {
          SEND_TO_Q("Senha incorreta.\r\n", d);
	  echo_off(d);
	}
	return;
      }

      /* Password OK */
      load_result = GET_BAD_PWS(d->character);
      GET_BAD_PWS(d->character) = 0;
      d->bad_pws = 0;

      if (!allow_login(d, d->character)) {
	STATE(d) = CON_REJECT;
	return;
      }

      /* check and make sure no other copies of this player are logged in */
      if (perform_dupe_check(d))
	return;

#ifdef PLUGIN_SUPPORT
      {
	Plugin *plg;

	SLIST_FOR(loaded_plugins, plg)
	  if (plg->on_player_login && plg->on_player_login(d->character)) {
	    STATE(d) = CON_REJECT;
	    return;
	  }
      }
#endif

      CLS(d);
      SET_BIT(DSC_FLAGS(d), DSC_LOGGED);
      etext_load_char(d->character);

      if (GET_LEVEL(d->character) < 1 && GET_INCARNATIONS(d->character) == 1)
	SEND_TO_Q(txtRecall("INTR-FIRST-CONN"), d);
      else if (GET_LEVEL(d->character) >= LVL_IMMORT)
	SEND_TO_Q(txtRecall("IMOTD"), d);
      else
	SEND_TO_Q(txtRecall("MOTD"), d);

      set_term_title(d, "%s - %s", GET_NAME(d->character), mud.title);
      SEND_TO_Q("\r\n", d);

      log(logBrf | logFile, MAX(LVL_DEMIGOD, GET_INVIS_LEV(d->character)),
	  "Player %s from %08lx [%s] has connected.",
	  GET_PC_NAME(d->character), (unsigned long) d->addr, d->host);

      if (load_result) {
	sprintf(buf,
		"\a\a\a&+R&f%d FALHA%s DE LOGIN DESDE O ULTIMO LOGIN COM SUCESSO.&+n\r\n\r\n",
		load_result, (load_result > 1) ? "S" : "");
	SEND_TO_Q(buf, d);
	GET_BAD_PWS(d->character) = 0;
      }

      PLAYER(d->character)->time.access = time(NULL);
      wtmp_login(d->character, wtmpLogin);
      STATE(d) = CON_PAUSE;
    }
    break;

  case CON_NEW_NAME:		// entered name for new player
    if (d->character == NULL) {
      d->character = create_player();
      DESC(d->character) = d;
    }

    if (!*arg)
      STATE(d) = CON_CLOSE;
    else if (!strcasecmp(arg, "NOVO"))
      SEND_TO_Q("Nome invalido, tente outro.\r\n", d);
    else {
      if (_parse_name(arg, tmp_name) || strlen(tmp_name) < 4 ||
	  strlen(tmp_name) > MAX_NAME_LENGTH || !Valid_Name(tmp_name) ||
	  fill_word(strcpy(buf, tmp_name)) || reserved_word(buf)) {
	SEND_TO_Q("Este nome nao e' permitido.\r\n"
		  "Escolha outro, por favor.\r\n", d);
	return;
      }

      middle_case(tmp_name);

      if ((player_i = load_char(tmp_name, &tmp_store)) > -1) {	// found in db
	store_to_char(&tmp_store, d->character);
	GET_PFILEPOS(d->character) = player_i;

	if (PLR_FLAGGED(d->character, PLR_DELETED)) {

	  /*
	   * Deleted players, with NODELETE flag should not be overwritten.
	   */
	  if (PLR_FLAGGED(d->character, PLR_NODELETE)) {
	    SEND_TO_Q("Esse nome nao pode ser utilizado.\r\n"
		      "Escolha outro, por favor.\r\n", d);
	    destroy_character(d->character);
	    d->character = NULL;
	    return;
	  }

	  destroy_character(d->character);
	  d->character = create_player();
	  DESC(d->character) = d;
	  GET_KEYWORD(d->character) = GET_NAME(d->character) =
	    strdup(tmp_name);
	  GET_PFILEPOS(d->character) = player_i;

	  STATE(d) = CON_NAME_CNFRM;
	} else {
	  SEND_TO_Q("Ja' existe um outro personagem utilizando este nome.\r\n"
		    "Escolha outro, por favor.\r\n", d);
	  destroy_character(d->character);
	  d->character = NULL;
	  return;
	}
      } else {	// not found
	GET_KEYWORD(d->character) = GET_NAME(d->character) =
	  strdup(tmp_name);

	STATE(d) = CON_NAME_CNFRM;
      }
    }
    break;

  case CON_NAME_CNFRM:		// wait for conf. of new name
    if (UPPER(*arg) == 'S') {
      STATE(d) = CON_QSEX;
    } else if (UPPER(*arg) == 'N') {
      destroy_character(d->character);
      d->character = NULL;
      STATE(d) = CON_NEW_NAME;
    } else {
      SEND_TO_Q("Por favor, digite Sim ou Nao.\r\n", d);
    }
    break;

  case CON_QSEX:		// query sex of new user
    switch (*arg) {
      case 'm': case 'M':
	GET_SEX(d->character) = SEX_MALE;
	break;
      case 'f': case 'F':
	GET_SEX(d->character) = SEX_FEMALE;
	break;
      default:
	SEND_TO_Q("Por favor, escolha um sexo valido...\r\n", d);
	return;
    }

    CLS(d);

    sprintf(buf, txtRecall("INTR-GET-CLASS"),
	    (GET_SEX(d->character) == SEX_FEMALE) ?
	    "a" : "o", GET_PC_NAME(d->character));

    SEND_TO_Q(buf, d);
    SEND_TO_Q("\r\n", d);
    STATE(d) = CON_QCLASS;
    break;

  case CON_QCLASS:		// query class of new user
    load_result = parse_class(*arg);
    if (load_result == CLASS_UNDEFINED) {
      SEND_TO_Q("Isso nao e' uma classe valida.\r\n", d);
      return;
    }
    GET_CLASS(d->character) = load_result;

    if (!mud.opt.need_approve || (top_of_p_table < 0)) {
      CLS(d);
      sprintf(buf, txtRecall("INTR-GET-PASSWD"), GET_PC_NAME(d->character));
      SEND_TO_Q(buf, d);
      SEND_TO_Q("\r\n", d);
      echo_off(d);
      STATE(d) = CON_NEWPASSWD;
    } else {
      CLS(d);
      sprintf(buf, txtRecall("INTR-GET-EMAIL"), GET_PC_NAME(d->character));
      SEND_TO_Q(buf, d);
      SEND_TO_Q("\r\n", d);
      STATE(d) = CON_EMAIL;
    }
    break;

  case CON_EMAIL:		// Enter e-mail
    if (!*arg || !strchr(arg, '@') || !EMail_Parse(arg, email_usr, email_hst)) {
      SEND_TO_Q("Isso nao e' um e-mail valido.\r\n", d);
      return;
    }

    if (strlen(arg) > 48) {
      SEND_TO_Q("Endereco muito extenso.\r\n", d);
      return;
    }

    switch (EMail_Validate(email_usr, email_hst)) {
      case 1:		// Invalid username
	sprintf(buf, "Conta '%s' invalida.\r\n", email_usr);
	SEND_TO_Q(buf, d);
	return;
      case 2:		// Invalid hostname
	sprintf(buf, "Domínio '%s' nao permitido.\r\n", email_hst);
	SEND_TO_Q(buf, d);
	return;
    }

    sprintf(buf, "%s@%s", email_usr, email_hst);

    if (EMAIL(d->character))
      free(EMAIL(d->character));

    EMAIL(d->character) = str_dup(buf);

#ifdef HAVE_LIBADNS
    if (adns) {
      d_printf(d, "Verificando o domínio %s...", email_hst);
      echo_off(d);
      CREATE(dns, NSLookup, 1);
      INIT_SLIST_LINK(dns);
      dns->desc = d;
      SLIST_APPEND(nslookup_list, dns);
      if (adns_submit(adns, email_hst, adns_r_mx, adns_qf_cname_loose, NULL,
		      &dns->query))
	slog("SYSERR: adns_submit: %s", strerror(errno));
      STATE(d) = CON_EMAIL_NSLK;
    } else {
#endif
      STATE(d) = CON_EMAIL_CNFRM;
#ifdef HAVE_LIBADNS
    }
#endif

    break;

  case CON_EMAIL_CNFRM:		// Confirm e-mail
    if (UPPER(*arg) == 'S') {
      /* Finish player creation */
      set_passwd(d->character, NULL);		// No password

      init_new_player(d->character);
      delete_aliases(d->character);
      etext_save(d->character, NULL);
      Crash_delete_file(GET_PC_NAME(d->character));
      GET_CREDITS(d->character) = 9;
      if (GET_LEVEL(d->character) < 1)
	roll_real_abils(d->character);
      save_char(d->character);
      etext_save_char(d->character);

      CLS(d);
      sprintf(buf, "   Nome: %-20s   Sexo: %s\r\n"
	           "   Classe: %-18s   E-mail: %s\r\n\n",
	      GET_PC_NAME(d->character), genders[(int) GET_SEX(d->character)],
	      pc_class_types[(int) GET_CLASS(d->character)], EMAIL(d->character));
      strcat(buf, txtRecall("INTR-WAIT-EMAIL"));
      SEND_TO_Q(buf, d);
      SEND_TO_Q("\r\n", d);

      STATE(d) = CON_TERMINATE;

      log(logNrm | logFile, LVL_DEMIGOD, "(NEW) New player %s from %08lx [%s].",
	  GET_PC_NAME(d->character), (unsigned long) d->addr, d->host);
      log(logNrm, LVL_GOD, "%s's e-mail is <%s>.",
	  GET_PC_NAME(d->character), EMAIL(d->character));
    } else if (UPPER(*arg) == 'N') {
      free(EMAIL(d->character));
      EMAIL(d->character) = NULL;
      STATE(d) = CON_EMAIL;
    } else {
      SEND_TO_Q("Por favor, digite Sim ou Nao.\r\n", d);
    }
    break;

  case CON_CHEMAIL:		// New e-mail
    if (!*arg) {
      if (EMAIL(d->character)) {
	d_printf(d, "Seu e-mail foi mantido como %s.\r\n", EMAIL(d->character));
	STATE(d) = CON_PAUSE;
      } else
	desc_menu(d, NULL);
      return;
    } else if (*arg == '!') {
      if (EMAIL(d->character)) {
	free(EMAIL(d->character));
	EMAIL(d->character) = NULL;
      }

      save_char(d->character);
      etext_save_char(d->character);

      desc_menu(d, "Seu e-mail foi apagado do cadastro.");
      return;
    }

    if (!strchr(arg, '@') || !EMail_Parse(arg, email_usr, email_hst)) {
      SEND_TO_Q("Isso não é um e-mail válido.\r\n", d);
      return;
    }

    if (strlen(arg) > 48) {
      SEND_TO_Q("Endereço muito extenso.\r\n", d);
      return;
    }

    switch (EMail_Validate(email_usr, email_hst)) {
      case 1:		// Invalid username
	sprintf(buf, "Conta '%s' invalida.\r\n", email_usr);
	SEND_TO_Q(buf, d);
	return;
      case 2:		// Invalid hostname
	sprintf(buf, "Domínio '%s' nao permitido.\r\n", email_hst);
	SEND_TO_Q(buf, d);
	return;
    }

    sprintf(buf, "%s@%s", email_usr, email_hst);

    if (EMAIL(d->character))
      free(EMAIL(d->character));

    EMAIL(d->character) = str_dup(buf);

#ifdef HAVE_LIBADNS
    if (adns) {
      d_printf(d, "Verificando o domínio %s...", email_hst);
      echo_off(d);
      CREATE(dns, NSLookup, 1);
      INIT_SLIST_LINK(dns);
      dns->desc = d;
      SLIST_APPEND(nslookup_list, dns);
      if (adns_submit(adns, email_hst, adns_r_mx, adns_qf_cname_loose, NULL,
		      &dns->query))
	slog("SYSERR: adns_submit: %s", strerror(errno));
      STATE(d) = CON_CHEMAIL_NSLK;
    } else {
#endif
      save_char(d->character);
      etext_save_char(d->character);

      d_printf(d, "Seu e-mail foi alterado para %s.\r\n", EMAIL(d->character));
      STATE(d) = CON_PAUSE;
#ifdef HAVE_LIBADNS
    }
#endif
    break;

  case CON_NEWPASSWD:
  case CON_CHPWD_GETNEW:
    SEND_TO_Q("\r\n", d);

    if (!*arg || strlen(arg) > MAX_PWD_LENGTH || strlen(arg) < 5 ||
	!str_cmp(arg, GET_PC_NAME(d->character))) {
      SEND_TO_Q("Senha invalida!\r\n", d);
      return;
    }
    set_passwd(d->character, arg);

    if (STATE(d) == CON_NEWPASSWD)
      STATE(d) = CON_CNFPASSWD;
    else
      STATE(d) = CON_CHPWD_VRFY;

    break;

  case CON_CNFPASSWD:
  case CON_CHPWD_VRFY:
    SEND_TO_Q("\r\n", d);

    if (!check_passwd(d->character, arg)) {
      SEND_TO_Q("As senhas nao combinaram... vamos comecar denovo.\r\n", d);
      if (STATE(d) == CON_CNFPASSWD)
	STATE(d) = CON_NEWPASSWD;
      else
	STATE(d) = CON_CHPWD_GETNEW;
      return;
    }

    echo_on(d);

    if (STATE(d) == CON_CNFPASSWD) {
      /* Finish player creation */
      init_new_player(d->character);
      delete_aliases(d->character);
      etext_save(d->character, NULL);
      Crash_delete_file(GET_PC_NAME(d->character));
      GET_CREDITS(d->character) = 9;
      if (GET_LEVEL(d->character) < 1)
	roll_real_abils(d->character);
      save_char(d->character);
      etext_save_char(d->character);

      CLS(d);

      if (GET_LEVEL(d->character) >= LVL_IMMORT)
	SEND_TO_Q(txtRecall("IMOTD"), d);
      else
	SEND_TO_Q(txtRecall("INTR-FIRST-CONN"), d);

      SEND_TO_Q("\r\n", d);

      SET_BIT(DSC_FLAGS(d), DSC_LOGGED);
      wtmp_login(d->character, wtmpLogin);

      STATE(d) = CON_PAUSE;

      log(logFile | logNrm, LVL_DEMIGOD,
	  "(NEW) New player %s from %08lx [%s].",
	  GET_PC_NAME(d->character), (unsigned long) d->addr, d->host);
    } else {
      save_char(d->character);
      desc_menu(d, "Sua senha foi alterada com sucesso.");
    }

    break;

  case CON_REROLL:
  case CON_RB_REROLL:
    if (UPPER(*arg) == 'S') {
      GET_CREDITS(d->character) = 0;
      save_char(d->character);
      choose_hometown(d, NULL);
      STATE(d) = (STATE(d) == CON_RB_REROLL ? CON_RB_QHOME : CON_QHOME);
    } else if (GET_CREDITS(d->character) <= 0) {
      d_printf(d, "Você não pode mais escolher novos atributos, e terá que aceitar estes.\r\n\n");
    } else {
      reroll_abils(d, false);
      save_char(d->character);
    }
    break;

  case CON_QHOME:
  case CON_RB_QHOME:
    {
      int id, show_info = false;
      Hometown *ht;

      arg = any_one_arg(arg, buf);

      if (is_abbrev(buf, "info")) {
	show_info = true;
	any_one_arg(arg, buf);
      }

      id = atoi(buf);
      ht = get_home_by_vnum(id);

      if (!ht) {
	d_printf(d, "Número inválido.\r\n");
	return;
      }

      if (show_info)
	choose_hometown(d, ht);
      else {
	GET_HOME(d->character) = ht;
	GET_HOME_ID(d->character) = ht->vnum;
	save_char(d->character);
	desc_menu(d, STATE(d) == CON_RB_QHOME ? "Você renasceu!!" : NULL);
      }
    }
    break;

  case CON_PAUSE:		// read CR after printing motd
    if (GET_LEVEL(d->character) < 1 && GET_CREDITS(d->character) > 0) {
      reroll_abils(d, true);
    } else
      desc_menu(d, NULL);
    break;

  case CON_MENU:		// get selection from main menu
    switch (*arg) {
    case '0':
      set_term_title(d, "xterm");
      SEND_TO_Q("\r\nUm grande vazio preenche seu corpo, e você se sente retornando à vida real...\r\n", d);
      goodbye(d);
      STATE(d) = CON_CLOSE;
      break;

    case '1':
      read_aliases(d->character);

      if (PLR_FLAGGED(d->character, PLR_INVSTART))
	GET_INVIS_LEV(d->character) = GET_LEVEL(d->character);

      /*
       * If character is affected by sleep spell, it must enter sleeping.
       */
      if (AFF_FLAGGED(d->character, AFF_SLEEP))
	GET_POS(d->character) = POS_SLEEPING;

      /*
       * We have to place the character in a room before equipping them
       * or equip_char() will gripe about the person in NOWHERE.
       */
      /* -- jr - 18/05/99 * Makes highly important players always impls */
      if (is_important(d->character)) {
        if (GET_LEVEL(d->character) != LVL_IMPL) {
          send_to_char("&+W(Impl)&+n Corrigindo seu nível...\r\n",d->character);
          GET_LEVEL(d->character) = LVL_IMPL;
          GET_EXP(d->character) = (level_exp(GET_CLASS(d->character), LVL_IMPL));
	  log(logBrf | logFile, LVL_IMPL, "Fixing level of %s (ID: %d)",
	      GET_PC_NAME(d->character), (int) GET_IDNUM(d->character));
        }

	if (mud.sys.unrestrict) {
	  ch_printf(d->character, "\n&+RAVISO:&+W O jogo estava irrestrito.\r\n");
	  ch_printf(d->character, "Com a sua entrada, ele se tornou restrito novamente.\r\n\n");
	  mud.sys.unrestrict = false;
	}
      }
      /* -- jr - 01/06/99 * Sanity Check */
      if ((GET_LEVEL(d->character) >= LVL_GOD) && (IS_DEAD(d->character))) {
	send_to_char("&+W(WizProt)&+n Você estava morto! Corrigindo...\r\n",d->character);
	REMOVE_BIT(PLR_FLAGS(d->character), PLR_DEAD);
      }
      check_wiz_flags(d->character);

      if (GET_LOADROOM(d->character) != NOWHERE)
	load_room = get_room_by_vnum(GET_LOADROOM(d->character));

      if (load_room && ZONE_FLAGGED(load_room->zone, ZONE_NOLOAD) &&
	  !PLR_FLAGGED(d->character, PLR_LOADROOM))
	load_room = NULL;

      if (PLR_FLAGGED(d->character, PLR_FROZEN))
	load_room = r_frozen_start_room;
      else if (PLR_FLAGGED(d->character, PLR_JAILED))
	load_room = empty_jail(d->character);

      if (!load_room) {
        if (GET_LEVEL(d->character) >= LVL_IMMORT)
	  load_room = r_immort_start_room;
	else if (GET_LEVEL(d->character) == 0)
	  load_room = r_newbie_start_room;
	else if (IS_DEAD(d->character))
	  load_room = r_dead_start_room;
	else
	  load_room = GET_HOME(d->character)->start;
      }

      send_to_char(WELC_MESSG, d->character);

      /* Insert it on top of character list and set INGAME */
      LIST_APPEND(character_list, d->character, l_global);
      SET_BIT(PLR_FLAGS(d->character), PLR_INGAME);

      /* Character must be inroom before Crash_load() */
      char_to_room(d->character, load_room);
      act("$n entrou no jogo.", TRUE, d->character, 0, 0, TO_ROOM);

      /* Report special states */
      if (PLR_FLAGGED(d->character, PLR_DEAD | PLR_JAILED | PLR_FROZEN))
	log(logNrm, MAX(LVL_IMMORT, GET_INVIS_LEV(d->character)),
	    "%s entering game,%s%s%s!",
	    GET_PC_NAME(d->character),
	    PLR_FLAGGED(d->character, PLR_DEAD) ? " DEAD" : "",
	    PLR_FLAGGED(d->character, PLR_JAILED) ? " JAILED" : "",
	    PLR_FLAGGED(d->character, PLR_FROZEN) ? " FROZEN" : "");

      STATE(d) = CON_PLAYING;
      if (GET_LEVEL(d->character) == 0) {
	load_result = Crash_delete_file(GET_NAME(d->character));
	do_start(d->character);
	do_newbie_equip(d->character, FALSE);
	send_to_char(START_MESSG, d->character);
      } else {
	load_result = Crash_load(d->character);
      }

#ifdef PLUGIN_SUPPORT
      {
	Plugin *plg;

	SLIST_FOR(loaded_plugins, plg)
	  if (plg->on_player_enter)
	    plg->on_player_enter(d->character);
      }
#endif

      PLAYER(d->character)->time.access = time(NULL);
      save_char(d->character);

      update_pos(d->character);
      look_at_room(d->character, 0);

      /*
       * Check for mail.
       */
      {
	Mailer *mlr;
	int n1 = 0, n2 = 0;

	if ((mlr = load_mailer_ch(d->character))) {
	  n1 = count_mail_messages(mlr, 0);
	  n2 = count_mail_messages(mlr, mUnread);
	  unload_mailer(mlr);
	}

	if (n2)
	  ch_printf(d->character, "\r\n&WVocê tem %d %s esperando.&n\r\n\r\n",
		    n2, n2 != 1 ? "novas cartas" : "nova carta");
	else if (n1)
	  ch_printf(d->character, "Você tem %d %s.\r\n",
		    n1, n1 != 1 ? "cartas guardadas" : "carta guardada");
      }

      if (load_result == 2)	/* rented items lost */
        send_to_char("\r\n\aVocê não pode pagar seu aluguel!\r\n"
          "Suas posses foram doadas para o Exército da Salvação!\r\n",
		     d->character);
      d->has_prompt = 0;
      break;

    case '2':
      page_string(d, txtRecall("BACKGROUND"), 0);
      STATE(d) = CON_PAUSE;
      break;

    case '3':
      if (PLR_FLAGGED(d->character, PLR_FROZEN)) {
        SEND_TO_Q("Você tenta, mas o gelo te impede.\r\n", d);
	STATE(d) = CON_CLOSE;
	return;
      }
      CLS(d);
      desc_title(d, "Ajuste de descrição");

      {
	Editor *ed;

	SEND_TO_Q("Digite agora o texto que outros devem ler quando olharem para você.\r\n", d);

	ed = create_editor(&GET_DESCR(d->character), 1024);
	set_editor_cb(ed, exdesc_editor_cb, NULL);
	editor_start(d, ed);
      }

      STATE(d) = CON_EXDESC;
      break;

    case '4':
      if (PLR_FLAGGED(d->character, PLR_FROZEN)) {
        SEND_TO_Q("Você tenta, mas o gelo te impede.\r\n", d);
	STATE(d) = CON_CLOSE;
	return;
      }
      CLS(d);
      desc_title(d, "Mudança de e-mail");
      if (EMAIL(d->character)) {
	sprintf(buf, "Seu atual e-mail em nosso cadastro é: %s\r\n",
		EMAIL(d->character));
	SEND_TO_Q(buf, d);
      } else
	SEND_TO_Q("Você não possui e-mail registrado em nosso cadastro.\r\n", d);

      SEND_TO_Q("\r\nSe não desejar mudar o e-mail, simplesmente pressione ENTER.\r\n", d);

      if (EMAIL(d->character))
	SEND_TO_Q("Se desejar apagar o e-mail de nosso cadastro, digite um \"!\"\r\n"
		  "(ponto-de-exclamação).\r\n", d);
      STATE(d) = CON_CHEMAIL;
      break;

    case '5':
      CLS(d);
      desc_title(d, "Mudança de senha");
      echo_off(d);
      STATE(d) = CON_CHPWD_GETOLD;
      break;

    case '9':
      if (PLR_FLAGGED(d->character, PLR_NODELETE)) {
	desc_menu(d, "Este personagem não pode ser apagado.");
	return;
      }
      CLS(d);
      desc_title(d, "Exclusão de personagem");
      echo_off(d);
      STATE(d) = CON_DELCNF1;
      break;

    case 'R':
    case 'r':
      if (!can_rebegin(d->character))
	goto invalid_option;

      if (PLR_FLAGGED(d->character, PLR_KILLER | PLR_THIEF | PLR_FROZEN | PLR_JAILED)) {
	desc_menu(d, "Você não pode renascer agora!");
	return;
      }

      {
	vmString str;
	int i, j, count;
	Character *ch = d->character;

	CLS(d);
	desc_title(d, "Renascer");
	vmStrInit(&str);
	vmStrCat(&str, txtRecall("REBEGIN"));
	vmStrCat(&str, "\n   Habilidades e/ou magias disponíveis:\r\n");
	for (count = 0, i = 1; i <= MAX_SKILLS; i++) {
	  j = spell_sort_info[i];
	  if (GET_LEVEL(ch) < spell_info[j].min_level[(int) GET_CLASS(ch)])
	    continue;
	  if (spell_info[j].min_level[(int) GET_CLASS(ch)] >= LVL_IMMORT)
	    continue;
	  if (SKL_FLAGGED(ch, j, SKL_RETAIN))
	    continue;
	  sprintf(buf, "%-18s", spell_info[j].name);
	  vmStrCat(&str, buf);
	  if (!(++count % 4))
	    vmStrCat(&str, "\r\n");
	  else
	    vmStrCat(&str, "  ");
	}
	if (count % 4)
	  vmStrCat(&str, "\r\n");
	vmStrCat(&str, "\n");
	new_page_string(d, vmStrGet(&str), ps_dynamic, NULL);
	STATE(d) = CON_RB_SKILL;
      }
      break;

    case 'E':
    case 'e':
      if (!can_elevate(d->character))
	goto invalid_option;

      if (PLR_FLAGGED(d->character, PLR_KILLER | PLR_THIEF | PLR_FROZEN | PLR_JAILED)) {
	desc_menu(d, "Você não pode se elevar agora!");
	return;
      }

      CLS(d);
      desc_title(d, "Elevação");
      STATE(d) = CON_IMM_CONF;
      break;

    default:
    invalid_option:
      desc_menu(d, "Opção inválida!");
      break;
    }

    break;

  case CON_CHPWD_GETOLD:
    SEND_TO_Q("\r\n", d);
    if (!check_passwd(d->character, arg)) {
      echo_on(d);
      desc_menu(d, "Senha incorreta.");
    } else {
      STATE(d) = CON_CHPWD_GETNEW;
    }
    return;

  case CON_DELCNF1:
    SEND_TO_Q("\r\n", d);

    if (!check_passwd(d->character, arg)) {
      desc_menu(d, "Seu personagem NÃO foi apagado: senha incorreta.");
    } else {
      SEND_TO_Q("\r\nVOCÊ ESTÁ PRESTES A APAGAR PERMANENTEMENTE SEU PERSONAGEM.\r\n"
                "VOCÊ TEM CERTEZA ABSOLUTA?\r\n\r\n", d);
      STATE(d) = CON_DELCNF2;
    }
    echo_on(d);
    break;

  case CON_DELCNF2:
    if (!strcmp(arg, "sim") || !strcmp(arg, "SIM")) {
      if (PLR_FLAGGED(d->character, PLR_FROZEN)) {
        SEND_TO_Q("Você tenta se matar, mas o gelo te impede.\r\n", d);
        SEND_TO_Q("Seu personagem não foi apagado.\r\n\r\n", d);
	STATE(d) = CON_CLOSE;
	return;
      }

      if (GET_LEVEL(d->character) < LVL_GRGOD)
	SET_BIT(PLR_FLAGS(d->character), PLR_DELETED);

      clear_char_clan(d->character);
      save_char(d->character);
      delete_aliases(d->character);
      Crash_delete_file(GET_PC_NAME(d->character));

      sprintf(buf, "Personagem '%s' apagado!\r\n"
		   "Até mais.\r\n", GET_PC_NAME(d->character));
      SEND_TO_Q(buf, d);
      log(logNrm | logFile, MAX(LVL_DEMIGOD, GET_INVIS_LEV(d->character)),
	  "%s (lev %d) has self-deleted.",
	  GET_PC_NAME(d->character), GET_LEVEL(d->character));
      STATE(d) = CON_CLOSE;
      return;
    } else {
      desc_menu(d, "Seu personagem não foi apagado.");
    }
    break;

  case CON_RB_SKILL:
    {
      int i, skill;
      Character *ch = d->character;

      if (!*arg) {
	d_printf(d, "Escolha uma habilidade ou magia válida.\r\n\n");
	return;
      }

      skill = find_skill_num(arg);

      if (skill < 1 || skill > MAX_SKILLS) {
	d_printf(d, "Habilidade ou magia inexistente.\r\n\n");
	return;
      }
      if (GET_LEVEL(ch) < spell_info[skill].min_level[(int) GET_CLASS(ch)]
	  || spell_info[skill].min_level[(int) GET_CLASS(ch)] >= LVL_IMMORT) {
	d_printf(d, "Essa habilidade não pode ser retida.\r\n\n");
	return;
      }
      if (SKL_FLAGGED(ch, skill, SKL_RETAIN)) {
	d_printf(d, "Essa habilidade já foi retida.\r\n\n");
	return;
      }

      SET_BIT(SKL_FLAGS(ch, skill), SKL_RETAIN);

      d_printf(d, "\n   Classes disponíveis:\r\n");
      for (i = 0; i < NUM_CLASSES; i++)
	if (!IS_SET(GET_WAS_CLASS(ch), (1 << i)))
	  break;

      if (i >= NUM_CLASSES)
	for (i = 0; i < NUM_CLASSES; i++)
	  d_printf(d, "   <%c> %s\r\n", *pc_class_types[i], pc_class_types[i]);
      else
	for (i = 0; i < NUM_CLASSES; i++)
	  if (!IS_SET(GET_WAS_CLASS(ch), (1 << i)))
	    d_printf(d, "   <%c> %s\r\n", *pc_class_types[i], pc_class_types[i]);

      d_printf(d, "\n");
      STATE(d) = CON_RB_NEW_CLASS;
    }
    break;

  case CON_RB_NEW_CLASS:
    {
      int class = parse_class(*arg);
      int i, free_class = TRUE;

      if (class == CLASS_UNDEFINED) {
	d_printf(d, "Classe inválida.\r\n\n");
	return;
      }

      for (i = 0; i < NUM_CLASSES; i++)
	if (!IS_SET(GET_WAS_CLASS(d->character), (1 << i)))
	  free_class = FALSE;

      if (!free_class && IS_SET(GET_WAS_CLASS(d->character), (1 << class))) {
	d_printf(d, "Você já pertenceu a esta classe.\r\n");
	d_printf(d, "Selecione outra.\r\n\n");
	return;
      }

      GET_CLASS(d->character) = class;
      rebegin(d->character);
      reroll_abils(d, true);
      STATE(d) = CON_RB_REROLL;
    }
    break;

  case CON_IMM_CONF:
    if (UPPER(*arg) == 'S') {
      elevate(d->character);
      desc_menu(d, "Você se elevou!");
    }
    else if (UPPER(*arg) == 'N')
      desc_menu(d, NULL);
    else
      d_printf(d, "Por favor, digite Sim ou Nao.\r\n");

    break;

  case CON_TERMINATE:
    STATE(d) = CON_CLOSE;
    break;

  /*
   * It's possible, if enough pulses are missed, to kick someone off
   * while they are at the password prompt. We'll just defer to let
   * the game_loop() axe them.
   */
  case CON_CLOSE:
  case CON_DISCONNECT:
  case CON_REJECT:
  case CON_DETANSI:
  case CON_NSLOOKUP:
  case CON_IDENTLOOKUP:
  case CON_EMAIL_NSLK:
    break;		// Simply ignore

  default:
    slog("SYSERR: Nanny: illegal state of con'ness (%d) for '%s'; closing connection",
	STATE(d), d->character ? GET_PC_NAME(d->character) : "<unknown>");
    STATE(d) = CON_DISCONNECT; /* Safest to do. */
    break;
  }
}


static int exdesc_editor_cb(Descriptor *d, int func, void *data) {
  if (func == EDITOR_SAVE) {
    etext_save_char(d->character);
    desc_menu(d, "Descrição alterada!");
  } else {
    desc_menu(d, "Sua descrição não foi alterada.");
  }
  return (0);
}
