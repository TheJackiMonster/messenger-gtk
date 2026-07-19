/*
   This file is part of GNUnet.
   Copyright (C) 2024--2026 GNUnet e.V.

   GNUnet is free software: you can redistribute it and/or modify it
   under the terms of the GNU Affero General Public License as published
   by the Free Software Foundation, either version 3 of the License,
   or (at your option) any later version.

   GNUnet is distributed in the hope that it will be useful, but
   WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Affero General Public License for more details.

   You should have received a copy of the GNU Affero General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.

   SPDX-License-Identifier: AGPL3.0-or-later
 */
/*
 * @author Tobias Frisch
 * @file ui/new_tag.c
 */

#include "new_tag.h"

#include <gnunet/gnunet_common.h>
#include <string.h>

#include "../application.h"
#include "../ui.h"
#include "../util.h"

static void
_add_new_tag(MESSENGER_Application *app,
             UI_NEW_TAG_Handle *handle)
{
  g_assert((app) && (handle));

  char *tag = ui_entry_get_text(handle->tag_entry);

  if (handle->callback)
    handle->callback(
      app,
      handle->selected,
      tag,
      handle->user_data
    );

  if (tag)
    GNUNET_free(tag);
}

static void
handle_tag_entry_changed(GtkEditable *editable,
                         gpointer user_data)
{
  g_assert((editable) && (user_data));

  UI_NEW_TAG_Handle *handle = (UI_NEW_TAG_Handle*) user_data;

  const gchar *text = gtk_editable_get_text(editable);

  adw_alert_dialog_set_response_enabled(
    handle->dialog, "confirm", strlen(text) > 0
  );
}

static void
handle_tag_entry_activate(GtkEntry *entry,
                          gpointer user_data)
{
  g_assert(user_data);

  UI_NEW_TAG_Handle *handle = (UI_NEW_TAG_Handle*) user_data;

  const gchar *text = gtk_editable_get_text(
    GTK_EDITABLE(entry)
  );

  adw_alert_dialog_set_close_response(
    handle->dialog,
    strlen(text) > 0? "confirm" : "cancel"
  );

  if (strlen(text) > 0)
    ui_new_tag_dialog_close(handle);
}

static void
handle_dialog_response(UNUSED AdwAlertDialog* dialog,
                       gchar* response,
                       gpointer user_data)
{
  g_assert((response) && (user_data));

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  if (0 == strcmp(response, "confirm"))
    _add_new_tag(app, &(app->ui.new_tag));

  ui_new_tag_dialog_cleanup(&(app->ui.new_tag));
}

void
ui_new_tag_dialog_init(MESSENGER_Application *app,
                       UI_NEW_TAG_Handle *handle)
{
  g_assert((app) && (handle));

  handle->selected = NULL;
  handle->user_data = NULL;
  handle->callback = NULL;

  handle->builder = ui_builder_from_resource(
    application_get_resource_path(app, "ui/new_tag.ui")
  );

  handle->dialog = ADW_ALERT_DIALOG(
    ui_builder_get_widget(handle->builder, "new_tag_dialog")
  );

  adw_alert_dialog_add_responses(
    handle->dialog,
    "cancel", _("_Cancel"),
    "confirm", _("Confirm"),
    NULL
  );

  adw_alert_dialog_set_response_appearance(
    handle->dialog, "confirm", ADW_RESPONSE_SUGGESTED
  );

  adw_alert_dialog_set_response_enabled(
    handle->dialog, "confirm", false
  );

  handle->tag_entry = GTK_ENTRY(
    ui_builder_get_widget(handle->builder, "tag_entry")
  );

  g_signal_connect(
    handle->tag_entry,
    "changed",
    G_CALLBACK(handle_tag_entry_changed),
    handle
  );

  g_signal_connect(
    handle->tag_entry,
    "activate",
    G_CALLBACK(handle_tag_entry_activate),
    handle
  );

  g_signal_connect(
    handle->dialog,
    "response",
    G_CALLBACK(handle_dialog_response),
    app
  );
}

void
ui_new_tag_dialog_link(UI_NEW_TAG_Handle *handle,
                       UI_NEW_TAG_Callback callback,
                       GList *selected,
                       gpointer user_data)
{
  g_assert((handle) && (callback));

  handle->selected = selected;
  handle->user_data = user_data;
  handle->callback = callback;
}

void
ui_new_tag_dialog_cleanup(UI_NEW_TAG_Handle *handle)
{
  g_assert(handle);

  if (handle->selected)
    g_list_free(handle->selected);

  g_object_unref(handle->builder);

  memset(handle, 0, sizeof(*handle));
}

void
ui_new_tag_dialog_open(UI_NEW_TAG_Handle *handle,
                       GtkWindow *parent)
{
  g_assert(handle);

  adw_dialog_present(
    ADW_DIALOG(handle->dialog),
    GTK_WIDGET(parent)
  );
}

void
ui_new_tag_dialog_close(UI_NEW_TAG_Handle *handle)
{
  g_assert(handle);

  adw_dialog_close(ADW_DIALOG(handle->dialog));
}
