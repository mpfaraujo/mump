/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: gen-query.h
 *  Usage: Generic query structures
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef GEN_QUERY_H
#define GEN_QUERY_H

/* Structures _______________________________________________________________ */
/* Internal use */
typedef struct qry_range	qry_range;

/* Query types */
typedef struct qry_t_range	qry_t_range;
typedef struct qry_t_mrange	qry_t_mrange;
typedef struct qry_t_bitv	qry_t_bitv;
typedef struct qry_t_bitvx	qry_t_bitvx;
typedef struct qry_t_type	qry_t_type;
typedef struct qry_t_show	qry_t_show;

struct qry_t_range {
  qry_range *list;
};

struct qry_t_mrange {
  bool or;
};

struct qry_t_bitv {
  bool or;
  bitvector_t incl;
  bitvector_t excl;
};

struct qry_t_bitvx {
  bool or;
  size_t sz;
  unsigned char *incl;
  unsigned char *excl;
};

struct qry_t_type {
  bool excl;
  int *list;
};

struct qry_t_show {
  int *list;
};

/* Other structures */
typedef struct query_shortcut	query_shortcut;

struct query_shortcut {
  const char *id;
  const char *value;
};


/* Function prototypes ______________________________________________________ */
vmReturn query_range(char *, qry_t_range *);
vmReturn query_bitv(char *, qry_t_bitv *, const char **, const query_shortcut *);
vmReturn query_bitvx(char *, qry_t_bitvx *, size_t, const char **, const query_shortcut *);
vmReturn query_type(char *, qry_t_type *, const char **, const query_shortcut *);
vmReturn query_multirange(char *, qry_t_mrange *, qry_t_range [], const char **, const query_shortcut *);
vmReturn query_show(char *, qry_t_show *, const char **, const query_shortcut *);
int check_range(int, qry_t_range *);
int check_bitv(bitvector_t, qry_t_bitv *);
int check_bitvx(unsigned char *, qry_t_bitvx *);
int check_type(int, qry_t_type *);
int check_show(int, qry_t_show *);
void clear_qry_t_range(qry_t_range *);
void clear_qry_t_bitv(qry_t_bitv *);
void clear_qry_t_bitvx(qry_t_bitvx *);
void clear_qry_t_type(qry_t_type *);
void clear_qry_t_mrange(qry_t_mrange *);
void clear_qry_t_show(qry_t_show *);

#endif	/* GEN_QUERY_H */
