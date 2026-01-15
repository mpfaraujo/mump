# VitaliaMUD Makefile

SHELL= /bin/sh

BINDIR= ../../../bin

.PHONY: all dataclean check-dirs purge-alias

all:

dataclean:
	-rm -f {A-E,F-J,K-O,P-T,U-Z}/*

check-dirs:
	mkdir -p A-E F-J K-O P-T U-Z

purge-alias:
	date > ../purge.alias
	$(BINDIR)/delobjs ../players A-E/*.alias >> ../purge.alias
	$(BINDIR)/delobjs ../players F-J/*.alias >> ../purge.alias
	$(BINDIR)/delobjs ../players K-O/*.alias >> ../purge.alias
	$(BINDIR)/delobjs ../players P-T/*.alias >> ../purge.alias
	$(BINDIR)/delobjs ../players U-Z/*.alias >> ../purge.alias
