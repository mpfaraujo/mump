/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: socket.c
 *  Usage: Socket handling
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define SOCKET_C
#include "common.h"
#include "socket.h"

/* Local global variables ___________________________________________________ */
LIST_HEADER(Listen) lsock_list;
void (*socket_read_counter)(unsigned long) = NULL;
void (*socket_write_counter)(unsigned long) = NULL;

/* Local function prototypes ________________________________________________ */

/* Functions ________________________________________________________________ */
/*
 * Configures a new socket for listening.
 * Returns socket descritor on success, or -1 on fail.
 */
Listen *sockListen(const char *addr, unsigned short port, AcceptHnd *handler)
{
  socket_t s;
  struct sockaddr_in sa;
  Listen *sock;

  if ((s = socket(PF_INET, SOCK_STREAM, 0)) < 0) {
    log(logError, 0, "can't create socket: %s", strerror(errno));
    return (NULL);
  }

  sockSetReuse(s);
  sockSetSendBuf(s);
  sockSetLinger(s);

  /* Clear the structure */
  memset((char *)&sa, 0, sizeof(sa));

  sa.sin_family = AF_INET;
  sa.sin_port = htons(port);
  sa.sin_addr = *(get_bind_addr(mud.eth_addr));

  if (bind(s, (struct sockaddr *) &sa, sizeof(sa)) < 0) {
    log(logError, 0, "can't bind: %s", strerror(errno));
    close(s);
    exit(EXIT_FAILURE);
  }

  if (sockNonBlock(s) != vmOK)
    exit(EXIT_FAILURE);

  listen(s, 5);

  slog("   Listening on %s, port %d, for %s.",
       inet_ntoa(sa.sin_addr), port, handler->id);

  CREATE(sock, Listen, 1);
  INIT_SLIST_LINK(sock);
  sock->desc = s;
  sock->addr = sa.sin_addr;
  sock->port = port;
  sock->handler = handler;
  SLIST_APPEND(lsock_list, sock);

  return (sock);
}


/*
 * Destroy a listening socket
 */
void sockListenDestroy(Listen *sock)
{
  slog("Closing listen on %s, port %d.",
      inet_ntoa(sock->addr), sock->port);

  close(sock->desc);
  SLIST_REMOVE(lsock_list, sock);
  free(sock);
}


/* Sets SO_REUSEADDR for the descriptor */
vmReturn sockSetReuse(socket_t s)
{
#if defined(SO_REUSEADDR)
  int opt = 1;

  if (setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (char *) &opt, sizeof(opt)) < 0) {
    log(logError, 0, "can't set socket REUSEADDR: %s", strerror(errno));
    return (vmError);
  }
#endif

  return (vmOK);
}


/* Sets the kernel's send buffer size for the descriptor */
vmReturn sockSetSendBuf(socket_t s)
{
#if defined(SO_SNDBUF)
  int opt = MAX_SOCK_BUF;

  if (setsockopt(s, SOL_SOCKET, SO_SNDBUF, (char *) &opt, sizeof(opt)) < 0) {
    log(logError, 0, "can't set socket SNDBUF: %s", strerror(errno));
    return (vmError);
  }

#if 0
  if (setsockopt(s, SOL_SOCKET, SO_RCVBUF, (char *) &opt, sizeof(opt)) < 0) {
    log(logError, 0, "can't set socket RCVBUF: %s", strerror(errno));
    return (vmError);
  }
#endif

#endif

  return (vmOK);
}


/* Sets linger for the descriptor */
vmReturn sockSetLinger(socket_t s)
{
#if defined(SO_LINGER)
  struct linger ld;

  ld.l_onoff = 0;
  ld.l_linger = 0;
  if (setsockopt(s, SOL_SOCKET, SO_LINGER, (char *) &ld, sizeof(ld)) < 0) {
    log(logError, 0, "can't set socket LINGER: %s", strerror(errno));
    return (vmError);
  }
#endif

  return (vmOK);
}


/* Sets non-blocking I/O for the descriptor */
vmReturn sockNonBlock(socket_t s)
{
  int flags;

  flags = fcntl(s, F_GETFL, 0);
  flags |= O_NONBLOCK;
  if (fcntl(s, F_SETFL, flags) < 0) {
    log(logError, 0, "error executing nonblock: %s", strerror(errno));
    return (vmError);
  }

  return (vmOK);
}


/*
 * Parse IP address
 */
