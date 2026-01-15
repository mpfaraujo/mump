/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: email.h
 *  Usage: header file for email functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef EMAIL_H
#define EMAIL_H

/* Global Variables _________________________________________________________ */
#ifndef EMAIL_C
extern lh_Txt_t email_xusers;
extern lh_Txt_t email_xhosts;
#endif

/* Function prototypes ______________________________________________________ */
void EMail_ReadInvalid(void);
void EMail_WriteInvalid(void);
int EMail_Parse(char *, char *, char *);
int EMail_Validate(const char *, const char *);
int EMail_Queue(const char *, const char *);

#endif	/* EMAIL_H */
