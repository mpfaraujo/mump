# VitaliaMUD Makefile

SHELL= /bin/sh

BINDIR= ../../../bin

.PHONY: all dataclean check-dirs purge-mail

all:

dataclean:
	-rm -f {A-E,F-J,K-O,P-T,U-Z}/*

check-dirs:
	mkdir -p A-E F-J K-O P-T U-Z

purge-mail:
	date > ../purge.mail
	$(BINDIR)/delobjs ../players A-E/*.mail >> ../purge.mail
	$(BINDIR)/delobjs ../players F-J/*.mail >> ../purge.mail
	$(BINDIR)/delobjs ../players K-O/*.mail >> ../purge.mail
	$(BINDIR)/delobjs ../players P-T/*.mail >> ../purge.mail
	$(BINDIR)/delobjs ../players U-Z/*.mail >> ../purge.mail
