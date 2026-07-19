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
 * @file ui/send_file.c
 */

#include "send_file.h"

#include <glib-2.0/glib.h>

#include "chat_entry.h"
#include "chat_title.h"
#include "file_load_entry.h"

#include "../application.h"
#include "../file.h"
#include "../ui.h"
#include "../util.h"

static void
handle_sending_upload_file(UNUSED void *cls,
                           struct GNUNET_CHAT_File *file,
                           uint64_t completed,
                           uint64_t size)
{
  g_assert(file);

  UI_FILE_LOAD_ENTRY_Handle *file_load = cls;

  gtk_progress_bar_set_fraction(
      file_load->load_progress_bar,
      1.0 * completed / size
  );

  file_update_upload_info(file, completed, size);

  if ((completed >= size) && (file_load->chat_title))
    ui_chat_title_remove_file_load(file_load->chat_title, file_load);
}

static void
handle_send_button_click(GtkButton *button,
                         gpointer user_data)
{
  g_assert((button) && (user_data));

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  GtkTextView *text_view = GTK_TEXT_VIEW(
    g_object_get_qdata(G_OBJECT(button), app->quarks.widget)
  );

  if (!text_view)
    return;

  GString *filename = (GString*) (
    g_object_get_qdata(G_OBJECT(button), app->quarks.data)
  );

  if (!filename)
    return;

  struct GNUNET_CHAT_Context *context = (struct GNUNET_CHAT_Context*) (
    g_object_get_qdata(G_OBJECT(text_view), app->quarks.data)
  );

  UI_CHAT_ENTRY_Handle *entry = GNUNET_CHAT_context_get_user_pointer(context);
  UI_CHAT_Handle *handle = entry? entry->chat : NULL;

  UI_FILE_LOAD_ENTRY_Handle *file_load = NULL;
  struct GNUNET_CHAT_File *file = NULL;

  if ((context) && (handle))
  {
    file_load = ui_file_load_entry_new(app);

    gtk_label_set_text(file_load->file_label, filename->str);
    gtk_progress_bar_set_fraction(file_load->load_progress_bar, 0.0);

    application_chat_lock(app);

    file = GNUNET_CHAT_context_send_file(
      context,
      filename->str,
      handle_sending_upload_file,
      file_load
    );

    application_chat_unlock(app);
  }

  g_object_set_qdata(G_OBJECT(button), app->quarks.data, NULL);
  ui_send_file_dialog_close(&(app->ui.send_file));

  if (!file)
  {
    if (file_load)
      ui_file_load_entry_delete(file_load);

    return;
  }

  file_create_info(file);

  ui_chat_title_add_file_load(handle->title, file_load);
}

static void
handle_dialog_close(UNUSED AdwDialog *dialog,
                    gpointer user_data)
{
  g_assert(user_data);

  ui_send_file_dialog_cleanup((UI_SEND_FILE_Handle*) user_data);
}

static int
handle_file_animation(gpointer user_data)
{
  g_assert(user_data);

  UI_SEND_FILE_Handle *handle = (UI_SEND_FILE_Handle*) user_data;

  handle->animation_task = 0;

  if (handle->image)
  {
    if (handle->frame)
      g_object_unref(handle->frame);

    handle->frame = gly_image_next_frame(handle->image, NULL);
  }

  if (handle->frame)
  {
    int64_t delay = gly_frame_get_delay(handle->frame);

    if (handle->paintable)
      g_object_unref(handle->paintable);

    handle->paintable = GDK_PAINTABLE(
      gly_gtk_frame_get_texture(handle->frame));

    if (delay > 0)
      handle->animation_task = util_timeout_add(
        delay / 1000,
        handle_file_animation,
        handle
      );
  }

  if (handle->paintable)
    gtk_picture_set_paintable(handle->file_picture, handle->paintable);

  return FALSE;
}

