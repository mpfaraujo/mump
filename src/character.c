/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: character.c
 *  Usage: Functions for character handling
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define CHARACTER_C

#include "common.h"
#include "descriptor.h"
#include "player.h"
#include "zone.h"
#include "mobile.h"
#include "room.h"
#include "object.h"
#include "house.h"
#include "clan.h"

#include "handler.h"
#include "class.h"
#include "fight.h"
#include "db.h"
#include "constants.h"
#include "spells.h"

/* Constants ________________________________________________________________ */
/* Position types */
const char *pos_types[] = {
  "DEAD",
  "MORTALLYW",
  "INCAP",
  "STUNNED",
  "MEDITATING",
  "SLEEPING",
  "RESTING",
  "SITTING",
  "FIGHTING",
  "STANDING",
  NULL
};

/* Affected bits */
const char *affected_bits[] = {
  "BLIND",
  "INVIS",
  "DET-ALIGN",
  "DET-INVIS",
  "DET-MAGIC",
  "SENSE-LIFE",
  "WATWALK",
  "SANCT",
  "GROUP",
  "CURSE",
  "INFRA",
  "POISON",
  "PROT-EVIL",
  "PROT-GOOD",
  "SLEEP",
  "NOTRACK",
  "STONESKIN",
  "FIRESHIELD",
  "SNEAK",
  "HIDE",
  "TALKDEAD",
  "CHARM",
  "FLY",
  "BREATH",
  "PARALYSE",
  "LIGHT",
  "FIREFLIES",
  "STINGING",
  "THISTLECOAT",
  NULL
};

/* Apply types */
const char *apply_types[] = {
  "NONE",
  "STR",
  "DEX",
  "INT",
  "WIS",
  "CON",
  "CHA",
  "CLASS",
  "LEVEL",
  "AGE",
  "WEIGHT",
  "HEIGHT",
  "MANA",
  "HIT",
  "MOVE",
  "GOLD",
  "EXP",
  "AC",
  "HITROLL",
  "DAMROLL",
  "SAV-PARA",
  "SAV-ROD",
  "SAV-PETRI",
  "SAV-BREATH",
  "SAV-SPELL",
  NULL
};


/* External function prototypes _____________________________________________ */
int find_eq_pos(Character *, Object *, char *);
int ok_damage_shopkeeper(Character *, Character *);
void unseize(Character *);


/* Local global variables ___________________________________________________ */
lh_Character_t character_list		/* Global character list	 */
	= LIST_CONSTR;


/* Local variables __________________________________________________________ */
static char chbuf[MAX_STRING_LENGTH];	/* Local text buffer		 */


/* Functions ________________________________________________________________ */

/* ************************************************************************** *
 * CHARACTER HANDLING FUNCTIONS
 * ************************************************************************** */

/*
 * Creates a new character structure of the given type.
 */
Character * create_character(char_type_t type) {
  Character *ch;

  if (type == CHAR_MOBILE)
    ch = (Character *) calloc(1, sizeof(Mobile));
  else if (type == CHAR_PLAYER)
    ch = (Character *) calloc(1, sizeof(Player));
  else {
    flog(logError, 0, "Invalid character type.");
    abort();
  }

  if (!ch) {
    log(logError, 0, "Couldn't allocate memory for character creation: %s",
	strerror(errno));
    abort();
  }

  INIT_LIST_LINK(ch, l_global);
  INIT_LIST_LINK(ch, l_room);
  INIT_LIST_LINK(ch, l_combat);

  ch->type = type;

  /* Character inits (common to players and mobiles) */
  FIGHTING(ch) = NULL;
  FIGHTSK(ch) = TYPE_UNDEFINED;
  SK_ACTIVE(ch) = TYPE_UNDEFINED;
  SK_PASSIVE(ch) = TYPE_UNDEFINED;

  return (ch);
}


/*
 * Release memory allocated for a character structure.
 */
