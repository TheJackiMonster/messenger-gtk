/*
   This file is part of GNUnet.
   Copyright (C) 2021--2026 GNUnet e.V.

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
 * @file ui/settings.c
 */

#include "settings.h"

#include <glib-2.0/glib.h>
#include <gnunet/gnunet_chat_lib.h>
#include <gnunet/gnunet_common.h>
#include <libadwaita-1/adwaita.h>

#ifndef MESSENGER_APPLICATION_NO_PORTAL
#include <libportal/portal.h>
#include <libportal/background.h>
#endif

#include "contact_entry.h"
#include "files.h"

#include "../application.h"
#include "../data/delay.h"
#include "../request.h"
#include "../ui.h"
#include "../util.h"

static void
handle_general_switch_state(UNUSED AdwSwitchRow *widget,
                            gboolean state,
                            gpointer user_data)
{
  g_assert(user_data);

  gboolean *setting = (gboolean*) user_data;
  *setting = state;
}

static void
_request_background_callback(MESSENGER_Application *app,
                             gboolean success,
                             gboolean error,
                             gpointer user_data)
{
  g_assert((app) && (user_data));

  AdwSwitchRow *switch_widget = ADW_SWITCH_ROW(user_data);

  if (error) {
    gtk_widget_set_sensitive(GTK_WIDGET(switch_widget), !success);
    adw_switch_row_set_active(switch_widget, success);
    return;
  }

  gboolean *setting = (gboolean*) (
    g_object_get_qdata(G_OBJECT(switch_widget), app->quarks.data)
  );

  handle_general_switch_state(switch_widget, success, setting);
}

static void
handle_background_switch_notify(GObject* object,
                                GParamSpec* pspec,
                                gpointer user_data)
{
  g_assert((object) && (pspec) && (user_data));

  AdwSwitchRow *row = ADW_SWITCH_ROW(object);
  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  if (0 != g_strcmp0(g_param_spec_get_name(pspec), "active"))
    return;

  gboolean state = adw_switch_row_get_active(row);

  gboolean *setting = (gboolean*) (
    g_object_get_qdata(object, app->quarks.data)
  );

  if ((!state) || (!gtk_widget_is_sensitive(GTK_WIDGET(row))))
  {
    handle_general_switch_state(row, state, setting);
    return;
  }

  XdpBackgroundFlags flags = XDP_BACKGROUND_FLAG_NONE;

  if (&(app->settings.autostart) == setting)
    flags |= XDP_BACKGROUND_FLAG_AUTOSTART;
  if (&(app->settings.background_task) == setting)
    flags |= XDP_BACKGROUND_FLAG_ACTIVATABLE;

  request_new_background(
    app,
    flags,
    _request_background_callback,
    object
  );

  gtk_widget_set_sensitive(GTK_WIDGET(row), FALSE);
}

static void
handle_general_switch_notify(GObject* object,
                             GParamSpec* pspec,
                             gpointer user_data)
{
  g_assert((object) && (pspec) && (user_data));

  AdwSwitchRow *row = ADW_SWITCH_ROW(object);

  if (0 != g_strcmp0(g_param_spec_get_name(pspec), "active"))
    return;

  gboolean state = adw_switch_row_get_active(row);

  handle_general_switch_state(row, state, user_data);
}

static void
handle_inverted_switch_notify(GObject* object,
                              GParamSpec* pspec,
                              gpointer user_data)
{
  g_assert((object) && (pspec) && (user_data));

  AdwSwitchRow *row = ADW_SWITCH_ROW(object);

  if (0 != g_strcmp0(g_param_spec_get_name(pspec), "active"))
    return;

  gboolean state = adw_switch_row_get_active(row);

  handle_general_switch_state(row, !state, user_data);
}

static void
handle_general_combo_box_notify(GObject* object,
                                GParamSpec* pspec,
                                gpointer user_data)
{
  g_assert((object) && (pspec) && (user_data));

  AdwComboRow *row = ADW_COMBO_ROW(object);
  gulong *duration = (gulong*) user_data;

  if (0 != g_strcmp0(g_param_spec_get_name(pspec), "selected"))
    return;

  MsgDelay *delay = MSG_DELAY(
    adw_combo_row_get_selected_item(row)
  );

  if (!delay)
    return;

  *duration = msg_delay_get_duration(delay);
}

