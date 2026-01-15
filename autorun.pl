#!/usr/bin/perl
# »«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»« VitaliaMUD »«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«
#    File: autorun.pl (perl script)
#   Usage: Keeps VitaliaMUD server up and running
#  Author: Juliano Ravasi Ferraz <jferraz@linkway.com.br>
# Version: 1.1
#
# Part of VitaliaMUD utils, Copyright (C) 2000 - Juliano Ravasi Ferraz
# Copyright (C) 2000-2002 - Juliano Ravasi Ferraz
# »«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«

require 5;
use IO::Handle;
use POSIX 'setsid';
use POSIX 'strftime';

$MIMESEND	= "/home/jrf/bin/mimesend";
$ZIP		= "/usr/bin/zip";

$home		= "/home/jrf/vitalia-server";
$cfgfile	= "vitalia.cfg";
$pshift		= 0;
$flags		= '';
$log_to_email	= 1;
$coredump_anal	= 1;
@log_emails	= ('blug@mud.linkway.com.br',
		   'maegali@mud.linkway.com.br',
		   'nemesis@mud.linkway.com.br');

$lib	= "lib";
$bin	= "bin";
$log	= "log";

$server	= "$bin/vitalia";

$lock	= "$lib/.lock";
$core	= "$lib/core";

$mark	= "[autorun script]";

chdir ($home) or die "Can't change to working dir: $!";

foreach $i (@log_emails) {
# $mail_recipients = "$mail_recipients $i";
  $mail_recipients = "$mail_recipients -T \"$i\"";
}

&daemonize();

