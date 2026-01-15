/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: cmd.social.c
 *  Usage: Functions to handle socials
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"
#include "character.h"

#include "interpreter.h"
#include "handler.h"
#include "db.h"
#include "spells.h"


/* Command definitions ______________________________________________________ */
game_command_func do_action;
game_command_func do_insult;

Command cmd_insult	= { 0, POS_RESTING, do_insult };

/* Type definitions _________________________________________________________ */
typedef LIST_HEADER(Social)	lh_Social_t;


/* Structures _______________________________________________________________ */
struct Social {
  SLIST_LINK(Social);

  char *name;
  char *name_pt;

  int hide;
  level_t level;
  pos_t char_pos;
  pos_t vict_pos;

  char *char_noarg;	/* No argument was supplied			 */
  char *room_noarg;

  char *char_found;	/* An argument was there, and a victim was found */
  char *room_found;	/* If NULL, read no further, ignore args	 */
  char *vict_found;

  char *not_found;	/* No victim was found				 */

  char *char_self;	/* The victim turned out to be the character	 */
  char *room_self;

  Command *cmd;
};


/* Local global variables ___________________________________________________ */
lh_Social_t socials = LIST_CONSTR;


/* Local function prototypes ________________________________________________ */
Social *create_social(char *);
void destroy_social(Social *);
vmReturn load_socials(void);
vmReturn unload_socials(void);


/* Functions ________________________________________________________________ */
Social *create_social(char *name) {
  Social *soc;

  if (!name || !*name)
    return (NULL);

  CREATE(soc, Social, 1);
  INIT_SLIST_LINK(soc);

  soc->name = name;
  soc->name_pt = name;
  soc->level = 0;
  soc->char_pos = POS_RESTING;
  soc->vict_pos = POS_DEAD;
  SLIST_APPEND(socials, soc);

  return (soc);
};

void destroy_social(Social *soc) {
  if (!soc)
    return;

  SLIST_REMOVE(socials, soc);

  if (soc->cmd) {
    unregister_command(&command_table_en, soc->cmd);
    unregister_command(&command_table_pt, soc->cmd);
    free(soc->cmd);
  }

  if (soc->name_pt && soc->name_pt != soc->name)
    free(soc->name_pt);
  if (soc->name)
    free(soc->name);
  if (soc->char_noarg)
    free(soc->char_noarg);
  if (soc->room_noarg)
    free(soc->room_noarg);
  if (soc->char_found)
    free(soc->char_found);
  if (soc->room_found)
    free(soc->room_found);
  if (soc->vict_found)
    free(soc->vict_found);
  if (soc->char_self)
    free(soc->char_self);
  if (soc->room_self)
    free(soc->room_self);

  free(soc);
}

