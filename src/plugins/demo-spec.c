/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: demo-spec.c
 *  Usage: (PLUGIN) Demo plugin of a special procedure
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "interpreter.h"
#include "special.h"

PLUGIN_HANDLE("demo-spec");
PLUGIN_NAME("Demo plugin of a special procedure");

extern Command cmd_say;
SPECIAL(demospec);

int plugin_load(void) {
  register_special("new-puff", spMobile | spPulseDrv, demospec);
  assign_mob_special(1, "new-puff");		/* a new mad Puff */
  return (0);
}

int plugin_unload(void) {
  assign_mob_special(1, "puff");		/* back to old-fashioned Puff */
  unregister_special("new-puff");
  return (0);
}

SPECIAL(demospec) {
  switch (number(0, 12)) {
    case 0:
      CALL_COMMAND(ch, cmd_say, "Aí cara! Tudo em cima?");
      return (1);
    case 1:
      CALL_COMMAND(ch, cmd_say, "Pô, mó legal!");
      return (1);
    case 2:
      CALL_COMMAND(ch, cmd_say, "É nóis na fita!");
      return (1);
    case 3:
      CALL_COMMAND(ch, cmd_say, "Xik nu úrtimo!");
      return (1);
    default:
      return (0);
  }

  return (0);
}
