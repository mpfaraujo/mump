ifdef MAKE_VERBOSE
  MESSAGE=
  PRINT=
  EXEC=
else
  define MESSAGE
    @echo "[0;1;34m-=>[0m $(1) '[32m$(2)[0m'..."
  endef
  define PRINT
    @echo "[0;1;34m-=>[0m $(1)"
  endef
  EXEC=@
endif

define INSTALL_FILE
  $(call MESSAGE,Installing,$(1))
  $(EXEC) $(INSTALL) $(1) $(BINDIR)
endef
