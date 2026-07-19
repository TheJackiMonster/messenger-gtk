/*
   This file is part of GNUnet.
   Copyright (C) 2026 GNUnet e.V.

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
 * @file ui/send_delayed_message.c
 */

#include "send_delayed_message.h"

#include "../application.h"
#include "../data/delay.h"
#include "../ui.h"
#include "../util.h"
#include "adwaita.h"
#include "glib.h"

static void
handle_dialog_response(UNUSED AdwAlertDialog* dialog,
                       gchar* response,
                       gpointer user_data)
{
  g_assert((response) && (user_data));

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  if (0 == strcmp(response, "confirm"))
  {
    MsgDelay *delay = MSG_DELAY(gtk_drop_down_get_selected_item(
      app->ui.send_message.delay_dropdown
    ));

    gulong duration = delay? msg_delay_get_duration(delay) : 0;

    if (app->ui.send_message.callback)
      app->ui.send_message.callback(
        app,
        duration,
        app->ui.send_message.user_data
      );
  }

  ui_send_delayed_message_dialog_cleanup(&(app->ui.send_message));
}

void
ui_send_delayed_message_dialog_init(MESSENGER_Application *app,
                                    UI_SEND_DELAYED_MESSAGE_Handle *handle)
{
  g_assert((app) && (handle));

  handle->user_data = NULL;
  handle->callback = NULL;

  handle->builder = ui_builder_from_resource(
    application_get_resource_path(app, "ui/send_delayed_message.ui")
  );

  handle->dialog = ADW_ALERT_DIALOG(
    ui_builder_get_widget(handle->builder, "send_delayed_message_dialog")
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

  g_signal_connect(
    handle->dialog,
    "response",
    G_CALLBACK(handle_dialog_response),
    app
  );
}

void
ui_send_delayed_message_dialog_link(UI_SEND_DELAYED_MESSAGE_Handle *handle,
                                    UI_SEND_DELAYED_MESSAGE_Callback callback,
                                    gpointer user_data)
{
  g_assert((handle) && (callback));

  handle->user_data = user_data;
  handle->callback = callback;
}

void
ui_send_delayed_message_dialog_cleanup(UI_SEND_DELAYED_MESSAGE_Handle *handle)
{
  g_assert(handle);

  g_object_unref(handle->builder);

  memset(handle, 0, sizeof(*handle));
}

void
ui_send_delayed_message_dialog_open(UI_SEND_DELAYED_MESSAGE_Handle *handle,
                                    GtkWindow *parent)
{
  g_assert(handle);

  adw_dialog_present(
    ADW_DIALOG(handle->dialog),
    GTK_WIDGET(parent)
  );
}

void
ui_send_delayed_message_dialog_close(UI_SEND_DELAYED_MESSAGE_Handle *handle)
{
  g_assert(handle);

  adw_dialog_close(ADW_DIALOG(handle->dialog));
}