static enum GNUNET_GenericReturnValue
_iterate_unblocking_contacts(void *cls,
                             UNUSED struct GNUNET_CHAT_Handle *handle,
                             struct GNUNET_CHAT_Contact *contact)
{
  g_assert((cls) && (contact));

  MESSENGER_Application *app = (MESSENGER_Application*) cls;

  if ((GNUNET_YES == GNUNET_CHAT_contact_is_owned(contact)) ||
      (GNUNET_YES != GNUNET_CHAT_contact_is_blocked(contact)))
    return GNUNET_YES;

  application_chat_lock(app);
  GNUNET_CHAT_contact_set_blocked(contact, GNUNET_NO);
  application_chat_unlock(app);

  return GNUNET_YES;
}

void
reload_blocked_contacts(MESSENGER_Application *app,
                        UI_SETTINGS_Handle *handle,
                        gboolean forced_zero);

static void
handle_unblock_all_button_click(GtkButton *button,
                                gpointer user_data)
{
  g_assert(user_data);

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  UI_SETTINGS_Handle *handle = (UI_SETTINGS_Handle*) g_object_get_qdata(
    G_OBJECT(button),
    app->quarks.ui
  );

  GNUNET_CHAT_iterate_contacts(
    app->chat.messenger.handle,
    _iterate_unblocking_contacts,
    app
  );

  reload_blocked_contacts(app, handle, TRUE);
}

static void
handle_clear_history_button_click(UNUSED GtkButton *button,
                                  gpointer user_data)
{
  g_assert(user_data);

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  // TODO
}

int
_leave_group_iteration(UNUSED void *cls,
                       UNUSED struct GNUNET_CHAT_Handle *handle,
                       struct GNUNET_CHAT_Group *group)
{
  g_assert(group);

  GNUNET_CHAT_group_leave(group);
  return GNUNET_YES;
}

int
_delete_contact_iteration(UNUSED void *cls,
                          UNUSED struct GNUNET_CHAT_Handle *handle,
                          struct GNUNET_CHAT_Contact *contact)
{
  g_assert(contact);

  GNUNET_CHAT_contact_delete(contact);
  return GNUNET_YES;
}

static void
handle_leave_chats_button_click(UNUSED GtkButton* button,
				                        gpointer user_data)
{
  g_assert(user_data);

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  application_chat_lock(app);

  GNUNET_CHAT_iterate_groups(
    app->chat.messenger.handle,
    _leave_group_iteration,
    NULL
  );

  GNUNET_CHAT_iterate_contacts(
    app->chat.messenger.handle,
    _delete_contact_iteration,
    NULL
  );

  application_chat_unlock(app);
}

static void
handle_show_files_button_click(UNUSED GtkButton* button,
				                       gpointer user_data)
{
  g_assert(user_data);

  UI_SETTINGS_Handle *handle = (UI_SETTINGS_Handle*) user_data;

  handle->open_files = true;
  ui_settings_dialog_close(handle);
}

static void
handle_dialog_close(UNUSED AdwDialog *dialog,
                    gpointer user_data)
{
  g_assert(user_data);

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;
  UI_SETTINGS_Handle *handle = &(app->ui.settings);

  if (handle->open_files)
  {
    ui_files_dialog_init(app, &(app->ui.files));
    ui_files_dialog_open(
      &(app->ui.files),
      GTK_WINDOW(app->ui.messenger.main_window)
    );
  }

  ui_settings_dialog_cleanup(handle);
}

static void
_set_combobox_to_active_by_delay(AdwComboRow *widget,
                                 gulong duration)
{
  g_assert(widget);

  GListModel *model = adw_combo_row_get_model(widget);

  if (!model)
    return;

  guint n = g_list_model_get_n_items(model);

  if (n <= 0)
    return;

  MsgDelay *delay;
  for (guint i = 0; i < n; i++)
  {
    delay = MSG_DELAY(g_list_model_get_object(model, i));

    if (!delay)
      continue;

    if (duration == msg_delay_get_duration(delay))
    {
      adw_combo_row_set_selected(widget, i);
      break;
    }
  }
}

static enum GNUNET_GenericReturnValue
_count_blocked_contacts(void *cls,
                        UNUSED struct GNUNET_CHAT_Handle *handle,
                        struct GNUNET_CHAT_Contact *contact)
{
  g_assert((cls) && (contact));

  if (GNUNET_YES == GNUNET_CHAT_contact_is_owned(contact))
    return GNUNET_YES;

  guint *count = (guint*) cls;

  if (GNUNET_YES == GNUNET_CHAT_contact_is_blocked(contact))
    *count = (*count) + 1;

