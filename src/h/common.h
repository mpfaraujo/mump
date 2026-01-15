/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: common.h
 *  Usage: Common header file for all modules of VitaliaMUD
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef COMMON_H
#define COMMON_H

#define SERVER		1		/* We are the VitaliaMUD Server	 */
#define BUILDER		0

#define MUD_VERSION	0x000E00 /* Major/Minor/Revision - MMmmRR */

#include "conf.h"	/* configuration details for current OS		 */
#include "sysdep.h"	/* system-specific defs based on conf.h		 */
#include "compat.h"	/* compatibility functions based on conf.h	 */
#include "list.h"	/* doubly linked-lists support			 */
#include "defs.h"	/* definitions common to the entire source code	 */

#ifndef UTIL
# include "main.h"	/* basic information about the mud boot process	 */
# include "log.h"	/* mud status and output logging		 */
# include "utils.h"	/* utilitary functions                           */
#endif

#ifdef PLUGIN
# include "plugin.h"	/* plugin support structures			 */
#endif

#endif /* COMMON_H */
