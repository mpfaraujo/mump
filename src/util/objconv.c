/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: objconv.c
 *  Usage: Object/House file conversion
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "object.h"

char buf[MAX_STRING_LENGTH];


/* Old structure ____________________________________________________________ */

typedef struct {
   char location;
   signed char modifier;
} ObjAffect_0;

typedef struct {
  obj_vnum item_number;

  signed short location;
  int	value[4];
  int	extra_flags;
  int	weight;
  int	timer;
  long	bitvector;
  int	minlevel;
  int	spare1;
  long	spare2;
  long	spare3;

  ObjAffect_0 affected[MAX_OBJ_AFFECT];
} ObjStore_0;

typedef struct {
  int	time;
  int	rentcode;
  int	net_cost_per_diem;
  int	gold;
  int	account;
  int	nitems;
  int	spare[8];
} ObjStoreHeader_0;


/* Conversion functions _____________________________________________________ */
void error(const char *format, ...) {
  va_list args;

  va_start(args, format);
  vfprintf(stderr, format, args);
  va_end(args);

  fprintf(stderr, "\n");
  fflush(stderr);
}


void convert_objstore_data(ObjStore *dst, ObjStore_0 *src) {
  int i;

  dst->vnum		= src->item_number;
  dst->extended	= 0;
  dst->location		= src->location;
  dst->flags		= src->extra_flags;

  for (i = 0; i < OBJ_VALS; i++)
    if (i < 4)
      dst->value[i]	= src->value[i];
    else
      dst->value[i]	= 0;

  dst->weight		= src->weight;
  dst->timer		= src->timer;
  dst->level		= src->minlevel;

  for (i = 0; i < AFF_BITVECTOR_SZ; i++)
    if (i < sizeof(src->bitvector))
      dst->affect_bits[i]	= ((unsigned char *) &src->bitvector)[i];
    else
      dst->affect_bits[i]	= 0;

  for (i = 0; i < MAX_OBJ_AFFECT; i++) {
    dst->affect_fields[i].location	= src->affected[i].location;
    dst->affect_fields[i].modifier	= src->affected[i].modifier;
  }
}

int convert_file(const char *filename) {
  ObjStore stNew;
  ObjStore_0 stOld;
  FILE *flNew = NULL, *flOld = NULL;
  const char *s;
  int count;
  bool is_house = false;

  /* Get filename extension */
  if (!(s = strrchr(filename, '/')))
    s = filename;
  if (!(s = strrchr(s, '.'))) {
    error("[ERR] %s: no extension, couldn't determine file type", filename);
    return (false);
  }

  /* Determine file type (using the extension) */
  if (!strcmp(s, ".house"))
    is_house = true;
  else if (strcmp(s, ".objs"))
    error("[ERR] %s: unknown extension, default to object rent file", filename);

  /* Make a backup copy */
  sprintf(buf, "%s.backup", filename);
  if (rename(filename, buf)) {
    error("[ERR] %s: %s", filename, strerror(errno));
    goto err;
  }

  /* Open the files */
  if (!(flOld = fopen(buf, "rb"))) {
    error("[ERR] %s: %s", buf, strerror(errno));
    goto err;
  }
  if (!(flNew = fopen(filename, "wb"))) {
    error("[ERR] %s: %s", filename, strerror(errno));
    goto err;
  }

  /* Convert the header */
  if (!is_house) {
    ObjStoreHeader hdrNew;
    ObjStoreHeader_0 hdrOld;

    memset(&hdrNew, 0, sizeof(ObjStoreHeader));
    hdrNew.version = 0;
    hdrNew.code = RENT_UNDEF;
    hdrNew.time = time(0);

    if (fread(&hdrOld, sizeof(ObjStoreHeader_0), 1, flOld) == 1) {
      hdrNew.code = hdrOld.rentcode;
      hdrNew.time = hdrOld.time;
    }
    if (fwrite(&hdrNew, sizeof(ObjStoreHeader), 1, flNew) == 0) {
      error("[ERR] %s: %s:", filename, strerror(errno));
      goto err;
    }
  }

  if (feof(flOld)) {
    error("[ERR] %s: Premature end-of-file", filename);
    goto err;
  } else if (ferror(flOld)) {
    error("[ERR] %s: %s", filename, strerror(errno));
    goto err;
  }

  /* Do the conversion */
  for (count = 0;; count++) {
    memset(&stNew, 0, sizeof(ObjStore));

    if (fread(&stOld, sizeof(ObjStore_0), 1, flOld) == 0) {
      if (feof(flOld))
	break;

      error("[ERR] %s: %s", filename, strerror(errno));
      goto err;
    }

    convert_objstore_data(&stNew, &stOld);

    if (fwrite(&stNew, sizeof(ObjStore), 1, flNew) == 0) {
      error("[ERR] %s: %s", filename, strerror(errno));
      goto err;
    }
  }

  error("[OK ] %s: %d records converted.", filename, count);
  fclose(flOld);
  fclose(flNew);
  return (true);

err:
  if (flOld)
    fclose(flOld);
  if (flNew)
    fclose(flNew);

  return (false);
}

int main(int argc, char *argv[]) {
  const char *progname;
  bool ok = true;

  progname = *argv++; argc--;

  if (!*argv) {
    error("usage: %s <file> [ <file> ... ]\n", progname);
    exit(EXIT_FAILURE);
  }

  for (; *argv; argv++)
    ok &= convert_file(*argv);

  return (ok ? EXIT_SUCCESS : EXIT_FAILURE);
}
