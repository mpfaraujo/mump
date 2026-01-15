/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: castle.c
 *  Usage: Special procedures for King's Castle area
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * Special procedures for Kings Castle by Pjotr (d90-pem@nada.kth.se)
 * Coded by Sapowox (d90-jkr@nada.kth.se)
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#include "common.h"

#include "descriptor.h"
#include "mobile.h"
#include "room.h"
#include "object.h"

#include "spells.h"
#include "db.h"
#include "handler.h"
#include "fight.h"
#include "interpreter.h"
#include "special.h"

/*
 * IMPORTANT!
 * The below defined number is the zone number of the Kings Castle.
 * Change it to apply to your chosen zone number. The default zone
 * number (On Alex and Alfa) is 80 (That is rooms and mobs have numbers
 * in the 8000 series...
 */

#define Z_KINGS_C 150

/**********************************************************************\
|* Special procedures for Kings Castle by Pjotr (d90-pem@nada.kth.se) *|
|* Coded by Sapowox (d90-jkr@nada.kth.se)                             *|
\**********************************************************************/

#define R_MOB(zone, mob) (real_mobile(((zone)*100)+(mob)))
#define R_OBJ(zone, obj) (real_object(((zone)*100)+(obj)))
#define R_ROOM(zone, num) (get_room_by_vnum(((zone)*100)+(num)))

#define CASTLE_ITEM(item) (Z_KINGS_C*100+(item))

/* External function prototypes _____________________________________________ */
int perform_get_from_room(Character *, Object *);

/* External variables _______________________________________________________ */
extern game_command_func do_move;
extern Command cmd_north, cmd_east, cmd_south, cmd_west, cmd_up, cmd_down;
extern Command cmd_northwest, cmd_northeast, cmd_southeast, cmd_southwest;
extern Command cmd_open, cmd_close, cmd_lock, cmd_unlock;
extern Command cmd_follow;

/* Local function prototypes ________________________________________________ */
int member_of_staff(Character * chChar);
int member_of_royal_guard(Character * chChar);
Character *find_npc_by_name(Character * chAtChar, const char *pszName);
Character *find_guard(Character * chAtChar);
Character *get_victim(Character * chAtChar);
int banzaii(Character * ch);
int do_npc_rescue(Character * ch_hero, Character * ch_victim);
int block_way(Character * ch, int dir, room_vnum iIn_room, int iProhibited_direction);
int is_trash(Object * i);
void fry_victim(Character * ch);

/* Local special procedures _________________________________________________ */
specproc_func CastleGuard;
specproc_func cleaning;
specproc_func DicknDavid;
specproc_func twin;
specproc_func king_welmar;
specproc_func training_master;
specproc_func peter;
specproc_func jerry;


/* Functions ________________________________________________________________ */
/*
 * Routine castle_spec_reg
 *
 * Registers all Welmar Castle's special procedures.
 * Called from spec_procs.c.
 *
 * -- jr - Mar 07, 2001
 */
void castle_spec_reg(void)
{
  register_special("welmar:guard",	spMobile|spPulseDrv,	CastleGuard);
  register_special("welmar:cleaning",	spMobile|spPulseDrv,	cleaning);
  register_special("welmar:dick",	spMobile|spPulseDrv|spEventDrv, DicknDavid);
  register_special("welmar:twin",	spMobile|spPulseDrv|spEventDrv, twin);
  register_special("welmar:king",	spMobile|spPulseDrv,	king_welmar);
  register_special("welmar:master",	spMobile|spPulseDrv,	training_master);
  register_special("welmar:peter",	spMobile|spPulseDrv,	peter);
  register_special("welmar:jerry",	spMobile|spPulseDrv,	jerry);
}


int find_direction_by_command(Command *cmd) {
  Command *cmdlist[] = {
    &cmd_north, &cmd_east, &cmd_south, &cmd_west, &cmd_up, &cmd_down,
    &cmd_northwest, &cmd_northeast, &cmd_southeast, &cmd_southwest, NULL
  };

  int i;

  if (cmd->func != do_move)
    return (0);
  for (i = 0; cmdlist[i]; i++)
    if (cmd == cmdlist[i])
      return (i + 1);
  return (0);
}

/*
 * Routine: member_of_staff
 *
 * Used to see if a character is a member of the castle staff.
 * Used mainly by BANZAI:ng NPC:s
 */
