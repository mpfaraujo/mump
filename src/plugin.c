/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: plugin.c
 *  Usage: Dynamically loadable plugin support
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define PLUGIN_C
#include "common.h"
#include "character.h"
#include "player.h"
#include "interpreter.h"
#include "handler.h"
#include "plugin.h"

#ifdef PLUGIN_SUPPORT
#include <dlfcn.h>
#endif


/* Command definitions ______________________________________________________ */
#ifdef PLUGIN_SUPPORT
game_command_func do_pload;
game_command_func do_punload;

Command cmd_pload	= { LVL_IMPL, POS_DEAD, do_pload };
Command cmd_punload	= { LVL_IMPL, POS_DEAD, do_punload };
#endif


/* Global variables _________________________________________________________ */
#ifdef PLUGIN_SUPPORT
LIST_HEADER(Plugin) loaded_plugins = LIST_CONSTR;
static Character *log_output = NULL;
static lh_Txt_t dep_list = LIST_CONSTR;
static time_t dep_update = 0;
#endif


/* Functions ________________________________________________________________ */
#ifdef PLUGIN_SUPPORT
static
PluginParam *build_param_table(const char *envstr){
  char *str, *n, *s;

  PluginParam *par;
  int count = 0;

  if (!envstr)
    return (NULL);

  n = str = strdup(envstr);

  CREATE(par, PluginParam, count + 1);
  par[count].name = NULL;
  par[count].value = NULL;

  skip_spaces(&n);
  while (*n) {
    for (s = n; *s != '\0' && *s != ':' && *s != ' '; s++)
      *s = UPPER(*s);

    if (*s == ':') {
      *s++ = '\0';
      par[count].name = strdup(n);
      if (*s == '\0')
	par[count].value = NULL;
      else if (*s == '"') {
	for (n = s; *s != '\0' && *s != '"'; s++);
	if (*s)
	  *s++ = '\0';
	par[count].value = strdup(n);
      } else {
	for (n = s; *s != '\0' && *s != ' '; s++);
	if (*s)
	  *s++ = '\0';
	par[count].value = strdup(n);
      }
    } else {
      if (*s)
        *s++ = '\0';
      par[count].name = strdup(n);
      par[count].value = NULL;
    }

    n = s;

    count++;
    RECREATE(par, PluginParam, count + 1);
    par[count].name = NULL;
    par[count].value = NULL;

    skip_spaces(&n);
  }

  free(str);
  return (par);
}


static
void destroy_param_table(PluginParam *par) {
  int i;

  if (!par)
    return;

  for (i = 0; par[i].name; i++) {
    free(par[i].name);
    if (par[i].value)
      free(par[i].value);
  }

  free(par);
}


static
int check_dependencies_to_load(const char *pl_name) {
  struct stat st_data;
  Txt *txt;
  Plugin *plg;
  char buf[READ_SIZ], *s;

  if (stat(FILE_PLUGINS_DEP, &st_data))
    log(logError, 0, FILE_PLUGINS_DEP ": %s", strerror(errno));
  else if (st_data.st_mtime > dep_update) {
    FILE *fl;

    if ((fl = fopen(FILE_PLUGINS_DEP, "r"))) {
      while ((txt = LIST_HEAD(dep_list))) {
	SLIST_REMOVE(dep_list, txt);
	free(txt->data);
	free(txt);
      }
      while (getline(fl, buf, sizeof(buf), ig_empty | ig_hashed | strip_nl)) {
	CREATE(txt, Txt, 1);
	txt->data = strdup(buf);
	SLIST_APPEND(dep_list, txt);
      }
      fclose(fl);
      dep_update = st_data.st_mtime;
    } else
      log(logError, 0, FILE_PLUGINS_DEP ": %s", strerror(errno));
  }

  SLIST_FOR(dep_list, txt) {
    s = txt->data;
    s = one_argument(s, buf);
    if (strcmp(pl_name, buf))
      continue;

    /* Found the entry on dep_list for this plugin */
    one_argument(s, buf);

    SLIST_FOR(loaded_plugins, plg)
      if (isexactname(plg->handle, buf))
	break;

    if (!plg)
      return (false);
  }

  return (true);
}


static
int check_dependencies_to_unload(const char *pl_name) {
  Plugin *plg;

  SLIST_FOR(loaded_plugins, plg)
    if (plg->dep)
      if (isexactname(pl_name, plg->dep))
	return (false);

  return (true);
}


void pl_log(logFlags flags, level_t level, const char *format, ...) {
  va_list args;

  va_start(args, format);

  if (log_output && GET_LEVEL(log_output) >= level) {
    ch_vprintf(log_output, format, args);
    ch_print(log_output, "\r\n");
  } else
    logv(flags, level, format, args);

  va_end(args);
}


