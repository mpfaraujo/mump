/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: constants.c
 *  Usage: Numeric and string contants used by the MUD
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#define CONSTANTS_C
#include "common.h"
#include "constants.h"
#include "room.h"		/* For NORTH, SOUTH, etc... */

/* Fill/reserved words */
const char *fill[] = {
  /* pt */
  "em",
  "de",
  "com",
  "no",
  "na",
  "para",
  /* en */
  "in",
  "from",
  "with",
  "the",
  "on",
  "at",
  "to",
  NULL
};

const char *reserved[] = {
  /* pt */
  "um",
  "uma",
  "eu",
  "mim",
  "tudo",
  "todos",
  "todas",
  "algo",
  "alguem",
  "alguém",
  "sala",
  /* en */
  "a",
  "an",
  "self",
  "me",
  "all",
  "room",
  "someone",
  "something",
  NULL
};


/*
 * CHANNEL_x
 */
const char *channel_types[] =
{
  "SAY",
  "EMOTE",
  "TELL",
  "WHISPER",
  "ASK",
  "GROUP",
  "QUEST",
  "SHOUT",
  "GOSSIP",
  "AUCTION",
  "GRATS",
  "CLAN",
  "PRAY",
  "WIZNET",
  NULL
};


/*
 * SEX_x
 * Not used in sprinttype() so no \n
 */
const char *genders[] =
{
  "neutro",
  "masculino",
  "feminino",
  NULL
};


/* CON_x */
const char *connected_types[] = {
  "Playing",		// CON_PLAYING
  "Connecting",		// CON_CONNECTING
  "Disconnecting",	// CON_CLOSE
  "Disconnecting",	// CON_DISCONNECT
  "Disconnecting",	// CON_REJECT
  "ANSI Detect",	// CON_DETANSI
  "NS Lookup",		// CON_NSLOOKUP
  "Ident Lookup",	// CON_IDENTLOOKUP   -- unused --
  "Get name",		// CON_GET_NAME
  "Get password",	// CON_PASSWORD
  "Get new name",	// CON_NEW_NAME
  "Confirm name",	// CON_NAME_CNFRM
  "Select sex",		// CON_QSEX
  "Select class",	// CON_QCLASS
  "Get e-mail",		// CON_EMAIL
  "E-mail lookup",      // CON_EMAIL_NSLK
  "Confirm e-mail",	// CON_EMAIL_CNFRM
  "Get new PW",		// CON_NEWPASSWD
  "Confirm new PW",	// CON_CNFPASSWD
  "Rerolling",		// CON_REROLL
  "Terminating",	// CON_TERMINATE
  "Press ENTER",	// CON_PAUSE
  "Main Menu",		// CON_MENU
  "Get descript.",	// CON_EXDESC
  "Changing PW 1",	// CON_CHPWD_GETOLD
  "Changing PW 2",	// CON_CHPWD_GETNEW
  "Changing PW 3",	// CON_CHPWD_VRFY
  "Change e-mail",	// CON_CHEMAIL
  "Ch E-mail lk",	// CON_CHEMAIL_NSLK
  "Self-Delete 1",	// CON_DELCNF1
  "Self-Delete 2",	// CON_DELCNF2
  NULL
};


/* -- jr - Mar06/2000 */
const char *conn_types[] = {
  "PLAY",	// CON_PLAYING
  "CONN",	// CON_CONNECTING
  "DISC",	// CON_CLOSE
  "DISC",	// CON_DISCONNECT
  "DISC",	// CON_REJECT
  "INIT",	// CON_DETANSI
  "NSLK",	// CON_NSLOOKUP
  "IDLK",	// CON_IDENTLOOKUP   -- unused --
  "NAME",	// CON_GET_NAME
  "PASS",	// CON_PASSWORD
  "NEW",	// CON_NEW_NAME
  "NEW",	// CON_NAME_CNFRM
  "NEW",	// CON_QSEX
  "NEW",	// CON_QCLASS
  "NEW",	// CON_EMAIL
  "NEW",	// CON_EMAIL_NSLK
  "NEW",	// CON_EMAIL_CNFRM
  "NEW",	// CON_NEWPASSWD
  "NEW",	// CON_CNFPASSWD
  "RERL",	// CON_REROLL
  "TERM",	// CON_TERMINATE
  "MENU",	// CON_PAUSE
  "MENU",	// CON_MENU
  "DSCR",	// CON_EXDESC
  "CHPW",	// CON_CHPWD_GETOLD
  "CHPW",	// CON_CHPWD_GETNEW
  "CHPW",	// CON_CHPWD_VRFY
  "CHEM",	// CON_CHEMAIL
  "CHEM",	// CON_CHEMAIL_NSLK
  "DEL",	// CON_DELCNF1
  "DEL",	// CON_DELCNF2
  NULL
};


