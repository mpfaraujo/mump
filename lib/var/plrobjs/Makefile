# VitaliaMUD Makefile

SHELL= /bin/sh

BINDIR= ../../../bin

.PHONY: all dataclean check-dirs purge-objs

all:

dataclean:
	-rm -f {A-E,F-J,K-O,P-T,U-Z}/*

check-dirs:
	mkdir -p A-E F-J K-O P-T U-Z

purge-objs:
	date > ../purge.objs
	$(BINDIR)/delobjs ../players A-E/*.objs >> ../purge.objs
	$(BINDIR)/delobjs ../players F-J/*.objs >> ../purge.objs
	$(BINDIR)/delobjs ../players K-O/*.objs >> ../purge.objs
	$(BINDIR)/delobjs ../players P-T/*.objs >> ../purge.objs
	$(BINDIR)/delobjs ../players U-Z/*.objs >> ../purge.objs