while (1) {

  open (SYSLOG,   ">> syslog") or die "Can't open syslog"; SYSLOG->autoflush(1);
# open (STDERR,   ">& SYSLOG");
  STDOUT->autoflush(1);
  STDERR->autoflush(1);

  open (DELETE,   ">> $log/delete");     DELETE->autoflush(1);
  open (DTS,      ">> $log/dts");        DTS->autoflush(1);
  open (RIP,      ">> $log/rip");        RIP->autoflush(1);
  open (LEVELS,   ">> $log/levels");     LEVELS->autoflush(1);
  open (USAGE,    ">> $log/usage");      USAGE->autoflush(1);
  open (NEWPLR,   ">> $log/newplayers"); NEWPLR->autoflush(1);
  open (ERRORS,   ">> $log/errors");     ERRORS->autoflush(1);
  open (GODCMDS,  ">> $log/godcmds");    GODCMDS->autoflush(1);
  open (IMMLOG,   ">> $log/immlog");     IMMLOG->autoflush(1);
  open (GODNOTES, ">> $log/godnotes");   GODNOTES->autoflush(1);
  open (BADPWDS,  ">> $log/badpwds");    BADPWDS->autoflush(1);
  open (OUTLAWS,  ">> $log/outlaws");    OUTLAWS->autoflush(1);
  open (CLANS,    ">> $log/clans");      CLANS->autoflush(1);

  $server_up = scalar localtime;

  open (SERVER, "$server $flags -- $cfgfile $pshift 2>&1 |") or die "Can't start server";

  print SYSLOG "$mark Starting game at $server_up.\n";
  print SYSLOG "$mark Running: $server $flags $port\n";
  
  open (RESTARTS, ">> $log/restarts");
  print RESTARTS "$server_up :: started\n";
  close (RESTARTS);

  while (<SERVER>) {
    print SYSLOG;

    print DELETE   if (/self-delete/);
    print DTS      if (/death trap/);
    print RIP      if (/\(RIP\)/);
    print LEVELS   if (/\(Lvl\)/);
    print USAGE    if (/usage/);
    print NEWPLR   if (/\(NEW\)/);
    print ERRORS   if (/SYSERR/);
    print GODCMDS  if (/\(GC\)/);
    print IMMLOG   if (/\(ImmLog\)/);
    print GODNOTES if (/\(GodNote\)/);
    print BADPWDS  if (/Bad PW/);
    print OUTLAWS  if (/PC Killer/ or /PC Thief/);
    print CLANS    if (/\(Clan\)/);
  }

  close (SERVER);
  
  $server_down = scalar localtime;

  open (RESTARTS, ">> $log/restarts");
  if (-r $lock) {
    print SYSLOG "$mark Game crashed at $server_down.\n";
    print RESTARTS "$server_down :: terminated (crash)\n";
    if ($coredump_anal) {
      if (-r $core) {
	print SYSLOG "$mark Coredump found: $core.\n";
	print SYSLOG "$mark Starting coredump analysis...\n";
	open (GDB, "gdb --quiet --batch --se=$server --core=$core --command=misc/segfault.gdb |");
	
	while (<GDB>) {
	  print SYSLOG;
	}

	close (GDB);
	print SYSLOG "$mark Coredump analysis done.\n";
      } else {
	print SYSLOG "$mark No coredump found.\n";
      }
    }
  } else {
    print SYSLOG "$mark Game terminated at $server_down.\n";
    print RESTARTS "$server_down :: terminated (shutdown)\n";
  }
  close (RESTARTS);

  if (-r '.killscript') {
    print SYSLOG "$mark Killing script.\n";
  } elsif (-r '.fastboot') {
    print SYSLOG "$mark Waiting 5 seconds to reboot the server.\n";
  } elsif (-r 'pause') {
    print SYSLOG "$mark Script paused.\n";
  } else {
    print SYSLOG "$mark Waiting 60 seconds to reboot the server.\n";
  }

  if (-s "$lib/var/bugs") {
    open (BUGS, "< $lib/var/bugs");
    open (ALLBUGS, ">> $lib/var/bugs.all");
    print SYSLOG "$mark Received bugs on this session:\n";
    while (<BUGS>) {
      print ALLBUGS;
      print SYSLOG;
    }
    close (BUGS); close (ALLBUGS);
  }
  
  if (-s "$lib/var/ideas") {
    open (IDEAS, "< $lib/var/ideas");
    open (ALLIDEAS, ">> $lib/var/ideas.all");
    print SYSLOG "$mark Received ideas on this session:\n";
    while (<IDEAS>) {
      print ALLIDEAS;
      print SYSLOG;
    }
    close (IDEAS); close (ALLIDEAS);
  }
  
  if (-s "$lib/var/typos") {
    open (TYPOS, "< $lib/var/typos");
    open (ALLTYPOS, ">> $lib/var/typos.all");
    print SYSLOG "$mark Received typos on this session:\n";
    while (<TYPOS>) {
      print ALLTYPOS;
      print SYSLOG;
    }
    close (TYPOS); close (ALLTYPOS);
  }

  open (TOUCH, "> $lib/var/bugs");
  open (TOUCH, "> $lib/var/ideas");
  open (TOUCH, "> $lib/var/typos");
  close (TOUCH);

  close (SYSLOG);

  # log-to-email
  if ($log_to_email) {
    if (-r $lock) {
      $mail_subject = "[VitaliaMUD-Crash] - $server_down."
    } else {
      $mail_subject = "[VitaliaMUD-Shutdown] - $server_down."
    }

#   open (MAILSRC, "< syslog");
#   open (MAILPRG, "| mail -s \"$mail_subject\" $mail_recipients");
#   
#   while (<MAILSRC>) {
#     print MAILPRG;
#   }
#
#   close (MAILPRG); close (MAILSRC);

    ##########################################################################
    $dt = strftime "%Y%m%d%H%M", localtime;
    $nm = "syslog.$dt.txt";
    symlink ("syslog", $nm);
    system ("$ZIP -l syslog.zip $nm");
    unlink ($nm);
    system ("$MIMESEND -m \"mixed\" -S \"$mail_subject\" -F \"mud\@linkway.com.br\" $mail_recipients -f \"syslog.zip\" -c \"application/zip\"");
    unlink ("syslog.zip");
    ##########################################################################
  }

  unlink ("$log/syslog.6") if (-r "$log/syslog.6");
  rename ("$log/syslog.5", "$log/syslog.6") if (-r "$log/syslog.5");
  rename ("$log/syslog.4", "$log/syslog.5") if (-r "$log/syslog.4");
  rename ("$log/syslog.3", "$log/syslog.4") if (-r "$log/syslog.3");
  rename ("$log/syslog.2", "$log/syslog.3") if (-r "$log/syslog.2");
  rename ("$log/syslog.1", "$log/syslog.2") if (-r "$log/syslog.1");
  rename ("syslog", "$log/syslog.1");

  unlink ($lock) if (-r $lock);
  
  if (-r '.killscript') {
    unlink ('.killscript');
    exit;
  }

  if (-r 'pause') {
    sleep (10) while (-r 'pause');
  } elsif (-r '.fastboot') {
    unlink '.fastboot';
    sleep 5;
  } else {
    sleep 60;
  }
}

sub daemonize {
  open (STDIN,  "/dev/null")  or die "Can't read /dev/null: $!";
  open (STDOUT, ">/dev/null") or die "Can't write to /dev/null: $!";
  defined(my $pid = fork)     or die "Can't fork: $!";
  exit if $pid;
  setsid                      or die "Can't start a new session: $!";
}