/* DSC_x */
const char *descriptor_bits[] = {
  "BLOCKING",
  "AFK",
  "LOCK",
  "CACHEFULL",
  "LOGGED",
  "ANSI",
  "PAUSE",
  NULL
};


/* TERM_x */
const char *term_types[] = {
  "ANSI",
  "XTERM",
  "DOSANSI",
  NULL
};


/*
 * WEAR_x - for eq list
 * Not used in sprinttype() so no \n.
 */
const char *where[] = {
  "Como luz:          ",
  "No dedo:           ",
  "No dedo:           ",
  "No pescoço:        ",
  "No pescoço:        ",
  "No corpo:          ",
  "Na cabeça:         ",
  "Nas pernas:        ",
  "Nos pés:           ",
  "Nas mãos:          ",
  "Nos braços:        ",
  "Como escudo:       ",
  "Sobre o corpo:     ",
  "Sobre a cintura:   ",
  "No pulso direito:  ",
  "No pulso esquerdo: ",
  "Empunhando:        ",
  "Segurando:         ",
  "Como asas:         ",
  "Na orelha:         ",
  "Na orelha:         ",
  "No rosto:          ",
  "No nariz:          "
};


/* Hit type */
const char *hit_types[] = {
  "hit",
  "sting",
  "whip",
  "slash",
  "bite",
  "bludgeon",
  "crush",
  "pound",
  "claw",
  "maul",
  "thrash",
  "pierce",
  "blast",
  "punch",
  "stab",
  NULL
};


/* LIQ_x */
/* -- jr - Apr 02, 2000 * translation */
const char *drinks[] =
{
  "água",
  "cerveja",
  "vinho",
  "chopp",
  "chopp escuro",
  "uísque",
  "limonada",
  "rabo-de-galo",
  "especialidade local",
  "saliva",
  "leite",
  "chá",
  "café",
  "sangue",
  "água salgada",
  "água cristalina",
  "néctar",
  NULL
};


/* one-word alias for each drink */
/* -- jr - Apr 02, 2000 * translation */
const char *drinknames[] =
{
  "agua",
  "cerveja",
  "vinho",
  "chopp",
  "chopp",
  "uisque",
  "limonada",
  "rabo-de-galo",
  "especialidade",
  "saliva",
  "leite",
  "cha",
  "cafe",
  "sangue",
  "agua",
  "agua",
  "nectar",
  NULL
};


/* effect of drinks on hunger, thirst, and drunkenness -- see values.doc */
int drink_aff[][3] = {
  {0, 1, 10},
  {3, 2, 5},
  {5, 2, 5},
  {2, 2, 5},
  {1, 2, 5},
  {6, 1, 4},
  {0, 1, 8},
  {10, 0, 0},
  {3, 3, 3},
  {0, 4, -8},
  {0, 3, 6},
  {0, 1, 6},
  {0, 1, 6},
  {0, 2, -1},
  {0, 1, -2},
  {0, 0, 13},
  {0, 2, 9}
};


/* color of the various drinks */
/* -- jr - 10/06/99 */
const char *color_liquid[] =
{
  "claro",
  "marrom",
  "claro",
  "marrom",
  "escuro",
  "amarelo",
  "vermelho",
  "verde",
  "claro",
  "verde claro",
  "branco",
  "marrom",
  "preto",
  "vermelho",
  "claro",
  "claro e cristalino",
  "dourado e cristalino",
  NULL
};


/*
 * level of fullness for drink containers
 * Not used in sprinttype() so no \n.
 */
/* -- jr - 10/06/99 */
const char *fullness[] =
{
  "menos da metade cheio",
  "cheio até a metade",
  "mais da metade cheio",
  "cheio"
};

const char imm_color[10] = {
  'w', 'w', 'w', 'c', 'C', 'b', 'B', 'g', 'G', 'Y'
};


/* str, int, wis, dex, con applies **************************************/


