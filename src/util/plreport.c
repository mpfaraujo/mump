/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: plreport.c
 *  Usage: Reports all users on playerfile
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "player.h"
#include "utils.h"
#include "db.h"

const char *DFLT_DIR = "lib";
const char *class[] = { "Mag", "Cle", "Lad", "Gue", "Dru" };
const char *gender[] = { "N", "M", "F" };

long long total_gold  = 0;
long long total_bank  = 0;
long int num_plr      = 0;
long int num_deleted  = 0;
long int num_dead     = 0;
long int num_outlaw   = 0;
long int num_punished = 0;

const char *progname;
FILE *output = NULL;
FILE *player_fl = NULL;


void basic_mud_log(const char *format, ...) {
  va_list args;

  if (format == NULL)
    format = "SYSERR: log() received a NULL format.";

  va_start(args, format);
  vfprintf(stderr, format, args);
  va_end(args);

  fprintf(stderr, "\n");
  fflush(stderr);
}


int _get_line(FILE *fl, char *buf, int strip) {
  if (fgets(buf, MAX_STRING_LENGTH, fl) == NULL || feof(fl))
    return (0);

  if (strip) {
    int i = strlen(buf) - 1;
    while (buf[i] == '\n' || buf[i] == '\r')
      buf[i--] = '\0';
  }

  return (1);
}


int get_email(PlayerStore *ch, char *em1, char *em2) {
  char buf[MAX_STRING_LENGTH];
  char name[64], filename[128];
  char *m, *ptr;
  FILE *fp;

  *em1 = '\0';
  *em2 = '\0';

  strcpy(name, ch->name);
  for (ptr = name; *ptr; ptr++)
    *ptr = LOWER(*ptr);

  switch (*name) {
    case 'a':  case 'b':  case 'c':  case 'd':  case 'e':
      m = "A-E"; break;
    case 'f':  case 'g':  case 'h':  case 'i':  case 'j':
      m = "F-J"; break;
    case 'k':  case 'l':  case 'm':  case 'n':  case 'o':
      m = "K-O"; break;
    case 'p':  case 'q':  case 'r':  case 's':  case 't':
      m = "P-T"; break;
    case 'u':  case 'v':  case 'w':  case 'x':  case 'y':  case 'z':
      m = "U-Z"; break;
    default:
      m = "ZZZ"; break;
  }

  sprintf(filename, "%s%s/%s.%s", DIR_PLRTEXT, m, name, SUF_TEXT);

  if (!(fp = fopen(filename, "r")))
    return (0);

  while (_get_line(fp, buf, TRUE)) {
    et_type_t type = etext_multiline;
    char *bp;

    if (buf == '\0')	// Empty line
      continue;

    for (bp = buf + 1; *bp; bp++)
      if (*bp == '\t' || *bp == ' ') {
	*bp++ = '\0';
	type = etext_oneline;
	break;
      }

    if (type == etext_oneline) {
      if (strcasecmp(buf, "email") == 0) {
	strncpy(em1, bp, 256);
	em1[255] = '\0';
      } else if (strcasecmp(buf, "email-r") == 0) {
	strncpy(em2, bp, 256);
	em2[255] = '\0';
      }
    } else if (type == etext_multiline) {
      while (_get_line(fp, buf, TRUE) && *buf != '~');
    }
  }

  if (*em2 && !*em1) {
    strcpy(em1, em2);
    *em2 = '\0';
  } else if (*em1 && *em2 && strcasecmp(em1, em2) == 0) {
    *em2 = '\0';
  } else if (!*em1) {
    strcpy(em1, " - ");
  }

  fclose(fp);
  return (1);
}


void show_player(PlayerStore *ch) {
  char last[256], email1[256], email2[256];
  int del, dead, siteok, frozen, jailed, mute, notitle, outlaw;

  strftime(last, 256, "%b %d %Y", localtime(&ch->time.access));

  get_email(ch, email1, email2);

  del    = IS_SET(ch->flags, PLR_DELETED);
  dead   = IS_SET(ch->flags, PLR_DEAD);
  siteok = IS_SET(ch->flags, PLR_SITEOK);
  frozen = IS_SET(ch->flags, PLR_FROZEN);
  jailed = IS_SET(ch->flags, PLR_JAILED);
  mute   = IS_SET(ch->flags, PLR_NOSHOUT);
  notitle= IS_SET(ch->flags, PLR_NOTITLE);
  outlaw = IS_SET(ch->flags, PLR_KILLER | PLR_THIEF);

  num_plr++;
  total_gold += ch->points.gold;
  total_bank += ch->points.bank_gold;

  fprintf(output,
#ifdef USE_THOUSANDS_SEP
	  "%5ld [%3d %3s-%1s] %-12s %c%-50s %-32s %-11s %'11ld %'11ld",
#else
	  "%5ld [%3d %3s-%1s] %-12s %c%-50s %-32s %-11s %11ld %11ld",
#endif
	  ch->idnum, ch->level, class[(int) ch->chclass],
	  gender[(int) ch->sex], ch->name, ch->bad_pws ?
	  '+' : ' ', ch->host, email1, last, ch->points.gold,
	  ch->points.bank_gold);

  if (ch->level >= LVL_DEMIGOD)
    fprintf(output, " ***");
  else
    fprintf(output, " %+3d", ch->karma);

  if (del) {
    fprintf(output, " DELETED");
    num_deleted++;
  }
  if (dead) {
    fprintf(output, " DEAD");
    num_dead++;
  }
  if (siteok)
    fprintf(output, " SITEOK");
  if (frozen)
    fprintf(output, " FROZEN");
  if (jailed)
    fprintf(output, " JAILED");
  if (mute)
    fprintf(output, " MUTE");
  if (notitle)
    fprintf(output, " NOTITLE");

  if (frozen | mute | notitle)
    num_punished++;

  if (outlaw) {
    fprintf(output, " OUTLAW");
    num_outlaw++;
  }

  fprintf(output, "\n");

  if (*email2)
    fprintf(output, "%-5.5s %-11.11s %-12s %51s %-32s\n",
	    "", "", ch->name, "email-r:", email2);
}


