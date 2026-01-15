/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: gen-query.c
 *  Usage: Generic query functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "gen-query.h"
#include "interpreter.h"


/* Local Structures _________________________________________________________ */
typedef
enum range_types {
  rg_nothing,
  rg_value,
  rg_range,
  rg_gt,
  rg_ge,	/* Should always be after rg_gt */
  rg_lt,
  rg_le,	/* Should always be after rg_lt */
} qry_rt;

struct qry_range {
  bool excl;
  qry_rt rt;
  int a, b;
};


/* Local function prototypes ________________________________________________ */
static int search_shortcut(const char *, const query_shortcut *);
static vmReturn parse_q_range(char *, qry_t_range *);
static vmReturn parse_q_type(char *, qry_t_type *, const char **, const query_shortcut *);
static vmReturn parse_q_show(char *, qry_t_show *, const char **, const query_shortcut *);
static vmReturn parse_q_bitv(char *, qry_t_bitv *, const char **, const query_shortcut *);
static vmReturn parse_q_multirange(char *, qry_t_mrange *, qry_t_range [], const char **, const query_shortcut *);


/* Local variables __________________________________________________________ */
static struct qry_range dummy = { false, rg_nothing, 0, 0 };


/* Functions ________________________________________________________________ */
static
int search_shortcut(const char *arg, const query_shortcut *list) {
  int i;

  for (i = 0; list[i].id; i++)
    if (!strcasecmp(arg, list[i].id))
      return (i);

  return (-1);
}


static
vmReturn parse_q_range(char *src, qry_t_range *dest) {
  char *s, *s1;
  int last = false;
  int count = 0, is_neg;
  qry_range tmp;

  for (s = src; s && !last; s = s1) {
    if ((s1 = strchr(s, ',')))
      *(s1++) = '\0';
    else
      last = true;

    if (*s == '\0')
      return (vmErrParse);

    /* Parse range */
    tmp.rt = rg_value;
    tmp.a = tmp.b = 0;
    is_neg = false;

    if ((tmp.excl = (*s == '!')))
      s++;

    if (*s == '>') {
      tmp.rt = rg_gt;
      s++;
    } else if (*s == '<') {
      tmp.rt = rg_lt;
      s++;
    }

    if ((tmp.rt == rg_gt || tmp.rt == rg_lt) && *s == '=') {
      tmp.rt++;		/* rg_gt -> rg_ge; rg_lt -> rg_le */
      s++;
    }

    if (*s == '-') {
      is_neg = true;
      s++;
    }

    if (!isdigit(*s))
      return (vmErrParse);

    while (isdigit(*s)) {
      tmp.a *= 10;	/* shift */
      tmp.a += (*s) - '0';
      s++;
    }

    if (is_neg)
      tmp.a = -tmp.a;

    if (*s == '-') {
      /* range */
      if (tmp.rt != rg_value)
	return (vmErrParse);

      tmp.rt = rg_range;
      is_neg = false;

      if (*(++s) == '-') {
	is_neg = true;
	s++;
      }

      if (!isdigit(*s))
	return (vmErrParse);

      while (isdigit(*s)) {
	tmp.b *= 10;	/* shift */
	tmp.b += (*s) - '0';
	s++;
      }

      if (is_neg)
	tmp.b = -tmp.b;
    }

    if (*s != '\0')
      return (vmErrParse);

    RECREATE(dest->list, qry_range, (++count) + 1);
    dest->list[count - 1] = tmp;
    dest->list[count]     = dummy;
  }

  return (vmOK);
}


vmReturn query_range(char *src, qry_t_range *dest) {
  if (!src)
    return (vmErrInternal);
  if (!*src)
    return (vmErrParse);
  if (dest->list)
    return (vmErrAlreadySet);

  return (parse_q_range(src, dest));
}


