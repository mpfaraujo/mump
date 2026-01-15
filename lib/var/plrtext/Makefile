# VitaliaMUD Makefile

SHELL= /bin/sh

BINDIR= ../../../bin

.PHONY: all dataclean check-dirs purge-text

all:

dataclean:
	-rm -f {A-E,F-J,K-O,P-T,U-Z}/*

check-dirs:
	mkdir -p A-E F-J K-O P-T U-Z

purge-text:
	date > ../purge.text
	$(BINDIR)/delobjs ../players A-E/*.text >> ../purge.text
	$(BINDIR)/delobjs ../players F-J/*.text >> ../purge.text
	$(BINDIR)/delobjs ../players K-O/*.text >> ../purge.text
	$(BINDIR)/delobjs ../players P-T/*.text >> ../purge.text
	$(BINDIR)/delobjs ../players U-Z/*.text >> ../purge.text