void destroy_character(Character * ch) {
  const MobProto *proto;

  if (IS_MOB(ch)) {
    /* prototyped mobile */
    proto = GET_MOB_PROTO(ch);
    if (GET_KEYWORD(ch) && GET_KEYWORD(ch) != proto->keyword)
      free(GET_KEYWORD(ch));
    if (GET_NAME(ch) && GET_NAME(ch) != proto->name)
      free(GET_NAME(ch));
    if (GET_DESCR(ch) && GET_DESCR(ch) != proto->long_descr)
      free(GET_DESCR(ch));
    if (MOBILE(ch)->room_descr && MOBILE(ch)->room_descr != proto->room_descr)
      free(MOBILE(ch)->room_descr);

    ((MobProto *) proto)->load_count--;
  } else if (IS_NPC(ch)) {
    /* non-prototyped mobile */
    if (GET_KEYWORD(ch))
      free(GET_KEYWORD(ch));
    if (GET_NAME(ch))
      free(GET_NAME(ch));
    if (GET_DESCR(ch))
      free(GET_DESCR(ch));
    if (MOBILE(ch)->room_descr)
      free(MOBILE(ch)->room_descr);
  } else {
    /* playing character */
    if (GET_NAME(ch))		/* keyword and name points to the same string */
      free(GET_NAME(ch));
    if (GET_DESCR(ch))
      free(GET_DESCR(ch));
    if (GET_TITLE(ch))
      free(GET_TITLE(ch));
    if (GET_PASSWD(ch))
      free(GET_PASSWD(ch));
    if (POOFIN(ch))
      free(POOFIN(ch));
    if (POOFOUT(ch))
      free(POOFOUT(ch));
    if (EMAIL(ch))
      free(EMAIL(ch));
  }

  while (ch->affected)
    affect_remove(ch, ch->affected);

  if (ch->desc)
    ch->desc->character = NULL;

  free(ch);
}


/* ************************************************************************** *
 * CHARACTER EVENTS
 * ************************************************************************** */
void on_player_linkless(Character *ch) {
  act("$n perdeu a conexão.", TRUE, ch, 0, 0, TO_ROOM);

  /* Save access time. */
  PLAYER(ch)->time.played += (time(NULL) - PLAYER(ch)->time.access);
  PLAYER(ch)->time.access = time(NULL);
  save_char(ch);
}

void on_player_relink(Character *ch) {
  act("$n se reconectou.", TRUE, ch, 0, 0, TO_ROOM);

  /* Fix access time. */
  PLAYER(ch)->time.access = time(NULL);
  save_char(ch);
}

void on_player_flee(Character *ch, Character *target, skill_t skill) {
  exp_t loss;

  if (GET_MAX_HIT(target) <= GET_HIT(target))
    loss = 0;
  else
    loss = GET_MAX_HIT(target) - GET_HIT(target);
  loss *= GET_LEVEL(target);
  ch_printf(ch, "Você perdeu %ld pontos de experiência.\r\n", (long) loss);
  gain_exp(ch, -loss);

  if (skill == SKILL_COMBO_ATTACK)
    worsen_skill(ch, skill);
}


/* ************************************************************************** *
 * CHARACTER UTILS
 * ************************************************************************** */
/*
 * Returns true if char is wearing wings or can fly.
 */
int can_fly(Character *ch) {
  int i;

  if (GET_LEVEL(ch) >= LVL_IMMORT)
    return (TRUE);

  if (IS_DEAD(ch))
    return (TRUE);

  if (MOB_FLAGGED(ch, MOB_CANFLY))
    return (TRUE);

  if (AFF_FLAGGED(ch, AFF_LIGHT))
    return (TRUE);

  for (i=0; i < NUM_WEARS; i++)
    if (GET_EQ(ch, i) && GET_OBJ_TYPE(GET_EQ(ch, i)) == ITEM_WINGS)
      return (TRUE);

  return (FALSE);
}


/*
 * Returns true if char can walk on water.
 */
