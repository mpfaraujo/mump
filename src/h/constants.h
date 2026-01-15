/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: constants.h
 *  Usage: Header file for numeric and string contants used by the MUD
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef CONSTANTS_H
#define CONSTANTS_H

/* Structures _______________________________________________________________ */
struct dex_skill_type {
   signed short p_pocket;
   signed short p_locks;
   signed short traps;
   signed short sneak;
   signed short hide;
   signed short seize;
};

struct dex_app_type {
   signed short reaction;
   signed short miss_att;
   signed short defensive;
};

struct str_app_type {
   signed short tohit;    /* To Hit (THAC0) Bonus/Penalty        */
   signed short todam;    /* Damage Bonus/Penalty                */
   signed short carry_w;  /* Maximum weight that can be carrried */
   signed short wield_w;  /* Maximum weight that can be wielded  */
};

struct wis_app_type {
   char bonus;       /* how many practices player gains per lev */
};

struct int_app_type {
   char learn;       /* how many % a player learns a spell/skill */
};

struct con_app_type {
   signed short hitp;
   signed short shock;
};

struct weapon_prof_data {
   short to_hit;
   short to_dam;
   short to_ac;
   short num_of_attacks;
};

struct nighthammer_data {
   short to_hit;
   short to_dam;
   short to_ac;
};


/* Prototypes _______________________________________________________________ */
#ifndef CONSTANTS_C
extern const char *fill[];
extern const char *reserved[];
extern const char *channel_types[];
extern const char *genders[];
extern const char *connected_types[];
extern const char *conn_types[];
extern const char *descriptor_bits[];
extern const char *term_types[];
extern const char *where[];
extern const char *hit_types[];
extern const char *drinks[];
extern const char *drinknames[];
extern const char *color_liquid[];
extern const char *fullness[];
extern const char *npc_class_types[];
extern const char *weekdays[];
extern const char *month_name[];
extern const char imm_color[10];
extern const struct str_app_type str_app[];
extern const struct dex_skill_type dex_app_skill[];
extern const struct dex_app_type dex_app[];
extern const struct con_app_type con_app[];
extern const struct int_app_type int_app[];
extern const struct wis_app_type wis_app[];
extern const struct weapon_prof_data wpn_prof[];
extern const struct nighthammer_data nighthammer_info[];
extern int rev_dir[];
extern int movement_loss[];
extern int drink_aff[][3];
#endif /* CONSTANTS_C */

#endif /* CONSTANTS_H */