/* [ch] strength apply (all) */
const struct str_app_type str_app[] = {
  {-5, -4, 0, 0},	/* str = 0 */
  {-5, -4, 3, 1},	/* str = 1 */
  {-3, -2, 3, 2},
  {-3, -1, 10, 3},
  {-2, -1, 25, 4},
  {-2, -1, 55, 5},	/* str = 5 */
  {-1, 0, 80, 6},
  {-1, 0, 90, 7},
  {0, 0, 100, 8},
  {0, 0, 100, 9},
  {0, 0, 115, 10},	/* str = 10 */
  {0, 0, 115, 11},
  {0, 0, 140, 12},
  {0, 0, 140, 13},
  {0, 0, 170, 14},
  {0, 0, 170, 15},	/* str = 15 */
  {0, 1, 195, 16},
  {1, 1, 220, 18},
  {1, 2, 255, 20},      /* str = 18 */
  {3, 7, 640, 40},
  {3, 8, 800, 40},	/* str = 20 */
  {4, 9, 1000, 40},
  {4, 10, 1500, 40},
  {5, 11, 1750, 40},
  {6, 12, 2000, 40},
  {7, 14, 2250, 40},	/* str = 25 */
  {1, 3, 280, 22},	/* str = 18/0 - 18-50 */
  {2, 3, 305, 24},	/* str = 18/51 - 18-75 */
  {2, 4, 330, 26},	/* str = 18/76 - 18-90 */
  {2, 5, 380, 28},	/* str = 18/91 - 18-99 */
  {3, 6, 480, 30}	/* str = 18/100 */
};



/* [dex] skill apply (thieves only) */
const struct dex_skill_type dex_app_skill[] = {
// pkt, lck, trp, snk, hid, sze
  {-99, -99, -90, -99, -60, -99},	/* dex = 0 */
  {-90, -90, -60, -90, -50, -90},	/* dex = 1 */
  {-80, -80, -40, -80, -45, -90},
  {-70, -70, -30, -70, -40, -90},
  {-60, -60, -30, -60, -35, -90},
  {-50, -50, -20, -50, -30, -80},	/* dex = 5 */
  {-40, -40, -20, -40, -25, -80},
  {-30, -30, -15, -30, -20, -70},
  {-20, -20, -15, -20, -15, -60},
  {-15, -10, -10, -20, -10, -50},
  {-10,  -5, -10, -15,  -5, -40},	/* dex = 10 */
  { -5,   0,  -5, -10,   0, -30},
  {  0,   0,   0,  -5,   0, -20},
  {  0,   0,   0,   0,   0, -15},
  {  0,   0,   0,   0,   0, -10},
  {  0,   0,   0,   0,   0,  -5},	/* dex = 15 */
  {  0,   5,   0,   0,   0,   0},
  {  5,  10,   0,   5,   5,   0},
  { 10,  15,   5,  10,  10,   5},	/* dex = 18 */
  { 15,  20,  10,  15,  15,  10},
  { 15,  20,  10,  15,  15,  10},	/* dex = 20 */
  { 20,  25,  10,  15,  20,  15},
  { 20,  25,  15,  20,  20,  15},
  { 25,  25,  15,  20,  20,  20},
  { 25,  30,  15,  25,  25,  20},
  { 25,  30,  15,  25,  25,  25}	/* dex = 25 */
};



/* [dex] apply (all) */
const struct dex_app_type dex_app[] = {
  {-7, -7, 6},		/* dex = 0 */
  {-6, -6, 5},		/* dex = 1 */
  {-4, -4, 5},
  {-3, -3, 4},
  {-2, -2, 3},
  {-1, -1, 2},		/* dex = 5 */
  {0, 0, 1},
  {0, 0, 0},
  {0, 0, 0},
  {0, 0, 0},
  {0, 0, 0},		/* dex = 10 */
  {0, 0, 0},
  {0, 0, 0},
  {0, 0, 0},
  {0, 0, 0},
  {0, 0, -1},		/* dex = 15 */
  {1, 1, -2},
  {2, 2, -3},
  {2, 2, -4},		/* dex = 18 */
  {3, 3, -4},
  {3, 3, -5},		/* dex = 20 */
  {4, 4, -5},
  {4, 4, -6},
  {4, 4, -6},
  {5, 5, -7},
  {5, 5, -7}		/* dex = 25 */
};



/* [con] apply (all) */
const struct con_app_type con_app[] = {
  {-4, 20},		/* con = 0 */
  {-3, 25},		/* con = 1 */
  {-2, 30},
  {-2, 35},
  {-1, 40},
  {-1, 45},		/* con = 5 */
  {-1, 50},
  {0, 55},
  {0, 60},
  {0, 65},
  {0, 70},		/* con = 10 */
  {0, 75},
  {0, 80},
  {0, 85},
  {0, 88},
  {1, 90},		/* con = 15 */
  {2, 95},
  {2, 97},
  {3, 99},		/* con = 18 */
  {3, 99},
  {4, 99},		/* con = 20 */
  {5, 99},
  {5, 99},
  {5, 99},
  {6, 99},
  {6, 99}		/* con = 25 */
};