int can_walk_on_water(Character *ch) {
  Object *obj;
  int i;

  if (GET_LEVEL(ch) >= LVL_GRIMM)
    return (TRUE);

  if (IS_DEAD(ch))
    return (TRUE);

  if (AFF_FLAGGED(ch, AFF_WATERWALK))
    return (TRUE);

  if (AFF_FLAGGED(ch, AFF_FLYING))
    return (TRUE);

  /* non-wearable boats in inventory will do it */
  LIST_FOR(ch->carrying, obj, l_content)
    if (GET_OBJ_TYPE(obj) == ITEM_BOAT && (find_eq_pos(ch, obj, NULL) < 0))
      return (TRUE);

  /* and any boat you're wearing will do it too */
  for (i = 0; i < NUM_WEARS; i++)
    if (GET_EQ(ch, i) && GET_OBJ_TYPE(GET_EQ(ch, i)) == ITEM_BOAT)
      return (TRUE);

  return (FALSE);
}


/*
 * Checks if ch can fight with vict.  If msg is set and the fight is not
 * allowed, ch will see a msg explaining why it can't fight vict.
 * Returns only true or false.
 */
int can_fight(Character *ch, Character *vict) {
  if (ch == vict) {
    return (true);
  } else if (IS_DEAD(ch) || GET_POS(ch) <= POS_DEAD) {
    ch_printf(ch, "Você não pode atacar ninguém nestas condições!\r\n");
    return (false);
  } else if (PLR_FLAGGED(ch, PLR_TRNS) || MOB_FLAGGED(ch, MOB_NOKILL)) {
    ch_printf(ch, "Você não pode lutar.\r\n");
    return (false);
  } else if (IN_ROOM(ch) != IN_ROOM(vict)) {
    ch_printf(ch, "Procure alguém na sua sala para lutar.\r\n");
    return (false);
  } else if (!HAS_HOLYPOWER(ch, LVL_GRGOD) &&
	     ROOM_FLAGGED(IN_ROOM(ch), ROOM_PEACEFUL)) {
    ch_printf(ch, "Este lugar é muito calmo, sem violências...\r\n");
    return (false);
  } else if (!ok_damage_shopkeeper(ch, vict)) {
    /* msg is sent by the function itself */
    return (false);
  } else if (IS_DEAD(vict) || GET_POS(vict) <= POS_DEAD) {
    act("$N já está mort$R! Não adianta tentar matá-l$R.", FALSE, ch, NULL, vict, TO_CHAR);
    return (false);
  } else if (PLR_FLAGGED(vict, PLR_TRNS) || MOB_FLAGGED(vict, MOB_NOKILL)) {
    act("Você não pode atacar $N!", FALSE, ch, NULL, vict, TO_CHAR);
    return (false);
  } else
    return (true);
}


int can_rebegin(Character *ch) {
  if (!PLR_FLAGGED(ch, PLR_TRNS))
    return (false);

  return (true);
}


int can_elevate(Character *ch) {
  if (!PLR_FLAGGED(ch, PLR_TRNS))
    return (false);
  if (GET_INCARNATIONS(ch) < 4)
    return (false);

  return (true);
}


vmReturn chLink(Character *active, Character *passive, int skill) {
  if (IS_SK_ACTIVE(active) || IS_SK_PASSIVE(passive))
    return (vmError);
  if (IN_ROOM(active) != IN_ROOM(passive))
    return (vmError);

  SK_ACTIVE(active) = skill;
  SK_ACTIVE_CH(active) = passive;
  SK_PASSIVE(passive) = skill;
  SK_PASSIVE_CH(passive) = active;
  return (vmOK);
}


