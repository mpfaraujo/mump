/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: filepath.h
 *  Usage: header for directory configs
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

/*
 * NOTE: All these paths are relative to lib directory, or that specified
 * with -d command-line argument.
 */

/* Directories ______________________________________________________________ */
#define DIR_ETC		"etc/"		// Server configuration
#define DIR_IPC		"ipc/"		// Inter-process communications
#define DIR_TEXT	"text/"		// Text files
#define DIR_VAR		"var/"		// Server run-time files
#define DIR_WORLD	"world/"	// World files

#define DIR_INTRO	DIR_TEXT"intro/"	// Intro text files
#define DIR_HELP	DIR_TEXT"help/"		// Help files
#define DIR_TEXTEMAIL	DIR_TEXT"email/"	// Email source files

#define DIR_PLAYER	DIR_VAR			// Player files
#define DIR_HOUSE	DIR_VAR"house/"		// House files
#define DIR_BOARD	DIR_VAR"board/"		// Board files
#define DIR_EMAIL	DIR_VAR"email/"		// E-mail queue
#define DIR_CLAN	DIR_VAR"clan/"		// Clan files

#define DIR_PLROBJS	DIR_PLAYER"plrobjs/"	// Player rent files
#define DIR_PLRALIAS	DIR_PLAYER"plralias/"	// Player aliases files
#define DIR_PLRTEXT	DIR_PLAYER"plrtext/"	// Player text-fields files
#define DIR_PLRMAIL	DIR_PLAYER"plrmail/"	// Player mail files

/* Prefixes _________________________________________________________________ */
#define WLD_PREFIX	DIR_WORLD"wld/"		// room definitions
#define MOB_PREFIX	DIR_WORLD"mob/"		// monster prototypes
#define OBJ_PREFIX	DIR_WORLD"obj/"		// object prototypes
#define ZON_PREFIX	DIR_WORLD"zon/"		// zon defs & command tables
#define SHP_PREFIX	DIR_WORLD"shp/"		// shop definitions
#define SPC_PREFIX	DIR_WORLD"spc/"		// specproc definitions
#define HOME_PREFIX	DIR_WORLD"home/"	// hometown definitions

/* Sufixes __________________________________________________________________ */
#define SUF_OBJS	"objs"
#define SUF_ALIAS	"alias"
#define SUF_TEXT	"text"
#define SUF_MAIL	"mail"
#define SUF_CLAN	"clan"
#define SUF_HOUSE	"house"
#define SUF_BOARD	"board"

/* Files ____________________________________________________________________ */
#define FILE_CREDITS	DIR_TEXT"credits"	// credits command
#define FILE_NEWS	DIR_TEXT"news"		// news command
#define FILE_MOTD	DIR_TEXT"motd"		// motd for mortals
#define FILE_IMOTD	DIR_TEXT"imotd"		// motd for immortals
#define FILE_MENU	DIR_TEXT"menu"		// main menu logo
#define FILE_INFO	DIR_TEXT"info"		// info command
#define FILE_GREETINGS	DIR_TEXT"greetings"	// greetings
#define FILE_BACKGROUND	DIR_TEXT"background"	// background story
#define FILE_POLICIES	DIR_TEXT"policies"	// mortal policies
#define FILE_HANDBOOK	DIR_TEXT"handbook"	// immortal policies
#define FILE_CLANPOL	DIR_TEXT"clan-policies"	// clan policies
#define FILE_INTRO_1	DIR_INTRO"get-name"
#define FILE_INTRO_2	DIR_INTRO"get-class"
#define FILE_INTRO_3	DIR_INTRO"get-email"
#define FILE_INTRO_4	DIR_INTRO"get-passwd"
#define FILE_INTRO_5	DIR_INTRO"wait-email"
#define FILE_INTRO_6	DIR_INTRO"first-conn"
#define FILE_REBEGIN	DIR_INTRO"rebegin"
#define FILE_HELP_MAIN	DIR_HELP"main"		// main help page
#define FILE_EMAIL_APPROVE	DIR_TEXTEMAIL "approve"
#define FILE_EMAIL_REJECT	DIR_TEXTEMAIL "reject"
#define FILE_EMAIL_CHPASS	DIR_TEXTEMAIL "chpass"
#define FILE_EMAIL_FILE1	DIR_TEXTEMAIL "file1"

#define FILE_IDEA	DIR_VAR"ideas"		// idea command
#define FILE_TYPO	DIR_VAR"typos"		// typo command
#define FILE_BUG	DIR_VAR"bugs"		// bug command
#define FILE_PRAY	DIR_VAR"pray"		// pray channel
#define FILE_MESSAGES	DIR_ETC"messages"	// damage messages
#define FILE_SOCIALS	DIR_ETC"socials.bx"	// social acts
#define FILE_XNAME	DIR_ETC"xnames"		// invalid name substrings
#define FILE_XUSERS	DIR_ETC"email-xusers"	// invalid email users
#define FILE_XHOSTS	DIR_ETC"email-xhosts"	// invalid email hosts

#define FILE_PLAYER	DIR_PLAYER"players"	// player database
#define FILE_BAN	DIR_VAR"banlist"	// siteban system
#define FILE_HOUSELIST	DIR_HOUSE"houses"	// house system
#define FILE_WTMP	DIR_VAR"wtmp"		// wtmp-last system

#define FILE_FASTBOOT	"../.fastboot"		// autorun: boot without sleep
#define FILE_KILLSCRIPT	"../.killscript"	// autorun: shut mud down
#define FILE_PAUSE	"../pause"		// autorun: don't restart mud

#define FILE_INDEX	"index"			// index of world files
#define FILE_MINI_INDEX	"index.mini"		// ... and for mini-mud-mode

#define LOCK_SERVER	".lock"			// lockfile for vitalia server
