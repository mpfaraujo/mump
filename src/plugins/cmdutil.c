/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmdutil.c
 *  Usage: (PLUGIN) Command table handling commands
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "player.h"
#include "interpreter.h"
#include "handler.h"

PLUGIN_HANDLE("cmdutil");
PLUGIN_NAME("Utilitários para manutenção de comandos");

const char *cmd_priority_type[] = {
  "unknown",
  "MOVE",
  "BASI",
  "ALFA",
  "BETA",
  "INFO",
  "SKIL",
  "SOCI",
  "LOWP",
  NULL
};

show_command_func show_command;
show_command_func show_cmdparity;
show_command_func show_cmdabbrev;

int plugin_load(void) {
  register_show_command("command", LVL_DEMIGOD, show_command);
  register_show_command("cmdparity", LVL_DEMIGOD, show_cmdparity);
  register_show_command("cmdabbrev", LVL_DEMIGOD, show_cmdabbrev);
  return (0);
}

int plugin_unload(void) {
  unregister_show_command(show_command);
  unregister_show_command(show_cmdparity);
  unregister_show_command(show_cmdabbrev);
  return (0);
}

vmReturn show_command(SHOWPRT) {
  const char *usage =
    "Uso: show command { en | pt } <comando>\r\n";

  CommandTable *tbl;
  int i, j;

  argument = any_one_arg(argument, arg);

  if (!*arg) {
    if (ch)
      ch_print(ch, usage);
    return (vmError);
  }

  if (isname(arg, "en")) {
    tbl = &command_table_en;
  } else if (isname(arg, "pt")) {
    tbl = &command_table_pt;
  } else {
    if (ch)
      ch_print(ch, usage);
    return (vmError);
  }

  any_one_arg(argument, arg);

  if (!*arg) {
    if (ch)
      ch_print(ch, usage);
    return (vmError);
  }

  for (i = 0; i < tbl->num_cmds; i++)
    if (!strcmp(arg, tbl->table[i].name))
      if (!ch || GET_LEVEL(ch) >= tbl->table[i].cmd->level)
	break;

  if (i >= tbl->num_cmds) {
    if (ch)
      ch_printf(ch, "Comando não encontrado.\r\n");
    return (vmSkip);
  }

  strcpy(buf, "&WComando.:&g");
  for (j = 0; j < tbl->num_cmds; j++)
    if (i == j || tbl->table[j].cmd == tbl->table[i].cmd)
      sprintf(END_OF(buf), " %s(%s)",
	      tbl->table[j].name, cmd_priority_type[(int) tbl->table[j].prior]);
  strcat(buf, "&n\r\n");
  vmStrCat(str, buf);

  sprintf(buf, "Nivel...: %3d\r\n", tbl->table[i].cmd->level);
  vmStrCat(str, buf);

  sprintf(buf, "Posiçao.: %s\r\n", pos_types[(int) tbl->table[i].cmd->position]);
  vmStrCat(str, buf);

  sprintf(buf, "Função..: %p\r\n", tbl->table[i].cmd->func);
  vmStrCat(str, buf);

  return (vmOK);
}

vmReturn show_cmdparity(SHOWPRT) {
  const char *usage =
    "Uso: show cmdparity { commands | socials | wizhelp } { en | pt } [sort]\r\n";

  CommandTable *tbl, *opposite;
  int i, j, cmdn, found;

  enum { SH_CMDS, SH_SOCS, SH_WIZS } sh;
  bool sort = false;

  argument = any_one_arg(argument, arg);

  if (!*arg) {
    if (ch)
      ch_print(ch, usage);
    return (vmError);
  }

  if (isname(arg, "commands"))
    sh = SH_CMDS;
  else if (isname(arg, "socials"))
    sh = SH_SOCS;
  else if (isname(arg, "wizhelp"))
    sh = SH_WIZS;
  else {
    if (ch)
      ch_print(ch, usage);
    return (vmError);
  }

  argument = any_one_arg(argument, arg);

  if (!*arg) {
    if (ch)
      ch_print(ch, usage);
    return (vmError);
  }

  if (isname(arg, "en")) {
    tbl = &command_table_en;
    opposite = &command_table_pt;
  } else if (isname(arg, "pt")) {
    tbl = &command_table_pt;
    opposite = &command_table_en;
  } else {
    if (ch)
      ch_print(ch, usage);
    return (vmError);
  }

  argument = any_one_arg(argument, arg);

  if (*arg && isname(arg, "sort")) {
    sort = true;
    sort_command_table(tbl);
  }

  for (i = 0; i < tbl->num_cmds; i++) {
    cmdn = sort ? tbl->sort[i] : i;
    if (ch && GET_LEVEL(ch) < tbl->table[cmdn].cmd->level)
      continue;
    if ((sh == SH_WIZS) != tbl->table[cmdn].cmd->level >= LVL_IMMORT)
      continue;
    if ((sh != SH_WIZS) && (sh == SH_SOCS) != (tbl->table[cmdn].prior == CP_SOCI))
      continue;

    sprintf(buf, "%-15s ::", tbl->table[cmdn].name);

    found = 0;
    for (j = 0; j < opposite->num_cmds; j++)
      if (opposite->table[j].cmd == tbl->table[cmdn].cmd) {
	sprintf(END_OF(buf), " %s", opposite->table[j].name);
	found++;
      }

    if (!found)
      strcat(buf, "&R(nenhum)&n\r\n");
    else
      strcat(buf, "\r\n");

    vmStrCat(str, buf);
  }

  return (vmOK);
}

vmReturn show_cmdabbrev(SHOWPRT) {
  const char *usage =
    "Uso: show cmdabbrev { en | pt } <comando>\r\n";

  CommandTable *tbl;
  int i, length, found = 0;

  argument = any_one_arg(argument, arg);

  if (!*arg) {
    if (ch)
      ch_print(ch, usage);
    return (vmError);
  }

  if (isname(arg, "en")) {
    tbl = &command_table_en;
  } else if (isname(arg, "pt")) {
    tbl = &command_table_pt;
  } else {
    if (ch)
      ch_print(ch, usage);
    return (vmError);
  }

  any_one_arg(argument, arg);

  if (!*arg) {
    if (ch)
      ch_print(ch, usage);
    return (vmError);
  }

  found = 0;
  for (i = 0; i < tbl->num_cmds; i++)
    if (!strcmp(arg, tbl->table[i].name))
      if (!ch || GET_LEVEL(ch) >= tbl->table[i].cmd->level) {
	sprintf(buf, "&WExato:&n %s\r\n", tbl->table[i].name);
	vmStrCat(str, buf);
	found++;
      }

  length = strlen(arg);
  for (i = 0; i < tbl->num_cmds; i++)
    if (!strncmp(arg, tbl->table[i].name, length))
      if (!ch || GET_LEVEL(ch) >= tbl->table[i].cmd->level) {
	if (!found)
	  sprintf(buf, "&WAbrev:&n %s\r\n", tbl->table[i].name);
	else
	  sprintf(buf, "%6c %s\r\n", ' ', tbl->table[i].name);
	vmStrCat(str, buf);
	found++;
      }

  if (!found)
    vmStrCat(str, "Nenhum comando encontrado.\r\n");

  return (vmOK);
}
