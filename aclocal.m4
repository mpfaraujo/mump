dnl VitaliaMUD, Copyright (C) 2000-2001 - Juliano Ravasi Ferraz

dnl Check for various mud options
AC_DEFUN(MUD_CHECK_DEBUG, [
  AC_ARG_ENABLE(debug, [  --enable-debug          enable better debug support])
  if test ${enable_debug-no} = yes; then
    CFLAGS="-ggdb -fno-builtin"
  fi
])

AC_DEFUN(MUD_CHECK_OPTIONS, [
  AC_ARG_ENABLE(global-debug,
    [  --enable-global-debug   enable global debug option],
    [
      if test $enable_global_debug = yes; then
	AC_DEFINE(USE_GLOBAL_DEBUG)
      fi
    ])
  AC_ARG_ENABLE(mcheck,
    [  --enable-mcheck         enable memory leak tracing],
    [
      if test $enable_mcheck = yes; then
	AC_DEFINE(USE_MCHECK)
      fi
    ])
])

dnl Check for lib adns
AC_DEFUN(MUD_CHECK_LIBADNS, [
  AC_MSG_CHECKING(if GNU ADNS support is requested)

  AC_ARG_ENABLE(
    adns,
    [  --enable-adns           force GNU ADNS support
  --disable-adns          skip GNU ADNS support],
    WITH_ADNS=$enableval, WITH_ADNS="check")

  if test $WITH_ADNS = yes; then
    AC_MSG_RESULT(yes)
    AC_CHECK_LIB(adns, adns_init,
      AC_DEFINE(HAVE_LIBADNS) LIBS="-ladns $LIBS",
      AC_MSG_ERROR([Your system does not have the ADNS library properly instaled.]))
    AC_CHECK_HEADER(adns.h,,
      [AC_MSG_ERROR([Couldn't find adns.h header file, necessary for GNU ADNS support.])])
  elif test $WITH_ADNS = check; then
    AC_MSG_RESULT(unknown)
    AC_CHECK_LIB(adns, adns_init,
      AC_CHECK_HEADER(adns.h,
	AC_DEFINE(HAVE_LIBADNS) LIBS="-ladns $LIBS",
	AC_MSG_WARN(GNU ADNS support disabled.)),
      AC_MSG_WARN(GNU ADNS support disabled.))
  else
    AC_MSG_RESULT(no)
  fi
])

dnl Check for lib bx
AC_DEFUN(MUD_CHECK_LIBBX, [
  AC_CHECK_LIB(bx, bx_init_parser,
    AC_DEFINE(HAVE_LIBBX) LIBS="-lbx $LIBS",
    AC_MSG_ERROR([Your system does not have the bx library properly instaled.
Install a fresh copy from http://libbx.sourceforge.net and try again.]))
  AC_CHECK_HEADER(bx.h,,
    AC_MSG_ERROR([[Could not find bx.h header file, necessary to compile VitaliaMUD.]]))
  AC_CACHE_CHECK([if libbx version is >= 0.0.2], ac_cv_libbx_version, [
    AC_TRY_RUN(
changequote(<<,>>)dnl
<<
#include <stdlib.h>
#include <stdio.h>
#include <bx.h>
int main(void) {
  return !((bx_version[0] > 0) ||
           (bx_version[0] == 0 && bx_version[1] > 0) ||
	   (bx_version[0] == 0 && bx_version[1] == 0 && bx_version[2] >= 2));
}
>>,
changequote([,])dnl
ac_cv_libbx_version=yes, ac_cv_libbx_version=no, ac_cv_libbx_version=no)])
  if test $ac_cv_libbx_version = no; then
    AC_MSG_ERROR([Your system does not have libbx version >= 0.0.2.
Update your system with a fresh copy from http://libbx.sourceforge.net and
try again.])
  fi
])

dnl Check for lib dl
AC_DEFUN(MUD_CHECK_LIBDL, [
  AC_ARG_ENABLE(plugins, [  --disable-plugins       disable plugin support])

  if test ${enable_plugins-yes} = yes; then
    AC_CHECK_LIB(dl, dlopen, [
      AC_DEFINE(HAVE_LIBDL)
      AC_DEFINE(PLUGIN_SUPPORT)
      LIBS="-ldl $LIBS"
      LDFLAGS="-rdynamic $LDFLAGS"
      PLUGINS_TARGET="plugins"])
  else
    PLUGINS_TARGET="no-plugins"
  fi
])

dnl Check for crypt() support
AC_DEFUN(MUD_CHECK_LIBCRYPT, [
  AC_CHECK_LIB(crypt, crypt,
    AC_DEFINE(HAVE_LIBCRYPT) LIBS="-lcrypt $LIBS" LIBCRYPT="-lcrypt")
  AC_CHECK_HEADER(crypt.h)
  if test ${ac_cv_lib_crypt_crypt-no} = yes; then
    AC_CACHE_CHECK([if crypt does MD5 encryption], ac_cv_md5_crypt, [
      if test ${ac_cv_header_crypt_h-no} = yes; then
	crypt_header="#include <crypt.h>"
      fi
      AC_TRY_RUN([
#include <string.h>
$crypt_header
int main(void) {
  const char *right = "test";
  const char *wrong = "wrong";
  const char *enc = "\0441\044LSoHw8C0\044.TrVFW8Qm8Ou9.a.rVrUD.";
  return (strcmp(enc, crypt(right, enc)) || !strcmp(enc, crypt(wrong, enc)));
}
], ac_cv_md5_crypt=yes, ac_cv_md5_crypt=no, ac_cv_md5_crypt=no)])
    if test $ac_cv_md5_crypt = yes; then
      AC_DEFINE(HAVE_MD5_CRYPT)
    fi
  fi
])

dnl Check if the type socklen_t is defined anywhere
AC_DEFUN(AC_TYPE_SOCKLEN_T, [
  AC_CACHE_CHECK(for socklen_t, ac_cv_type_socklen_t, [
    AC_TRY_COMPILE([
      #include <sys/types.h>
      #include <sys/socket.h>
    ],[
      socklen_t foo;
    ],[
      ac_cv_type_socklen_t=yes
    ],[
      ac_cv_type_socklen_t=no
    ])
  ])
  if test $ac_cv_type_socklen_t = no; then
    AC_DEFINE(socklen_t, int)
  fi
])

dnl Check if the type in_addr_t is defined anywhere
AC_DEFUN(AC_TYPE_IN_ADDR_T, [
  AC_CACHE_CHECK(for in_addr_t, ac_cv_type_in_addr_t, [
    AC_TRY_COMPILE([
      #include <sys/types.h>
      #include <netinet/in.h>
    ],[
      in_addr_t foo;
    ],[
      ac_cv_type_in_addr_t=yes
    ],[
      ac_cv_type_in_addr_t=no
    ])
  ])
  if test $ac_cv_type_in_addr_t = no; then
    AC_DEFINE(in_addr_t, unsigned long)
  fi
])

dnl Check if the type in_port_t is defined anywhere
AC_DEFUN(AC_TYPE_IN_PORT_T, [
  AC_CACHE_CHECK(for in_port_t, ac_cv_type_in_port_t, [
    AC_TRY_COMPILE([
      #include <sys/types.h>
      #include <netinet/in.h>
    ],[
      in_port_t foo;
    ],[
      ac_cv_type_in_port_t=yes
    ],[
      ac_cv_type_in_port_t=no
    ])
  ])
  if test $ac_cv_type_in_port_t = no; then
    AC_DEFINE(in_port_t, unsigned short)
  fi
])

dnl Check for C99 stdint types
AC_DEFUN(MUD_CHECK_STDINT_TYPES,  [
  AC_CACHE_CHECK(for stdint types, ac_cv_stdint_types, [
    if test $ac_cv_header_stdint_h = no; then
      ac_cv_stdint_types=no
    else
      AC_TRY_COMPILE([
	#include <stdint.h>
	#include <sys/types.h>
      ],[
	uint8_t foo1;
	uint16_t foo2;
	uint32_t foo3;
      ],[
	ac_cv_stdint_types=C99
      ],[
	AC_TRY_COMPILE([
	  #include <stdint.h>
	  #include <sys/types.h>
	],[
	  u_int8_t foo1;
	  u_int16_t foo2;
	  u_int32_t foo3;
	],[
	  ac_cv_stdint_types='old style'
	],[
	  ac_cv_stdint_types=no
	])
      ])
    fi

    if test $ac_cv_stdint_types = 'old style'; then
      AC_DEFINE(uint8_t, u_int8_t)
      AC_DEFINE(uint16_t, u_int16_t)
      AC_DEFINE(uint32_t, u_int32_t)
    elif test $ac_cv_stdint_types = no; then
      AC_DEFINE(uint8_t, unsigned char)
      AC_DEFINE(uint16_t, unsigned short)
      AC_DEFINE(uint32_t, unsigned long)
    fi
  ])
])