static
vmReturn parse_q_bitv(char *src, qry_t_bitv *dest, const char **list,
		      const query_shortcut *sh_cuts) {
  char *s, *s1;
  int last = false;
  int r, is_excl;

  for (s = src; s && !last; s = s1) {
    if ((s1 = strchr(s, ',')))
      *(s1++) = '\0';
    else
      last = true;

    if (*s == '\0')
      return (vmErrParse);

    /* Parse */

    if (!strcmp(s, "|")) {
      dest->or = true;
      continue;
    }

    if ((is_excl = (*s == '!')))
      s++;

    if (!isalpha(*s))
      return (vmErrParse);

    if ((r = search_block(s, list, true)) != -1) {
      if (is_excl)
	dest->excl |= (1 << r);
      else
	dest->incl |= (1 << r);
    } else if (sh_cuts && (r = search_shortcut(s, sh_cuts)) != -1) {
      char *arg1 = strdup(sh_cuts[r].value);
      r = parse_q_bitv(arg1, dest, list, NULL);
      free(arg1);

      if (r != vmOK)
	return (r);
    } else
      return (vmErrUnknownName);
  }

  return (vmOK);
}


vmReturn query_bitv(char *src, qry_t_bitv *dest, const char **list,
		    const query_shortcut *sh_cuts) {
  int r;

  if (!src)
    return (vmErrInternal);
  if (!*src)
    return (vmErrParse);
  if (dest->incl || dest->excl)
    return (vmErrAlreadySet);

  if ((r = parse_q_bitv(src, dest, list, sh_cuts)) != vmOK)
    return (r);

  return (vmOK);
}


static
vmReturn parse_q_bitvx(char *src, qry_t_bitvx *dest, size_t sz,
		       const char **list, const query_shortcut *sh_cuts) {
  char *s, *s1;
  int last = false;
  int r, is_excl;

  for (s = src; s && !last; s = s1) {
    if ((s1 = strchr(s, ',')))
      *(s1++) = '\0';
    else
      last = true;

    if (*s == '\0')
      return (vmErrParse);

    /* Parse */

    if (!strcmp(s, "|")) {
      dest->or = true;
      continue;
    }

    if ((is_excl = (*s == '!')))
      s++;

    if (!isalpha(*s))
      return (vmErrParse);

    if ((r = search_block(s, list, true)) != -1) {
      if (is_excl)
	SET(dest->excl, r);
      else
	SET(dest->incl, r);
    } else if (sh_cuts && (r = search_shortcut(s, sh_cuts)) != -1) {
      char *arg1 = strdup(sh_cuts[r].value);
      r = parse_q_bitvx(arg1, dest, sz, list, NULL);
      free(arg1);

      if (r != vmOK)
	return (r);
    } else
      return (vmErrUnknownName);
  }

  return (vmOK);
}


vmReturn query_bitvx(char *src, qry_t_bitvx *dest, size_t sz,
		     const char **list, const query_shortcut *sh_cuts) {
  int r;

  if (!src)
    return (vmErrInternal);
  if (!*src)
    return (vmErrParse);
  if (dest->incl || dest->excl)
    return (vmErrAlreadySet);

  dest->sz = sz;
  CREATE(dest->incl, unsigned char, dest->sz);
  CREATE(dest->excl, unsigned char, dest->sz);

  if ((r = parse_q_bitvx(src, dest, sz, list, sh_cuts)) != vmOK) {
    free(dest->incl);
    dest->incl = 0;
    free(dest->excl);
    dest->excl = 0;

    return (r);
  }

  return (vmOK);
}


static
vmReturn parse_q_type(char *src, qry_t_type *dest, const char **list,
		      const query_shortcut *sh_cuts) {
  char *s, *s1;
  int last = false;
  int r, i, count = 0;

  if (dest->list)
    while (dest->list[count] != -1)
      count++;

  for (s = src; s && !last; s = s1) {
    if ((s1 = strchr(s, ',')))
      *(s1++) = '\0';
    else
      last = true;

    if (*s == '\0')
      return (vmErrParse);

    /* Parse */

    if (!isalpha(*s))
      return (vmErrParse);

    if ((r = search_block(s, list, true)) != -1) {
      for (i = 0; i < count; i++)
	if (dest->list[i] == r)
	  break;
      if (i >= count) {
	RECREATE(dest->list, int, (++count) + 1);
	dest->list[count - 1] = r;
	dest->list[count]     = -1;
      }
    } else if (sh_cuts && (r = search_shortcut(s, sh_cuts)) != -1) {
      char *arg1 = strdup(sh_cuts[r].value);
      r = parse_q_type(arg1, dest, list, NULL);
      free(arg1);

      if (dest->list)
	while (dest->list[count] != -1)
	  count++;

      if (r != vmOK)
	return (r);
    } else
      return (vmErrUnknownName);
  }

  return (vmOK);
}