int member_of_staff(Character * chChar)
{
  int ch_num;

  if (!IS_NPC(chChar))
    return (FALSE);

  ch_num = GET_MOB_VNUM(chChar);

  if (ch_num == CASTLE_ITEM(1))
    return (TRUE);

  if (ch_num > CASTLE_ITEM(2) && ch_num < CASTLE_ITEM(15))
    return (TRUE);

  if (ch_num > CASTLE_ITEM(15) && ch_num < CASTLE_ITEM(18))
    return (TRUE);

  if (ch_num > CASTLE_ITEM(18) && ch_num < CASTLE_ITEM(30))
    return (TRUE);

  return (FALSE);
}


/*
 * Function: member_of_royal_guard
 *
 * Returns TRUE if the character is a guard on duty, otherwise FALSE.
 * Used by Peter the captain of the royal guard.
 */
int member_of_royal_guard(Character * chChar)
{
  int ch_num;

  if (!chChar || !IS_NPC(chChar))
    return (FALSE);

  ch_num = GET_MOB_VNUM(chChar);

  if (ch_num == CASTLE_ITEM(3) || ch_num == CASTLE_ITEM(6))
    return (TRUE);

  if (ch_num > CASTLE_ITEM(7) && ch_num < CASTLE_ITEM(12))
    return (TRUE);

  if (ch_num > CASTLE_ITEM(23) && ch_num < CASTLE_ITEM(26))
    return (TRUE);

  return (FALSE);
}


/*
 * Function: find_npc_by_name
 *
 * Returns a pointer to an npc by the given name.
 * Used by Tim and Tom
 */
Character *find_npc_by_name(Character * chAtChar, const char * pszName)
{
  Character *ch;

  LIST_FOR(IN_ROOM(chAtChar)->people, ch, l_room)
    if (IS_NPC(ch) && !strncmp(pszName, GET_NAME(ch), strlen(pszName)))
      return (ch);

  return (NULL);
}


/*
 * Function: find_guard
 *
 * Returns the pointer to a guard on duty.
 * Used by Peter the Captain of the Royal Guard
 */
Character *find_guard(Character * chAtChar)
{
  Character *ch;

  LIST_FOR(IN_ROOM(chAtChar)->people, ch, l_room)
    if (!FIGHTING(ch) && member_of_royal_guard(ch))
      return (ch);

  return (NULL);
}


/*
 * Function: get_victim
 *
 * Returns a pointer to a randomly chosen character in the same room,
 * fighting someone in the castle staff...
 * Used by BANZAII-ing characters and King Welmar...
 */
Character *get_victim(Character * chAtChar)
{
  Character *ch;
  int iNum_bad_guys = 0, iVictim;

  LIST_FOR(IN_ROOM(chAtChar)->people, ch, l_room)
    if (FIGHTING(ch) && member_of_staff(FIGHTING(ch)))
      iNum_bad_guys++;

  if (!iNum_bad_guys)
    return (NULL);

  iVictim = number(0, iNum_bad_guys);	/* How nice, we give them a chance */
  if (!iVictim)
    return (NULL);

  iNum_bad_guys = 0;

  LIST_FOR(IN_ROOM(chAtChar)->people, ch, l_room) {
    if (FIGHTING(ch) == NULL)
      continue;

    if (!member_of_staff(FIGHTING(ch)))
      continue;

    if (++iNum_bad_guys != iVictim)
      continue;

    return (ch);
  }

  return (NULL);
}


/*
 * Function: banzaii
 *
 * Makes a character banzaii on attackers of the castle staff.
 * Used by Guards, Tim, Tom, Dick, David, Peter, Master, King and Guards.
 */
int banzaii(Character * ch)
{
  Character *chOpponent;

  if (!AWAKE(ch) || GET_POS(ch) == POS_FIGHTING || !(chOpponent = get_victim(ch)))
    return (FALSE);

  act("$n berra: 'Protejam o Reino do Grande Rei Welmar!  BANZAIIII!!!'",
      FALSE, ch, 0, 0, TO_ROOM);
  hit(ch, chOpponent, TYPE_UNDEFINED);
  return (TRUE);
}


/*
 * Function: do_npc_rescue
 *
 * Makes ch_hero rescue ch_victim.
 * Used by Tim and Tom
 */