vmReturn chUnLink(Character *active) {
  Character *passive;
  short type;

  if (!IS_SK_ACTIVE(active))
    return (vmError);

  passive = SK_ACTIVE_CH(active);

  /* Lots of sanity checks */
  if (passive == NULL) {
    log(logError, 0, "NULL character got from active ch info.");
    log(logError, 0, "  [active: %s(%d)]",
	GET_NAME(active), SK_ACTIVE(active));
    abort();
  }
  if (!IS_SK_PASSIVE(passive)) {
    log(logError, 0, "Non-passive character got from active ch info.");
    log(logError, 0, "  [active: %s(%d), passive: %s]",
	GET_NAME(active), SK_ACTIVE(active), GET_NAME(passive));
    abort();
  }
  if (SK_ACTIVE(active) != SK_PASSIVE(passive)) {
    log(logError, 0, "Inconsistent active and passive information.");
    log(logError, 0, "  [active: %s(%d), passive: %s(%d)]",
	GET_NAME(active), SK_ACTIVE(active),
	GET_NAME(passive), SK_PASSIVE(passive));
    abort();
  }
  if (SK_PASSIVE_CH(passive) != active) {
    log(logError, 0, "Inconsistent active and passive information.");
    log(logError, 0, "  [active: %s(%d), passive: %s(%d), active for this passive: %s(%d)]",
	GET_NAME(active), SK_ACTIVE(active),
	GET_NAME(passive), SK_PASSIVE(passive),
	GET_NAME(SK_PASSIVE_CH(passive)), SK_ACTIVE(SK_PASSIVE_CH(passive)));
    abort();
  }

  type = SK_ACTIVE(active);
  SK_PASSIVE(passive) = TYPE_UNDEFINED;
  SK_PASSIVE_CH(passive) = NULL;
  SK_ACTIVE(active) = TYPE_UNDEFINED;
  SK_ACTIVE_CH(active) = NULL;

  switch (type) {
    case SKILL_SEIZE:
      act("Você se livra de $N, que estava lhe imobilizando.", FALSE, passive, NULL, active, TO_CHAR);
      act("$n se livra de $N, que estava $r imobilizando.", FALSE, passive, NULL, active, TO_NOTVICT);
      act("$n se livra de você.", FALSE, passive, NULL, active, TO_VICT);
      GET_WAIT_STATE(passive) = 0;
      GET_WAIT_STATE(active) = 0;
      break;
    case SKILL_BACKFLIP:
      if (IN_ROOM(active) != IN_ROOM(passive))
	break;
      act("$N olha espantad$R para você! $L te encontrou!.", FALSE, active, 0, passive, TO_CHAR);
      act("Ha! $n estava se escondendo atrás de você!", FALSE, active, 0, passive, TO_VICT);
      act("$N parece ter visto $n.", TRUE, active, 0, passive, TO_NOTVICT);
      GET_WAIT_STATE(active) = 0;
      if (GET_POS(passive) > POS_STUNNED && FIGHTING(passive) == NULL)
	set_fighting(passive, active, TYPE_UNDEFINED);
      break;
    case SKILL_MOUNT:
      if (IN_ROOM(active) != IN_ROOM(passive))
	break;
      act("Você desmonta d$L.", FALSE, active, 0, passive, TO_CHAR);
      act("$n desmonta de você.", FALSE, active, 0, passive, TO_VICT);
      act("$n desmonta de $N.", TRUE, active, 0, passive, TO_NOTVICT);
      break;
  }

  return (vmOK);
}