static void
_clear_file_preview_data(UI_SEND_FILE_Handle *handle)
{
  g_assert(handle);

  if (handle->paintable)
  {
    g_object_unref(handle->paintable);
    handle->paintable = NULL;
  }

  if (handle->animation_task)
  {
    util_source_remove(handle->animation_task);
    handle->animation_task = 0;
  }

  if (handle->frame)
  {
    g_object_unref(handle->frame);
    handle->frame = NULL;
  }

  if (handle->image)
  {
    g_object_unref(handle->image);
    handle->image = NULL;
  }

  if (handle->loader)
  {
    g_object_unref(handle->loader);
    handle->loader = NULL;
  }
}

void
ui_send_file_dialog_init(MESSENGER_Application *app,
                         UI_SEND_FILE_Handle *handle)
{
  g_assert((app) && (handle));

  handle->filename = NULL;

  handle->builder = ui_builder_from_resource(
    application_get_resource_path(app, "ui/send_file.ui")
  );

  handle->dialog = ADW_DIALOG(
    ui_builder_get_widget(handle->builder, "send_file_dialog")
  );

  handle->file_picture = GTK_PICTURE(
    ui_builder_get_widget(handle->builder, "file_picture")
  );

  handle->file_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "file_button")
  );

  handle->send_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "send_button")
  );

  g_signal_connect(
    handle->send_button,
    "clicked",
    G_CALLBACK(handle_send_button_click),
    app
  );

  g_signal_connect(
    handle->dialog,
    "closed",
    G_CALLBACK(handle_dialog_close),
    handle
  );

  handle->loader = NULL;
  handle->image = NULL;
  handle->frame = NULL;
  handle->paintable = NULL;

  handle->animation_task = 0;
}

void
ui_send_file_dialog_update(UI_SEND_FILE_Handle *handle,
                           const gchar *filename)
{
  g_assert((handle) && (filename));

  if (handle->filename)
    handle->filename = g_string_assign(handle->filename, filename);
  else
    handle->filename = g_string_new(filename);

  if (!(handle->filename))
    return;

  GFile *file_object = g_file_new_for_path(filename);

  if (file_object)
  {
    handle->loader = gly_loader_new(file_object);
    g_object_unref(file_object);
  }

  if (handle->loader)
  {
    handle->image = gly_loader_load(handle->loader, NULL);

    g_object_unref(handle->loader);
    handle->loader = NULL;
  }

  if (handle->image)
  {
    if (handle->frame)
      g_object_unref(handle->frame);

    handle->frame = gly_image_next_frame(handle->image, NULL);
  }

  if (handle->frame)
  {
    int64_t delay = gly_frame_get_delay(handle->frame);

    if (handle->paintable)
      g_object_unref(handle->paintable);

    handle->paintable = GDK_PAINTABLE(
      gly_gtk_frame_get_texture(handle->frame));

    if (handle->animation_task)
      util_source_remove(handle->animation_task);

    if (delay > 0)
      handle->animation_task = util_timeout_add(
        delay / 1000,
        handle_file_animation,
        handle
      );
    else
      handle->animation_task = 0;
  }

  if (handle->paintable)
    gtk_picture_set_paintable(handle->file_picture, handle->paintable);
}

void
ui_send_file_dialog_cleanup(UI_SEND_FILE_Handle *handle)
{
  g_assert(handle);

  _clear_file_preview_data(handle);

  g_object_unref(handle->builder);

  if (handle->filename)
    g_string_free(handle->filename, TRUE);

  memset(handle, 0, sizeof(*handle));
}

void
ui_send_file_dialog_open(UI_SEND_FILE_Handle *handle,
                         GtkWindow *parent)
{
  g_assert(handle);

  adw_dialog_present(
    handle->dialog,
    GTK_WIDGET(parent)
  );
}

void
ui_send_file_dialog_close(UI_SEND_FILE_Handle *handle)
{
  g_assert(handle);

  adw_dialog_close(handle->dialog);
}
