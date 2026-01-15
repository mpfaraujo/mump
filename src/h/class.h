/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: class.h
 *  Usage: Header file for class.c functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef CLASS_H
#define CLASS_H


#define LEARNED_LEVEL	0	/* % known which is considered "learned" */
#define MAX_PER_PRAC	1	/* max percent gain in skill per practice */
#define MIN_PER_PRAC	2	/* min percent gain in skill per practice */

#define LEARNED(ch) (prac_params[(int)GET_CLASS(ch)][LEARNED_LEVEL])
#define MINGAIN(ch) (prac_params[(int)GET_CLASS(ch)][MIN_PER_PRAC])
#define MAXGAIN(ch) (prac_params[(int)GET_CLASS(ch)][MAX_PER_PRAC])


/* Variable prototypes ______________________________________________________ */
int prac_params[NUM_CLASSES][3];


/* Function prototypes ______________________________________________________ */
int parse_class(char);
long find_class_bitvector(char);
const char *imm_name(Character *);
const char *imm_shortname(Character *);
char saving_throws(int, int, int);
int thaco(int, int);
void roll_real_abils(Character *);
void do_start(Character *);
void advance_level(Character *);
int backstab_mult(int);
int invalid_class(Character *, Object *);
void init_spell_levels(void);
exp_t level_exp(int, level_t);
const char *title_male(int, int);
const char *title_female(int, int);

#endif	/* CLASS_H */