vmReturn load_socials(void) {
  bxParser *bx;
  bxBlock *root, *blk;
  bxEntry *ent1, *ent2;
  Social *soc;
  char *s1;
  int i1;

  bx = bx_init_parser();
  bx_set_error_function(bx, bxlog);
  i1 = bx_parse_file(bx, FILE_SOCIALS);

  if (i1 != BX_OK) {
    log(logError, 0, "Unable to read socials due to bxRead() errors.");
    bx_destroy_parser(bx);
    return (vmError);
  }

  i1 = unload_socials();

  if (!SUCCESS(i1)) {
    bx_destroy_parser(bx);
    return (i1);
  }

  root = bx_get_root_block(bx);

  for (ent1 = bx_get_entry(root, "social", NULL); ent1;
       ent1 = bx_get_entry(root, "social", ent1)) {
    s1 = NULL;
    if (bx_parse_entry(ent1, "sb*", &s1, &blk) != 2) {
      if (s1)
	free(s1);
      log(logError, 0, "%s:%d: Invalid 'social' entry.",
	  bx_entry_filename(bx, ent1, 0), bx_entry_fileline(bx, ent1));
      continue;
    }

    if (!(soc = create_social(s1)))
      goto err_create;

    if ((ent2 = bx_get_entry(blk, "name-pt", NULL)))
      bx_parse_entry(ent2, "s", &soc->name_pt);

    if (!soc->name_pt)
      soc->name_pt = soc->name;

    if ((ent2 = bx_get_entry(blk, "hide-invis", NULL)))
      soc->hide = true;

    if ((ent2 = bx_get_entry(blk, "level", NULL)))
      if (bx_parse_entry(ent2, "i", &i1))
	soc->level = i1;

    if ((ent2 = bx_get_entry(blk, "char-pos", NULL)))
      if (bx_parse_entry(ent2, "c*", &s1))
	if ((i1 = search_block(s1, pos_types, true)) >= 0)
	  soc->char_pos = i1;

    if ((ent2 = bx_get_entry(blk, "vict-pos", NULL)))
      if (bx_parse_entry(ent2, "c*", &s1))
	if ((i1 = search_block(s1, pos_types, true)) >= 0)
	  soc->vict_pos = i1;

    if ((ent2 = bx_get_entry(blk, "char-noarg", NULL)) &&
	bx_parse_entry(ent2, "s", &s1) == 1)
      soc->char_noarg = s1;
    else
      log(logError, 0, "Social '%s' doesn't have the mandatory char-noarg field.",
	  soc->name);

    if ((ent2 = bx_get_entry(blk, "room-noarg", NULL)))
      if (bx_parse_entry(ent2, "s", &s1) == 1)
	soc->room_noarg = s1;

    if ((ent2 = bx_get_entry(blk, "char-found", NULL)))
      if (bx_parse_entry(ent2, "s", &s1) == 1)
	soc->char_found = s1;

    if (!soc->char_found)
      goto register_social;

    if ((ent2 = bx_get_entry(blk, "room-found", NULL)))
      if (bx_parse_entry(ent2, "s", &s1) == 1)
	soc->room_found = s1;

    if ((ent2 = bx_get_entry(blk, "vict-found", NULL)))
      if (bx_parse_entry(ent2, "s", &s1) == 1)
	soc->vict_found = s1;

    if ((ent2 = bx_get_entry(blk, "not-found", NULL)))
      if (bx_parse_entry(ent2, "s", &s1) == 1)
	soc->not_found = s1;

    if ((ent2 = bx_get_entry(blk, "char-self", NULL)))
      if (bx_parse_entry(ent2, "s", &s1) == 1)
	soc->char_self = s1;

    if (!soc->char_self)
      goto register_social;

    if ((ent2 = bx_get_entry(blk, "room-self", NULL)))
      if (bx_parse_entry(ent2, "s", &s1) == 1)
	soc->room_self = s1;

register_social:
    /*
     * When loading socials, all needed commands are created on-the-fly.
     */
    CREATE(soc->cmd, Command, 1);
    soc->cmd->level = soc->level;
    soc->cmd->position = soc->char_pos;
    soc->cmd->func = do_action;
    register_command(&command_table_en, CP_SOCI, soc->name, soc->cmd);
    register_command(&command_table_pt, CP_SOCI, soc->name_pt, soc->cmd);
    continue;

err_create:
    log(logError, 0, "%s:%d: Couldn't create social.",
	bx_entry_filename(bx, ent1, 0), bx_entry_fileline(bx, ent1));
    continue;
  }

  bx_destroy_parser(bx);
  bx_destroy_block(root);

  /*
   * Special socials
   */
  register_command(&command_table_en, CP_SOCI, "insult", &cmd_insult);
  register_command(&command_table_pt, CP_SOCI, "insultar", &cmd_insult);
  return (vmOK);
}

vmReturn unload_socials(void) {
  Social *soc;

  while ((soc = LIST_HEAD(socials)))
    destroy_social(soc);

  /*
   * Special socials
   */
  unregister_command(&command_table_en, &cmd_insult);
  unregister_command(&command_table_pt, &cmd_insult);
  return (vmOK);
}


Social *find_social(const char *name) {
  Social *soc;

  SLIST_FOR(socials, soc)
    if (!strcasecmp(name, soc->name))
      return (soc);

  return (NULL);
}


