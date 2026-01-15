# VitaliaMUD Makefile

SHELL= /bin/sh

.PHONY: all install check-dirs dataclean

all:

install: check-dirs

check-dirs:
	mkdir -p var/plr{alias,mail,objs,text}/{A-E,F-J,K-O,P-T,U-Z}/

dataclean:
	-rm -f .lock core*
	@$(MAKE) -C var $@
