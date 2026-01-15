/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: compat.h
 *  Usage: prototypes for functions that may not have on all OSs
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef COMMON_H
# error "Do not include compat.h directely; include common.h instead."
#endif

/* CircleMUD dialectic backwards compatibility */
#define str_dup(s)		strdup(s)
#define str_cmp(s1, s2)		strcasecmp(s1, s2)
#define strn_cmp(s1, s2, n)	strncasecmp(s1, s2, n)

#ifndef HAVE_STRDUP
char *strdup(const char *s);
#endif
#ifndef HAVE_STRCMP
int strcmp(const char *s1, const char *s2);
#endif
#ifndef HAVE_STRCASECMP
int strcasecmp(const char *s1, const char *s2);
#endif
#ifndef HAVE_STRNCMP
int strncmp(const char *s1, const char *s2, size_t n);
#endif
#ifndef HAVE_STRNCASECMP
int strncasecmp(const char *s1, const char *s2, size_t n);
#endif
