/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: signals.h
 *  Usage: Header file for signal handling functions prototypes
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef SIGNALS_H
#define SIGNALS_H

/* Function prototypes ______________________________________________________ */
RETSIGTYPE reread_wizlists(int sig);
RETSIGTYPE unrestrict_game(int sig);
RETSIGTYPE reap(int sig);
RETSIGTYPE checkpointing(int sig);
RETSIGTYPE hupsig(int sig);
RETSIGTYPE termsig(int sig);
RETSIGTYPE faultsig(int sig);
void signal_setup(void);

#endif	/* SIGNALS_H */
