/* ************************************************************************
*  file: listrent.c                                  Part of CircleMUD *
*  Usage: list player rent files                                          *
*  Written by Jeremy Elson                                                *
*  All Rights Reserved                                                    *
*  Copyright (C) 1993 The Trustees of The Johns Hopkins University        *
************************************************************************* */

#include "common.h"
#include "character.h"
#include "object.h"

int display_mode = 0;

void Crash_listrent(char *fname) {
  FILE *fl;
  char *s;
  ObjStore object;
  ObjStoreHeader rent;
  bool is_house = false;

  if (!(fl = fopen(fname, "rb"))) {
    perror(fname);
    return;
  }

  if (display_mode == 0)
    printf("%s\n", fname);

  if ((s = strrchr(fname, '/')))
    fname = s + 1;
  if ((s = strrchr(fname, '.'))) {
    if (!strcmp(s, ".house"))
      is_house = true;
    if (display_mode == 1)
      *s = '\0';
  }

  if (!is_house) {
    if (!feof(fl))
      fread(&rent, sizeof(ObjStoreHeader), 1, fl);
    if (display_mode == 0) {
      switch (rent.code) {
	case RENT_RENTED:
	  printf("Rent\n");
	  break;
	case RENT_CRASH:
	  printf("Crash\n");
	  break;
	case RENT_CRYO:
	  printf("Cryo\n");
	  break;
	case RENT_TIMEDOUT:
	case RENT_FORCED:
	  printf("TimedOut\n");
	  break;
	default:
	  printf("Undef\n");
	  break;
      }
    }
  }

  while (!feof(fl)) {
    fread(&object, sizeof(ObjStore), 1, fl);
    if (ferror(fl)) {
      fclose(fl);
      return;
    }
    if (!feof(fl)) {
      if (display_mode == 1)
	printf("%5d\t%s\n", object.vnum, fname);
      else
	printf("[%5d] %s\n", object.vnum, fname);
    }
  }
  fclose(fl);
}

int main(int argc, char **argv) {
  const char *progname;
  char *arg;

  progname = *argv++; argc--;

  if (!*argv) {
usage_error:
    fprintf(stderr, "usage: %s [-d<0|1>] <file> [<file> ...]\n", progname);
    exit(EXIT_FAILURE);
  }

  for (; *argv; argv++, argc--) {
    arg = *argv;

    if (arg[0] == '-') {
      switch (arg[1]) {
	case 'd':
	  if (arg[2] < '0' || arg[2] > '1')
	    goto usage_error;
	  display_mode = arg[2] - '0';
	  break;
	default:
	  goto usage_error;
      }
      continue;
    }

    Crash_listrent(*argv);
  }

  return (0);
}
