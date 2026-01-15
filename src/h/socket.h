/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: socket.h
 *  Usage: Prototypes of public communication functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef SOCKET_H
#define SOCKET_H

/* Defines __________________________________________________________________ */

/* Enums ____________________________________________________________________ */

/* Structures _______________________________________________________________ */
struct sock_listen_data {
  SLIST_LINK(Listen);			/* linked list pointers		 */
  socket_t desc;			/* socket descriptor		 */
  struct in_addr addr;			/* socket address		 */
  unsigned short port;			/* socket port			 */
  AcceptHnd *handler;			/* input connection handler	 */
};

struct sock_accept_handler {
  const char *id;			/* id of this handler		 */
  vmReturn (*func)(Listen *);		/* function to call		 */
};


/* Global variables _________________________________________________________ */
#ifndef SOCKET_C
extern LIST_HEADER(Listen) lsock_list;
extern void (*socket_read_counter)(unsigned long);
extern void (*socket_write_counter)(unsigned long);
#endif

/* Function prototypes ______________________________________________________ */
Listen *sockListen(const char *, unsigned short, AcceptHnd *);
void sockListenDestroy(Listen *);
vmReturn sockSetReuse(socket_t);
vmReturn sockSetSendBuf(socket_t);
vmReturn sockSetLinger(socket_t);
vmReturn sockNonBlock(socket_t);
vmReturn parse_ip(const char *, struct in_addr *);
struct in_addr *get_bind_addr(const char *);
ssize_t perform_socket_write(socket_t, const char *, size_t, int *);
int write_to_descriptor(socket_t, const char *, int *);
ssize_t perform_socket_read(socket_t, char *, size_t, int *);

#endif /* SOCKET_H */
