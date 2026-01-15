/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: list.h
 *  Usage: Doubly-linked lists manipulation macros
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

/*
 * These doubly-linked list manipulation macros ARE NOT for the same type of
 * lists that the funcions on the file list.c manipulates.  These type of
 * linked-lists consumes somewhat less memory than list.c's ones, but these
 * only allow to link-list structs that are managed only on memory.
 *
 * If you want to link-list structs that are managed in memory and disks, or
 * any other things that are not structs (like "int"s, "long"s, "char *"s,
 * etc), then you need to use the list.c style of doubly-linked list.
 *
 * -- jr - Jan 21, 2001
 */

#ifndef LIST_H
#define LIST_H

#define LIST_HEADER(type)	\
  struct {			\
    type *head;			\
    type *tail;			\
  }

/* list header constructor for an empty list */
#define LIST_CONSTR		{ NULL, NULL }

#define LIST_LINK(type)		\
  struct {			\
    type *prev;			\
    type *next;			\
  }

#define LIST_HEAD(list)		((list).head)
#define LIST_TAIL(list)		((list).tail)
#define ITEM_NEXT(item, link)	((item)->link.next)
#define ITEM_PREV(item, link)	((item)->link.prev)

#define LIST_FOR(list, item, link)				\
  for ((item) = (list).head; (item); (item) = (item)->link.next)

#define LIST_FOR_SECURE(list, item, next_item, link)		\
  for ((item) = (list).head, (next_item) = (item) ? (item)->link.next : NULL; \
       (item); (item) = (next_item), (next_item) = (item) ? (item)->link.next : NULL)

#define LIST_FOR_REVERSE(list, item, link)			\
  for ((item) = (list).tail; (item); (item) = (item)->link.prev)

#define LIST_FOR_SECURE_REVERSE(list, item, next_item, link)	\
  for ((item) = (list).tail, (next_item) = (item) ? (item)->link.prev : NULL; \
       (item); (item) = (next_item), (next_item) = (item) ? (item)->link.prev : NULL)

#define INIT_LIST_HEADER(list) ({				\
  (list).head = NULL;						\
  (list).tail = NULL;						\
})

#define INIT_LIST_LINK(item, link) ({				\
  (item)->link.prev = NULL;					\
  (item)->link.next = NULL;					\
})

#define LIST_INSERT(list, item, link) ({			\
  if ((list).tail == NULL)					\
    (list).tail = (item);					\
  else								\
    (list).head->link.prev = (item);				\
  (item)->link.prev = NULL;					\
  (item)->link.next = (list).head;				\
  (list).head = (item);						\
})

#define LIST_INS_BEFORE(list, item, current, link) ({		\
  if ((list).head == (current)) {				\
    (list).head = (item);					\
    (item)->link.prev = NULL;					\
  } else {							\
    (current)->link.prev->link.next = (item);			\
    (item)->link.prev = (current)->link.prev;			\
  }								\
  (current)->link.prev = (item);				\
  (item)->link.next = (current);				\
})

#define LIST_APPEND(list, item, link) ({			\
  if ((list).head == NULL)					\
    (list).head = (item);					\
  else								\
    (list).tail->link.next = (item);				\
  (item)->link.next = NULL;					\
  (item)->link.prev = (list).tail;				\
  (list).tail = (item);						\
})

#define LIST_APP_AFTER(list, item, current, link) ({		\
  if ((list).tail == (current)) {				\
    (list).tail = (item);					\
    (item)->link.next = NULL;					\
  } else {							\
    (current)->link.next->link.prev = (item);			\
    (item)->link.next = (current)->link.next;			\
  }								\
  (current)->link.next = (item);				\
  (item)->link.prev = (current);				\
})

#define LIST_REMOVE(list, item, link) ({			\
  if ((item)->link.prev == NULL)				\
    (list).head = (item)->link.next;				\
  else								\
    (item)->link.prev->link.next = (item)->link.next;		\
  if ((item)->link.next == NULL)				\
    (list).tail = (item)->link.prev;				\
  else								\
    (item)->link.next->link.prev = (item)->link.prev;		\
  (item)->link.prev = NULL;					\
  (item)->link.next = NULL;					\
})

#define LIST_EMPTY(list)					\
  ((list).head == NULL || (list).tail == NULL)

#define ITEM_IN_LIST(item, list, link)				\
  (!LIST_EMPTY(list) && (LIST_HEAD(list) == item || ITEM_NEXT(item, link)))

/*
 * For structures with only a single doubly-linked-list.
 * It works like the macros above, but manages a single '_link' member
 * on structures.  Mixing single and multiple dlls macros for the same
 * structure is uncommon, but allowed.
 */
#define SLIST_LINK(type)					\
  LIST_LINK(type) _link
#define SLIST_FOR(list, item)					\
  LIST_FOR(list, item, _link)
#define SLIST_FOR_SECURE(list, item, nextitem)			\
  LIST_FOR_SECURE(list, item, nextitem, _link)
#define SLIST_FOR_REVERSE(list, item)				\
  LIST_FOR_REVERSE(list, item, _link)
#define SLIST_FOR_SECURE_REVERSE(list, item, nextitem)		\
  LIST_FOR_SECURE_REVERSE(list, item, nextitem, _link)
#define INIT_SLIST_LINK(item)					\
  INIT_LIST_LINK(item, _link)
#define SLIST_INSERT(list, item)				\
  LIST_INSERT(list, item, _link)
#define SLIST_INS_BEFORE(list, item, current)			\
  LIST_INS_BEFORE(list, item, current, _link)
#define SLIST_APPEND(list, item)				\
  LIST_APPEND(list, item, _link)
#define SLIST_APP_AFTER(list, item, current)			\
  LIST_APP_AFTER(list, item, current, _link)
#define SLIST_REMOVE(list, item)				\
  LIST_REMOVE(list, item, _link)

#endif /* LIST_H */