static
void retrieve_plugin_functions(void *pl_address, Plugin *plugin) {
# define RET_FUNC(name) plugin->name = dlsym(pl_address, #name)
  RET_FUNC(plugin_unload);
  RET_FUNC(on_new_descriptor);
  RET_FUNC(on_new_player);
  RET_FUNC(on_player_login);
  RET_FUNC(on_player_logout);
  RET_FUNC(on_player_enter);
  RET_FUNC(on_player_quit);
  RET_FUNC(on_player_linkless);
  RET_FUNC(on_player_recon);
  RET_FUNC(on_player_command);
  RET_FUNC(on_player_speech);
  RET_FUNC(on_pc_death);
  RET_FUNC(on_npc_death);
  RET_FUNC(on_finish_db);
  RET_FUNC(on_system_shutdown);
  /* --- (new events goes here) --- */
# undef RET_FUNC
}
#endif	/* PLUGIN_SUPPORT */


vmReturn load_plugin(const char *pl_name, const char *pl_params) {
#ifdef PLUGIN_SUPPORT
  char filename[PATH_MAX];
  struct stat st_data;
  void *pl_address = NULL;
  int (*load_func)(void);
  PluginParam **param_table;
  Plugin *plugin, **self_ptr;

  getcwd(filename, sizeof(filename));
  if (strlen(filename) + strlen(pl_name) + 16 > PATH_MAX) {
    pl_log(logBrf | logError | logFile, LVL_IMPL,
	   "Couldn't load plugin '%s': %s", pl_name, strerror(ENAMETOOLONG));
    return (vmErrTooBig);
  }

  sprintf(filename, DIR_PLUGINS "%s.so", pl_name);

  if (stat(filename, &st_data)) {
    pl_log(logBrf | logError | logFile, LVL_IMPL,
	   "Couldn't load plugin '%s': %s", pl_name, strerror(errno));
    return (vmError);
  }

  if (!check_dependencies_to_load(pl_name)) {
    pl_log(logBrf | logError | logFile, LVL_IMPL,
	   "Loading plugin '%s': failed dependencies", pl_name);
    return (vmError);
  }

  if ((pl_address = dlopen(filename, RTLD_NOW)) == NULL) {
    pl_log(logBrf | logError | logFile, LVL_IMPL,
	   "Loading plugin '%s': %s", pl_name, dlerror());
    return (vmError);
  }

  SLIST_FOR(loaded_plugins, plugin)
    if (plugin->address == pl_address)
      break;

  if (plugin) {
    pl_log(logBrf | logError | logFile, LVL_IMPL,
	   "Couldn't load plugin '%s': already loaded.", pl_name);
    goto err;
  }

  CREATE(plugin, Plugin, 1);
  INIT_SLIST_LINK(plugin);
  plugin->address = pl_address;
  plugin->param = build_param_table(pl_params);

  if ((plugin->handle = dlsym(pl_address, "plugin_handle")) == NULL)
    goto err_symbol;

  if ((plugin->name = dlsym(pl_address, "plugin_name")) == NULL)
    goto err_symbol;

  plugin->dep = dlsym(pl_address, "plugin_dep");

  if ((self_ptr = dlsym(pl_address, "self")))
    *self_ptr = plugin;

  if ((param_table = dlsym(pl_address, "param_table")))
    *param_table = plugin->param;

  load_func = dlsym(pl_address, "plugin_load");
  retrieve_plugin_functions(pl_address, plugin);

  if (load_func && (*load_func)()) {
    pl_log(logBrf | logError | logFile, LVL_IMPL,
	   "Plugin '%s': error running load function.", pl_name);
    goto err;
  }

  SLIST_INSERT(loaded_plugins, plugin);

  log(logBrf | logFile, LVL_IMPL,
      "Plugin %s (%s) loaded.", plugin->handle, plugin->name);
  return (vmOK);

err_symbol:
  pl_log(logBrf | logError | logFile, LVL_IMPL,
	 "Couldn't load plugin '%s': necessary symbols not found.", pl_name);
  goto err;

err:
  if (pl_address)
    dlclose(pl_address);

  if (plugin) {
    destroy_param_table(plugin->param);
    free(plugin);
  }

  return (vmError);
#else
  return (vmError);
#endif
}


vmReturn unload_plugin(Plugin *plugin) {
#ifdef PLUGIN_SUPPORT
  char pl_name[MAX_INPUT_LENGTH];

  sprintf(pl_name, "%s (%s)", plugin->handle, plugin->name);

  if (!check_dependencies_to_unload(plugin->handle)) {
    pl_log(logBrf | logWarn | logFile, LVL_IMPL,
	   "Plugin '%s': busy.", plugin->handle);
    return (vmErrBusy);
  }

  if (plugin->plugin_unload && (*plugin->plugin_unload)()) {
    pl_log(logBrf | logWarn | logFile, LVL_IMPL,
	   "Plugin '%s': error running unload function.", plugin->handle);
    return (vmError);
  }

  SLIST_REMOVE(loaded_plugins, plugin);

  if (dlclose(plugin->address))
    pl_log(logBrf | logError | logFile, LVL_IMPL,
	   "Releasing plugin handle: %s", dlerror());

  destroy_param_table(plugin->param);
  free(plugin);

  log(logBrf | logFile, LVL_IMPL,
      "Plugin %s unloaded.", pl_name);
  return (vmOK);
#else
  return (vmError);
#endif
}


