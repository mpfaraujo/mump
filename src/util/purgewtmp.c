/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: purgewtmp.c
 *  Usage: Purge old entries on WTMP file
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "descriptor.h"

char buf[MAX_STRING_LENGTH];

static const char wtmp_header[WTMP_HEADER_SIZE] =
  { 'W', 'T', 'M', 'P', 0, 0,
    'V', 'i', 't', 'a', 'l', 'i', 'a', 0, 0, 0 };

#define EXPIRE_TIME (45 * SECS_PER_REAL_DAY)

void purge(FILE *input, FILE *output) {
  LastEnt lent;
  long size, recs, kept = 0;
  int i;

  fread(buf, WTMP_HEADER_SIZE, 1, input);
  fseek(input, 0, SEEK_END);
  size = ftell(input);
  fseek(input, WTMP_HEADER_SIZE, SEEK_SET);

  if (memcmp(buf, wtmp_header, WTMP_HEADER_SIZE)) {
    fprintf(stderr, "ERR: Input file appears not to be a valid VitaliaMUD WTMP file.\n");
    exit(EXIT_FAILURE);
  }
  if ((size - WTMP_HEADER_SIZE) % sizeof(LastEnt)) {
    fprintf(stderr, "ERR: Input file appears to be corrupted.\n");
    exit(EXIT_FAILURE);
  }

  recs = (size - WTMP_HEADER_SIZE) / sizeof(LastEnt);
  fwrite(wtmp_header, WTMP_HEADER_SIZE, 1, output);
  /*
  fprintf(stderr, "Input file has %ld records.\n", recs);
  */

  while (fread(&lent, sizeof(LastEnt), 1, input)) {
    if (lent.ch == 0)
      goto keep;
    if (lent.disconnect.type == wtmpPlaying)
      goto keep;

    if (time(0) - lent.connect.time > EXPIRE_TIME)
      continue;

keep:
    kept++;
    for (i = strlen(lent.host); i < HOST_LENGTH; i++)
      lent.host[i] = 0;
    fwrite(&lent, sizeof(LastEnt), 1, output);
  }

  /*
  fprintf(stderr, "Output file received %ld records.\n", kept);
  */
}

int main(int argc, char *argv[]) {
  FILE *input, *output;
  char *infname, *outfname;

  if (argc != 2) {
    printf("Usage: %s wtmp-file\n", argv[0]);
    return (EXIT_FAILURE);
  }

  infname = malloc(strlen(argv[1]) + 1);
  strcpy(infname, argv[1]);
  outfname = malloc(strlen(argv[1]) + 5);
  strcpy(outfname, argv[1]);
  strcat(outfname, ".new");

  if (!(input = fopen(infname, "rb"))) {
    perror(infname);
    return (EXIT_FAILURE);
  }
  if (!(output = fopen(outfname, "wb"))) {
    perror(outfname);
    return (EXIT_FAILURE);
  }

  purge(input, output);

  fclose(input);
  fclose(output);

  return (EXIT_SUCCESS);
}
