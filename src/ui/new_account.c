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
 * @file ui/new_account.c
 */

#include "new_account.h"

#include "../application.h"
#include "../file.h"
#include "../ui.h"
#include "../util.h"

static void
_open_new_account(GtkEntry *entry,
                  MESSENGER_Application *app)
{
  g_assert((entry) && (app));

  const gchar *name = gtk_editable_get_text(GTK_EDITABLE(entry));

  application_chat_lock(app);

  const enum GNUNET_GenericReturnValue result = GNUNET_CHAT_account_create(
    app->chat.messenger.handle, name
  );

  application_chat_unlock(app);

  if (GNUNET_OK != result)
    return;

  app->ui.state = MESSENGER_STATE_NEW_ACCOUNT;

  gtk_list_box_unselect_all(app->ui.messenger.accounts_listbox);
  gtk_widget_set_sensitive(GTK_WIDGET(app->ui.new_account.dialog), FALSE);
}

static void
handle_account_entry_changed(GtkEditable *editable,
                             gpointer user_data)
{
  g_assert((editable) && (user_data));

  UI_NEW_ACCOUNT_Handle *handle = (UI_NEW_ACCOUNT_Handle*) user_data;

  const gchar *text = gtk_editable_get_text(editable);

  adw_avatar_set_text(handle->account_avatar, text);

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->create_button),
    (text) && (strlen(text) > 0)
  );
}

static void
handle_account_entry_activate(UNUSED GtkEntry *entry,
                              gpointer user_data)
{
  g_assert(user_data);

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  _open_new_account(app->ui.new_account.account_entry, app);
}

static void
handle_account_avatar_dialog_selected(GObject* source,
                                      GAsyncResult* result,
                                      gpointer user_data)
{
  g_assert((source) && (result) && (user_data));

  GtkFileDialog *file_dialog = GTK_FILE_DIALOG(source);
  UI_NEW_ACCOUNT_Handle *handle = (UI_NEW_ACCOUNT_Handle*) user_data;

  GFile *file = gtk_file_dialog_open_finish(file_dialog, result, NULL);

  if (!file)
    return;

  GdkTexture *texture = gdk_texture_new_from_file(file, NULL);

  if (!texture)
    goto cleanup_file;

  handle->filename = g_file_get_path(file);

  adw_avatar_set_custom_image(handle->account_avatar, GDK_PAINTABLE(texture));
  g_object_unref(G_OBJECT(texture));

cleanup_file:
  g_object_unref(file);
}

static void
handle_account_avatar_button_click(UNUSED GtkButton *button,
                                   gpointer user_data)
{
  g_assert(user_data);

  UI_NEW_ACCOUNT_Handle *handle = user_data;

  GtkFileDialog *file_dialog = gtk_file_dialog_new();

  if (!file_dialog)
    return;

  gtk_file_dialog_open(
    file_dialog,
    NULL,
    NULL,
    handle_account_avatar_dialog_selected,
    handle
  );
}

static void
handle_create_button_click(UNUSED GtkButton *button,
                           gpointer user_data)
{
  g_assert(user_data);

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  _open_new_account(app->ui.new_account.account_entry, app);
}

static void
handle_dialog_close(UNUSED AdwDialog *dialog,
                    gpointer user_data)
{
  g_assert(user_data);

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  ui_new_account_dialog_cleanup(&(app->ui.new_account));

  if (MESSENGER_STATE_MAIN_WINDOW == app->ui.state)
    return;

  ui_messenger_close(&(app->ui.messenger));
}

void
ui_new_account_dialog_init(MESSENGER_Application *app,
                           UI_NEW_ACCOUNT_Handle *handle)
{
  g_assert((app) && (handle));

  handle->builder = ui_builder_from_resource(
    application_get_resource_path(app, "ui/new_account.ui")
  );

  handle->dialog = ADW_DIALOG(
    ui_builder_get_widget(handle->builder, "new_account_dialog")
  );

  handle->account_avatar = ADW_AVATAR(
    ui_builder_get_widget(handle->builder, "account_avatar")
  );

  handle->account_avatar_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "account_avatar_button")
  );

  g_signal_connect(
    handle->account_avatar_button,
    "clicked",
    G_CALLBACK(handle_account_avatar_button_click),
    handle
  );

  handle->account_entry = GTK_ENTRY(
    ui_builder_get_widget(handle->builder, "account_entry")
  );

  g_signal_connect(
    handle->account_entry,
    "changed",
    G_CALLBACK(handle_account_entry_changed),
    handle
  );

  g_signal_connect(
    handle->account_entry,
    "activate",
    G_CALLBACK(handle_account_entry_activate),
    app
  );

  handle->create_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "create_button")
  );

  gtk_widget_set_sensitive(GTK_WIDGET(handle->create_button), false);

  g_signal_connect(
    handle->create_button,
    "clicked",
    G_CALLBACK(handle_create_button_click),
    app
  );

  g_signal_connect(
    handle->dialog,
    "closed",
    G_CALLBACK(handle_dialog_close),
    app
  );
}

static void
_cb_file_upload(void *cls,
                struct GNUNET_CHAT_File *file,
                uint64_t completed,
                uint64_t size)
{
  g_assert((cls) && (file));

  MESSENGER_Application *app = (MESSENGER_Application*) cls;

  file_update_upload_info(file, completed, size);

  if ((GNUNET_YES == GNUNET_CHAT_file_is_uploading(file)) ||
      (completed < size))
    return;

  struct GNUNET_CHAT_Uri *uri = GNUNET_CHAT_file_get_uri(file);

  if (!uri)
    return;

  char *uri_string = GNUNET_CHAT_uri_to_string(uri);

  if (uri_string)
  {
    GNUNET_CHAT_set_attribute(
      app->chat.messenger.handle,
      GNUNET_CHAT_ATTRIBUTE_AVATAR,
      uri_string
    );

    GNUNET_free(uri_string);
  }

  GNUNET_CHAT_uri_destroy(uri);
}

void
ui_new_account_dialog_update(MESSENGER_Application *app,
                             UI_NEW_ACCOUNT_Handle *handle)
{
  g_assert((app) && (handle));

  if (!(handle->filename))
    goto skip_upload;

  application_chat_lock(app);
  GNUNET_CHAT_upload_file(
    app->chat.messenger.handle,
    handle->filename,
    _cb_file_upload,
    app
  );
  application_chat_unlock(app);

  g_free(handle->filename);
  handle->filename = NULL;

skip_upload:
  gtk_widget_set_sensitive(GTK_WIDGET(app->ui.new_account.dialog), TRUE);
  ui_new_account_dialog_close(handle);
}

void
ui_new_account_dialog_cleanup(UI_NEW_ACCOUNT_Handle *handle)
{
  g_assert(handle);

  g_object_unref(handle->builder);

  if (handle->filename)
    g_free(handle->filename);

  memset(handle, 0, sizeof(*handle));
}

void
ui_new_account_dialog_open(UI_NEW_ACCOUNT_Handle *handle,
                           GtkWindow *parent)
{
  g_assert(handle);

  adw_dialog_present(handle->dialog, GTK_WIDGET(parent));
}

void
ui_new_account_dialog_close(UI_NEW_ACCOUNT_Handle *handle)
{
  g_assert(handle);

  adw_dialog_close(handle->dialog);
}