vmReturn query_type(char *src, qry_t_type *dest, const char **list,
		    const query_shortcut *sh_cuts) {
  if (!src)
    return (vmErrInternal);
  if (!*src)
    return (vmErrParse);
  if (dest->list)
    return (vmErrAlreadySet);

  dest->list = NULL;
  if ((dest->excl = (*src == '!')))
    src++;

  return (parse_q_type(src, dest, list, sh_cuts));
}


static
vmReturn parse_q_multirange(char *src, qry_t_mrange *destf,
		qry_t_range dest[], const char **list, const
		query_shortcut *sh_cuts) {
  char *s, *s1;
  int last = false;
  int r, i;

  if ((s = strchr(src, ':'))) {
    /*
     * An identifier and a range separated by a colon.
     */
    *(s++) = '\0';
    if ((i = search_block(src, list, true)) != -1)
      return (query_range(s, &dest[i]));
    else
      return (vmErrUnknownName);
  }

  /*
   * Comma-separated list of identifiers "a,b,c".
   * Set each corresponding item on list to !0.
   */
  for (s = src; s && !last; s = s1) {
    if ((s1 = strchr(s, ',')))
      *(s1++) = '\0';
    else
      last = true;

    if (*s == '\0')
      return (vmErrParse);

    /* Parse */

    if (!strcmp(s, "|")) {
      destf->or = true;
      continue;
    }

    if (!isalpha(*s))
      return (vmErrParse);

    if ((i = search_block(s, list, true)) != -1) {
      if (dest[i].list == NULL) {
	char *arg1 = strdup("!0");
	r = parse_q_range(arg1, &dest[i]);
	free(arg1);

	if (r != vmOK)
	  return (vmErrInternal);
      }
    } else if (sh_cuts && (i = search_shortcut(s, sh_cuts)) != -1) {
      char *arg1 = strdup(sh_cuts[i].value);
      r = parse_q_multirange(arg1, destf, dest, list, NULL);
      free(arg1);

      if (r != vmOK)
	return (r);
    } else
      return (vmErrUnknownName);
  }

  return (vmOK);
}


vmReturn query_multirange(char *src, qry_t_mrange *destf, qry_t_range dest[],
			  const char **list, const query_shortcut *sh_cuts) {
  if (!src)
    return (vmErrInternal);
  if (!*src)
    return (vmErrParse);

  return (parse_q_multirange(src, destf, dest, list, sh_cuts));
}


static vmReturn parse_q_show(char *src, qry_t_show *dest, const char **list,
			     const query_shortcut *sh_cuts) {
  char *s, *s1;
  int last = false;
  int r, i, count = 0;

  if (dest->list)
    while (dest->list[count] != -1)
      count++;

  for (s = src; s && !last; s = s1) {
    if ((s1 = strchr(s, ',')))
      *(s1++) = '\0';
    else
      last = true;

    if (*s == '\0')
      return (vmErrParse);

    /* Parse */

    if (!isalpha(*s))
      return (vmErrParse);

    if ((r = search_block(s, list, true)) != -1) {
      for (i = 0; i < count; i++)
	if (dest->list[i] == r)
	  break;
      if (i >= count) {
	RECREATE(dest->list, int, (++count) + 1);
	dest->list[count - 1] = r;
	dest->list[count]     = -1;
      }
    } else if (sh_cuts && (r = search_shortcut(s, sh_cuts)) != -1) {
      char *arg1 = strdup(sh_cuts[r].value);
      r = parse_q_show(arg1, dest, list, NULL);
      free(arg1);

      if (dest->list)
	while (dest->list[count] != -1)
	  count++;

      if (r != vmOK)
	return (r);
    } else
      return (vmErrUnknownName);
  }

  return (vmOK);
}


vmReturn query_show(char *src, qry_t_show *dest, const char **list,
		    const query_shortcut *sh_cuts) {
  if (!src)
    return (vmErrInternal);
  if (!*src)
    return (vmErrParse);
  if (dest->list)
    return (vmErrAlreadySet);

  return (parse_q_show(src, dest, list, sh_cuts));
}