/* [int] apply (all) */
const struct int_app_type int_app[] = {
  {3},		/* int = 0 */
  {5},		/* int = 1 */
  {7},
  {8},
  {9},
  {10},		/* int = 5 */
  {11},
  {12},
  {13},
  {15},
  {17},		/* int = 10 */
  {19},
  {22},
  {25},
  {30},
  {35},		/* int = 15 */
  {40},
  {45},
  {50},		/* int = 18 */
  {53},
  {55},		/* int = 20 */
  {56},
  {57},
  {58},
  {59},
  {60}		/* int = 25 */
};


/* [wis] apply (all) */
const struct wis_app_type wis_app[] = {
  {0},	/* wis = 0 */
  {0},  /* wis = 1 */
  {0},
  {0},
  {0},
  {0},  /* wis = 5 */
  {0},
  {0},
  {0},
  {0},
  {0},  /* wis = 10 */
  {0},
  {2},
  {2},
  {3},
  {3},  /* wis = 15 */
  {3},
  {4},
  {5},	/* wis = 18 */
  {6},
  {6},  /* wis = 20 */
  {6},
  {6},
  {7},
  {7},
  {7}  /* wis = 25 */
};


const char *npc_class_types[] = {
  "Normal",
  "Undead",
  NULL
};


int rev_dir[] =
{
 /* North */  SOUTH,
 /* East  */  WEST,
 /* South */  NORTH,
 /* West  */  EAST,
 /* Up    */  DOWN,
 /* Down  */  UP,
 /* NW    */  SOUTHEAST,
 /* NE    */  SOUTHWEST,
 /* SE    */  NORTHWEST,
 /* SW    */  NORTHEAST,
};


int movement_loss[] =
{
  1,	/* Inside     */
  1,	/* City       */
  2,	/* Field      */
  3,	/* Forest     */
  4,	/* Hills      */
  6,	/* Mountains  */
  4,	/* Swimming   */
  1,	/* Unswimable */
  5,	/* Underwater */
  1,	/* Flying     */
  6	/* Climbing   */
};


const char *weekdays[] = {
  "Dia da Lua",
  "Dia do Touro",
  "Dia da Decepção",
  "Dia do Trovão",
  "Dia da Liberdade",
  "dia dos Grandes Deuses",
  "Dia do Sol"
};


const char *month_name[] = {
  "Mês do Inverno",		/* 0 */
  "Mês do Lobo do Inverno",
  "Mês do Gelo Gigante",
  "Mês dos Velhos Poderes",
  "Mês do Grande Esforço",
  "Mês da Primavera",
  "Mês da Natureza",
  "Mês da Futilidade",
  "Mês do Dragão",
  "Mês do Sol",
  "Mês do Calor",
  "Mês da Batalha",
  "Mês da Escuridão",
  "Mês das Sombras",
  "Mês das Longas Sombras",
  "Mês da Velha Escuridão",
  "Mês da Grande Maldade"
};


/* -- jr - 24/08/99 * Weapon Proficiences */
const struct weapon_prof_data wpn_prof[] = {
  { 0,  0,  0,  0},  /* not warriors or non-learned weapons */
  { 1,  0,  0,  0},  /* prof <= 20   */
  { 2,  1,  0,  0},  /* prof <= 40   */
  { 3,  2,  0,  0},  /* prof <= 60   */
  { 4,  3,  0,  1},  /* prof <= 80   */
  { 5,  4, -1,  2},  /* prof <= 85   */
  { 6,  5, -1,  2},  /* prof <= 90   */
  { 7,  6, -2,  3},  /* prof <= 95   */
  { 8,  7, -2,  3},  /* prof <= 99   */
  { 9,  9, -3,  4},  /* prof == 100  */
  {-2, -2,  0,  0}   /* prof == 0    */
};


/* -- jr - Oct 07, 2001 */
const struct nighthammer_data nighthammer_info[] = {
 /* HIT, DAM, AC  */
  {   0,   0,   0 },	/* mod = 0 */
  {   0,   0,  -1 },	/* mod = 1 */
  {   1,   0,  -2 },	/* mod = 2 */
  {   1,   1,  -3 },	/* mod = 3 */
  {   1,   1,  -4 },	/* mod = 4 */
  {   2,   1,  -6 },	/* mod = 5 */
  {   2,   2,  -8 },	/* mod = 6 */
  {   2,   2, -10 },	/* mod = 7 */
  {   2,   2, -12 }	/* mod = 8 */
};