int do_npc_rescue(Character * ch_hero, Character * ch_victim)
{
  Character *ch_bad_guy;

  LIST_FOR(IN_ROOM(ch_hero)->people, ch_bad_guy, l_room)
    if (FIGHTING(ch_bad_guy) == ch_victim)
      break;

  /* NO WAY I'll rescue the one I'm fighting! */
  if (!ch_bad_guy || ch_bad_guy == ch_hero)
    return (FALSE);

  act("Você salva bravamente $N.", FALSE, ch_hero, 0, ch_victim, TO_CHAR);
  act("Você foi salv$r por $N, $X(seu,sua) leal amig$R!",
	FALSE, ch_victim, 0, ch_hero, TO_CHAR);
  act("$n heroicamente salva $N.", FALSE, ch_hero, 0, ch_victim, TO_NOTVICT);

  if (FIGHTING(ch_bad_guy))
    stop_fighting(ch_bad_guy);
  if (FIGHTING(ch_hero))
    stop_fighting(ch_hero);

  set_fighting(ch_hero, ch_bad_guy, TYPE_UNDEFINED);
  set_fighting(ch_bad_guy, ch_hero, TYPE_UNDEFINED);
  return (TRUE);
}


/*
 * Procedure to block a person trying to enter a room.
 * Used by Tim/Tom at Kings bedroom and Dick/David at treasury.
 */
int block_way(Character * ch, int dir, room_vnum iIn_room,
	      int iProhibited_direction)
{
  if (dir != iProhibited_direction)
    return (FALSE);

  if (GET_NAME(ch) && !strncmp(GET_NAME(ch), "Rei Welmar", 10))
    return (FALSE);

  if (IN_ROOM(ch) != get_room_by_vnum(iIn_room))
    return (FALSE);

  if (!member_of_staff(ch))
    act("O guarda berra para $n e empurra $l para trás.", FALSE, ch, 0, 0, TO_ROOM);

  send_to_char("O guarda berra: 'Entrada Proibida!', e empurra você para trás.\r\n", ch);
  return (TRUE);
}


/*
 * Routine to check if an object is trash...
 * Used by James the Butler and the Cleaning Lady.
 */
int is_trash(Object * i)
{
  if (!CAN_WEAR(i, ITEM_WEAR_TAKE))
    return (FALSE);

  if (GET_OBJ_TYPE(i) == ITEM_DRINKCON || GET_OBJ_COST(i) <= 10)
    return (TRUE);

  return (FALSE);
}


/*
 * Function: fry_victim
 *
 * Finds a suitabe victim, and cast some _NASTY_ spell on him.
 * Used by King Welmar
*/
void fry_victim(Character * ch)
{
  Character *tch;

  if (ch->points.mana < 10)
    return;

  /* Find someone suitable to fry ! */
  if (!(tch = get_victim(ch)))
    return;

  switch (number(0, 8)) {
    case 1:
    case 2:
    case 3:
      send_to_char("Você ergue sua mão em um gesto teatral.\r\n", ch);
      act("$n ergue sua mão em um gesto teatral.", 1, ch, 0, 0, TO_ROOM);
      cast_spell(ch, tch, 0, SPELL_COLOR_SPRAY);
      break;
    case 4:
    case 5:
      send_to_char("Você se concentra e resmunga consigo mesmo.\r\n", ch);
      act("$n concentra-se, e resmunga cosigo mesm$r.", 1, ch, 0, 0, TO_ROOM);
      cast_spell(ch, tch, 0, SPELL_HARM);
      break;
    case 6:
    case 7:
      act("Você olha profundamente nos olhos de $N.", 1, ch, 0, tch, TO_CHAR);
      act("$n olha profundamente nos olhos de $N.", 1, ch, 0, tch, TO_NOTVICT);
      act("Você observa uma chama de maldade nos olhos de $n.", 1, ch, 0, tch, TO_VICT);
      cast_spell(ch, tch, 0, SPELL_FIREBALL);
      break;
    default:
      if (!number(0, 1))
	cast_spell(ch, ch, 0, SPELL_HEAL);
      break;
  }

  ch->points.mana -= 10;

  return;
}


/*
 * Function: king_welmar
 *
 * Control the actions and movements of the King.
 * Used by King Welmar.
 */