vmReturn show_plugins(SHOWPRT) {
#ifdef PLUGIN_SUPPORT
  int count = 0, p;
  Plugin *plugin;

  argument = one_argument(argument, arg);

  if (!*arg) {
    /* List loaded plugins */
    SLIST_FOR(loaded_plugins, plugin) {
      count++;
      sprintf(buf, "%-15s :: %s\r\n",
	      plugin->handle, plugin->name);
      vmStrCat(str, buf);
    }

    if (count) {
      sprintf(buf2, "&W%-15.15s .. %s&n\r\n",
	      "Apelido", "Nome");
      *header = buf2;
    } else
      vmStrCpy(str, "Nenhum plugin carregado.\r\n");

    return (vmOK);
  }

  SLIST_FOR(loaded_plugins, plugin)
    if (!strcmp(arg, plugin->handle))
      break;

  if (!plugin) {
    if (ch)
      ch_printf(ch, "Plugin não encontrado.\r\n");
    return (vmError);
  }

  sprintf(buf, "Apelido...: %s\r\n", plugin->handle);
  vmStrCat(str, buf);

  sprintf(buf, "Nome......: %s\r\n", plugin->name);
  vmStrCat(str, buf);

  if (plugin->dep) {
    sprintf(buf, "Depende de: %s\r\n", plugin->dep);
    vmStrCat(str, buf);
  }

  if (plugin->param && plugin->param[0].name) {
    strcpy(buf, "Parâmetros:");
    for (p = 0; plugin->param[p].name; p++)
      sprintf(END_OF(buf), " %s:\"%s\"", plugin->param[p].name, plugin->param[p].value);
    strcat(buf, "\r\n");
    vmStrCat(str, buf);
  }

  count = 0;
  strcpy(buf, "Eventos...:");

#define PRINT_IF_EVENT(evnt) \
  if (plugin->evnt) { sprintf(END_OF(buf), " %s", #evnt); count++; }

  PRINT_IF_EVENT(plugin_unload);
  PRINT_IF_EVENT(on_new_descriptor);
  PRINT_IF_EVENT(on_new_player);
  PRINT_IF_EVENT(on_player_login);
  PRINT_IF_EVENT(on_player_logout);
  PRINT_IF_EVENT(on_player_enter);
  PRINT_IF_EVENT(on_player_quit);
  PRINT_IF_EVENT(on_player_linkless);
  PRINT_IF_EVENT(on_player_recon);
  PRINT_IF_EVENT(on_player_command);
  PRINT_IF_EVENT(on_player_speech);
  PRINT_IF_EVENT(on_pc_death);
  PRINT_IF_EVENT(on_npc_death);
  PRINT_IF_EVENT(on_finish_db);
  PRINT_IF_EVENT(on_system_shutdown);
  /* --- (new events goes here) --- */

#undef PRINT_IF_EVENT

  if (count) {
    strcat(buf, "\r\n");
    vmStrCat(str, buf);
  }

  return (vmOK);
#else
  if (ch)
    ch_printf(ch, "O suporte a plugins não foi instalado.\r\n");

  return (vmError);
#endif
}


#ifdef PLUGIN_SUPPORT
ACMD(do_pload) {
  const char *usage =
    "Uso: pload <nome do plugin>\r\n";

  vmReturn r;

  argument = one_argument(argument, arg);
  skip_spaces(&argument);

  if (!*arg) {
    ch_print(ch, usage);
    return;
  }

  log_output = ch;
  r = load_plugin(arg, argument);
  log_output = NULL;

  if (!SUCCESS(r)) {
    ch_printf(ch, "Não foi possível carregar o plugin '%s'.\r\n", arg);
    return;
  }

  ch_printf(ch, "Plugin carregado com sucesso.\r\n");
}


ACMD(do_punload) {
  const char *usage =
    "Uso: pload <nome do plugin>\r\n";

  Plugin *plugin;
  vmReturn r;

  one_argument(argument, arg);

  if (!*arg) {
    ch_print(ch, usage);
    return;
  }

  SLIST_FOR(loaded_plugins, plugin)
    if (!strcasecmp(arg, plugin->handle))
      break;

  if (!plugin) {
    ch_printf(ch, "Plugin não encontrado.\r\n");
    return;
  }

  log_output = ch;
  r = unload_plugin(plugin);
  log_output = NULL;

  if (!SUCCESS(r)) {
    ch_printf(ch, "Houve algum problema ao descarregar o plugin '%s'.\r\n", arg);
    return;
  }

  ch_printf(ch, "Plugin descarregado com sucesso.\r\n");
}
#endif	/* PLUGIN_SUPPORT */
