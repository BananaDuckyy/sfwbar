/* This entire file is licensed under GNU General Public License v3.0
 *
 * Copyright 2024- sfwbar maintainers
 */

#include "wayland.h"
#include "wintree.h"
#include "gui/capture.h"
#include "util/string.h"
#include "ext-foreign-toplevel-list-v1.h"

#define EXT_FOREIGN_TOPLEVEL_LIST_VERSION 1

static struct ext_foreign_toplevel_list_v1 *ftl_list;

GHashTable *ext_ftl_map;

/* what each handle has told us about its window */
typedef struct {
  struct ext_foreign_toplevel_handle_v1 *handle;
  gchar *id, *appid, *title;
} ext_ftl_info_t;

static GList *ext_ftl_list; /* oldest first */

static gboolean ext_ftl_id_claimed ( const gchar *id )
{
  GList *iter;

  for(iter=wintree_get_list(); iter; iter=g_list_next(iter))
    if(!g_strcmp0(((window_t *)(iter->data))->stable_id, id))
      return TRUE;
  return FALSE;
}

/* Sway reports stable ids itself. Elsewhere, pair a window with a handle by
 * app_id and title. Windows sharing both are paired in order of creation */
void ext_ftl_match ( window_t *win )
{
  GList *iter;
  ext_ftl_info_t *info;

  if(!win || win->pin || win->stable_id)
    return;

  for(iter=ext_ftl_list; iter; iter=g_list_next(iter))
  {
    info = iter->data;
    if(info->id && !g_strcmp0(info->appid, win->appid) &&
        !g_strcmp0(info->title, win->title) && !ext_ftl_id_claimed(info->id))
    {
      wintree_set_stable_id(win->uid, info->id);
      return;
    }
  }
}

static gboolean ext_ftl_map_match ( gpointer key, gpointer value, gpointer d )
{
  return (value == d);
}

gpointer ext_ftl_lookup ( gchar *id )
{
  return id? g_hash_table_lookup(ext_ftl_map, id) : NULL;
}

static void ext_ftl_handle_closed ( void *data,
    struct ext_foreign_toplevel_handle_v1 *toplevel )
{
  ext_ftl_info_t *info = data;

  g_hash_table_foreach_remove(ext_ftl_map, ext_ftl_map_match, toplevel);
  ext_ftl_list = g_list_remove(ext_ftl_list, info);
  g_free(info->id);
  g_free(info->appid);
  g_free(info->title);
  g_free(info);
  ext_foreign_toplevel_handle_v1_destroy(toplevel);
}

static void ext_ftl_handle_done ( void *data,
    struct ext_foreign_toplevel_handle_v1 *toplevel )
{
  /* nop */
}

static void ext_ftl_handle_title ( void *data,
    struct ext_foreign_toplevel_handle_v1 *toplevel,
    const char *title )
{
  str_assign(&((ext_ftl_info_t *)data)->title, g_strdup(title));
}

static void ext_ftl_handle_appid ( void *data,
    struct ext_foreign_toplevel_handle_v1 *toplevel,
    const char *appid )
{
  str_assign(&((ext_ftl_info_t *)data)->appid, g_strdup(appid));
}

static void ext_ftl_handle_identifier ( void *data,
    struct ext_foreign_toplevel_handle_v1 *toplevel,
    const char *id )
{
  GList *iter;

  str_assign(&((ext_ftl_info_t *)data)->id, g_strdup(id));
  g_hash_table_insert(ext_ftl_map, g_strdup(id), toplevel);

  for(iter=wintree_get_list(); iter; iter=g_list_next(iter))
    if(!g_strcmp0(((window_t *)(iter->data))->stable_id, id))
      capture_window(iter->data);
}

static struct ext_foreign_toplevel_handle_v1_listener ext_ftl_handle_impl = {
  .closed = ext_ftl_handle_closed,
  .done = ext_ftl_handle_done,
  .title = ext_ftl_handle_title,
  .app_id = ext_ftl_handle_appid,
  .identifier = ext_ftl_handle_identifier,
};

static void ext_ftl_toplevel ( void *data,
    struct ext_foreign_toplevel_list_v1 *list,
    struct ext_foreign_toplevel_handle_v1 *toplevel )
{
  ext_ftl_info_t *info = g_malloc0(sizeof(ext_ftl_info_t));

  info->handle = toplevel;
  ext_ftl_list = g_list_append(ext_ftl_list, info);
  ext_foreign_toplevel_handle_v1_add_listener(toplevel, &ext_ftl_handle_impl,
      info);
}

static void ext_ftl_finished ( void *data,
    struct ext_foreign_toplevel_list_v1 *list )
{
  /* nop */
}

static struct ext_foreign_toplevel_list_v1_listener ext_ftl_impl = {
  .toplevel = ext_ftl_toplevel,
  .finished = ext_ftl_finished,
};

void ext_ftl_init ( void )
{
  if( !(ftl_list = wayland_iface_register(
          ext_foreign_toplevel_list_v1_interface.name,
          EXT_FOREIGN_TOPLEVEL_LIST_VERSION,
          EXT_FOREIGN_TOPLEVEL_LIST_VERSION,
          &ext_foreign_toplevel_list_v1_interface)) )
    return;

  ext_ftl_map = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
  ext_foreign_toplevel_list_v1_add_listener(ftl_list, &ext_ftl_impl, NULL);
}