SPECIAL(king_welmar)
{
  const char *monolog[] = {
    "$n proclama 'Primus in regnis Geticis coronam'.",
    "$n proclama 'regiam gessi, subiique regis'.",
    "$n proclama 'munus et mores colui sereno'.",
    "$n proclama 'principe dignos'."
  };

  const char bedroom_path[] = "s33004o1c1S.";
  const char throne_path[] = "W3o3cG52211rg.";
  const char monolog_path[] = "ABCDPPPP.";

  Character *mob = me;

  static const char *path;
  static int index;
  static bool move = FALSE;

  if (!move) {
    if (mud.time.hours == 8 && IN_ROOM(mob) == R_ROOM(Z_KINGS_C, 51)) {
      move = TRUE;
      path = throne_path;
      index = 0;
    } else if (mud.time.hours == 21 && IN_ROOM(mob) == R_ROOM(Z_KINGS_C, 17)) {
      move = TRUE;
      path = bedroom_path;
      index = 0;
    } else if (mud.time.hours == 12 && IN_ROOM(mob) == R_ROOM(Z_KINGS_C, 17)) {
      move = TRUE;
      path = monolog_path;
      index = 0;
    }
  }

  if (GET_POS(mob) < POS_SLEEPING || (GET_POS(mob) == POS_SLEEPING && !move))
    return (FALSE);

  if (GET_POS(mob) == POS_FIGHTING) {
    fry_victim(mob);
    return (FALSE);
  } else if (banzaii(mob))
    return (FALSE);

  if (!move)
    return (FALSE);

  switch (path[index]) {
    case '0':
    case '1':
    case '2':
    case '3':
    case '4':
    case '5':
      perform_move(mob, path[index] - '0', 1);
      break;

    case 'A':
    case 'B':
    case 'C':
    case 'D':
      act(monolog[path[index] - 'A'], FALSE, mob, 0, 0, TO_ROOM);
      break;

    case 'P':
      break;

    case 'W':
      GET_POS(mob) = POS_STANDING;
      act("$n acorda e coloca-se de pé.", FALSE, mob, 0, 0, TO_ROOM);
      break;

    case 'S':
      GET_POS(mob) = POS_SLEEPING;
      act("$n se deita em sua bela cama e, instantâneamente adormece.", FALSE, mob, 0, 0, TO_ROOM);
      break;

    case 'r':
      GET_POS(mob) = POS_SITTING;
      act("$n senta-se em seu imponente trono.", FALSE, mob, 0, 0, TO_ROOM);
      break;

    case 's':
      GET_POS(mob) = POS_STANDING;
      act("$n levanta-se.", FALSE, mob, 0, 0, TO_ROOM);
      break;

    case 'G':
      act("$n diz 'Bom dia, veneráveis amigos.'", FALSE, mob, 0, 0, TO_ROOM);
      break;

    case 'g':
      act("$n diz 'Bom dia, queridos súditos.'", FALSE, mob, 0, 0, TO_ROOM);
      break;

    case 'o':
      CALL_COMMAND(mob, cmd_unlock, "porta");
      CALL_COMMAND(mob, cmd_open, "porta");
      break;

    case 'c':
      CALL_COMMAND(mob, cmd_close, "porta");
      CALL_COMMAND(mob, cmd_lock, "porta");
      break;

    case '.':
      move = FALSE;
      break;
  }

  index++;
  return (FALSE);
}


/*
 * Function: training_master
 *
 * Acts actions to the training room, if his students are present.
 * Also allowes warrior-class to practice.
 * Used by the Training Master.
 */
