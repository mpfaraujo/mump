#!/usr/bin/perl
# »«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»« VitaliaMUD »«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«
#    File: mrtg.pl (perl script)
#   Usage: Reads statistics from VitaliaMUD, suitable for MRTG
#  Author: Juliano Ravasi Ferraz <jferraz@linkway.com.br>
# Version: 1.0
#
# Part of VitaliaMUD utils, Copyright (C) 2001 - Juliano Ravasi Ferraz
# Copyright (C) 2000-2001 - Juliano Ravasi Ferraz
# »«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«»«

die if ($#ARGV < 1);

$mode = $ARGV[0];
open FL, "< $ARGV[1]" or die;

$otime=<FL>;
chop $otime;
$ln=<FL>;
chop $ln;
($host,$uptime)=split(/ /, $ln);
($output,$input)=(<FL> =~ /dat (\d*) (\d*)/);
($maxplr)=(<FL> =~ /plr (\d*)/);
close FL;

if ($uptime == 1) {
  $uptime .= " hour";
} else {
  $uptime .= " hours";
}

if (time() - $otime > 600) {
  $uptime = "[[SERVER IS DOWN!!]]";
  $maxplr = 0;
}

if ($mode eq "plr") {
  print "$maxplr\n";
  print "$maxplr\n";
} else {
  print "$input\n";
  print "$output\n";
}
print "$uptime\n";
print "$host\n";
