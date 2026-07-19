/*
   This file is part of GNUnet.
   Copyright (C) 2022--2026 GNUnet e.V.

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
 * @file ui/delete_messages.c
 */

#include "delete_messages.h"

#include "../data/delay.h"

#include "../application.h"
#include "../ui.h"
#include "../util.h"

static void
handle_dialog_response(UNUSED AdwAlertDialog* dialog,
                       gchar* response,
                       gpointer user_data)
{
  g_assert((response) && (user_data));

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  app->settings.hide_delete_dialog = gtk_check_button_get_active(
      GTK_CHECK_BUTTON(app->ui.delete_messages.hide_checkbox)
  );

  if (0 == strcmp(response, "confirm"))
  {
    MsgDelay *delay = MSG_DELAY(gtk_drop_down_get_selected_item(
      app->ui.delete_messages.delay_dropdown
    ));

    gulong duration = delay? msg_delay_get_duration(delay) : 0;

    if (app->ui.delete_messages.callback)
      app->ui.delete_messages.callback(
        app,
        app->ui.delete_messages.selected,
        duration
      );
  }

  ui_delete_messages_dialog_cleanup(&(app->ui.delete_messages));
}

void
ui_delete_messages_dialog_init(MESSENGER_Application *app,
                               UI_DELETE_MESSAGES_Handle *handle)
{
  g_assert((app) && (handle));

  handle->selected = NULL;
  handle->callback = NULL;

  handle->builder = ui_builder_from_resource(
    application_get_resource_path(app, "ui/delete_messages.ui")
  );

  handle->dialog = ADW_ALERT_DIALOG(
    ui_builder_get_widget(handle->builder, "delete_messages_dialog")
  );

  adw_alert_dialog_add_responses(
    handle->dialog,
    "cancel", _("_Cancel"),
    "confirm", _("Confirm"),
    NULL
  );

  adw_alert_dialog_set_response_appearance(
    handle->dialog, "confirm", ADW_RESPONSE_DESTRUCTIVE
  );

  handle->delay_store = G_LIST_STORE(
    ui_builder_get_object(handle->builder, "delay_store")
  );

  {
    g_list_store_append(handle->delay_store, msg_delay_new(_("Off"), 0));
    g_list_store_append(handle->delay_store, msg_delay_new(_("4 weeks"), 28*24*60*60));
    g_list_store_append(handle->delay_store, msg_delay_new(_("1 week"), 7*24*60*60));
    g_list_store_append(handle->delay_store, msg_delay_new(_("1 day"), 24*60*60));
    g_list_store_append(handle->delay_store, msg_delay_new(_("8 hours"), 8*60*60));
    g_list_store_append(handle->delay_store, msg_delay_new(_("1 hour"), 60*60));
    g_list_store_append(handle->delay_store, msg_delay_new(_("5 minutes"), 5*60));
    g_list_store_append(handle->delay_store, msg_delay_new(_("30 seconds"), 30));
  }

  handle->delay_dropdown = GTK_DROP_DOWN(
    ui_builder_get_widget(handle->builder, "delay_dropdown")
  );

  gtk_drop_down_set_expression(
    handle->delay_dropdown,
    gtk_property_expression_new(
      TYPE_MSG_DELAY,
      NULL,
      "name"
    )
  );

  gtk_drop_down_set_selected(handle->delay_dropdown, 0);

  handle->hide_checkbox = GTK_CHECK_BUTTON(
    ui_builder_get_widget(handle->builder, "hide_checkbox")
  );

  g_signal_connect(
    handle->dialog,
    "response",
    G_CALLBACK(handle_dialog_response),
    app
  );
}

void
ui_delete_messages_dialog_link(UI_DELETE_MESSAGES_Handle *handle,
                               UI_DELETE_MESSAGES_Callback callback,
                               GList *selected)
{
  g_assert((handle) && (callback));

  handle->selected = selected;
  handle->callback = callback;
}

void
ui_delete_messages_dialog_cleanup(UI_DELETE_MESSAGES_Handle *handle)
{
  g_assert(handle);

  g_object_unref(handle->builder);

  if (handle->selected)
    g_list_free(handle->selected);

  memset(handle, 0, sizeof(*handle));
}

void
ui_delete_messages_dialog_open(UI_DELETE_MESSAGES_Handle *handle,
                               GtkWindow *parent)
{
  g_assert(handle);

  adw_dialog_present(
    ADW_DIALOG(handle->dialog),
    GTK_WIDGET(parent)
  );
}

void
ui_delete_messages_dialog_close(UI_DELETE_MESSAGES_Handle *handle)
{
  g_assert(handle);

  adw_dialog_close(ADW_DIALOG(handle->dialog));
}