SPECIAL(training_master)
{
  Character *mob = me;
  Character *pupil1, *pupil2 = NULL, *tch;

  if (!AWAKE(mob) || (GET_POS(mob) == POS_FIGHTING))
    return (FALSE);

  if (banzaii(mob) || number(0, 2))
    return (FALSE);

  if (!(pupil1 = find_npc_by_name(mob, "Brian")))
    return (FALSE);

  if (!(pupil2 = find_npc_by_name(mob, "Mick")))
    return (FALSE);

  if (FIGHTING(pupil1) || FIGHTING(pupil2))
    return (FALSE);

  if (number(0, 1)) {
    tch = pupil1;
    pupil1 = pupil2;
    pupil2 = tch;
  }

  switch (number(0, 7)) {
    case 0:
      act("$n atinge $N na cabeça com um poderoso golpe.", FALSE, pupil1, 0, pupil2, TO_NOTVICT);
      act("Você atinge $N na cabeça com um poderoso golpe.", FALSE, pupil1, 0, pupil2, TO_CHAR);
      act("$n atinge você na cabeça com um poderoso golpe.", FALSE, pupil1, 0, pupil2, TO_VICT);
      break;

    case 1:
      act("$n atinge $N no tórax com um ataque.", FALSE, pupil1, 0, pupil2, TO_NOTVICT);
      act("Você desfere um ataque no toráx de $N.", FALSE, pupil1, 0, pupil2, TO_CHAR);
      act("$n desfere um ataque no seu tórax.", FALSE, pupil1, 0, pupil2, TO_VICT);
      break;

    case 2:
      send_to_char("Você ordena seus alunos a se cumprimentarem.\r\n.", mob);
      act("$n ordena seus alunos a se cumprimentarem.", FALSE, mob, 0, 0, TO_ROOM);
      act("$n se curva diante de $N.", FALSE, pupil1, 0, pupil2, TO_NOTVICT);
      act("$N se curva diante de $n.", FALSE, pupil1, 0, pupil2, TO_NOTVICT);
      act("Você se curva diante de $N, que retribui da mesma forma.", FALSE, pupil1, 0, pupil2, TO_CHAR);
      act("Você se curva diante de $n, que retribui da mesma forma.", FALSE, pupil1, 0, pupil2, TO_VICT);
      break;

    case 3:
      act("$N grita com $n, enquanto $l cai no chão e solta a sua arma.", FALSE, pupil1, 0, mob, TO_NOTVICT);
      act("$n rapidamente pega sua arma.", FALSE, pupil1, 0, 0, TO_ROOM);
      act("$N grita com você enquanto você cai, perdendo sua arma.", FALSE, pupil1, 0, mob, TO_CHAR);
      send_to_char("Você rapidamente pega sua arma de novo.\r\n", pupil1);
      act("Você grita com $n, enquanto $l cai no chão, perdendo sua arma.", FALSE, pupil1, 0, mob, TO_VICT);
      break;

    case 4:
      act("$N trapaceia com $n, e golpeia $l pelas costas.", FALSE, pupil1, 0, pupil2, TO_NOTVICT);
      act("$N trapaceia com você, e golpeia você pelas costas.", FALSE, pupil1, 0, pupil2, TO_CHAR);
      act("Você trapaceia com $n, e rapidamente golpeia $l pelas costas.", FALSE, pupil1, 0, pupil2, TO_VICT);
      break;

    case 5:
      act("$n investe um golpe contra $N mas $N desvia habilidosamente.", FALSE, pupil1, 0, pupil2, TO_NOTVICT);
      act("Você investe um golpe contra $N mas $L desvia habilidosamente.", FALSE, pupil1, 0, pupil2, TO_CHAR);
      act("$n investe um golpe contra você, mas você habilidosamente desvia dele.", FALSE, pupil1, 0, pupil2, TO_VICT);
      break;

    case 6:
      act("$n desajeitadamente tenta chutar $N, mas erra.", FALSE, pupil1, 0, pupil2, TO_NOTVICT);
      act("Você erra grosseiramente um chute contra $N, sem direito a desculpas.", FALSE, pupil1, 0, pupil2, TO_CHAR);
      act("$n falha uma anormal tentativa grosseira de chutar você.", FALSE, pupil1, 0, pupil2, TO_VICT);
      break;

    default:
      send_to_char("Você mostra para seus alunos uma avançada técnica.\r\n", mob);
      act("$n mostra para seus alunos uma avançada técnica.", FALSE, mob, 0, 0, TO_ROOM);
      break;
  }

  return (FALSE);
}



/*
 * Common routine for the Castle Twins.
 */
SPECIAL(twin)
{
  Character *mob = me;

  if (!AWAKE(mob))
    return (FALSE);

  if (SPEC_EVENT == spEvDepart) {
    int dir = va_arg(ap, int);
    return (block_way(mob, dir, CASTLE_ITEM(49), EAST));
  }

  if (SPEC_EVENT == spEvPulse) {
    Character *king, *twin;
    const char *twinname;

    if ((king = find_npc_by_name(mob, "Rei Welmar")) != NULL) {
      if (!ch->master)
	CALL_COMMAND(mob, cmd_follow, "welmar");
      if (FIGHTING(king))
	do_npc_rescue(mob, king);
    }

    twinname = GET_MOB_VNUM(mob) == CASTLE_ITEM(20) ? "Tom" : "Tim";
    if ((twin = find_npc_by_name(mob, twinname)) != NULL)
      if (FIGHTING(twin) && 2 * GET_HIT(twin) < GET_HIT(mob))
	do_npc_rescue(mob, twin);

    if (GET_POS(mob) != POS_FIGHTING)
      banzaii(mob);
  }

  return (FALSE);
}


