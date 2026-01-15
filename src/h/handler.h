/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: handler.h
 *  Usage: header file: prototypes of handling and utility functions
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

/* utility */
char *firstname(const char *);
int isname(const char *, const char *);
int single_isname(const char *, const char *);
int comp_isname(char *, const char *);
int isexactname(const char *, const char *);
int get_number(char **);

/* handling the affected-structures */
struct affected_type;
void affect_modify(Character *, char, signed char, affect_bit_t, bool);
void affect_total(Character *);
void affect_to_char(Character *, ChAffection *);
void affect_remove(Character *, ChAffection *);
void affect_from_char(Character *, int);
void one_affect_update(Character *, int);
void affect_update(void);
bool affected_by_spell(Character *, int);
void affect_join(Character *, ChAffection *, bool, bool, bool, bool);

int check_breath(Character *);
int check_fly(Character *);
void check_characters(void);

void char_from_room(Character *);
void char_to_room(Character *, Room *);
Room *empty_jail(Character *);
int apply_ac(Character *, int);
int invalid_align(Character *, Object *);
void equip_char(Character *, Object *, int, int);
Object *unequip_char(Character *, int);
Object *get_obj_in_list_proto(const ObjProto *, lh_Object_t *);
Object *get_obj_proto(const ObjProto *);
Character *get_char_room(char *, int *, Room *);
Character *get_char_proto(const MobProto *);
void object_list_new_owner(Object *, Character *);
void update_char_objects(Character *);
void extract_char(Character *);
void extract_char_final(Character *);
void extract_pending_chars(void);

Character *get_player_vis(Character *, char *, int *, int);
Character *get_mobile_vis(Character *, char *, int *, int);
Character *get_char_room_vis(Character *, char *, int *);
Character *get_char_world_vis(Character *, char *, int *);
Character *get_char_vis(Character *, char *, int *, int);
Object *get_obj_in_list_vis(Character *, char *, int *, lh_Object_t *);
Object *get_obj_in_list_rec(Character *, char *, int *, lh_Object_t *);
Object *get_obj_vis(Character *, char *, int *);
Object *get_object_in_equip_vis(Character *, char *, int *, Object *[], int *);
Object *get_object_in_equip_rec(Character *, char *, int *, Object *[], int *);
const char *money_desc(int);
Object *create_money(int);
int generic_find(char *, bitvector_t, Character *, Character **, Object **);
int find_all_dots(char *);

/* find all dots */
#define FIND_INDIV	0
#define FIND_ALL	1
#define FIND_ALLDOT	2

/* Generic Find */
#define FIND_CHAR_ROOM     (1 << 0)
#define FIND_CHAR_WORLD    (1 << 1)
#define FIND_OBJ_INV       (1 << 2)
#define FIND_OBJ_ROOM      (1 << 3)
#define FIND_OBJ_WORLD     (1 << 4)
#define FIND_OBJ_EQUIP     (1 << 5)

/* prototypes from crash save system */
int	Crash_get_filename(char *orig_name, char *filename);
int	Crash_delete_file(char *name);
int	Crash_delete_crashfile(Character *ch);
int	Crash_clean_file(char *name);
int	Crash_load(Character *ch);
void	Crash_crashsave(Character *ch);
void	Crash_idlesave(Character *ch);
void	Crash_save_all(void);