void transcend(Character *ch) {
  Character *k, *temp;

  /* Set the experience */
  GET_EXP(ch) = level_exp(GET_CLASS(ch), GET_LEVEL(ch) + 1) - 1;

  /* Stop fighting, seizing, mounting, etc */
  if (FIGHTING(ch))
    stop_fighting(ch);

  if (IS_SK_ACTIVE(ch))
    chUnLink(ch);
  if (IS_SK_PASSIVE(ch))
    chUnLink(SK_PASSIVE_CH(ch));

  LIST_FOR_SECURE(combat_list, k, temp, l_combat)
    if (FIGHTING(k) == ch)
      stop_fighting(k);

  /* Set the transcendent flag */
  SET_BIT(PLR_FLAGS(ch), PLR_TRNS);

#if 0  /* Check invisibility */
  if (GET_INVIS_LEV(ch) < LVL_IMMORT)
    GET_INVIS_LEV(ch) = LVL_IMMORT;
#endif

#if 0
  {
    int i;

    /* Junk all the equipment ... */
    for (i = 0; i < NUM_WEARS; i++)
      if (GET_EQ(ch, i))
	destroy_object(GET_EQ(ch, i));

    /* ... and all objects in the inventory. */
    while (ch->carrying)
      destroy_object(ch->carrying);
  }
#endif

  /* Restore character points */
  GET_HIT(ch) = GET_MAX_HIT(ch);
  GET_MANA(ch) = GET_MAX_MANA(ch);
  GET_MOVE(ch) = GET_MAX_MOVE(ch);

  /* Reset other variables */
  GET_PRACTICES(ch) = 0;

  /* Explain what happened */
  ch_printf(ch,
	    "\n&+cAo lutar, uma estranha sensação vem sobre você, e você\r\n"
	    "sente como se você não pudesse mais aprender, como se o seu\r\n"
	    "conhecimento houvesse chegado ao limite...\r\n\n"
	    "\a\a&+WVocê transcendeu!!&+n\r\n\n");

  /* Log */
  log(logBrf | logFile, MAX(LVL_IMMORT, GET_INVIS_LEV(ch)),
      "(Lvl) %s (level %d) trancended.", GET_NAME(ch), GET_LEVEL(ch));

  /* Save */
  save_char(ch);
}


void rebegin(Character *ch) {
  int i;

  for (i = 1; i <= MAX_SKILLS; i++) {
    if (SKL_FLAGGED(ch, i, SKL_RETAIN)) {
      switch (i) {	/*  The exceptions... Damn!  */
	case SKILL_WEAPON_SWORDS:
	case SKILL_WEAPON_DAGGERS:
	case SKILL_WEAPON_WHIPS:
	case SKILL_WEAPON_TALONOUS_ARMS:
	case SKILL_WEAPON_BLUDGEONS:
	case SKILL_WEAPON_EXOTICS:
	  GET_SKILL_PRAC(ch, i) = 80;
	  break;
	default:
	  GET_SKILL_PRAC(ch, i) = RETAIN_LEARNED;
	  break;
      }
    } else
      GET_SKILL_PRAC(ch, i) = 0;
  }

  while (ch->affected)
    affect_remove(ch, ch->affected);

  GET_LEVEL(ch) = 0;
  GET_EXP(ch) = 0;
  GET_MAX_HIT(ch) = 0;
  GET_MAX_MANA(ch) = 300;
  GET_MAX_MOVE(ch) = 82;
  GET_BREA(ch) = GET_MAX_BREA(ch);
  set_title(ch, NULL);

  check_wiz_flags(ch);
  REMOVE_BIT(PLR_FLAGS(ch), PLR_LOADROOM | PLR_TRNS);
  REMOVE_BIT(PRF_FLAGS(ch), PRF_QUEST | PRF_SUMMONABLE);

  GET_INVIS_LEV(ch) = 0;

  PLAYER(ch)->time.birth = time(NULL);
  PLAYER(ch)->time.access = time(NULL);
  PLAYER(ch)->time.modify = time(NULL);

  if (GET_SEX(ch) == SEX_MALE) {
    GET_WEIGHT(ch) = number(120, 180);
    GET_HEIGHT(ch) = number(160, 200);
  } else {
    GET_WEIGHT(ch) = number(100, 160);
    GET_HEIGHT(ch) = number(150, 180);
  }

  GET_HIT(ch) = GET_MAX_HIT(ch);
  GET_MANA(ch) = GET_MAX_MANA(ch);
  GET_MOVE(ch) = GET_MAX_MOVE(ch);
  GET_GOLD(ch) = 0;
  GET_BANK_GOLD(ch) = 0;
  GET_PRACTICES(ch) = 0;
  GET_AC(ch) = 100;

  CLRALL(AFF_FLAGS(ch));

  for (i = 0; i < 5; i++)
    GET_SAVE(ch, i) = 0;

  for (i = 0; i < 3; i++)
    GET_COND(ch, i) = 24;

  GET_LOADROOM(ch) = NOWHERE;
  GET_INCARNATIONS(ch)++;
  SET_BIT(GET_WAS_CLASS(ch), (1 << GET_CLASS(ch)));

  GET_CREDITS(ch) = 9;
  roll_real_abils(ch);

  save_char(ch);
  build_immlists();

  log(logBrf | logFile, LVL_DEMIGOD,
      "(Lvl) %s rebegan as %s (%d%s incarnation).",
      GET_NAME(ch), pc_class_types[(int) GET_CLASS(ch)], GET_INCARNATIONS(ch),
      ordinal_suffix(GET_INCARNATIONS(ch)));
}


