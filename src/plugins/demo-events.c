/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: demo-spec.c
 *  Usage: (PLUGIN) Demo plugin of event handling
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "constants.h"
#include "channels.h"
#include "room.h"
#include "clan.h"

PLUGIN_HANDLE("demo-events");
PLUGIN_NAME("Demo plugin of event handling");

int plugin_load(void) {
  return (0);
}

int plugin_unload(void) {
  return (0);
}

int on_player_command(Character *ch, Command *cmd, const char *cmdname, char *line) {
  pl_log(logFile, 0, "%s: on_player_command((Char) %s, \"%s%s\")",
	 plugin_handle, GET_NAME(ch), cmdname, line);
  return (0);
}

int on_player_speech(Character *ch, int channel, void *target, char *text) {
  char targtext[MAX_INPUT_LENGTH];

  switch (channel) {
    case CHANNEL_SAY:
    case CHANNEL_EMOTE:
      sprintf(targtext, "(Room) %d, ", ((Room *) target)->vnum);
      break;
    case CHANNEL_TELL:
    case CHANNEL_WHISPER:
    case CHANNEL_ASK:
      sprintf(targtext, "(Char) %s, ", GET_NAME(target));
      break;
    case CHANNEL_CLAN:
      sprintf(targtext, "(Clan) %d %s, ", ((Clan *) target)->number, ((Clan *) target)->name);
      break;
    case CHANNEL_WIZNET:
      sprintf(targtext, "%d, ", (int) *((level_t *) target));
      break;
    default:
      if (target)
	sprintf(targtext, "%p, ", target);
      else
	targtext[0] = '\0';
      break;
  }

  pl_log(logFile, 0, "%s: on_player_speech((Char) %s, %s, %s\"%s\")",
	 plugin_handle, GET_NAME(ch), channel_types[channel], targtext, text);
  return (0);
}

int on_player_login(Character *ch) {
  pl_log(logFile, 0, "%s: on_player_login(%s)", plugin_handle, GET_NAME(ch));

  if (!strcasecmp(GET_NAME(ch), "Badguy")) {
    pl_log(logFile, 0, "%s: Rejecting connection of %s.", plugin_handle, GET_NAME(ch));
    d_printf(DESC(ch), "Nah... Você não pode se conectar!\r\n");
    return (1);
  }

  return (0);
}

void on_player_enter(Character *ch) {
  pl_log(logFile, 0, "%s: on_player_enter(%s)", plugin_handle, GET_NAME(ch));
}

void on_player_quit(Character *ch) {
  pl_log(logFile, 0, "%s: on_player_quit(%s)", plugin_handle, GET_NAME(ch));
}

void on_player_logout(Character *ch) {
  pl_log(logFile, 0, "%s: on_player_logout(%s)", plugin_handle, GET_NAME(ch));
}

void on_pc_death(Character *ch) {
  pl_log(logFile, 0, "%s: on_pc_death(%s)", plugin_handle, GET_NAME(ch));
}

void on_npc_death(Character *ch) {
  pl_log(logFile, 0, "%s: on_npc_death(%s)", plugin_handle, GET_NAME(ch));
}