  return GNUNET_YES;
}

static enum GNUNET_GenericReturnValue
_iterate_blocked_contacts(void *cls,
                        UNUSED struct GNUNET_CHAT_Handle *handle,
                        struct GNUNET_CHAT_Contact *contact)
{
  g_assert((cls) && (contact));

  if ((GNUNET_YES == GNUNET_CHAT_contact_is_owned(contact)) ||
      (GNUNET_YES != GNUNET_CHAT_contact_is_blocked(contact)))
    return GNUNET_YES;

  MESSENGER_Application *app = (MESSENGER_Application*) cls;

  UI_CONTACT_ENTRY_Handle *entry = ui_contact_entry_new(app);
  ui_contact_entry_set_contact(entry, contact);

  gtk_list_box_prepend(
    app->ui.settings.blocked_listbox,
    entry->entry_box
  );

  GtkListBoxRow *row = GTK_LIST_BOX_ROW(
    gtk_widget_get_parent(entry->entry_box)
  );

  g_object_set_qdata(G_OBJECT(row), app->quarks.data, contact);

  g_object_set_qdata_full(
    G_OBJECT(row),
    app->quarks.ui,
    entry,
    (GDestroyNotify) ui_contact_entry_delete
  );

  return GNUNET_YES;
}

void
reload_blocked_contacts(MESSENGER_Application *app,
                        UI_SETTINGS_Handle *handle,
                        gboolean forced_zero)
{
  g_assert((app) && (handle));

  guint blocked_count = 0;

  if (!forced_zero)
    GNUNET_CHAT_iterate_contacts(
      app->chat.messenger.handle,
      _count_blocked_contacts,
      &blocked_count
    );

  gtk_widget_set_size_request(
    handle->blocked_scrolled_window,
    0,
    56 * (blocked_count > 3? 3 : blocked_count)
  );

  gtk_widget_set_visible(handle->blocked_scrolled_window, blocked_count > 0);

  GString *blocked_text = g_string_new(NULL);
  if (blocked_text)
  {
    g_string_printf(
      blocked_text,
      _("%u blocked contacts"),
      blocked_count
    );

    gtk_label_set_text(
      handle->blocked_label,
      blocked_text->str
    );

    g_string_free(blocked_text, TRUE);
  }

  gtk_list_box_remove_all(handle->blocked_listbox);

  if (blocked_count > 0)
    GNUNET_CHAT_iterate_contacts(
      app->chat.messenger.handle,
      _iterate_blocked_contacts,
      app
    );

  gtk_list_box_invalidate_filter(handle->blocked_listbox);

  gtk_widget_set_sensitive(GTK_WIDGET(handle->unblock_all_button), blocked_count > 0);
}

