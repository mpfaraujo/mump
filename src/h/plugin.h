/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: plugin.h
 *  Usage: Plugin support structures and functions
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef PLUGIN_H
#define PLUGIN_H


/*
 * To add a new plugin event:
 *
 * 1. Add it's typedef, with it's parameters and it's return type below,
 *    under "Function types", where pointed.
 *
 * 2. Add it's pointer on "Plugin" structure below, under "Structures",
 *    where pointed.
 *
 * 3. Add it's prototype (for plugins) below, under "Plugin internals",
 *    where pointed.
 *
 * 4. Add a RET_FUNC line for the new event on plugin.c,
 *    retrieve_plugin_functions() function, where pointed.
 *
 * 5. Add a PRINT_IF_EVENT line for the new event on plugin.c, show_plugins()
 *    function, where pointed.
 */

/* Directories ______________________________________________________________ */
#define DIR_PLUGINS	"plugins/"	/* Where plugins are installed	 */

#define FILE_PLUGINS_LIST	DIR_PLUGINS"plugins.list"
#define FILE_PLUGINS_DEP	DIR_PLUGINS"plugins.dep"


/* Function types ___________________________________________________________ */
typedef int (plugin_load_func)(void);
typedef int (plugin_unload_func)(void);
typedef int (new_descriptor_event)(Descriptor *);
typedef void (new_player_event)(Character *);
typedef int (player_login_event)(Character *);
typedef void (player_logout_event)(Character *);
typedef void (player_enter_event)(Character *);
typedef void (player_quit_event)(Character *);
typedef void (player_linkless_event)(Character *);
typedef void (player_recon_event)(Character *);
typedef int (player_command_event)(Character *, Command *, const char *, char *);
typedef int (player_speech_event)(Character *, int, void *, char *);
typedef void (pc_death_event)(Character *);
typedef void (npc_death_event)(Character *);
typedef void (finish_db_event)(void);
typedef void (system_shutdown_event)(int);
/* --- (new events goes here) --- */


/* Structures _______________________________________________________________ */
typedef struct PluginParam	PluginParam;
typedef struct Plugin		Plugin;

struct PluginParam {
  char *name;
  char *value;
};

struct Plugin {
  SLIST_LINK(Plugin);

  /* Plugin load information */
  const char *handle;
  const char *name;
  const char *dep;
  void *address;
  PluginParam *param;

  /* Events handled by the plugin */
  plugin_unload_func	*plugin_unload;
  new_descriptor_event	*on_new_descriptor;	/* TODO */
  new_player_event	*on_new_player;		/* TODO */
  player_login_event	*on_player_login;
  player_logout_event	*on_player_logout;
  player_enter_event	*on_player_enter;
  player_quit_event	*on_player_quit;
  player_linkless_event	*on_player_linkless;	/* TODO */
  player_recon_event	*on_player_recon;	/* TODO */
  player_command_event	*on_player_command;
  player_speech_event	*on_player_speech;
  pc_death_event	*on_pc_death;
  npc_death_event	*on_npc_death;
  finish_db_event	*on_finish_db;		/* TODO */
  system_shutdown_event	*on_system_shutdown;	/* TODO */
  /* --- (new events goes here) --- */
};


/* Macros ___________________________________________________________________ */
#ifdef PLUGIN
#define HAS_ENV(n)	({						\
  int _i_;								\
  for (_i_ = 0; param_table[_i_].name; _i_++)				\
    if (!strcmp((n), param_table[_i_].name))				\
      break;								\
  param_table[_i_].name ? 1 : 0;					\
})

#define GET_ENV(n)	({						\
  int _i_;								\
  for (_i_ = 0; param_table[_i_].name; _i_++)				\
    if (!strcmp((n), param_table[_i_].name))				\
      break;								\
  param_table[_i_].value;						\
})

#define PLUGIN_HANDLE(handle)	const char plugin_handle[] = (handle)
#define PLUGIN_NAME(name)	const char plugin_name[] = (name)
#define PLUGIN_DEP(dep)		const char plugin_dep[] = (dep)
#endif	/* PLUGIN */


/* Plugin internals _________________________________________________________ */
#ifdef PLUGIN
/* functions declaractions */
plugin_load_func	plugin_load;
plugin_unload_func	plugin_unload;
new_descriptor_event	on_new_descriptor;
new_player_event	on_new_player;
player_login_event	on_player_login;
player_logout_event	on_player_logout;
player_enter_event	on_player_enter;
player_quit_event	on_player_quit;
player_linkless_event	on_player_linkless;
player_recon_event	on_player_recon;
player_command_event	on_player_command;
player_speech_event	on_player_speech;
pc_death_event		on_pc_death;
npc_death_event		on_npc_death;
finish_db_event		on_finish_db;
system_shutdown_event	on_system_shutdown;
/* --- (new events goes here) --- */

/* internal data */
Plugin			*self;
PluginParam		*param_table;
#endif	/* PLUGIN */


/* Global variables _________________________________________________________ */
#ifndef PLUGIN_C
extern LIST_HEADER(Plugin) loaded_plugins;
#endif


/* Function prototypes ______________________________________________________ */
vmReturn load_plugin(const char *, const char *);
vmReturn unload_plugin(Plugin *);
void pl_log(logFlags, level_t, const char *, ...) __attribute__((format(printf, 3, 4)));

/* functions from other modules */
vmReturn register_show_command(const char *, level_t, show_command_func *);
vmReturn unregister_show_command(show_command_func *);


#endif	/* PLUGIN_H */
