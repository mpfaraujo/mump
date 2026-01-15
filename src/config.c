/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: config.c
 *  Usage: Configuration of various aspects of CircleMUD operation
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#define CONFIG_C

#include "common.h"
#include "room.h"

#define YES	TRUE
#define NO	FALSE

/*
 * Below are several constants which you can change to alter certain aspects
 * of the way CircleMUD acts.  Since this is a .c file, all you have to do
 * to change one of the constants (assuming you keep your object files around)
 * is change the constant in this file and type 'make'.  Make will recompile
 * this file and relink; you don't have to wait for the whole thing to
 * recompile as you do if you change a header file.
 *
 * I realize that it would be slightly more efficient to have lots of
 * #defines strewn about, so that, for example, the autowiz code isn't
 * compiled at all if you don't want to use autowiz.  However, the actual
 * code for the various options is quite small, as is the computational time
 * in checking the option you've selected at run-time, so I've decided the
 * convenience of having all your options in this one file outweighs the
 * efficency of doing it the other way.
 *
 */

/****************************************************************************/
/****************************************************************************/


/* GAME PLAY OPTIONS */

/*
 * pk_allowed sets the tone of the entire game.  If pk_allowed is set to
 * NO, then players will not be allowed to kill, summon, charm, or sleep
 * other players, as well as a variety of other "asshole player" protections.
 * However, if you decide you want to have an all-out knock-down drag-out
 * PK Mud, just set pk_allowed to YES - and anything goes.
 */
int pk_allowed = YES;

/*
 * pk_flag sets if the killer flag should be set even if pk is allowed.
 * WARNING: YOU MUST SET pk_flag to YES when pk_allowed is NO.
 */
int pk_flag = YES;

/* is playerthieving allowed? */
int pt_allowed = YES;

/* -- jr - 03/07/99
 * pt_flag sets if the thief will receive THIEF flag if they has been
 * discovered stealing other people.
 */
int pt_flag = YES;

/* number of tics (usually 75 seconds) before PC/NPC corpses decompose */
int max_npc_corpse_time = 5;
int max_pc_corpse_time = 168;

/* How many ticks before a player is sent to the void or idle-rented. */
int idle_void = 8;
int idle_rent_time = 48;

/* This level and up is immune to idling, LVL_IMPL+1 will disable it. */
int idle_max_level = LVL_DEMIGOD;

/* "okay" etc. */
const char *OK = "Pronto.\r\n";
const char *NOPERSON = "Ninguém com esse nome aqui.\r\n";
const char *NOEFFECT = "Aparentemente, nada aconteceu.\r\n";


/****************************************************************************/
/****************************************************************************/


/* RENT/CRASHSAVE OPTIONS */

/*
 * Should the MUD allow you to 'rent' for free?  (i.e. if you just quit,
 * your objects are saved at no cost, as in Merc-type MUDs.)
 */
/* -- jr - 22/07/99
 * To keep the god's sanity, I change it to YES.
 */
int free_rent = YES;

/* maximum number of items players are allowed to rent */
int max_obj_save = 45;

/* receptionist's surcharge on top of item costs */
int min_rent_cost = 250;

/*
 * Should the game automatically save people?  (i.e., save player data
 * every 4 kills (on average), and Crash-save as defined below.  This
 * option has an added meaning past bpl13.  If auto_save is YES, then
 * the 'save' command will be disabled to prevent item duplication via
 * game crashes.
 */
int auto_save = YES;

/*
 * if auto_save (above) is yes, how often (in minutes) should the MUD
 * Crash-save people's objects?   Also, this number indicates how often
 * the MUD will Crash-save players' houses.
 */
int autosave_time = 5;


/****************************************************************************/
/****************************************************************************/


/* GAME OPERATION OPTIONS */

/* maximum number of players allowed before game starts to turn people away */
int max_playing = 200;

/* maximum size of bug, typo and idea files in bytes (to prevent bombing) */
int max_filesize = 50000;

/* maximum number of password attempts before disconnection */
int max_bad_pws = 3;


const char *WELC_MESSG =
"\r\n"
"Bem vindo a Vitália, talvez sua visita aqui seja... Interessante.\r\n"
"\r\n";

const char *START_MESSG =
"Bem vindo.  Este é o seu novo personagem no Mundo de Vitália!  Agora você\r\n"
"pode acumular riquezas, ganhar experiências, encontrar armas e equipamentos,\r\n"
"e muito mais, explorando esse fascinante mundo.\r\n\r\n";