/*
 * Routine for the Cleaning Woman.
 * Picks up any trash she finds...
 */
SPECIAL(cleaning)
{
  Character *mob = me;
  Object *i;

  if (!AWAKE(mob) || GET_POS(mob) == POS_FIGHTING)
    return (FALSE);

  LIST_FOR(IN_ROOM(mob)->contents, i, l_content) {
    if (!is_trash(i))
      continue;

    if (GET_MOB_VNUM(mob) == CASTLE_ITEM(16))
      act("$n diz: 'Deus, ó Deus!  Eu tenho de demitir esta faxineira preguiçosa!'",
          FALSE, mob, 0, 0, TO_ROOM);

    perform_get_from_room(mob, i);
    return (TRUE);
  }

  return (FALSE);
}


/*
 * Routine: CastleGuard
 *
 * Standard routine for ordinary castle guards.
 */
SPECIAL(CastleGuard)
{
  if (!AWAKE(ch) || (GET_POS(ch) == POS_FIGHTING))
    return (FALSE);

  return (banzaii(ch));
}


/*
 * Routine: DicknDave
 *
 * Routine for the guards Dick and David.
 */
SPECIAL(DicknDavid)
{
  Character *mob = me;

  if (!AWAKE(mob))
    return (FALSE);

  if (SPEC_EVENT == spEvDepart) {
    int dir = va_arg(ap, int);
    return (block_way(mob, dir, CASTLE_ITEM(36), EAST));
  }

  if (GET_POS(mob) != POS_FIGHTING)
    banzaii(mob);

  return (0);
}


/*
 * Routine: peter
 * Routine for Captain of the Guards.
 */
SPECIAL(peter)
{
  Character *mob = me;
  Character *ch_guard = NULL;

  if (!AWAKE(mob) || GET_POS(mob) == POS_FIGHTING)
    return (FALSE);

  if (banzaii(mob))
    return (FALSE);

  if (!(number(0, 3)) && (ch_guard = find_guard(mob)))
    switch (number(0, 5)) {
      case 0:
	act("$N recupera rapidamente sua atenção no momento em que $n inspeciona $L.", FALSE, mob, 0, ch_guard, TO_NOTVICT);
	act("$N recupera rapidamente sua atenção no momento em que você inspeciona $L.", FALSE, mob, 0, ch_guard, TO_CHAR);
	act("Você recupera rapidamente a atenção no momento em que $n inspeciona você.", FALSE, mob, 0, ch_guard, TO_VICT);
	break;
      case 1:
	act("$N sente-se muito humilhad$R, no instante que $n berra com $L.", FALSE, mob, 0, ch_guard, TO_NOTVICT);
	act("$N sente-se muito humilhad$R no instante que você berra com $L.", FALSE, mob, 0, ch_guard, TO_CHAR);
	act("Você se sente muito humilhado no instante que $N berra com você.", FALSE, mob, 0, ch_guard, TO_VICT);
	break;
      case 2:
	act("$n fornece para $N algumas ordens reais.", FALSE, mob, 0, ch_guard, TO_NOTVICT);
	act("Você fornece para $N algumas ordens reais.", FALSE, mob, 0, ch_guard, TO_CHAR);
	act("$n fornece a você algumas ordens reais.", FALSE, mob, 0, ch_guard, TO_VICT);
	break;
      case 3:
	act("$n olha para você.", FALSE, mob, 0, ch_guard, TO_VICT);
	act("$n olha para $N.", FALSE, mob, 0, ch_guard, TO_NOTVICT);
	act("$n rosna: 'Estas botas precisam de polimento!'", FALSE, mob, 0, ch_guard, TO_ROOM);
	act("Você rosna com $N.", FALSE, mob, 0, ch_guard, TO_CHAR);
	break;
      case 4:
	act("$n olha para você.", FALSE, mob, 0, ch_guard, TO_VICT);
	act("$n olha para $N.", FALSE, mob, 0, ch_guard, TO_NOTVICT);
	act("$n rosna: 'Arrume seu colarinho!'", FALSE, mob, 0, ch_guard, TO_ROOM);
	act("Você rosna com $N.", FALSE, mob, 0, ch_guard, TO_CHAR);
	break;
      default:
	act("$n olha para você.", FALSE, mob, 0, ch_guard, TO_VICT);
	act("$n olha para $N.", FALSE, mob, 0, ch_guard, TO_NOTVICT);
	act("$n rosna: 'Esta armadura de correntes parece enferrujada!  LIMPE-A !!!'", FALSE, mob, 0, ch_guard, TO_ROOM);
	act("Você rosna com $N.", FALSE, mob, 0, ch_guard, TO_CHAR);
	break;
    }

  return (FALSE);
}