void elevate(Character *ch) {
  if (!PLR_FLAGGED(ch, PLR_TRNS) || GET_LEVEL(ch) >= LVL_GRIMM) {
    core_dump();
    return;
  }

  REMOVE_BIT(PLR_FLAGS(ch), PLR_TRNS);
  gain_exp_regardless(ch, level_exp(GET_CLASS(ch), GET_LEVEL(ch) + 1) - GET_EXP(ch));
  save_char(ch);
}


void check_wiz_flags(Character *ch) {
  if (GET_LEVEL(ch) < LVL_IMMORT) {
    REMOVE_BIT(PLR_FLAGS(ch), PLR_QUESTOP | PLR_INVSTART);
    REMOVE_BIT(PRF_FLAGS(ch), PRF_APPEAR | PRF_NOHASSLE | PRF_HOLYLIGHT | PRF_HOLYPOWER | PRF_ROOMFLAGS);
    REMOVE_BIT(CHN_FLAGS(ch), CHN_WIZNET | CHN_LOG1 | CHN_LOG2);
    GET_INVIS_LEV(ch) = 0;
  } else if (GET_LEVEL(ch) < LVL_GRIMM) {
    REMOVE_BIT(PLR_FLAGS(ch), PLR_QUESTOP);
  }
}


/*
 * Output functions.
 */
void ch_print(Character *ch, const char *msg) {
  if (msg == NULL || ch->desc == NULL)
    return;

  if (ch->desc->editor || ch->desc->mailer)
    send_to_cache(msg, ch->desc);
  else
    SEND_TO_Q(msg, ch->desc);
}


void ch_vprintf(Character *ch, const char *format, va_list args) {
  if (format == NULL || ch->desc == NULL)
    return;

  if (vsnprintf(chbuf, MAX_STRING_LENGTH, format, args) == -1)
    chbuf[MAX_STRING_LENGTH - 1] = '\0';

  ch_print(ch, chbuf);
}


void ch_printf(Character *ch, const char *format, ...) {
  va_list args;

  va_start(args, format);
  ch_vprintf(ch, format, args);
  va_end(args);
}


const char *ACTNULL = "<NULL>";
const char *ACTYOU = "você";

#define CHECK_NULL(pointer, expression) \
  if ((pointer) == NULL) i = ACTNULL; else i = (expression);