vmReturn parse_ip(const char *addr, struct in_addr *inaddr)
{
#ifdef HAVE_INET_ATON
  if (inet_aton(addr, inaddr) != 0)
    return (vmOK);
  else
    return (vmError);
#elif HAVE_INET_ADDR
  long ip;

  if ((ip = inet_addr(addr)) == -1) {
    return (vmError);
  } else {
    inaddr->s_addr = (unsigned long) ip;
    return (vmOK);
  }
#endif /* HAVE_INET_ATON and HAVE_INET_ADDR */
}


/*
 * get_bind_addr: Return a struct in_addr that should be used in our
 * call to bind().  If the user has specified a desired binding
 * address, we try to bind to it; otherwise, we bind to INADDR_ANY.
 * Note that inet_aton() is preferred over inet_addr() so we use it if
 * we can.  If neither is available, we always bind to INADDR_ANY.
 */
struct in_addr *get_bind_addr(const char *addr)
{
  static struct in_addr bind_addr;

  /* Clear the structure */
  memset((char *) &bind_addr, 0, sizeof(bind_addr));

  /* If addr is unspecified, use INADDR_ANY */
  if (addr == NULL) {
    bind_addr.s_addr = htonl(INADDR_ANY);
  } else {
    /* If the parsing fails, use INADDR_ANY */
    if (parse_ip(addr, &bind_addr) != vmOK) {
      log(logError, 0,
	  "get_bind_addr(): %s appears to be an invalid IP address", addr);
      bind_addr.s_addr = htonl(INADDR_ANY);
    }
  }

  return (&bind_addr);
}


/*
 * perform_socket_write: takes a descriptor, a pointer to text, and a
 * text length, and tries once to send that text to the OS.
 *
 * This function must return:
 *
 * -1  If a fatal error was encountered in writing to the descriptor.
 *  0  If a transient failure was encountered (e.g. socket buffer full).
 * >0  To indicate the number of bytes successfully written, possibly
 *     fewer than the number the caller requested be written.
 */
ssize_t perform_socket_write(socket_t desc, const char *txt, size_t length,
			     int *err)
{
  ssize_t result;

  result = write(desc, txt, length);

  /* Write was successful. */
  if (result > 0) {
    if (socket_write_counter)
      (*socket_write_counter)(length);

    return (result);
  }

  if (result == 0) {
    /* This should never happen! */
    log(logError, 0, "write() returned 0!  Please report this!");
    return (-1);
  }

  /*
   * result < 0, so an error was encountered - is it transient?
   * Unfortunately, different systems use different constants to
   * indicate this.
   */

  if (errno == EAGAIN)
    return (0);

  /* Looks like the error was fatal.  Too bad. */

  if (err)
    *err = errno;

  return (-1);
}


/*
 * write_to_descriptor takes a descriptor, and text to write to the
 * descriptor.  It keeps calling the system-level write() until all
 * the text has been delivered to the OS, or until an error is
 * encountered. 'written' is updated to add how many bytes were sent
 * over the socket successfully prior to the return. It is not zero'd.
 *
 * Returns:
 *  +  All is well and good.
 *  0  A fatal or unexpected error was encountered.
 *  -  The socket write would block.
 */
int write_to_descriptor(socket_t desc, const char *txt, int *err)
{
  ssize_t bytes_written, total_written = 0;
  size_t total = strlen(txt);

  while (total > 0) {
    bytes_written = perform_socket_write(desc, txt, total, err);

    if (bytes_written < 0)
      return (0);
    else if (bytes_written == 0) {
      /*
       * Temporary failure -- socket buffer full.  For now we'll just
       * cut off the player, but eventually we'll stuff the unsent
       * text into a buffer and retry the write later.  JE 30 June 98.
       * Implemented the anti-cut-off code he wanted. GG 13 Jan 99.
       */
      log(logWarn, 0, "write_to_descriptor: socket write would block");
      return (-total_written);
    } else {
      txt += bytes_written;
      total -= bytes_written;
      total_written += bytes_written;
    }
  }

  return (total_written);
}


/*
 * Same information about perform_socket_write applies here. I like
 * standards, there are so many of them. -gg 6/30/98
 */
ssize_t perform_socket_read(socket_t desc, char *read_point, size_t space_left,
			    int *err)
{
  ssize_t ret;

  ret = read(desc, read_point, space_left);

  /* Read was successful. */
  if (ret > 0) {
    if (socket_read_counter)
      (socket_read_counter)(ret);

    return (ret);
  }

  /* read() returned 0, meaning we got an EOF. */
  if (ret == 0) {
    // log(logWarn, 0, "EOF on socket read (connection broken by peer)");
    *err = ECONNRESET;
    return (-1);
  }

  /*
   * read returned a value < 0: there was an error
   */

  if (errno == EINTR)
    return (0);

  if (errno == EAGAIN)
    return (0);

  *err = errno;
  return (-1);
}