int check_range(int value, qry_t_range *rg) {
  int i, matched;

  if (rg->list == NULL)
    return (true);

  /*
   * If first range is an 'exclude', then the default is to match any number.
   * If first range is an 'include', then the default is to match no numbers.
   */
  matched = rg->list[0].excl;

  for (i = 0; rg->list[i].rt != rg_nothing; i++) {
    if ((rg->list[i].rt == rg_value && value == rg->list[i].a) ||
	(rg->list[i].rt == rg_range && value >= rg->list[i].a
				    && value <= rg->list[i].b) ||
	(rg->list[i].rt == rg_gt    && value >  rg->list[i].a) ||
	(rg->list[i].rt == rg_ge    && value >= rg->list[i].a) ||
	(rg->list[i].rt == rg_lt    && value <  rg->list[i].a) ||
	(rg->list[i].rt == rg_le    && value <= rg->list[i].a))
      matched = !(rg->list[i].excl);
  }

  return (matched);
}


int check_bitv(bitvector_t value, qry_t_bitv *bitv) {
  if (bitv->incl == 0 && bitv->excl == 0)
    return (true);

  if (bitv->or) {
    if (bitv->incl == 0)
      return ((value & bitv->excl) != bitv->excl);
    else
      return ((value & bitv->incl) && (value & bitv->excl) == 0);
  } else {
    if (bitv->incl == 0)
      return ((value & bitv->excl) == 0);
    else
      return ((value & bitv->incl) == bitv->incl && (value & bitv->excl) == 0);
  }
}


static inline
int bit_any_and(unsigned char *v1, unsigned char *v2, size_t sz) {
  int i;

  for (i = 0; i < sz; i++)
    if (v1[i] & v2[i])
      return (1);

  return (0);
}

static inline
int bit_all_and(unsigned char *v1, unsigned char *v2, size_t sz) {
  int i;

  for (i = 0; i < sz; i++)
    if ((v1[i] & v2[i]) != v2[i])
      return (0);

  return (1);
}

static inline
int bit_is_zero(unsigned char *v1, size_t sz) {
  int i;

  for (i = 0; i < sz; i++)
    if (v1[i])
      return (0);

  return (1);
}

int check_bitvx(unsigned char *value, qry_t_bitvx *bitv) {
  if (!bitv->incl || !bitv->excl)
    return (true);

  if (bitv->or) {
    if (bit_is_zero(bitv->incl, bitv->sz))
      return (!bit_all_and(value, bitv->excl, bitv->sz));
    else
      return (bit_any_and(value, bitv->incl, bitv->sz) && !bit_any_and(value, bitv->excl, bitv->sz));
  } else {
    if (bit_is_zero(bitv->incl, bitv->sz))
      return (!bit_any_and(value, bitv->excl, bitv->sz));
    else
      return (bit_all_and(value, bitv->incl, bitv->sz) && !bit_any_and(value, bitv->excl, bitv->sz));
  }
}


int check_type(int value, qry_t_type *type) {
  int i;

  /*
   * If is 'exclude' (excl = true), then match any type by default.
   * If is 'include' (excl = false), then match no types by default.
   */

  if (type->list == NULL)
    return (!type->excl);

  for (i = 0; type->list[i] != -1; i++)
    if (value == type->list[i])
      return (!type->excl);

  return (type->excl);
}


int check_show(int value, qry_t_show *show) {
  int i;

  if (show->list == NULL)
    return (false);

  for (i = 0; show->list[i] != -1; i++)
    if (value == show->list[i])
      return (true);

  return (false);
}


void clear_qry_t_range(qry_t_range *v) {
  if (v->list)
    free(v->list);
  v->list = NULL;
}


void clear_qry_t_bitv(qry_t_bitv *v) {
  v->or = false;
  v->incl = 0;
  v->excl = 0;
}


void clear_qry_t_bitvx(qry_t_bitvx *v) {
  if (v->incl)
    free(v->incl);
  if (v->excl)
    free(v->excl);
  v->or = false;
  v->sz = 0;
  v->incl = NULL;
  v->excl = NULL;
}


void clear_qry_t_type(qry_t_type *v) {
  if (v->list)
    free(v->list);
  v->list = NULL;
  v->excl = false;
}


void clear_qry_t_mrange(qry_t_mrange *v) {
  v->or = false;
}


void clear_qry_t_show(qry_t_show *v) {
  if (v->list)
    free(v->list);
  v->list = NULL;
}
