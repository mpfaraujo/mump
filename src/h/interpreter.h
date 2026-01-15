/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: interpreter.h
 *  Usage: header file: public procs, macro defs, subcommand defines
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef INTERPRETER_H
#define INTERPRETER_H

/* Type definitions _________________________________________________________ */
typedef struct CommandTable	CommandTable;
typedef struct CommandEntry	CommandEntry;


/* Enums ____________________________________________________________________ */
/*
 * Command priorities, determines what commands are executed according with
 * their abbreviations.
 *
 * CP_MOVE:
 *	Movement commands, such as "n", "w", etc.
 *
 * CP_BASIC:
 *	Basic games commands, such as "look", "tell", "reply", "get", "put",
 *	"drop", "junk", "cast", "flee", "help", "inventory" and "kill".
 *
 * CP_ALFA:
 *	Mostly used commands, such as "who", "where", "assist", "goto", "clan",
 *	"read", and all channel commands.
 *
 * CP_BETA:
 *	Commands less used than CP_ALFA ones: "wizlist", "news", "credits",
 *	"quest", "clear", "channel",
 *
 * CP_SKILL:
 *	Skills.
 *
 * CP_LOWP:
 *	Destructive commands, very low priority. E.g.: "shutdown", "quit",
 *	"confirm".
 */
typedef enum {
  CP_MOVE	= 1,
  CP_BASI,
  CP_ALFA,
  CP_BETA,
  CP_INFO,
  CP_SKIL,
  CP_SOCI,
  CP_LOWP,
} cmd_priority_t;

/* Drop command types */
enum {
  SCMD_DROP,
  SCMD_JUNK,
  SCMD_DONATE,
  SCMD_FAKEDON
};

/* Door command types */
enum {
  SCMD_OPEN,
  SCMD_CLOSE,
  SCMD_UNLOCK,
  SCMD_LOCK,
  SCMD_PICK
};


/* Structures _______________________________________________________________ */
struct Command {
  level_t level;
  pos_t position;
  game_command_func *func;
};

struct CommandEntry {
  const char *name;		/* Command name				 */
  cmd_priority_t prior:8;	/* Priority (when abbrev)		 */
  unsigned dyna:1;		/* Name dynamically allocated		 */
  Command *cmd;
};

struct CommandTable {
  CommandEntry *table;
  int num_cmds;
  int num_alloc;
  int *sort;
  unsigned sorted:1;
};


/* Macros ___________________________________________________________________ */
#define CALL_COMMAND(ch, cmd, args) \
  (cmd).func((ch), &(cmd), NULL, args)

#define CALL_COMMAND_F(ch, cmd, name, args) \
  (cmd).func((ch), &(cmd), (name), args)

#define GET_CMD_TABLE(ch)  (IS_PC(ch) && PRF_FLAGGED(ch, PRF_PT) ?	\
			    &command_table_pt : &command_table_en)

/* Used inside ACMD()s */
#define CONFIRM(msg, cmd_arg)						\
  if (!DESC(ch))							\
    return;								\
  if (DESC(ch)->confirm_cmd == cmd) {					\
    ch_printf(ch, "Confirmando.\r\n");					\
  } else {								\
    ch_print(ch, (msg));						\
    ch_printf(ch, "Para confirmar, digite '%s'.\r\n",			\
	      find_command_name(ch, &cmd_confirm));			\
    if (DESC(ch)->confirm_arg)						\
      free(DESC(ch)->confirm_arg);					\
    DESC(ch)->confirm_cmd = cmd;					\
    DESC(ch)->confirm_arg = strdup(cmd_arg);				\
    return;								\
  }


/* Global variables _________________________________________________________ */
#ifndef INTERPRETER_C
extern CommandTable command_table_en;
extern CommandTable command_table_pt;
extern Command cmd_confirm;
#endif


/* Function prototypes ______________________________________________________ */
vmReturn register_command(CommandTable *, cmd_priority_t, const char *, Command *);
vmReturn unregister_command(CommandTable *, Command *);
void sort_command_table(CommandTable *);
void command_interpreter(Character *, char *);
const char *find_command_name(Character *, Command *);
int _parse_name(char *, char *);
int perform_dupe_check(Descriptor *);
void desc_title(Descriptor *, const char *);
void desc_menu(Descriptor *, const char *);
void nanny(Descriptor *, char *);

Social *find_social(const char *);
void execute_social(Social *, Character *, Character *);

#endif	/* INTERPRETER_H */