/* higher-level communication: the act() function */
void perform_act(const char *orig, Character *ch, Object *obj,
		 const void *vict_obj, const Character *to, const char *pre)
{
  const char *i = NULL;
  const char *origback = orig;
  char *s, *j;
  bool uppercasenext = FALSE;

  if (pre) {
    sprintf(chbuf, "&c%s:&n ", pre);

    if (to->desc->editor || to->desc->mailer)
      send_to_cache(chbuf, to->desc);
    else
      SEND_TO_Q(chbuf, to->desc);
  }

  s = chbuf;

  for (;;) {
    if (*orig == '$') {
      switch (*(++orig)) {
      case 'n':
	i = (ch == to) ? ACTYOU : PERS(ch, to);
	break;
      case 'N':
	CHECK_NULL(vict_obj, ((const Character *) vict_obj == to) ? ACTYOU :
		   PERS((const Character *) vict_obj, to));
	break;
      case 'm':
	i = HMHR(ch);
	break;
      case 'M':
	CHECK_NULL(vict_obj, HMHR((const Character *) vict_obj));
	break;
      case 's':
	i = HSHR(ch);
	break;
      case 'S':
	CHECK_NULL(vict_obj, HSHR((const Character *) vict_obj));
	break;
      case 'e':
	i = HSSH(ch);
	break;
      case 'E':
	CHECK_NULL(vict_obj, HSSH((const Character *) vict_obj));
	break;
      case 'o':
	CHECK_NULL(obj, OBJN(obj, to));
	break;
      case 'O':
	CHECK_NULL(vict_obj, OBJN((const Object *) vict_obj, to));
	break;
      case 'p':
	CHECK_NULL(obj, OBJS(obj, to));
	break;
      case 'P':
	CHECK_NULL(vict_obj, OBJS((const Object *) vict_obj, to));
	break;
      case 'T':
	CHECK_NULL(vict_obj, (const char *) vict_obj);
	break;
      case 'F':
	CHECK_NULL(vict_obj, firstname((const char *) vict_obj));
	break;
      case 'l':		/* -- jr - 17/06/99 * portuguese language */
	i = ELEA(ch);
	break;
      case 'L':
	CHECK_NULL(vict_obj, ELEA((const Character *) vict_obj));
	break;
      case 'r':
	i = ARTI(ch);
	break;
      case 'R':
	CHECK_NULL(vict_obj, ARTI((const Character *) vict_obj));
	break;
      /* uppercase previous word */
      case 'u':
        for (j = s; j > chbuf && !isspace((int) *(j-1)); j--);
        if (j != s)
          *j = UPPER(*j);
        i = "";
        break;
      /* uppercase next word */
      case 'U':
        uppercasenext = TRUE;
        i = "";
        break;
      case 'x':
	i = "";
	if (*(++orig) != '(') {
	  log(logError, 0, "Illegal $x(...) code to act(): %s",
	      origback);
	  break;
	}
	if (GET_SEX(ch) == SEX_FEMALE) {
	  for (orig++; *orig && *orig != ',' && *orig != ')'; orig++);
	  if (!*orig || *orig == ')') {
	    log(logError, 0, "Illegal $x(...) code to act(): %s",
		origback);
	    break;
	  }
	}
	for (orig++; *orig && *orig != ',' && *orig != ')'; orig++)
	  *s++ = *orig;
	if (!*orig) {
	  log(logError, 0, "Unclosed $x(...) code to act(): %s",
	      origback);
	  break;
	} else if (*orig == ')')
	  break;
	for (orig++; *orig && *orig != ')'; orig++);
	if (!*orig)
	  log(logError, 0, "Unclosed $x(...) code to act(): %s",
	      origback);
	break;
      case 'X':
	i = "";
	if (*(++orig) != '(') {
	  log(logError, 0, "Illegal $X(...) code to act(): %s",
	      origback);
	  break;
	}
	if (GET_SEX((const Character *) vict_obj) == SEX_FEMALE) {
	  for (orig++; *orig && *orig != ',' && *orig != ')'; orig++);
	  if (!*orig || *orig == ')') {
	    log(logError, 0, "Illegal $X(...) code to act(): %s",
		origback);
	    break;
	  }
	}
	for (orig++; *orig && *orig != ',' && *orig != ')'; orig++)
	  *s++ = *orig;
	if (!*orig) {
	  log(logError, 0, "Unclosed $X(...) code to act(): %s",
	      origback);
	  break;
	} else if (*orig == ')')
	  break;
	for (orig++; *orig && *orig != ')'; orig++);
	if (!*orig)
	  log(logError, 0, "Unclosed $X(...) code to act(): %s",
	      origback);
	break;
      case '$':
	i = "$";
	break;
      default:
	log(logError, 0, "Illegal $-code to act(): %c", *orig);
	log(logError, 0, "%s", origback);
	i = "";
	break;
      }
      while ((*s = *(i++))) {
        if (uppercasenext && !isspace((int) *s)) {
          *s = UPPER(*s);
          uppercasenext = FALSE;
	}
	s++;
      }
      if (!*orig)
	break;
      orig++;
    } else if (!(*(s++) = *(orig++))) {
      break;
    } else if (uppercasenext && !isspace((int) *(s-1))) {
      *(s-1) = UPPER(*(s-1));
      uppercasenext = FALSE;
    }
  }

  *(--s) = '\r';
  *(++s) = '\n';
  *(++s) = '\0';

  CAP(chbuf);

  ch_print((Character *) to, chbuf);
}