void gen_report(void) {
  PlayerStore ch;

  for (; !feof(player_fl);) {
    fread(&ch, sizeof(PlayerStore), 1, player_fl);
    if (feof(player_fl))
      break;

    show_player(&ch);
  }
}


void report_header(void) {
  time_t ct = time(0);
  char *tmstr = ctime(&ct);

  tmstr[strlen(tmstr) - 1] = '\0';

  fprintf(output, "                .v~\n");
  fprintf(output, "               .(W      ';;'    ';' ,,   ,      ,;;  ';;   ,,\n");
  fprintf(output, "              /<M.       ;;     ,'  ''  ,;      ''    ;;   ''\n");
  fprintf(output, "\\~b__________/$@|\\--------;;   ,'  ';; ';;'' .,'';.   ;;  ';;  .,'';.-------.\n");
  fprintf(output, " >@)$$$$$$$$($( )#H>======';, ,'    ;;  ;;   '' ,;;   ;;   ;;  '' ,;;===----->\n");
  fprintf(output, "/_p~~~~~~~~~~\\$@|/---------';;;     ;;  ;;   .,' ;;   ;;   ;;  .,' ;;-------'\n");
  fprintf(output, "              \\<M`           ;     ,;;, ';,' ';,';;.',;;, ,;;, ';,';;.'\n");
  fprintf(output, "               `(B\n");
  fprintf(output, "_________________`?___________________[ Relatório do arquivo de jogadores ]___\n\n");
  fprintf(output, "   Gerado em: %s\n\n", tmstr);
  fprintf(output, " ID  | Classe    | Nome       | Endereço                                          | E-Mail                         | Logon     | Moedas    | Banco     | K | Flags\n");
  fprintf(output, "-----+-----------+------------+---------------------------------------------------+--------------------------------+-----------+-----------+-----------+---+-------···\n");
}


void report_footer(void) {
  fprintf(output, "-------------------------------------------------------------------------------------------------------------------------------------------------------------------···\n\n");
  fprintf(output, "            Total de personagens: %5ld\n", num_plr);
  fprintf(output, "           Personagens excluídos: %5ld\n", num_deleted);
  fprintf(output, "              Personagens mortos: %5ld\n", num_dead);
  fprintf(output, "        Personagens foras-da-lei: %5ld\n", num_outlaw);
  fprintf(output, "             Personagens punidos: %5ld\n\n", num_punished);
#ifdef USE_THOUSANDS_SEP
  fprintf(output, "   Total de moedas com jogadores: %'15lld\n", total_gold);
  fprintf(output, "        Total de moedas em banco: %'15lld\n", total_bank);
#else
  fprintf(output, "   Total de moedas com jogadores: %15lld\n", total_gold);
  fprintf(output, "        Total de moedas em banco: %15lld\n", total_bank);
#endif
}


int main(int argc, char **argv, char **envp) {
  long size, recs;
  int c;
  const char *dir;

  if ((progname = strrchr(*argv, '/')))
    progname++;
  else
    progname = *argv;

  setlocale(LC_NUMERIC, "en_DK");
  dir = DFLT_DIR;

  while ((c = getopt(argc, argv, "d:o:")) != -1)
    switch (c) {
      case 'd':
	dir = optarg;
	break;
      case 'o':
	if ((output = fopen(optarg, "w")) == NULL) {
	  fprintf(stderr, "Can't open output file %s: %s\n", optarg, strerror(errno));
	  exit(1);
	}
	break;
      default:
	fprintf(stderr, "usage: %s [-d <lib-dir>] [-o <output-file>]\n", progname);
	exit(1);
    }

  argc -= optind;
  argv += optind;

  if (!output)		// No output file, use stdout
    output = stdout;

  // Switch to data directory
  if (chdir(dir) < 0) {
    fprintf(stderr, "%s: FATAL ERROR: couldn't switch to data directory: %s\n",
	    progname, strerror(errno));
    exit(1);
  }

  // Open playerfile
  if ((player_fl = fopen(FILE_PLAYER, "r+b")) == NULL) {
    fprintf(stderr, "%s: FATAL ERROR: couldn't open playerfile: %s\n",
	    progname, strerror(errno));
    exit(1);
  }

  fseek(player_fl, 0L, SEEK_END);
  size = ftell(player_fl);
  rewind(player_fl);

  if (size % sizeof(PlayerStore))
    fprintf(stderr, "%s: WARNING: playerfile is probably corrupt!!\n",
	    progname);

  recs = size / sizeof(PlayerStore);

  if (!recs) {
    fprintf(stderr, "%s: Playerfile is empty, nothing to report.\n",
	    progname);
    exit(0);
  }

  fprintf(stderr, "%s: Playerfile open, %ld records.\n", progname, recs);
  fprintf(stderr, "%s: Generating report...\n", progname);

  report_header();
  gen_report();
  report_footer();

  fprintf(stderr, "%s:   Done.\n", progname);

  fclose(player_fl);
  fclose(output);
  return (0);
}
