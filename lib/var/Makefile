# VitaliaMUD Makefile

SHELL= /bin/sh
SUBDIRS= plralias plrmail plrobjs plrtext
IMPMAIL= blug@linkway.com.br

MAIL= /bin/mail

BINDIR= ../../bin

.PHONY: all dataclean install

all:

dataclean:
	-rm -f players banlist pray wtmp
	-rm -f {bugs,ideas,typos}{,.all}
	-rm -f board/*.board clan/* email/* house/*
	-rm -f purge.*
	@for subdir in $(SUBDIRS); do $(MAKE) -C $$subdir $@; done

install:
	@for subdir in $(SUBDIRS); do $(MAKE) -C $$subdir check-dirs; done

purge-players:
	date > purge.pfile
	$(BINDIR)/purgeplay players >> purge.pfile 2>> purge.pfile
	mv players players.old
	mv players.new players

purge-wtmp:
	$(BINDIR)/purgewtmp wtmp
	mv wtmp wtmp.old
	mv wtmp.new wtmp

purge-support: purge-alias purge-mail purge-objs purge-text

purge-alias:
	$(MAKE) -C plralias $@

purge-mail:
	$(MAKE) -C plrmail $@

purge-objs:
	$(MAKE) -C plrobjs $@

purge-text:
	$(MAKE) -C plrtext $@

mail:
	cat purge.pfile | $(MAIL) -s "VitaliaMUD Purge: playerfile" $(IMPMAIL)
	cat purge.alias | $(MAIL) -s "VitaliaMUD Purge: alias-files" $(IMPMAIL)
	cat purge.mail | $(MAIL) -s "VitaliaMUD Purge: mail-files" $(IMPMAIL)
	cat purge.objs | $(MAIL) -s "VitaliaMUD Purge: object-files" $(IMPMAIL)
	cat purge.text | $(MAIL) -s "VitaliaMUD Purge: text-files" $(IMPMAIL)
