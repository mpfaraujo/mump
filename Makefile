# VitaliaMUD Makefile

SHELL	= /bin/sh
SUBDIRS	= src lib
PACKAGE	= vitalia
VERSION	= 0.14.0

bindir	= bin
srcdir	= src
utldir	= src/util

.PHONY: default all vitalia utils install clean distclean \
	dataclean maintainer-clean dist

PROC_MAKEFILES	=		\
	src/Makefile		\
	src/plugins/Makefile	\
	src/util/Makefile

default: all

configure: configure.in aclocal.m4 acconfig.h
	autoconf

config.status: configure
	./configure --no-create

$(PROC_MAKEFILES): %: %.in config.status
	./config.status

all vitalia utils: $(PROC_MAKEFILES)
	@$(MAKE) -C src $@

install: $(PROC_MAKEFILES)
	@$(MAKE) -C src $@
	@$(MAKE) -C lib $@
	@echo ""; \
	 echo "[0;1;34m-=>[0m VitaliaMUD successfully made and installed!"; \
	 echo "    Program binary is [32mbin/vitalia[0m."

clean: $(PROC_MAKEFILES)
	@$(MAKE) -C src $@

distclean: clean
	-rm -f config.*
	-rm -f bin/*
	-rm -f tags src/tags
	-rm -f .killscript .fastboot pause
	@$(MAKE) -C src $@

dataclean: .maintainer
	-rm -f log/* syslog*
	@$(MAKE) -C lib $@

maintainer-clean: distclean dataclean
	@rm -f src/*.d src/util/*.d
	@rm -rf lib/var/plr{alias,mail,objs,text}/{A-E,F-J,K-O,P-T,U-Z}/

dist:
	rm -rf $(PACKAGE)-$(VERSION)/
	mkdir $(PACKAGE)-$(VERSION)
	mkdir $(PACKAGE)-$(VERSION)/bin $(PACKAGE)-$(VERSION)/log
	cp -a src/ lib/ doc/ misc/ $(PACKAGE)-$(VERSION)
	cp acconfig.h aclocal.h configure.in configure $(PACKAGE)-$(VERSION)
	cp autorun* Makefile vitalia.cfg $(PACKAGE)-$(VERSION)
	cp zone-pack zone-install $(PACKAGE)-$(VERSION)
	tar cvfz $(PACKAGE)-$(VERSION).tgz --exclude=CVS $(PACKAGE)-$(VERSION)/
	rm -rf $(PACKAGE)-$(VERSION)/
