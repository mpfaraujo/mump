/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: editor.h
 *  Usage: Header file for VitaliaMUD text editor
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef DESCRIPTOR_H
# error "You need to include descriptor.h before editor.h."
#endif

#ifndef EDITOR_H
#define EDITOR_H


/* Type definitions _________________________________________________________ */
typedef int editor_callback_func(Descriptor *d, int func, void *data);


/* Enums ____________________________________________________________________ */
enum {
  EDITOR_SAVE,
  EDITOR_ABORT
};


/* Structures _______________________________________________________________ */
struct Editor {
  char **str;			/* Pointer to editing string		 */
  size_t length;		/* Max length of string on editor	 */

  unsigned dyna:1;		/* Pointer is dynamically allocated	 */
  int line;			/* Current line number			 */
  char *backup;			/* Backup of string			 */

  editor_callback_func *cbfunc;	/* Callback function			 */
  void *extra;			/* Extra data (used by cb func)		 */
};


/* Function prototypes ______________________________________________________ */
Editor *create_editor(char **, size_t);
Editor *set_editor_cb(Editor *, editor_callback_func *, void *);
vmReturn editor_start(Descriptor *, Editor *);
vmReturn editor_stop(Descriptor *, int);
void editor_interface(Descriptor *, char *);
int editor_append(Descriptor *, char *);
int editor_edit(Descriptor *, char *);
int editor_insert(Descriptor *, char *);


#endif /* EDITOR_H */