void
ui_settings_dialog_init(MESSENGER_Application *app,
                        UI_SETTINGS_Handle *handle)
{
  g_assert((app) && (handle));

  handle->builder = ui_builder_from_resource(
    application_get_resource_path(app, "ui/settings.ui")
  );

  handle->dialog = ADW_PREFERENCES_DIALOG(
    ui_builder_get_widget(handle->builder, "settings_dialog")
  );

  handle->start_on_login_switch = ADW_SWITCH_ROW(
    ui_builder_get_widget(handle->builder, "start_on_login_switch")
  );

  adw_switch_row_set_active(
    handle->start_on_login_switch,
    app->settings.autostart
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->start_on_login_switch),
    !(app->settings.autostart)
  );

  g_object_set_qdata(
    G_OBJECT(handle->start_on_login_switch),
    app->quarks.data,
    &(app->settings.autostart)
  );

  g_signal_connect(
    handle->start_on_login_switch,
    "notify::active",
    G_CALLBACK(handle_background_switch_notify),
    app
  );

  handle->run_in_background_switch = ADW_SWITCH_ROW(
    ui_builder_get_widget(handle->builder, "run_in_background_switch")
  );

  adw_switch_row_set_active(
    handle->run_in_background_switch,
    app->settings.background_task
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->run_in_background_switch),
    !(app->settings.background_task)
  );

  g_object_set_qdata(
    G_OBJECT(handle->run_in_background_switch),
    app->quarks.data,
    &(app->settings.background_task)
  );

  g_signal_connect(
    handle->run_in_background_switch,
    "notify::active",
    G_CALLBACK(handle_background_switch_notify),
    app
  );

  handle->enable_notifications_switch = ADW_SWITCH_ROW(
    ui_builder_get_widget(handle->builder, "enable_notifications_switch")
  );

  handle->notification_sounds_switch = ADW_SWITCH_ROW(
    ui_builder_get_widget(handle->builder, "notification_sounds_switch")
  );

  adw_switch_row_set_active(
    handle->enable_notifications_switch,
    !(app->settings.disable_notifications)
  );

  adw_switch_row_set_active(
    handle->notification_sounds_switch,
    app->settings.play_notification_sounds
  );

  g_signal_connect(
    handle->enable_notifications_switch,
    "notify::active",
    G_CALLBACK(handle_inverted_switch_notify),
    &(app->settings.disable_notifications)
  );

  g_signal_connect(
    handle->notification_sounds_switch,
    "notify::active",
    G_CALLBACK(handle_general_switch_notify),
    &(app->settings.play_notification_sounds)
  );

  handle->blocked_label = GTK_LABEL(
    ui_builder_get_widget(handle->builder, "blocked_label")
  );

  handle->blocked_scrolled_window = GTK_WIDGET(
    ui_builder_get_widget(handle->builder, "blocked_scrolled_window")
  );

  handle->blocked_listbox = GTK_LIST_BOX(
    ui_builder_get_widget(handle->builder, "blocked_listbox")
  );

  handle->unblock_all_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "unblock_all_button")
  );

  g_object_set_qdata(
    G_OBJECT(handle->unblock_all_button),
    app->quarks.ui,
    handle
  );

  reload_blocked_contacts(app, handle, FALSE);

  g_signal_connect(
    handle->unblock_all_button,
    "clicked",
    G_CALLBACK(handle_unblock_all_button_click),
    app
  );

  handle->read_receipts_switch = ADW_SWITCH_ROW(
    ui_builder_get_widget(handle->builder, "read_receipts_switch")
  );

  adw_switch_row_set_active(
    handle->read_receipts_switch,
    app->settings.send_read_receipts
  );

  g_signal_connect(
    handle->read_receipts_switch,
    "notify::active",
    G_CALLBACK(handle_general_switch_notify),
    &(app->settings.send_read_receipts)
  );

  handle->auto_delete_combo_box = ADW_COMBO_ROW(
    ui_builder_get_widget(handle->builder, "auto_delete_combo_box")
  );

  adw_combo_row_set_expression(
    handle->auto_delete_combo_box,
    gtk_property_expression_new(
      TYPE_MSG_DELAY,
      NULL,
      "name"
    )
  );

  handle->delay_list_store = G_LIST_STORE(
    ui_builder_get_object(handle->builder, "delay_list_store")
  );

  {
    g_list_store_append(handle->delay_list_store, msg_delay_new(_("Off"), 0));
    g_list_store_append(handle->delay_list_store, msg_delay_new(_("4 weeks"), 28*24*60*60));
    g_list_store_append(handle->delay_list_store, msg_delay_new(_("1 week"), 7*24*60*60));
    g_list_store_append(handle->delay_list_store, msg_delay_new(_("1 day"), 24*60*60));
    g_list_store_append(handle->delay_list_store, msg_delay_new(_("8 hours"), 8*60*60));
    g_list_store_append(handle->delay_list_store, msg_delay_new(_("1 hour"), 60*60));
    g_list_store_append(handle->delay_list_store, msg_delay_new(_("5 minutes"), 5*60));
    g_list_store_append(handle->delay_list_store, msg_delay_new(_("30 seconds"), 30));
  }

  _set_combobox_to_active_by_delay(
    handle->auto_delete_combo_box,
    app->settings.auto_delete_delay
  );

  g_signal_connect(
    handle->auto_delete_combo_box,
    "notify::selected",
    G_CALLBACK(handle_general_combo_box_notify),
    &(app->settings.auto_delete_delay)
  );

  handle->auto_clear_history_combo_box = ADW_COMBO_ROW(
    ui_builder_get_widget(handle->builder, "auto_clear_history_combo_box")
  );

  adw_combo_row_set_expression(
    handle->auto_clear_history_combo_box,
    gtk_property_expression_new(
      TYPE_MSG_DELAY,
      NULL,
      "name"
    )
  );

  _set_combobox_to_active_by_delay(
    handle->auto_clear_history_combo_box,
    app->settings.auto_clear_history_delay
  );

  handle->clear_history_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "clear_history_button")
  );

  g_signal_connect(
    handle->clear_history_button,
    "clicked",
    G_CALLBACK(handle_clear_history_button_click),
    app
  );

  handle->auto_accept_invitations_switch = ADW_SWITCH_ROW(
    ui_builder_get_widget(handle->builder, "auto_accept_invitations_switch")
  );

  adw_switch_row_set_active(
    handle->auto_accept_invitations_switch,
    app->settings.accept_all_invitations
  );

  g_signal_connect(
    handle->auto_accept_invitations_switch,
    "notify::active",
    G_CALLBACK(handle_general_switch_notify),
    &(app->settings.accept_all_invitations)
  );

  handle->delete_invitations_combo_box = ADW_COMBO_ROW(
    ui_builder_get_widget(handle->builder, "delete_invitations_combo_box")
  );

  adw_combo_row_set_expression(
    handle->delete_invitations_combo_box,
    gtk_property_expression_new(
      TYPE_MSG_DELAY,
      NULL,
      "name"
    )
  );

  _set_combobox_to_active_by_delay(
    handle->delete_invitations_combo_box,
    app->settings.delete_invitations_delay
  );

  g_signal_connect(
    handle->delete_invitations_combo_box,
    "notify::selected",
    G_CALLBACK(handle_general_combo_box_notify),
    &(app->settings.delete_invitations_delay)
  );

  handle->delete_invitations_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "delete_invitations_button")
  );

  handle->auto_accept_files_switch = ADW_SWITCH_ROW(
    ui_builder_get_widget(handle->builder, "auto_accept_files_switch")
  );

  adw_switch_row_set_active(
    handle->auto_accept_files_switch,
    app->settings.accept_all_files
  );

  g_signal_connect(
    handle->auto_accept_files_switch,
    "notify::active",
    G_CALLBACK(handle_general_switch_notify),
    &(app->settings.accept_all_files)
  );

  handle->delete_files_combo_box = ADW_COMBO_ROW(
    ui_builder_get_widget(handle->builder, "delete_files_combo_box")
  );

  adw_combo_row_set_expression(
    handle->delete_files_combo_box,
    gtk_property_expression_new(
      TYPE_MSG_DELAY,
      NULL,
      "name"
    )
  );

  _set_combobox_to_active_by_delay(
    handle->delete_files_combo_box,
    app->settings.delete_files_delay
  );

  g_signal_connect(
    handle->delete_files_combo_box,
    "notify::selected",
    G_CALLBACK(handle_general_combo_box_notify),
    &(app->settings.delete_files_delay)
  );

  handle->show_files_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "show_files_button")
  );

  g_signal_connect(
    handle->show_files_button,
    "clicked",
    G_CALLBACK(handle_show_files_button_click),
    handle
  );

  handle->delete_files_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "delete_files_button")
  );

  handle->leave_chats_combo_box = ADW_COMBO_ROW(
    ui_builder_get_widget(handle->builder, "leave_chats_combo_box")
  );

  adw_combo_row_set_expression(
    handle->leave_chats_combo_box,
    gtk_property_expression_new(
      TYPE_MSG_DELAY,
      NULL,
      "name"
    )
  );

  _set_combobox_to_active_by_delay(
    handle->leave_chats_combo_box,
    app->settings.leave_chats_delay
  );

  g_signal_connect(
    handle->leave_chats_combo_box,
    "notify::selected",
    G_CALLBACK(handle_general_combo_box_notify),
    &(app->settings.leave_chats_delay)
  );

  handle->leave_chats_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "leave_chats_button")
  );

  g_signal_connect(
    handle->leave_chats_button,
    "clicked",
    G_CALLBACK(handle_leave_chats_button_click),
    app
  );

  g_signal_connect(
    handle->dialog,
    "closed",
    G_CALLBACK(handle_dialog_close),
    app
  );
}

void
ui_settings_dialog_cleanup(UI_SETTINGS_Handle *handle)
{
  g_assert(handle);

  if (handle->builder)
    g_object_unref(handle->builder);

  memset(handle, 0, sizeof(*handle));
}

void
ui_settings_dialog_open(UI_SETTINGS_Handle *handle,
                        GtkWindow *parent)
{
  g_assert(handle);

  adw_dialog_present(
    ADW_DIALOG(handle->dialog),
    GTK_WIDGET(parent)
  );
}

void
ui_settings_dialog_close(UI_SETTINGS_Handle *handle)
{
  g_assert(handle);

  adw_dialog_close(ADW_DIALOG(handle->dialog));
}
