/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: descriptor.h
 *  Usage: Header file for descriptor related structures and functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2001 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef DESCRIPTOR_H
#define DESCRIPTOR_H

/* Constants ________________________________________________________________ */
#define MAX_PROMPT_LENGTH	256	/* Max length of prompt		 */
#define MAX_CACHE_LENGTH	8192	/* Max cache length		 */
#define HISTORY_SIZE		5	/* Keep last 5 commands.	 */
#define GARBAGE_SPACE		32	/* Space for **OVERFLOW** etc	 */
#define SMALL_BUFSIZE		1024	/* Static output buffer size	 */
#define LARGE_BUFSIZE	   (MAX_SOCK_BUF - GARBAGE_SPACE - MAX_PROMPT_LENGTH)

#define WTMP_HEADER_SIZE	16

/* Enums ____________________________________________________________________ */
typedef enum {		/* Modes of connectedness */
  CON_PLAYING,		/* Playing - Nominal state	 */
  CON_CONNECTING,	/* Connectiong state (internal)	 */
  CON_CLOSE,		/* Disconnecting		 */
  CON_DISCONNECT,	/* In-game disconnection	 */
  CON_REJECT,		/* Rejecting conn (siteban)	 */
  CON_DETANSI,		/* Detecting ANSI compliance	 */
  CON_NSLOOKUP,		/* Resolving hostname		 */
  CON_IDENTLOOKUP,	/* --unused--			 */
  CON_GET_NAME,		/* Enter char name..		 */
  CON_PASSWORD,		/* Password:			 */
  CON_NEW_NAME,		/* What name you want?		 */
  CON_NAME_CNFRM,	/* Do you want this name, x?	 */
  CON_QSEX,		/* Sex?				 */
  CON_QCLASS,		/* Class?			 */
  CON_EMAIL,		/* Enter your e-mail		 */
  CON_EMAIL_NSLK,	/* E-mail nslookup		 */
  CON_EMAIL_CNFRM,	/* Is your e-mail correct?	 */
  CON_NEWPASSWD,	/* Give me a password for x	 */
  CON_CNFPASSWD,	/* Please retype password:	 */
  CON_REROLL,		/* Reroll your stats		 */
  CON_QHOME,		/* Hometown?			 */
  CON_TERMINATE,	/* Press ENTER to disconnect	 */
  CON_PAUSE,		/* PRESS RETURN after MOTD	 */
  CON_MENU,		/* Your choice: (main menu)	 */
  CON_EXDESC,		/* Enter a new description:	 */
  CON_CHPWD_GETOLD,	/* Changing passwd: get old	 */
  CON_CHPWD_GETNEW,	/* Changing passwd: get new	 */
  CON_CHPWD_VRFY,	/* Verify new password		 */
  CON_CHEMAIL,		/* Changing e-mail: get new	 */
  CON_CHEMAIL_NSLK,	/* Changing e-mail: nslookup	 */
  CON_DELCNF1,		/* Delete confirmation 1	 */
  CON_DELCNF2,		/* Delete confirmation 2	 */
  CON_RB_SKILL,		/* Rebegin: retain skill	 */
  CON_RB_NEW_CLASS,	/* Rebegin: select new class	 */
  CON_RB_REROLL,	/* Rebegin: reroll abils	 */
  CON_RB_QHOME,		/* Rebegin: hometown?		 */
  CON_IMM_CONF		/* Immortalize: confirm?	 */
} desc_state_t;

enum {			/* Flags for descriptor */
  DSC_BLOCKING		= BIT(0),	/* Data sent is blocked		 */
  DSC_AFK		= BIT(1),	/* Away from keyboard		 */
  DSC_LOCK		= BIT(2),	/* Descriptor locked (need pass) */
  DSC_CACHEFULL		= BIT(3),	/* Desc cache is full -- jr	 */
  DSC_LOGGED		= BIT(4),	/* Logged in			 */
  DSC_ANSI		= BIT(5),	/* Client is ANSI compliant	 */
  DSC_PAUSE		= BIT(6)	/* Pause before getting to menu	 */
};