void execute_social(Social *soc, Character *ch, Character *vict) {
  if (!soc || !ch)
    return;

  if (!vict) {
    act(soc->char_noarg, FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
    if (soc->room_noarg)
      act(soc->room_noarg, soc->hide, ch, NULL, NULL, IS_DEAD(ch) ? TO_DEAD : TO_ROOM);
    return;
  }

  if (vict == ch) {
    act(soc->char_self, FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
    if (soc->room_self)
      act(soc->room_self, soc->hide, ch, NULL, NULL, IS_DEAD(ch) ? TO_DEAD : TO_ROOM);
    return;
  }

  if (GET_POS(vict) < soc->vict_pos) {
    act("$N não está na melhor posição para isso.", FALSE, ch, NULL, vict, TO_CHAR | TO_SLEEP);
    return;
  }

  if (IS_DEAD(ch)) {
    if (!IS_DEAD(vict)) {
      act("Não parece que estará apto a ver isso...", 0, ch, 0, vict, TO_CHAR | TO_SLEEP);
      return;
    }
    act(soc->char_found, FALSE, ch, NULL, vict, TO_CHAR | TO_SLEEP);
    act(soc->room_found, soc->hide, ch, NULL, vict, TO_DEAD);
    act(soc->vict_found, soc->hide, ch, NULL, vict, TO_VICT);
  } else {
    act(soc->char_found, FALSE, ch, NULL, vict, TO_CHAR | TO_SLEEP);
    act(soc->room_found, soc->hide, ch, NULL, vict, TO_NOTVICT);
    act(soc->vict_found, soc->hide, ch, NULL, vict, TO_VICT);
  }
}


ACMD(do_action)
{
  Social *soc;
  Character *vict = NULL;

  SLIST_FOR(socials, soc)
    if (cmd == soc->cmd)
      break;

  if (!soc) {
    ch_printf(ch, "Esta ação não é suportada.\r\n");
    return;
  }

  if (soc->char_found) {
    one_argument(argument, arg);

    if (*arg && !(vict = get_char_vis(ch, arg, NULL, FIND_CHAR_ROOM))) {
      if (soc->not_found)
	act(soc->not_found, FALSE, ch, NULL, NULL, TO_CHAR | TO_SLEEP);
      else
	ch_print(ch, NOPERSON);
      return;
    }
  }

  execute_social(soc, ch, vict);
}


ACMD(do_insult)
{
  Character *victim;

  one_argument(argument, arg);

  if (*arg) {
    if (!(victim = get_char_vis(ch, arg, NULL, FIND_CHAR_ROOM)))
      send_to_char("Esta pessoa não pode lhe ouvir!\r\n", ch);
    else {
      if (victim != ch) {
	sprintf(buf, "Você insulta %s.\r\n", GET_NAME(victim));
	send_to_char(buf, ch);

	switch (number(0, 2)) {
	  case 0:
	    if (GET_SEX(ch) == SEX_MALE) {
	      if (GET_SEX(victim) == SEX_MALE)
		act("$n diz que você luta como uma mulher!", FALSE, ch, 0, victim, TO_VICT);
	      else
		act("$n diz que mulheres não lutam.", FALSE, ch, 0, victim, TO_VICT);
	    } else {		/* Ch == Woman */
	      if (GET_SEX(victim) == SEX_MALE)
		act("$n acusa você de ter o menor... (cérebro?)",
		    FALSE, ch, 0, victim, TO_VICT);
	      else
		act("$n diz a você que você perdeu um concurso de beleza para um troll.",
		    FALSE, ch, 0, victim, TO_VICT);
	    }
	    break;
	  case 1:
	    act("$n insulta sua mãe!", FALSE, ch, 0, victim, TO_VICT);
	    break;
	  default:
	    act("$n diz que você é fracassad$R!", FALSE, ch, 0, victim, TO_VICT);
	    break;
	}			/* end switch */

	act("$n insulta $N.", TRUE, ch, 0, victim, TO_NOTVICT);
      } else {			/* ch == victim */
	ch_printf(ch, "Você se sente insultado.\r\n");
      }
    }
  } else
    ch_printf(ch, "Estou certo de que você não deseja insultar *todo mundo*...\r\n");
}
