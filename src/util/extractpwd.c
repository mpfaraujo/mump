/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: extractpwd.c
 *  Usage: Extract crypted password of pfile, in Apache-AuthFile format
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "player.h"

const char *progname, *filename;

int main(int argc, char **argv)
{
  FILE *fl;
  PlayerStore ch;

  // Get process name
  progname = strrchr(*argv, '/');
  if (progname)
    progname++;
  else
    progname = *argv;

  argc--; argv++;

  // Check for filename
  if (argc == 0) {
    fprintf(stderr, "Uso: %s <arquivo> [ <personagem> ... ]\n", progname);
    exit(1);
  }

  // Get filename
  filename = *argv;

  // Open playerfile
  if (!(fl = fopen(filename, "r"))) {
    perror(filename);
    exit(1);
  }

  argc--; argv++;

  if (argc == 0)
  {					// No names given, read entire file
    while (fread(&ch, sizeof(ch), 1, fl), !feof(fl)) {
      if (IS_SET(ch.flags, PLR_DELETED | PLR_FROZEN) ||
	  (!*ch.passwd))
	continue;
      fprintf(stdout, "%s:%s\n", ch.name, ch.passwd);
    }
  }
  else
  {					// Print only entries specified
    char *name;
    int i;

    for (i = 0; i < argc; i++) {
      rewind(fl);
      name = argv[i];

      while (fread(&ch, sizeof(ch), 1, fl),
	     (!feof(fl) && strcasecmp(name, ch.name)));

      if (feof(fl))
	fprintf(stderr, "%s não encontrado.\n", name);
      else {
	if (IS_SET(ch.flags, PLR_DELETED))
	  fprintf(stderr, "%s foi excluído.\n", ch.name);
	else if (IS_SET(ch.flags, PLR_FROZEN))
	  fprintf(stderr, "%s foi congelado.\n", ch.name);
	else if (!*ch.passwd)
	  fprintf(stderr, "%s não possui senha.\n", ch.name);
	else
	  fprintf(stdout, "%s:%s\n", ch.name, ch.passwd);
      }
    }
  }

  fclose(fl);
  return (0);
}
