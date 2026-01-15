/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: fight.h
 *  Usage: Fight related variables and functions prototypes
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef FIGHT_H
#define FIGHT_H

/* Constants ________________________________________________________________ */
#define MAX_MESSAGES		60

/* Enums ____________________________________________________________________ */

/* Structures _______________________________________________________________ */
struct msg_type {
   char	*attacker_msg;		/* message to attacker			 */
   char	*victim_msg;		/* message to victim			 */
   char	*room_msg;		/* message to room			 */
};

struct message_type {
   struct msg_type die_msg;	/* messages when death			 */
   struct msg_type miss_msg;	/* messages when miss			 */
   struct msg_type hit_msg;	/* messages when hit			 */
   struct msg_type god_msg;	/* messages when hit on god		 */
   struct message_type *next;	/* to next messages of this kind.	 */
};

struct message_list {
   int	a_type;			/* Attack type				 */
   int	number_of_attacks;	/* How many attack messages		 */
   struct message_type *msg;	/* List of messages.			 */
};


/* Variable prototypes ______________________________________________________ */
#ifndef FIGHT_C
extern struct message_list fight_messages[MAX_MESSAGES];
extern lh_Character_t combat_list;
#endif

/* Function prototypes ______________________________________________________ */
void appear(Character *);
int compute_armor_class(Character *);
int compute_thaco(Character *);
int attacks_per_round(Character *);
void load_messages(void);
void destroy_messages(void);
void update_pos(Character *);
void check_killer(Character *, Character *);
void set_fighting(Character *, Character *, skill_t skill);
void stop_fighting(Character *);
void make_corpse(Character *);
void junk_corpse(Character *);
void change_alignment(Character *, Character *);
void death_cry(Character *);
void raw_kill(Character *, int);
void fake_kill(Character *);
void die(Character *, int);
void perform_group_gain(Character *, int, Character *);
void group_gain(Character *, Character *);
void solo_gain(Character *, Character *);
char *replace_string(const char *, const char *, const char *, const char *, const char *, const char *);
void dam_message(int, Character *, Character *, int);
int skill_message(int, Character *, Character *, int);
int damage(Character *, Character *, int, int);
void hit(Character *, Character *, int);
void perform_violence(void);
int get_weapon_prof(Character *, Object *);
int get_nighthammer(Character *, bool);
int fightcmp(Character *, Character *);


#endif	/* FIGHT_H */