#define SENDOK(ch) ((ch)->desc && (to_sleeping || AWAKE(ch)))

void act(const char *str, int hide_invisible, Character *ch,
	 Object *obj, const void *vict_obj, int type)
{
  const Character *to;
  int to_sleeping;
  Room *room1, *room2;

  if (!str || !*str)
    return;

  /*
   * Warning: the following TO_SLEEP code is a hack.
   *
   * I wanted to be able to tell act to deliver a message regardless of sleep
   * without adding an additional argument.  TO_SLEEP is 128 (a single bit
   * high up).  It's ONLY legal to combine TO_SLEEP with one other TO_x
   * command.  It's not legal to combine TO_x's with each other otherwise.
   * TO_SLEEP only works because its value "happens to be" a single bit;
   * do not change it to something else.  In short, it is a hack.
   */

  /* check if TO_SLEEP is there, and remove it if it is. */
  if ((to_sleeping = (type & TO_SLEEP)))
    type &= ~TO_SLEEP;

  if (type == TO_CHAR) {
    if (ch && SENDOK(ch))
      perform_act(str, ch, obj, vict_obj, ch, NULL);
    return;
  }

  if (type == TO_VICT) {
    if ((to = (const Character *) vict_obj) != NULL && SENDOK(to))
      perform_act(str, ch, obj, vict_obj, to, NULL);
    return;
  }

  /*
   * ASSUMPTION: at this point we know that the message should go to room.
   * Type is TO_NOTVICT, TO_ROOM, TO_DEAD or TO_NOTDEAD.
   */
  if (ch && IN_ROOM(ch))
    room1 = IN_ROOM(ch);
  else if (obj && obj->in_room)
    room1 = obj->in_room;
  else {
    log(logError, 0, "no valid target to act()!");
    return;
  }

  LIST_FOR(room1->people, to, l_room) {
    if (!SENDOK(to) || (to == ch))
      continue;
    if (hide_invisible && ch && !CAN_SEE(to, ch))
      continue;
    if (type != TO_ROOM && to == vict_obj)
      continue;
    if (type == TO_DEAD && ALIVE(to) && !AFF_FLAGGED(to, AFF_TALKDEAD) &&
	GET_LEVEL(to) < LVL_DEMIGOD)
      continue;
    if (type == TO_NOTDEAD && !ALIVE(to))
      continue;

    perform_act(str, ch, obj, vict_obj, to, NULL);
  }

  if (!ROOM_FLAGGED(room1, ROOM_BROADCAST))
    return;

  /*
   * Broadcasting implementation.
   */
  LIST_FOR(room1->zone->rooms, room2, in_zone) {
    if (room2 == room1)
      continue;
    if (room2->subzone != room1->subzone)
      continue;

    LIST_FOR(room2->people, to, l_room) {
      if (!SENDOK(to) || (to == ch))
	continue;
      if (hide_invisible && ch && !CAN_SEE(to, ch))
	continue;
      if (type != TO_ROOM && to == vict_obj)
	continue;
      if (type == TO_DEAD && ALIVE(to) && !AFF_FLAGGED(to, AFF_TALKDEAD) &&
	  GET_LEVEL(to) < LVL_DEMIGOD)
	continue;
      if (type == TO_NOTDEAD && !ALIVE(to))
	continue;

      perform_act(str, ch, obj, vict_obj, to, room1->name);
    }
  }
}
