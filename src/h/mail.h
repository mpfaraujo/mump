/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: mail.h
 *  Usage: header file for mail system
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef MAIL_H
#define MAIL_H

/* Enums ____________________________________________________________________ */
enum {
  mUnread	= BIT_16(0),	/* Unread message			 */
  mDeleted	= BIT_16(1),	/* Deleted message, do not save		 */
};

typedef enum {
  mlrOff,			/* no Mailer interface			 */
  mlrMenu,			/* Mailer menu				 */
  mlrSubject,			/* subject of new message		 */
  mlrBody			/* body of new message			 */
} mlrState;


/* Structures _______________________________________________________________ */
typedef struct MailMsg		MailMsg;

struct MailMsg {
  SLIST_LINK(MailMsg);

  time_t time;
  bitvector16_t status;
  long from_id;
  char *from_name;
  char *recipients;
  char *subject;
  char *body;
};

struct Mailer {
  char *filename;		/* Name of the file assigned to Mailer	 */
  long owner;			/* Owner of this Mailer			 */
  Descriptor *desc;		/* Descriptor of an online Mailer	 */
  mlrState state;		/* Current Mailer state			 */
  unsigned changed:1;		/* Flag: Message list was changed	 */

  LIST_HEADER(MailMsg) msgs;	/* Message list				 */

  struct {			/* Writting new message			 */
    long *to;			/*   Destination			 */
    char *subject;		/*   Message subject			 */
  } newmsg;
};


/* Function prototypes ______________________________________________________ */
void add_recipient_list(char *, long);
MailMsg *dup_message(MailMsg *);
Mailer *load_mailer_ch(Character *);
void unload_mailer(Mailer *);
vmReturn erase_message(MailMsg *, Mailer *);
vmReturn store_message(MailMsg *, long);
int count_mail_messages(Mailer *, bitvector16_t);
int extract_mail(Character *);
void mailerStart(Descriptor *);
void mailerInput(Descriptor *, char *);
void mailerPrompt(Descriptor *, char *);
void Mail_store(long, long, const char *);


#endif /* MAIL_H */