enum {			/* Terminal types */
  TERM_ANSI		= 0,	/* Term with full ANSI support		 */
  TERM_XTERM,			/* Linux-compatible XTerminal		 */
  TERM_DOSANSI,			/* Term with DOS ANSI support		 */
};


/* Enums ____________________________________________________________________ */
enum ps_keep {
  ps_point,
  ps_copy,
  ps_dynamic
};
enum wtmp_type {
  wtmpUnknown,			/* Unknown, generic login		 */
  wtmpLogin,			/* Normal login				 */
  wtmpRecon,			/* Reconnection				 */
  wtmpUsurp,			/* Usurped his own body			 */
  wtmpQuit,			/* Chose 0 in main menu			 */
  wtmpDisconnect,		/* In-game disconnection		 */
  wtmpIdleout,			/* Idle timeout				 */
  wtmpError,			/* Socket error				 */
  wtmpShutdown,			/* Game shutdown			 */
  wtmpReboot,			/* Game reboot				 */
  wtmpCrash,			/* Game crash				 */
  wtmpPlaying,			/* Playing				 */

  wtmp_type_first = wtmpUnknown,	/* bound-check			 */
  wtmp_type_last  = wtmpPlaying		/* bound-check			 */
};

#define is_valid_wtmp(a) ((a) >= wtmp_type_first && (a) <= wtmp_type_last)


/* Structures _______________________________________________________________ */
typedef
struct txt_block {
   char	*text;
   int aliased;
   struct txt_block *next;
} txt_block;

typedef
struct txt_q {
   struct txt_block *head;
   struct txt_block *tail;
} txt_q;

struct Descriptor {
  /* Linked lists */
  SLIST_LINK(Descriptor);	/* Global descriptor list		 */

  /* Descriptor basic information */
  int id;			/* Unique ID assigned to descriptor	 */
  desc_state_t state;		/* Connection state			 */
  time_t login_time;		/* When the person connected		 */
  time_t act_time;		/* Time of the last action		 */
  Character *character;		/* Character linked to this descriptor	 */
  Character *original;		/* Original character if switched	 */
  Descriptor *snoop_by;		/* Who is snooping this char		 */

  /* Connection information */
  socket_t descriptor;		/* File descriptor for socket		 */
  in_addr_t addr;		/* IP address (IPv4 format)		 */
  char *host;			/* Hostname				 */
  int err;			/* Last socket error (errno)		 */

  /* Descriptor/terminal configuration */
  bitvector_t flags;		/* Descriptor flags			 */
  char term_type;		/* Terminal type			 */

  /* Input/Output buffers */
  char inbuf[MAX_RAW_INPUT_LENGTH];  /* buffer for raw input		 */
  char last_input[MAX_INPUT_LENGTH]; /* the last input			 */
  char small_outbuf[SMALL_BUFSIZE];  /* standard output buffer		 */
  char *output;			/* ptr to the current output buffer	 */
  char *cached;			/* cached output			 */
  char **history;		/* History of commands, for ! mostly.	 */
  int history_pos;		/* Circular array position.		 */
  int bufptr;			/* ptr to end of current output		 */
  int bufspace;			/* space left in the output buffer	 */
  struct txt_block *large_outbuf; /* ptr to large buffer, if we need it */
  struct txt_q input;		/* q of unprocessed input		 */

  /* Extra functionality */
  Editor *editor;		/* Text Editor System			 */
  Mailer *mailer;		/* MudMail System			 */
  char *showstr_head;		/* for keeping track of an internal str	 */
  char **showstr_vector;	/* for paging through texts		 */
  char *showstr_header;		/* optional header for paging		 */
  int showstr_count;		/* number of pages to page through	 */
  int showstr_page;		/* which page are we currently showing?	 */

  /* Misc information */
  Command *confirm_cmd;		/* Command to confirm -- jr		 */
  char *confirm_arg;		/* Args to command to confirm		 */
  char bad_pws;			/* number of bad pw attemps this login	 */
  int has_prompt;		/* is the user at a prompt?		 */
};