/*
 * Procedure for Jerry and Michael in x08 of King's Castle.
 * Code by Sapowox modified by Pjotr.(Original code from Master)
 */
SPECIAL(jerry)
{
  Character *mob = me;
  Character *gambler1, *gambler2 = NULL, *tch;

  if (!AWAKE(mob) || (GET_POS(mob) == POS_FIGHTING))
    return (FALSE);

  if (banzaii(mob) || number(0, 2))
    return (FALSE);

  if (!(gambler1 = mob))
    return (FALSE);

  if (!(gambler2 = find_npc_by_name(mob, "Michael")))
    return (FALSE);

  if (FIGHTING(gambler1) || FIGHTING(gambler2))
    return (FALSE);

  if (number(0, 1)) {
    tch = gambler1;
    gambler1 = gambler2;
    gambler2 = tch;
  }

  switch (number(0, 5)) {
    case 0:
      act("$n joga os dados e, alegre, grita alto com o resultado.", FALSE, gambler1, 0, gambler2, TO_NOTVICT);
      act("Você joga os dados e grita: GRANDE!", FALSE, gambler1, 0, gambler2, TO_CHAR);
      act("$n grita alto enquanto $l joga os dados.", FALSE, gambler1, 0, gambler2, TO_VICT);
      break;
    case 1:
      act("$n amaldiçoa a Deusa da Sorte veementemente quando $l vê a jogada de $N.", FALSE, gambler1, 0, gambler2, TO_NOTVICT);
      act("Você amaldiçoa a Deusa da Sorte quando $N joga.", FALSE, gambler1, 0, gambler2, TO_CHAR);
      act("$n pragueja irritadamente. Você está com sorte!", FALSE, gambler1, 0, gambler2, TO_VICT);
      break;
    case 2:
      act("$n suspira alto e dá para $N um pouco de ouro.", FALSE, gambler1, 0, gambler2, TO_NOTVICT);
      act("Você suspira alto pela dor de ter que dar para $N um pouco de ouro.", FALSE, gambler1, 0, gambler2, TO_CHAR);
      act("$n suspira alto no instante em que $l lhe dá seu justo prêmio pela vitória.", FALSE, gambler1, 0, gambler2, TO_VICT);
      break;
    case 3:
      act("$n sorri chei$r de remorso quando a jogada de $N supera a d$l.", FALSE, gambler1, 0, gambler2, TO_NOTVICT);
      act("Você sorri tristemente quando você vê que $N vence você. Novamente.", FALSE, gambler1, 0, gambler2, TO_CHAR);
      act("$n sorri chei$r de remorso quando sua jogada supera a d$l.", FALSE, gambler1, 0, gambler2, TO_VICT);
      break;
    case 4:
      act("$n, excitad$r, segue a jogada com seus olhos.", FALSE, gambler1, 0, gambler2, TO_NOTVICT);
      act("Você excitadamente segue a jogada com seus olhos.", FALSE, gambler1, 0, gambler2, TO_CHAR);
      act("$n, excitad$r, segue a jogada com seus olhos.", FALSE, gambler1, 0, gambler2, TO_VICT);
      break;
    default:
      act("$n diz 'Bem, minha sorte tem de mudar logo', no momento em que $l balança os dados.", FALSE, gambler1, 0, gambler2, TO_NOTVICT);
      act("Você diz 'Bem, minha sorte tem de mudar logo' e balança os dados.", FALSE, gambler1, 0, gambler2, TO_CHAR);
      act("$n diz 'Bem, minha sorte tem de mudar logo', no momento em que $l balança os dados.", FALSE, gambler1, 0, gambler2, TO_VICT);
      break;
  }
  return (FALSE);
}
