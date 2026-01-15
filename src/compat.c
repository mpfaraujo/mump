/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: compat.c
 *  Usage: functions responsible to make VitaliaMUD compatible to many OSs
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"

#ifndef HAVE_STRDUP
char *strdup(const char *s)
{
  char *new_z;

  CREATE(new_z, char, strlen(s) + 1);
  return (strcpy(new_z, s));
}
#endif

#ifndef HAVE_STRCMP
int strcmp(const char *s1, const char *s2)
{
  int chk, i;

  for (i = 0; s1[i] || s2[i]; i++)
    if ((chk = s1[i] - s2[i]) != 0)
      return (chk);

  return (0);
}
#endif

#ifndef HAVE_STRCASECMP
int strcasecmp(const char *s1, const char *s2)
{
  int chk, i;

  for (i = 0; s1[i] || s2[i]; i++)
    if ((chk = LOWER(s1[i]) - LOWER(s2[i])) != 0)
      return (chk);

  return (0);
}
#endif

#ifndef HAVE_STRNCMP
int strncmp(const char *s1, const char *s2, size_t n)
{
  int chk, i;

  for (i = 0; (s1[i] || s2[i]) && (n > 0); i++, n--)
    if ((chk = s1[i] - s2[i]) != 0)
      return (chk);

  return (0);
}
#endif

#ifndef HAVE_STRNCASECMP
int strncasecmp(const char *s1, const char *s2, size_t n)
{
  int chk, i;

  for (i = 0; (s1[i] || s2[i]) && (n > 0); i++, n--)
    if ((chk = LOWER(s1[i]) - LOWER(s2[i])) != 0)
      return (chk);

  return (0);
}
#endif