struct last_data {
  idnum_t ch;			/* Character IDNUM (0 = system)		 */
  level_t level;		/* Character level			 */
  in_addr_t addr;		/* Connection IP address		 */
  char host[HOST_LENGTH+1];	/* Connection host name			 */
  struct {			/* Connection info			 */
    enum wtmp_type type;	/*   Connection type			 */
    time_t time;		/*   Connection time/date		 */
  } connect;
  struct {			/* Disconnection info			 */
    enum wtmp_type type;	/*   Disconnection type			 */
    time_t time;		/*   Disconnection time/date		 */
  } disconnect;
};

#ifdef HAVE_LIBADNS
typedef struct NSLookup		NSLookup;

struct NSLookup {
  SLIST_LINK(NSLookup);		/* Global nslookup list			 */

  Descriptor *desc;		/* Pointer to descriptor		 */
  adns_query query;		/* ADNS Query data			 */
};
#endif


/* Macros ___________________________________________________________________ */
#define page_string(d, str, keep) \
	new_page_string((d), (str), (keep), NULL)

#define DSC_FLAGS(desc)		((desc)->flags)
#define DSC_FLAGGED(desc, flag)	(IS_SET(DSC_FLAGS(desc), (flag)))

#define DSC_TERM_TYPE(desc)	((desc)->term_type)

#define STATE(d)		((d)->state)
#define IS_PLAYING(d)		(STATE(d) == CON_PLAYING)

#define SEND_TO_Q(messg, desc)  write_to_output((messg), desc, FALSE)
#define RAW_SEND_TO_Q(messg, desc)  write_to_output((messg), desc, TRUE)

#define USING_SMALL(d)	((d)->output == (d)->small_outbuf)
#define USING_LARGE(d)  ((d)->output == (d)->large_outbuf)

/* Terminal control */
#define CLS(d) RAW_SEND_TO_Q("\e[H\e[J", (d))


/* Variable prototypes ______________________________________________________ */
#ifndef DESCRIPTOR_C
extern LIST_HEADER(Descriptor) descriptor_list;
extern int buf_largecount, buf_overflows, buf_switches;
# ifdef HAVE_LIBADNS
extern adns_state adns;
extern LIST_HEADER(NSLookup) nslookup_list;
# endif
extern AcceptHnd mud_telnet;
extern FILE *wtmp;
extern size_t this_wtmp;
extern const char *wtmp_types[];
extern const char *wtmp_abbr_types[];
#endif

/* Function prototypes ______________________________________________________ */
int process_output(Descriptor *);
int process_input(Descriptor *);
char *make_prompt(Descriptor *);
void cancel_adns_query(Descriptor *);
void close_socket(Descriptor *);
void check_idle_conn(void);
void write_to_q(const char *, struct txt_q *, int);
int get_from_q(struct txt_q *, char *, int *);
void flush_queues(Descriptor *);
void write_to_output(const char *, Descriptor *, int);
void send_to_cache(const char *, Descriptor *);
void echo_off(Descriptor *);
void echo_on(Descriptor *);
void d_printf(Descriptor *, const char *, ...) __attribute__ ((format (printf, 2, 3)));
void send_to_all(const char *);
vmReturn new_descriptor(Listen *);
vmReturn parse_nslookup(Descriptor *, const char *);
vmReturn init_autoansi(Descriptor *);
vmReturn parse_autoansi(Descriptor *, const char *);
vmReturn init_login(Descriptor *);
void set_term_title(Descriptor *, const char *, ...) __attribute__ ((format (printf, 2, 3)));

void wtmp_init(void);
void wtmp_login(Character *, enum wtmp_type);
void wtmp_logout(Character *, enum wtmp_type);
void wtmp_finish(enum wtmp_type);

/* in modify.c */
void new_page_string(Descriptor *, char *, enum ps_keep, const char *);

#endif	/* DESCRIPTOR_H */
