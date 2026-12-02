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
 * @file ui/chat.c
 */

#include "chat.h"

#include <gdk/gdkkeysyms.h>
#include <glib-2.0/glib.h>
#include <gnunet/gnunet_chat_lib.h>
#include <stdlib.h>

#include "account_entry.h"
#include "chat_entry.h"
#include "chat_title.h"
#include "file_entry.h"
#include "file_load_entry.h"
#include "media_preview.h"
#include "message.h"
#include "messenger.h"
#include "picker.h"
#include "send_delayed_message.h"

#include "../application.h"
#include "../file.h"
#include "../ui.h"
#include "../util.h"

static void
handle_chat_details_via_button_click(UNUSED GtkButton* button,
                                     gpointer user_data)
{
  g_assert(user_data);

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;

  ui_chat_switch_overlay(handle);
}

static void
_adjust_auto_scrolling(UI_CHAT_Handle *handle,
                       gboolean enabled)
{
  g_assert(handle);

  if ((!enabled) && (handle->scroll_timer))
  {
    util_source_remove(handle->scroll_timer);
    handle->scroll_timer = 0;
  }

  handle->auto_scrolling = enabled;
}

static void
handle_chat_scrolled_window_edge_reached(GtkScrolledWindow *scrolled_window,
                                         GtkPositionType position,
                                         gpointer user_data)
{
  g_assert((scrolled_window) && (user_data));

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;

  _adjust_auto_scrolling(handle, GTK_POS_BOTTOM == position);
}

static void
handle_chat_scrolled_window_vadjustment_value_changed(GtkAdjustment* vadjustment,
                                                      gpointer user_data)
{
  g_assert((vadjustment) && (user_data));

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;

  double value = gtk_adjustment_get_value(vadjustment);
  double upper = gtk_adjustment_get_upper(vadjustment);
  double page_size = gtk_adjustment_get_page_size(vadjustment);

  double edge_value = upper - page_size;

  if ((handle->auto_scrolling) && (value < handle->edge_value))
    _adjust_auto_scrolling(handle, FALSE);

  handle->edge_value = edge_value;
}

static void
_connect_handle_scroll_signal(UI_CHAT_Handle *handle,
                              gboolean connected)
{
  if (((!connected) == (!handle->scroll_signal)))
    return;

  GtkAdjustment *vadjustment = gtk_scrolled_window_get_vadjustment(
    handle->chat_scrolled_window
  );

  if (connected)
    handle->scroll_signal = g_signal_connect(
      vadjustment,
      "value-changed",
      G_CALLBACK(handle_chat_scrolled_window_vadjustment_value_changed),
      handle
    );
  else
  {
    g_signal_handler_disconnect(vadjustment, handle->scroll_signal);
    handle->scroll_signal = 0;
  }
}

static void
handle_chat_contacts_listbox_row_activated(GtkListBox *listbox,
                                           GtkListBoxRow *row,
                                           gpointer user_data)
{
  g_assert((listbox) && (row) && (user_data));

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;
  MESSENGER_Application *app = handle->app;

  GtkTextView *text_view = GTK_TEXT_VIEW(
    g_object_get_qdata(G_OBJECT(listbox), app->quarks.widget)
  );

  if (!text_view)
    return;

  if (!gtk_list_box_row_get_selectable(row))
  {
    ui_invite_contact_dialog_init(app, &(app->ui.invite_contact));

    g_object_set_qdata(
      G_OBJECT(app->ui.invite_contact.contacts_listbox),
      app->quarks.widget,
      text_view
    );

    ui_invite_contact_dialog_open(
      &(app->ui.invite_contact),
      GTK_WINDOW(app->ui.messenger.main_window)
    );

    return;
  }

  struct GNUNET_CHAT_Contact *contact = (struct GNUNET_CHAT_Contact*) (
    g_object_get_qdata(G_OBJECT(row), app->quarks.data)
  );

  if (!contact)
    return;

  ui_chat_set_overlay_revealed(handle, FALSE);

  ui_contact_info_dialog_init(app, &(app->ui.contact_info));
  ui_contact_info_dialog_update(&(app->ui.contact_info), contact, FALSE);

  ui_contact_info_dialog_open(
    &(app->ui.contact_info),
    GTK_WINDOW(app->ui.messenger.main_window)
  );
}

static void
handle_reveal_identity_button_click(GtkButton *button,
                                    gpointer user_data)
{
  g_assert((button) && (user_data));

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;
  MESSENGER_Application *app = handle->app;

  struct GNUNET_CHAT_Contact *contact = (struct GNUNET_CHAT_Contact*) (
    g_object_get_qdata(G_OBJECT(button), app->quarks.data)
  );

  if (!contact)
    return;

  ui_chat_set_overlay_revealed(handle, FALSE);

  ui_contact_info_dialog_init(app, &(app->ui.contact_info));
  ui_contact_info_dialog_update(&(app->ui.contact_info), contact, TRUE);
  ui_contact_info_dialog_open(
    &(app->ui.contact_info),
    GTK_WINDOW(app->ui.messenger.main_window)
  );
}

static void
handle_discourse_button_click(GtkButton *button,
                              gpointer user_data)
{
  g_assert((button) && (user_data));

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;
  MESSENGER_Application *app = handle->app;

  ui_chat_set_overlay_revealed(handle, FALSE);

  ui_discourse_window_init(app, &(app->ui.discourse));
  ui_discourse_window_update(&(app->ui.discourse), handle->context);

  gtk_window_present(GTK_WINDOW(app->ui.discourse.window));
}

static void
handle_block_button_click(UNUSED GtkButton *button,
                          gpointer user_data)
{
  g_assert(user_data);

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;

  struct GNUNET_CHAT_Contact *contact = (struct GNUNET_CHAT_Contact*) (
    g_object_get_qdata(G_OBJECT(handle->block_stack), handle->app->quarks.data)
  );

  if (!contact)
    return;

  application_chat_lock(handle->app);
  GNUNET_CHAT_contact_set_blocked(contact, GNUNET_YES);
  application_chat_unlock(handle->app);

  gtk_stack_set_visible_child(handle->block_stack, GTK_WIDGET(handle->unblock_button));
}

static void
handle_unblock_button_click(UNUSED GtkButton *button,
                            gpointer user_data)
{
  g_assert(user_data);

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;

  struct GNUNET_CHAT_Contact *contact = (struct GNUNET_CHAT_Contact*) (
    g_object_get_qdata(G_OBJECT(handle->block_stack), handle->app->quarks.data)
  );

  if (!contact)
    return;

  application_chat_lock(handle->app);
  GNUNET_CHAT_contact_set_blocked(contact, GNUNET_NO);
  application_chat_unlock(handle->app);

  gtk_stack_set_visible_child(handle->block_stack, GTK_WIDGET(handle->block_button));
}

static void
handle_leave_chat_button_click(UNUSED GtkButton *button,
                               gpointer user_data)
{
  g_assert(user_data);

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;

  if ((!handle) || (!(handle->context)))
    return;

  application_chat_lock(handle->app);

  struct GNUNET_CHAT_Contact *contact = GNUNET_CHAT_context_get_contact(
    handle->context
  );

  struct GNUNET_CHAT_Group *group = GNUNET_CHAT_context_get_group(
    handle->context
  );

  if (contact)
    GNUNET_CHAT_contact_delete(contact);
  else if (group)
    GNUNET_CHAT_group_leave(group);

  application_chat_unlock(handle->app);

  UI_CHAT_ENTRY_Handle *entry = GNUNET_CHAT_context_get_user_pointer(
    handle->context
  );

  if ((!entry) || (!(handle->app)))
    return;

  ui_chat_entry_dispose(entry, handle->app);
}

static gint
handle_chat_messages_sort(GtkListBoxRow* row0,
                          GtkListBoxRow* row1,
                          gpointer user_data)
{
  g_assert((row0) && (row1) && (user_data));

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  UI_MESSAGE_Handle *message0 = (UI_MESSAGE_Handle*) (
    g_object_get_qdata(G_OBJECT(row0), app->quarks.ui)
  );

  UI_MESSAGE_Handle *message1 = (UI_MESSAGE_Handle*) (
    g_object_get_qdata(G_OBJECT(row1), app->quarks.ui)
  );

  if ((!message0) || (!message1))
    return 0;

  time_t timestamp0 = message0->timestamp;
  time_t timestamp1 = message1->timestamp;

  const double diff = difftime(timestamp0, timestamp1);

  if (diff < -0.0)
    return -1;
  else if (diff > +0.0)
    return +1;
  else
    return 0;
}

struct FilterTags
{
  const gchar *filter;
  gboolean matching;
};

static enum GNUNET_GenericReturnValue
_iterate_message_tags(void *cls,
                      struct GNUNET_CHAT_Message *message)
{
  g_assert((cls) && (message));

  struct FilterTags *filterTags = (struct FilterTags*) cls;

  const char *text = GNUNET_CHAT_message_get_text(message);
  if (!text)
    return GNUNET_YES;

  gchar *_text = g_locale_to_utf8(text, -1, NULL, NULL, NULL);
  if (!_text)
    return GNUNET_YES;

  if (g_strstr_len(_text, -1, filterTags->filter))
    filterTags->matching = TRUE;

  g_free(_text);
  return filterTags->matching? GNUNET_NO : GNUNET_YES;
}

static gboolean
handle_chat_messages_filter(GtkListBoxRow *row,
                            gpointer user_data)
{
  g_assert((row) && (user_data));

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  GtkListBox *listbox = GTK_LIST_BOX(gtk_widget_get_parent(GTK_WIDGET(row)));

  if (!listbox)
    return TRUE;

  UI_CHAT_Handle *chat = (UI_CHAT_Handle*) (
    g_object_get_qdata(G_OBJECT(listbox), app->quarks.ui)
  );

  if (!chat)
    return TRUE;

  const gchar *filter = gtk_editable_get_text(
    GTK_EDITABLE(chat->chat_search_entry)
  );

  if (!filter)
    return TRUE;

  UI_MESSAGE_Handle *message = (UI_MESSAGE_Handle*) (
    g_object_get_qdata(G_OBJECT(row), app->quarks.ui)
  );

  if (!message)
    return TRUE;

  const gchar *sender = gtk_label_get_text(message->sender_label);
  const gchar *text = gtk_label_get_text(message->text_label);

  gboolean result = FALSE;

  if (sender)
    result |= g_str_match_string(filter, sender, TRUE);

  if (text)
    result |= g_str_match_string(filter, text, TRUE);

  if (('#' == *filter) && (message->msg))
  {
    struct FilterTags filterTags;
    filterTags.filter = &(filter[1]);
    filterTags.matching = FALSE;

    application_chat_lock(app);

    GNUNET_CHAT_message_iterate_tags(
      message->msg,
      _iterate_message_tags,
      &filterTags
    );

    application_chat_unlock(app);

    result |= filterTags.matching;
  }

  return result;
}

static void
handle_chat_messages_selected_rows_changed(GtkListBox *listbox,
                                           gpointer user_data)
{
  g_assert((listbox) && (user_data));

  UI_CHAT_TITLE_Handle *handle = (UI_CHAT_TITLE_Handle*) user_data;

  GList *selected = gtk_list_box_get_selected_rows(listbox);
  uint32_t count = 0;

  GList *item = selected;
  while (item)
  {
    count++;
    item = item->next;
  }

  if (selected)
    g_list_free(selected);

  GString *counter = g_string_new("");
  g_string_append_printf(counter, "%u", count);
  gtk_label_set_text(handle->selection_count_label, counter->str);
  g_string_free(counter, TRUE);

  gtk_widget_set_sensitive(GTK_WIDGET(handle->selection_tag_button), count == 1);

  if (count > 0)
    gtk_stack_set_visible_child(handle->chat_title_stack, handle->selection_box);
  else
    gtk_stack_set_visible_child(handle->chat_title_stack, handle->title_box);
}

static void
handle_attach_file_dialog_selected(GObject* source,
                                   GAsyncResult* result,
                                   gpointer user_data)
{
  g_assert((source) && (result) && (user_data));

  GtkFileDialog *file_dialog = GTK_FILE_DIALOG(source);
  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  GtkTextView *text_view = GTK_TEXT_VIEW(
    g_object_get_qdata(G_OBJECT(file_dialog), app->quarks.widget)
  );

  GFile *file = gtk_file_dialog_open_finish(file_dialog, result, NULL);

  if (!file)
    return;

  gchar *filename = g_file_get_path(file);

  if (!filename)
    goto cleanup_file;

  ui_send_file_dialog_init(app, &(app->ui.send_file));
  ui_send_file_dialog_update(&(app->ui.send_file), filename);

  g_free(filename);

  g_object_set_qdata(
    G_OBJECT(app->ui.send_file.send_button),
    app->quarks.data,
    app->ui.send_file.filename
  );

  g_object_set_qdata(
    G_OBJECT(app->ui.send_file.send_button),
    app->quarks.widget,
    text_view
  );

  ui_send_file_dialog_open(
    &(app->ui.send_file),
    GTK_WINDOW(app->ui.messenger.main_window)
  );

cleanup_file:
  g_object_unref(file);
}

static void
handle_attach_file_button_click(GtkButton *button,
                                gpointer user_data)
{
  g_assert((button) && (user_data));

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  GtkTextView *text_view = GTK_TEXT_VIEW(
    g_object_get_qdata(G_OBJECT(button), app->quarks.widget)
  );

  if (!text_view)
    return;

  GtkFileDialog *file_dialog = gtk_file_dialog_new();

  g_object_set_qdata(
    G_OBJECT(file_dialog),
    app->quarks.widget,
    text_view
  );

  gtk_file_dialog_open(
    file_dialog,
    GTK_WINDOW(app->ui.messenger.main_window),
    NULL,
    handle_attach_file_dialog_selected,
    app
  );
}

static void
_update_send_record_button(GtkTextBuffer *buffer,
                           GtkMenuButton *button,
                           gboolean picker_revealed)
{
  g_assert((buffer) && (button));

  GtkTextIter start, end;
  gtk_text_buffer_get_start_iter(buffer, &start);
  gtk_text_buffer_get_end_iter(buffer, &end);

  gchar *text = gtk_text_buffer_get_text(buffer, &start, &end, TRUE);
  gboolean has_text = (0 < strlen(text));
  g_free(text);

  gtk_menu_button_set_icon_name(
    button,
    (has_text) || (picker_revealed)?
    "mail-send-symbolic" :
    "audio-input-microphone-symbolic"
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(button),
    (has_text) || (!picker_revealed)
  );
}

static void
handle_send_text_buffer_changed(GtkTextBuffer *buffer,
                                gpointer user_data)
{
  g_assert((buffer) && (user_data));

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;

  _update_send_record_button(
    buffer,
    handle->send_record_button,
    gtk_revealer_get_child_revealed(handle->picker_revealer)
  );
}

static void
_send_text_from_view(MESSENGER_Application *app,
                     UI_CHAT_Handle *handle,
                     GtkTextView *text_view)
{
  g_assert((app) && (handle) && (text_view));

  GtkTextBuffer *buffer = gtk_text_view_get_buffer(text_view);

  GtkTextIter start, end;
  gtk_text_buffer_get_start_iter(buffer, &start);
  gtk_text_buffer_get_end_iter(buffer, &end);

  gchar *text = gtk_text_buffer_get_text(buffer, &start, &end, TRUE);

  if (!text)
    return;

  if (0 == strlen(text))
  {
    g_free(text);
    return;
  }

  if (handle->context)
  {
    application_chat_lock(app);
    GNUNET_CHAT_context_send_text(handle->context, text);
    application_chat_unlock(app);
  }

  g_free(text);
  gtk_text_buffer_delete(buffer, &start, &end);
}

static void
_drop_any_recording(UI_CHAT_Handle *handle)
{
  g_assert(handle);

  if ((handle->record_pipeline) && (handle->recording))
  {
    gst_element_set_state(handle->record_pipeline, GST_STATE_NULL);
    handle->recording = FALSE;
  }

  if ((handle->play_pipeline) && (handle->playing))
  {
    gst_element_set_state(handle->play_pipeline, GST_STATE_NULL);
    handle->playing = FALSE;
  }

  _update_send_record_button(
    gtk_text_view_get_buffer(handle->send_text_view),
    handle->send_record_button,
    FALSE
  );

  gtk_stack_set_visible_child(handle->send_stack, handle->send_text_box);

  if (handle->recording_filename[0])
    remove(handle->recording_filename);

  handle->recording_filename[0] = 0;
  handle->recorded = FALSE;
}

static void
handle_sending_recording_upload_file(UNUSED void *cls,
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
handle_send_popover_close(GtkPopover *popover,
                          gpointer user_data)
{
  g_assert((popover) && (user_data));

  GtkMenuButton *send_record_button = GTK_MENU_BUTTON(user_data);

  gtk_menu_button_set_popover(send_record_button, NULL);
}

static void
_send_recording_as_file(MESSENGER_Application *app,
                        UI_CHAT_Handle *handle)
{
  g_assert((app) && (handle));

  if ((!handle->recorded) || (!handle->context) ||
      (!handle->recording_filename[0]) ||
      (gtk_revealer_get_child_revealed(handle->picker_revealer)))
    return;

  UI_FILE_LOAD_ENTRY_Handle *file_load = ui_file_load_entry_new(app);

  ui_label_set_text(file_load->file_label, handle->recording_filename);
  gtk_progress_bar_set_fraction(file_load->load_progress_bar, 0.0);

  application_chat_lock(app);

  struct GNUNET_CHAT_File *file = GNUNET_CHAT_context_send_file(
    handle->context,
    handle->recording_filename,
    handle_sending_recording_upload_file,
    file_load
  );

  if (file)
  {
    file_load->file = file;
    file_create_info(file);

    ui_chat_title_add_file_load(handle->title, file_load);
  }
  else if (file_load)
    ui_file_load_entry_delete(file_load);

  application_chat_unlock(app);

  _drop_any_recording(handle);
}

static void
handle_send_record_button_click(GtkMenuButton *button,
                                gpointer user_data)
{
  g_assert((button) && (user_data));

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) (
    g_object_get_qdata(G_OBJECT(button), app->quarks.ui)
  );

  if (gtk_stack_get_visible_child(handle->send_stack) == handle->send_recording_box)
  {
    _send_recording_as_file(app, handle);
    return;
  }
  else if (gtk_stack_get_visible_child(handle->send_stack) == handle->send_text_box)
  {
    GtkTextView *text_view = GTK_TEXT_VIEW(
      g_object_get_qdata(G_OBJECT(button), app->quarks.widget)
    );

    _send_text_from_view(app, handle, text_view);
  }
}

static void
_send_delayed_message_callback(MESSENGER_Application *app,
                               gulong delay,
                               gpointer user_data)
{
  g_assert((app) && (user_data));

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;

  // TODO: Actually use `delay` for message sending!

  GtkMenuButton *menu_button = GTK_MENU_BUTTON(handle->send_record_button);

  handle_send_record_button_click(menu_button, app);
}

static void
handle_send_later_button_click(GtkButton *button,
                               gpointer user_data)
{
  g_assert((button) && (user_data));

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) (
    g_object_get_qdata(G_OBJECT(button), app->quarks.ui)
  );

  if (gtk_widget_is_visible(GTK_WIDGET(handle->send_popover)))
    gtk_popover_popdown(handle->send_popover);

  ui_send_delayed_message_dialog_init(app, &(app->ui.send_message));

  ui_send_delayed_message_dialog_link(
    &(app->ui.send_message),
    _send_delayed_message_callback,
    handle
  );

  ui_send_delayed_message_dialog_open(
    &(app->ui.send_message),
    GTK_WINDOW(app->ui.messenger.main_window)
  );
}

static void
handle_send_now_button_click(GtkButton *button,
                             gpointer user_data)
{
  g_assert((button) && (user_data));

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) (
    g_object_get_qdata(G_OBJECT(button), app->quarks.ui)
  );

  if (gtk_widget_is_visible(GTK_WIDGET(handle->send_popover)))
    gtk_popover_popdown(handle->send_popover);

  GtkMenuButton *menu_button = GTK_MENU_BUTTON(handle->send_record_button);

  handle_send_record_button_click(menu_button, app);
}

static void
_switch_to_pre_recording(UI_CHAT_Handle *handle,
                         gboolean force_reset)
{
  g_assert(handle);

  if ((!force_reset) && (handle->send_recording_box == gtk_stack_get_visible_child(handle->send_stack)))
    return;

  gtk_button_set_icon_name(
    handle->recording_play_button,
    "media-playback-start-symbolic"
  );

  gtk_menu_button_set_icon_name(
    handle->send_record_button,
    "media-record-symbolic"
  );

  gtk_progress_bar_set_text(handle->recording_progress_bar, "00:00:00");
  gtk_progress_bar_set_fraction(handle->recording_progress_bar, 0.0);

  gtk_widget_set_sensitive(GTK_WIDGET(handle->recording_play_button), FALSE);
  gtk_stack_set_visible_child(handle->send_stack, handle->send_recording_box);
}

static void
_start_recording(UI_CHAT_Handle *handle)
{
  g_assert(handle);

  if ((handle->recorded) || (!(handle->record_pipeline)) ||
      (handle->recording_filename[0]) || (handle->recording) ||
      (gtk_revealer_get_child_revealed(handle->picker_revealer)))
    return;

  strcpy(handle->recording_filename, "/tmp/rec_XXXXXX.ogg");

  int fd = mkstemps(handle->recording_filename, 4);

  if (-1 == fd)
    return;
  else
    close(fd);

  if ((handle->play_pipeline) && (handle->playing))
  {
    gst_element_set_state(handle->play_pipeline, GST_STATE_NULL);
    handle->playing = FALSE;
  }

  _switch_to_pre_recording(handle, FALSE);

  g_object_set(
    G_OBJECT(handle->record_sink),
    "location",
    handle->recording_filename,
    NULL
  );

  gst_element_set_state(handle->record_pipeline, GST_STATE_PLAYING);
  handle->recording = TRUE;

  gtk_menu_button_set_icon_name(
    handle->send_record_button,
    "media-playback-stop"
  );
}

static void
_stop_recording(UI_CHAT_Handle *handle,
                gboolean force_stop)
{
  g_assert(handle);

  if ((handle->recorded) || (!(handle->record_pipeline)) ||
      (!(handle->recording_filename[0])) ||
      (gtk_revealer_get_child_revealed(handle->picker_revealer)) ||
      (handle->send_recording_box != gtk_stack_get_visible_child(
	  handle->send_stack)))
    return;

  handle->recording = FALSE;

  if (force_stop)
  {
    gtk_widget_set_sensitive(GTK_WIDGET(handle->recording_play_button), TRUE);

    gst_element_set_state(handle->record_pipeline, GST_STATE_NULL);
    handle->recorded = TRUE;

    gtk_menu_button_set_icon_name(
      handle->send_record_button,
      "mail-send-symbolic"
    );
  }
}

static void
handle_send_record_button_pressed(GtkGestureLongPress *gesture,
                                  double x,
                                  double y,
                                  gpointer user_data)
{
  g_assert((gesture) && (user_data));

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  GtkWidget *widget = g_object_get_qdata(
    G_OBJECT(gesture),
    app->quarks.widget
  );

  GtkTextView *text_view = GTK_TEXT_VIEW(
    g_object_get_qdata(G_OBJECT(widget), app->quarks.widget)
  );

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) (
    g_object_get_qdata(G_OBJECT(widget), app->quarks.ui)
  );

  if (gtk_stack_get_visible_child(handle->send_stack) == handle->send_text_box)
  {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(text_view);

    GtkTextIter start, end;
    gtk_text_buffer_get_start_iter(buffer, &start);
    gtk_text_buffer_get_end_iter(buffer, &end);

    gchar *text = gtk_text_buffer_get_text(buffer, &start, &end, TRUE);
    const size_t text_len = strlen(text);

    g_free(text);

    if (0 >= text_len)
    {
      _start_recording(handle);
      return;
    }
  }
  else if (gtk_stack_get_visible_child(handle->send_stack) == handle->send_recording_box)
  {
    if (handle->recording)
      _stop_recording(handle, TRUE);
    else if (!handle->recorded)
    {
      _start_recording(handle);
      return;
    }
  }

  gtk_menu_button_set_popover(
    handle->send_record_button,
    GTK_WIDGET(handle->send_popover)
  );

  if (!gtk_widget_is_visible(GTK_WIDGET(handle->send_popover)))
    gtk_popover_popup(handle->send_popover);
}

static void
handle_send_record_button_cancelled(GtkGestureLongPress *gesture,
                                    gpointer user_data)
{
  g_assert((gesture) && (user_data));

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  GtkWidget *widget = g_object_get_qdata(
    G_OBJECT(gesture),
    app->quarks.widget
  );

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) (
    g_object_get_qdata(G_OBJECT(widget), app->quarks.ui)
  );

  if (gtk_stack_get_visible_child(handle->send_stack) == handle->send_text_box)
  {
    GtkTextView *text_view = GTK_TEXT_VIEW(
      g_object_get_qdata(G_OBJECT(widget), app->quarks.widget)
    );

    GtkTextBuffer *buffer = gtk_text_view_get_buffer(text_view);

    GtkTextIter start, end;
    gtk_text_buffer_get_start_iter(buffer, &start);
    gtk_text_buffer_get_end_iter(buffer, &end);

    gchar *text = gtk_text_buffer_get_text(buffer, &start, &end, TRUE);
    const size_t text_len = strlen(text);

    g_free(text);

    if (0 >= text_len)
    {
      _switch_to_pre_recording(handle, TRUE);
      return;
    }
  }
  else if (gtk_stack_get_visible_child(handle->send_stack) == handle->send_recording_box)
  {
    if (handle->recording)
    {
      _stop_recording(handle, FALSE);
      return;
    }
    else if (!handle->recorded)
    {
      _start_recording(handle);
      return;
    }
  }

  GtkMenuButton *menu_button = GTK_MENU_BUTTON(handle->send_record_button);

  handle_send_record_button_click(menu_button, app);
}

static gboolean
handle_send_text_key_press (GtkEventControllerKey *controller,
                            guint keyval,
                            guint keycode,
                            GdkModifierType state,
                            gpointer user_data)
{
  g_assert((controller) && (user_data));

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  if ((state & GDK_SHIFT_MASK) ||
      ((keyval != GDK_KEY_Return) && (keyval != GDK_KEY_KP_Enter)))
    return FALSE;

  GtkWidget *widget = GTK_WIDGET(
    g_object_get_qdata(G_OBJECT(controller), app->quarks.widget)
  );

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) (
    g_object_get_qdata(G_OBJECT(widget), app->quarks.ui)
  );

  _send_text_from_view(app, handle, GTK_TEXT_VIEW(widget));
  return TRUE;
}

static void
handle_recording_close_button_click(UNUSED GtkButton *button,
                                    gpointer user_data)
{
  g_assert(user_data);

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;

  _drop_any_recording(handle);
}

static void
_stop_playing_recording(UI_CHAT_Handle *handle,
                        gboolean reset_bar)
{
  g_assert(handle);

  gst_element_set_state(handle->play_pipeline, GST_STATE_NULL);
  handle->playing = FALSE;

  gtk_button_set_icon_name(
    handle->recording_play_button,
    "media-playback-start-symbolic"
  );

  gtk_progress_bar_set_fraction(
    handle->recording_progress_bar,
    reset_bar? 0.0 : 1.0
  );

  if (handle->play_timer)
  {
    util_source_remove(handle->play_timer);
    handle->play_timer = 0;
  }
}

static void
handle_recording_play_button_click(UNUSED GtkButton *button,
                                   gpointer user_data)
{
  g_assert(user_data);

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;

  if ((!(handle->recorded)) || (!(handle->play_pipeline)))
    return;

  if (handle->playing)
    _stop_playing_recording(handle, TRUE);
  else if (handle->recording_filename[0])
  {
    GString* uri = g_string_new("file://");
    g_string_append(uri, handle->recording_filename);

    g_object_set(
      G_OBJECT(handle->play_pipeline),
      "uri",
      uri->str,
      NULL
    );

    g_string_free(uri, TRUE);

    gst_element_set_state(handle->play_pipeline, GST_STATE_PLAYING);
    handle->playing = TRUE;

    gtk_button_set_icon_name(
      handle->recording_play_button,
      "media-playback-stop-symbolic"
    );
  }
}

static void
handle_search_entry_search_changed(UNUSED GtkSearchEntry* search_entry,
                                   gpointer user_data)
{
  g_assert(user_data);

  GtkListBox *listbox = GTK_LIST_BOX(user_data);

  gtk_list_box_invalidate_filter(listbox);
}

static void
handle_picker_button_click(UNUSED GtkButton *button,
                           gpointer user_data)
{
  g_assert(user_data);

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;

  gboolean reveal = !gtk_revealer_get_child_revealed(handle->picker_revealer);

  gtk_revealer_set_reveal_child(handle->picker_revealer, reveal);

  _update_send_record_button(
    gtk_text_view_get_buffer(handle->send_text_view),
    handle->send_record_button,
    reveal
  );
}

static gboolean
_record_timer_func(gpointer user_data)
{
  g_assert(user_data);

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;

  GString *time_string = g_string_new(NULL);

  g_string_printf(
    time_string,
    "%02u:%02u:%02u",
    (handle->record_time / 3600),
    (handle->record_time / 60) % 60,
    (handle->record_time % 60)
  );

  gtk_progress_bar_set_text(handle->recording_progress_bar, time_string->str);
  g_string_free(time_string, TRUE);

  if (handle->recording)
  {
    handle->record_time++;
    handle->record_timer = util_timeout_add_seconds(
      1,
      _record_timer_func,
      handle
    );
  }
  else
  {
    if (!handle->recorded)
      _stop_recording(handle, TRUE);

    handle->record_timer = 0;
  }

  return FALSE;
}

static gboolean
_play_timer_func(gpointer user_data)
{
  g_assert(user_data);

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;
  gint64 pos, len;

  handle->play_timer = 0;

  if (!(handle->play_pipeline))
    return FALSE;

  if (!gst_element_query_position(handle->play_pipeline, GST_FORMAT_TIME, &pos))
    return FALSE;

  if (!gst_element_query_duration(handle->play_pipeline, GST_FORMAT_TIME, &len))
    return FALSE;

  if (pos < len)
    gtk_progress_bar_set_fraction(
      handle->recording_progress_bar,
      1.0 * pos / len
    );
  else
    gtk_progress_bar_set_fraction(
      handle->recording_progress_bar,
      1.0
    );

  if (handle->playing)
    handle->play_timer = util_timeout_add(
      10,
      _play_timer_func,
      handle
    );

  return FALSE;
}

static gboolean
handle_record_bus_watch(UNUSED GstBus *bus,
                        GstMessage *msg,
                        gpointer data)
{
  g_assert((msg) && (data));

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) data;
  GstMessageType type = GST_MESSAGE_TYPE(msg);

  switch (type)
  {
    case GST_MESSAGE_STREAM_START:
      handle->record_time = 0;
      handle->record_timer = util_idle_add(
        _record_timer_func,
        handle
      );

      break;
    default:
      break;
  }

  return TRUE;
}

static gboolean
handle_play_bus_watch(UNUSED GstBus *bus,
                      GstMessage *msg,
                      gpointer data)
{
  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) data;
  GstMessageType type = GST_MESSAGE_TYPE(msg);

  switch (type)
  {
    case GST_MESSAGE_STATE_CHANGED:
    {
      GstState old_state, new_state, pending_state;
      gst_message_parse_state_changed(msg, &old_state, &new_state, &pending_state);

      if (GST_STATE_PLAYING == new_state)
        handle->play_timer = util_idle_add(
          _play_timer_func,
          handle
        );
      else if (GST_STATE_PLAYING == old_state)
        _stop_playing_recording(handle, FALSE);
      break;
    }
    case GST_MESSAGE_EOS:
      if (handle->playing)
	      _stop_playing_recording(handle, FALSE);
      break;
    default:
      break;
  }

  return TRUE;
}

static void
_setup_gst_pipelines(UI_CHAT_Handle *handle)
{
  g_assert(handle);

  handle->record_pipeline = gst_parse_launch(
    "autoaudiosrc ! audioconvert ! vorbisenc ! oggmux ! filesink name=sink",
    NULL
  );

  handle->record_sink = gst_bin_get_by_name(
    GST_BIN(handle->record_pipeline), "sink"
  );

  {
    GstBus *bus = gst_pipeline_get_bus(GST_PIPELINE(handle->record_pipeline));

    handle->record_watch = gst_bus_add_watch(
      bus,
      handle_record_bus_watch,
      handle
    );

    gst_object_unref(bus);
  }

  handle->play_pipeline = gst_element_factory_make("playbin", NULL);
  handle->play_sink = gst_element_factory_make("autoaudiosink", "asink");

  if ((!(handle->play_pipeline)) || (!(handle->play_sink)))
    return;

  g_object_set(
      G_OBJECT(handle->play_pipeline),
      "audio-sink",
      handle->play_sink,
      NULL
  );

  {
    GstBus *bus = gst_pipeline_get_bus(GST_PIPELINE(handle->play_pipeline));

    handle->play_watch = gst_bus_add_watch(
      bus,
      handle_play_bus_watch,
      handle
    );

    gst_object_unref(bus);
  }
}

UI_CHAT_Handle*
ui_chat_new(MESSENGER_Application *app,
            struct GNUNET_CHAT_Context *context)
{
  g_assert((app) && (context));

  UI_CHAT_Handle *handle = g_malloc(sizeof(UI_CHAT_Handle));

  memset(handle, 0, sizeof(*handle));

  _setup_gst_pipelines(handle);

  handle->app = app;
  handle->context = context;

  handle->title = ui_chat_title_new(handle->app, handle);

  handle->builder = ui_builder_from_resource(
    application_get_resource_path(app, "ui/chat.ui")
  );

  handle->chat_box = GTK_WIDGET(
    ui_builder_get_widget(handle->builder, "chat_box")
  );

  handle->chat_details_overlay = ADW_OVERLAY_SPLIT_VIEW(
    ui_builder_get_widget(handle->builder, "chat_details_overlay")
  );

  handle->chat_search_bar = GTK_SEARCH_BAR(
    ui_builder_get_widget(handle->builder, "chat_search_bar")
  );

  handle->chat_search_entry = GTK_SEARCH_ENTRY(
    ui_builder_get_widget(handle->builder, "chat_search_entry")
  );

  handle->chat_details_label = GTK_LABEL(
    ui_builder_get_widget(handle->builder, "chat_details_label")
  );

  handle->hide_chat_details_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "hide_chat_details_button")
  );

  g_signal_connect(
    handle->hide_chat_details_button,
    "clicked",
    G_CALLBACK(handle_chat_details_via_button_click),
    handle
  );

  handle->chat_details_contacts_box = GTK_BOX(
    ui_builder_get_widget(handle->builder, "chat_details_contacts_box")
  );

  handle->chat_details_files_box = GTK_BOX(
    ui_builder_get_widget(handle->builder, "chat_details_files_box")
  );

  handle->chat_details_media_box = GTK_BOX(
    ui_builder_get_widget(handle->builder, "chat_details_media_box")
  );

  handle->chat_details_avatar = ADW_AVATAR(
    ui_builder_get_widget(handle->builder, "chat_details_avatar")
  );

  handle->reveal_identity_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "reveal_identity_button")
  );

  g_signal_connect(
    handle->reveal_identity_button,
    "clicked",
    G_CALLBACK(handle_reveal_identity_button_click),
    handle
  );

  handle->discourse_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "discourse_button")
  );

  g_signal_connect(
    handle->discourse_button,
    "clicked",
    G_CALLBACK(handle_discourse_button_click),
    handle
  );

  handle->block_stack = GTK_STACK(
    ui_builder_get_widget(handle->builder, "block_stack")
  );

  handle->block_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "block_button")
  );

  g_signal_connect(
    handle->block_button,
    "clicked",
    G_CALLBACK(handle_block_button_click),
    handle
  );

  handle->unblock_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "unblock_button")
  );

  g_signal_connect(
    handle->unblock_button,
    "clicked",
    G_CALLBACK(handle_unblock_button_click),
    handle
  );

  handle->leave_chat_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "leave_chat_button")
  );

  g_signal_connect(
    handle->leave_chat_button,
    "clicked",
    G_CALLBACK(handle_leave_chat_button_click),
    handle
  );

  handle->chat_notifications_switch = GTK_SWITCH(
    ui_builder_get_widget(handle->builder, "chat_notifications_switch")
  );

  handle->chat_scrolled_window = GTK_SCROLLED_WINDOW(
    ui_builder_get_widget(handle->builder, "chat_scrolled_window")
  );

  handle->chat_contacts_listbox = GTK_LIST_BOX(
    ui_builder_get_widget(handle->builder, "chat_contacts_listbox")
  );

  g_signal_connect(
    handle->chat_scrolled_window,
    "edge-reached",
    G_CALLBACK(handle_chat_scrolled_window_edge_reached),
    handle
  );

  _connect_handle_scroll_signal(handle, TRUE);

  g_signal_connect(
    handle->chat_contacts_listbox,
    "row-activated",
    G_CALLBACK(handle_chat_contacts_listbox_row_activated),
    handle
  );

  handle->chat_files_listbox = GTK_LIST_BOX(
    ui_builder_get_widget(handle->builder, "chat_files_listbox")
  );

  handle->chat_media_flowbox = GTK_FLOW_BOX(
    ui_builder_get_widget(handle->builder, "chat_media_flowbox")
  );

  handle->messages_listbox = GTK_LIST_BOX(
    ui_builder_get_widget(handle->builder, "messages_listbox")
  );

  gtk_list_box_set_sort_func(
    handle->messages_listbox,
    handle_chat_messages_sort,
    app,
    NULL
  );

  gtk_list_box_set_filter_func(
    handle->messages_listbox,
    handle_chat_messages_filter,
    app,
    NULL
  );

  g_signal_connect(
    handle->chat_search_entry,
    "search-changed",
    G_CALLBACK(handle_search_entry_search_changed),
    handle->messages_listbox
  );

  g_signal_connect(
    handle->messages_listbox,
    "selected-rows-changed",
    G_CALLBACK(handle_chat_messages_selected_rows_changed),
    handle->title
  );

  handle->send_stack = GTK_STACK(
    ui_builder_get_widget(handle->builder, "send_stack")
  );

  handle->send_text_box = GTK_WIDGET(
    ui_builder_get_widget(handle->builder, "send_text_box")
  );

  handle->send_recording_box = GTK_WIDGET(
    ui_builder_get_widget(handle->builder, "send_recording_box")
  );

  handle->attach_file_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "attach_file_button")
  );

  g_signal_connect(
    handle->attach_file_button,
    "clicked",
    G_CALLBACK(handle_attach_file_button_click),
    app
  );

  handle->send_text_view = GTK_TEXT_VIEW(
    ui_builder_get_widget(handle->builder, "send_text_view")
  );

  handle->emoji_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "emoji_button")
  );

  handle->send_record_button = GTK_MENU_BUTTON(
    ui_builder_get_widget(handle->builder, "send_record_button")
  );

  handle->send_popover = GTK_POPOVER(
    ui_builder_get_widget(handle->builder, "send_popover")
  );

  handle->send_now_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "send_now_button")
  );

  handle->send_later_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "send_later_button")
  );

  gtk_menu_button_set_popover(handle->send_record_button, NULL);

  GtkTextBuffer *send_text_buffer = gtk_text_view_get_buffer(
    handle->send_text_view
  );

  g_signal_connect(
    send_text_buffer,
    "changed",
    G_CALLBACK(handle_send_text_buffer_changed),
    handle
  );

  g_signal_connect(
    handle->send_popover,
    "closed",
    G_CALLBACK(handle_send_popover_close),
    handle->send_record_button
  );

  g_signal_connect(
    handle->send_later_button,
    "clicked",
    G_CALLBACK(handle_send_later_button_click),
    app
  );

  g_signal_connect(
    handle->send_now_button,
    "clicked",
    G_CALLBACK(handle_send_now_button_click),
    app
  );

  GtkGesture *popover_gesture = gtk_gesture_long_press_new();

  gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(popover_gesture), 1);

  g_object_set_qdata(
    G_OBJECT(popover_gesture),
    app->quarks.widget,
    handle->send_record_button
  );

  gtk_widget_add_controller(
    GTK_WIDGET(handle->send_record_button),
    GTK_EVENT_CONTROLLER(popover_gesture)
  );

  g_signal_connect(
    popover_gesture,
    "pressed",
    G_CALLBACK(handle_send_record_button_pressed),
    app
  );

  g_signal_connect(
    popover_gesture,
    "cancelled",
    G_CALLBACK(handle_send_record_button_cancelled),
    app
  );

  GtkEventController *controller = gtk_event_controller_key_new();

  g_object_set_qdata(
    G_OBJECT(controller),
    app->quarks.widget,
    handle->send_text_view
  );

  gtk_widget_add_controller(
    GTK_WIDGET(handle->send_text_view),
    controller
  );

  g_signal_connect(
    controller,
    "key-pressed",
    G_CALLBACK(handle_send_text_key_press),
    app
  );

  g_object_set_qdata(
    G_OBJECT(handle->chat_contacts_listbox),
    app->quarks.widget,
    handle->send_text_view
  );

  g_object_set_qdata(
    G_OBJECT(handle->attach_file_button),
    app->quarks.widget,
    handle->send_text_view
  );

  g_object_set_qdata(
    G_OBJECT(handle->send_record_button),
    app->quarks.widget,
    handle->send_text_view
  );

  g_object_set_qdata(
    G_OBJECT(handle->send_text_view),
    app->quarks.data,
    context
  );

  g_object_set_qdata(
    G_OBJECT(handle->send_text_view),
    app->quarks.ui,
    handle
  );

  g_object_set_qdata(
    G_OBJECT(handle->send_record_button),
    app->quarks.ui,
    handle
  );

  g_object_set_qdata(
    G_OBJECT(handle->send_later_button),
    app->quarks.ui,
    handle
  );

  g_object_set_qdata(
    G_OBJECT(handle->send_now_button),
    app->quarks.ui,
    handle
  );

  g_object_set_qdata(
    G_OBJECT(handle->messages_listbox),
    app->quarks.ui,
    handle
  );

  handle->recording_close_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "recording_close_button")
  );

  g_signal_connect(
    handle->recording_close_button,
    "clicked",
    G_CALLBACK(handle_recording_close_button_click),
    handle
  );

  handle->recording_play_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "recording_play_button")
  );

  g_signal_connect(
    handle->recording_play_button,
    "clicked",
    G_CALLBACK(handle_recording_play_button_click),
    handle
  );

  handle->recording_progress_bar = GTK_PROGRESS_BAR(
    ui_builder_get_widget(handle->builder, "recording_progress_bar")
  );

  handle->picker_revealer = GTK_REVEALER(
    ui_builder_get_widget(handle->builder, "picker_revealer")
  );

  handle->picker = ui_picker_new(app, handle);

  gtk_revealer_set_child(
    handle->picker_revealer,
    handle->picker->picker_box
  );

  gtk_widget_set_vexpand(GTK_WIDGET(handle->picker_revealer), false);

  g_signal_connect(
    handle->emoji_button,
    "clicked",
    G_CALLBACK(handle_picker_button_click),
    handle
  );

  _adjust_auto_scrolling(handle, TRUE);

  return handle;
}

struct IterateChatClosure {
  MESSENGER_Application *app;
  GtkWidget *widget;
};

static enum GNUNET_GenericReturnValue
iterate_ui_chat_update_group_contacts(void *cls,
                                      UNUSED struct GNUNET_CHAT_Group *group,
                                      struct GNUNET_CHAT_Contact *contact)
{
  struct IterateChatClosure *closure = (
    (struct IterateChatClosure*) cls
  );

  GtkListBox *listbox = GTK_LIST_BOX(closure->widget);
  UI_ACCOUNT_ENTRY_Handle* entry = ui_account_entry_new(closure->app);

  ui_account_entry_set_contact(entry, contact);

  gtk_list_box_prepend(listbox, entry->entry_box);

  GtkListBoxRow *row = GTK_LIST_BOX_ROW(
    gtk_widget_get_parent(entry->entry_box)
  );

  g_object_set_qdata(G_OBJECT(row), closure->app->quarks.data, contact);
  g_object_set_qdata_full(
    G_OBJECT(row),
    closure->app->quarks.ui,
    entry,
    (GDestroyNotify) ui_account_entry_delete
  );

  return GNUNET_YES;
}

static void
_chat_update_contacts(UI_CHAT_Handle *handle,
                      MESSENGER_Application *app,
                      struct GNUNET_CHAT_Group* group)
{
  g_assert((handle) && (app));

  GtkWidget *widget = gtk_widget_get_first_child(
    GTK_WIDGET(handle->chat_contacts_listbox)
  );

  while (widget)
  {
    GtkListBoxRow *row = GTK_LIST_BOX_ROW(widget);

    widget = gtk_widget_get_next_sibling(widget);

    if (gtk_list_box_row_get_selectable(row))
      gtk_list_box_remove(
        handle->chat_contacts_listbox,
        GTK_WIDGET(row)
      );
  }

  if (group)
  {
    struct IterateChatClosure closure;
    closure.app = app;
    closure.widget = GTK_WIDGET(handle->chat_contacts_listbox);

    GNUNET_CHAT_group_iterate_contacts(
	    group,
      iterate_ui_chat_update_group_contacts,
      &closure
    );
  }

  gtk_widget_set_visible(
    GTK_WIDGET(handle->chat_details_contacts_box),
    group? TRUE : FALSE
  );
}

static enum GNUNET_GenericReturnValue
iterate_ui_chat_update_context_files(void *cls,
                                     struct GNUNET_CHAT_Context *context,
                                     struct GNUNET_CHAT_File *file)
{
  struct IterateChatClosure *closure = (
    (struct IterateChatClosure*) cls
  );

  GtkListBox *listbox = GTK_LIST_BOX(closure->widget);
  UI_FILE_ENTRY_Handle* entry = ui_file_entry_new(closure->app);
  ui_file_entry_update(entry, file);

  gtk_list_box_prepend(listbox, entry->entry_box);

  GtkListBoxRow *row = GTK_LIST_BOX_ROW(
    gtk_widget_get_parent(entry->entry_box)
  );

  g_object_set_qdata(G_OBJECT(row), closure->app->quarks.data, file);
  g_object_set_qdata_full(
    G_OBJECT(row),
    closure->app->quarks.ui,
    entry,
    (GDestroyNotify) ui_file_entry_delete
  );

  return GNUNET_YES;
}

static void
_chat_update_files(UI_CHAT_Handle *handle,
                   MESSENGER_Application *app,
                   struct GNUNET_CHAT_Context *context)
{
  g_assert((handle) && (app));

  gtk_list_box_remove_all(handle->chat_files_listbox);

  struct IterateChatClosure closure;
  closure.app = app;
  closure.widget = GTK_WIDGET(handle->chat_files_listbox);

  const int count = context? GNUNET_CHAT_context_iterate_files(
    context,
    iterate_ui_chat_update_context_files,
    &closure
  ) : 0;

  gtk_widget_set_visible(
    GTK_WIDGET(handle->chat_details_files_box),
    count? TRUE : FALSE
  );
}

static enum GNUNET_GenericReturnValue
iterate_ui_chat_update_context_media(void *cls,
                                     struct GNUNET_CHAT_Context *context,
                                     struct GNUNET_CHAT_File *file)
{
  struct IterateChatClosure *closure = (
    (struct IterateChatClosure*) cls
  );

  GtkFlowBox *flowbox = GTK_FLOW_BOX(closure->widget);
  UI_MEDIA_PREVIEW_Handle* handle = ui_media_preview_new(closure->app);
  ui_media_preview_update(handle, file);

  GdkPaintable *paintable = file_get_current_preview_paintable(file);

  if (!paintable)
  {
    ui_media_preview_delete(handle);
    return GNUNET_YES;
  }

  gtk_flow_box_insert(flowbox, handle->media_box, 0);

  GtkFlowBoxChild *child = GTK_FLOW_BOX_CHILD(
    gtk_widget_get_parent(handle->media_box)
  );

  g_object_set_qdata(G_OBJECT(child), closure->app->quarks.data, file);
  g_object_set_qdata(
    G_OBJECT(child),
    closure->app->quarks.ui,
    handle
  );

  gtk_widget_set_size_request(GTK_WIDGET(child), 80, 80);
  gtk_widget_set_visible(GTK_WIDGET(child), true);
  return GNUNET_YES;
}

static void
_chat_update_media(UI_CHAT_Handle *handle,
                   MESSENGER_Application *app,
                   struct GNUNET_CHAT_Context *context)
{
  g_assert((handle) && (app));

  GtkWidget *child = gtk_widget_get_first_child(
    GTK_WIDGET(handle->chat_media_flowbox)
  );

  while (child)
  {
    UI_MEDIA_PREVIEW_Handle *media = g_object_get_qdata(
      G_OBJECT(child),
      app->quarks.ui
    );

    ui_media_preview_delete(media);

    child = gtk_widget_get_next_sibling(child);
  }

  gtk_flow_box_remove_all(handle->chat_media_flowbox);

  struct IterateChatClosure closure;
  closure.app = app;
  closure.widget = GTK_WIDGET(handle->chat_media_flowbox);

  int count = context? GNUNET_CHAT_context_iterate_files(
    context,
    iterate_ui_chat_update_context_media,
    &closure
  ) : 0;

  while ((count > 0) && (!gtk_flow_box_get_child_at_index(handle->chat_media_flowbox, count - 1)))
    count--;

  const guint max = gtk_flow_box_get_max_children_per_line(
    handle->chat_media_flowbox
  );

  gtk_flow_box_set_min_children_per_line(
    handle->chat_media_flowbox,
    count < max? count : max
  );

  gtk_widget_set_visible(
    GTK_WIDGET(handle->chat_details_media_box),
    count? TRUE : FALSE
  );
}

static const gchar*
_chat_get_default_subtitle(UI_CHAT_Handle *handle,
                           MESSENGER_Application *app,
                           struct GNUNET_CHAT_Group* group)
{
  g_assert((handle) && (app));

  GtkWidget *row = gtk_widget_get_first_child(
    GTK_WIDGET(handle->messages_listbox)
  );

  if (!row)
    return NULL;

  UI_MESSAGE_Handle *last_message = NULL;

  while (row)
  {
    UI_MESSAGE_Handle *message = (UI_MESSAGE_Handle*) g_object_get_qdata(
      G_OBJECT(row), app->quarks.ui
    );

    if (!message)
      continue;

    ui_message_refresh(message);
    last_message = message;

    row = gtk_widget_get_next_sibling(row);
  }

  if ((!last_message) || (!(last_message->timestamp_label)))
    return NULL;

  return group? NULL : gtk_label_get_text(last_message->timestamp_label);
}

void
ui_chat_update(UI_CHAT_Handle *handle,
               MESSENGER_Application *app)
{
  g_assert((handle) && (app));

  struct GNUNET_CHAT_Contact* contact;
  struct GNUNET_CHAT_Group* group;

  contact = GNUNET_CHAT_context_get_contact(handle->context);
  group = GNUNET_CHAT_context_get_group(handle->context);

  gboolean owned = (contact) && (GNUNET_YES == GNUNET_CHAT_contact_is_owned(contact));

  _chat_update_contacts(handle, app, group);
  _chat_update_files(handle, app, handle->context);
  _chat_update_media(handle, app, handle->context);

  const gchar *subtitle = _chat_get_default_subtitle(handle, app, group);

  ui_chat_title_update(handle->title, app, subtitle);

  g_object_set_qdata(
    G_OBJECT(handle->reveal_identity_button),
    app->quarks.data,
    contact
  );

  gtk_widget_set_visible(
    GTK_WIDGET(handle->reveal_identity_button),
    contact? TRUE : FALSE
  );

  g_object_set_qdata(
    G_OBJECT(handle->block_stack),
    app->quarks.data,
    contact
  );

  if (GNUNET_YES == GNUNET_CHAT_contact_is_blocked(contact))
    gtk_stack_set_visible_child(handle->block_stack, GTK_WIDGET(handle->unblock_button));
  else
    gtk_stack_set_visible_child(handle->block_stack, GTK_WIDGET(handle->block_button));

  gtk_widget_set_visible(
    GTK_WIDGET(handle->block_stack),
    (contact) && (!owned)? TRUE : FALSE
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->discourse_button),
    ((contact) && (!owned)) || (group)? TRUE : FALSE
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->leave_chat_button),
    (contact) || (group)? TRUE : FALSE
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->chat_notifications_switch),
    (contact) || (group)? TRUE : FALSE
  );

  const int status = GNUNET_CHAT_context_get_status(handle->context);
  const gboolean activated = (GNUNET_OK == status? TRUE : FALSE);

  gtk_text_view_set_editable(handle->send_text_view, activated);
  gtk_widget_set_sensitive(GTK_WIDGET(handle->send_text_view), activated);

  gtk_widget_set_sensitive(GTK_WIDGET(handle->attach_file_button), activated);
  gtk_widget_set_sensitive(GTK_WIDGET(handle->emoji_button), activated);

  _update_send_record_button(
    gtk_text_view_get_buffer(handle->send_text_view),
    handle->send_record_button,
    gtk_revealer_get_child_revealed(handle->picker_revealer)
  );

  if (!activated)
    gtk_widget_set_sensitive(GTK_WIDGET(handle->send_record_button), FALSE);
}

void
ui_chat_delete(UI_CHAT_Handle *handle)
{
  g_assert(handle);

  GtkWidget *row = gtk_widget_get_first_child(
    GTK_WIDGET(handle->messages_listbox)
  );

  while (row)
  {
    UI_MESSAGE_Handle *message = (UI_MESSAGE_Handle*) g_object_get_qdata(
      G_OBJECT(row), handle->app->quarks.ui
    );

    row = gtk_widget_get_next_sibling(row);

    if (message)
      ui_chat_remove_message(handle, handle->app, message);
  }

  ui_picker_delete(handle->picker);

  _chat_update_contacts(handle, handle->app, NULL);
  _chat_update_media(handle, handle->app, NULL);
  _chat_update_files(handle, handle->app, NULL);

  ui_chat_title_delete(handle->title);

  _adjust_auto_scrolling(handle, FALSE);

  g_object_unref(handle->builder);

  if (handle->record_pipeline)
  {
    gst_element_set_state(handle->record_pipeline, GST_STATE_NULL);
    gst_object_unref(GST_OBJECT(handle->record_pipeline));
  }

  if (handle->play_pipeline)
  {
    gst_element_set_state(handle->play_pipeline, GST_STATE_NULL);
    gst_object_unref(GST_OBJECT(handle->play_pipeline));
  }

  if (handle->recording_filename[0])
    remove(handle->recording_filename);

  if (handle->record_timer)
    util_source_remove(handle->record_timer);

  if (handle->play_timer)
    util_source_remove(handle->play_timer);

  g_free(handle);
}

static gboolean
_auto_scroll_func(gpointer user_data)
{
  g_assert(user_data);

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;

  handle->scroll_timer = 0;

  GtkAdjustment *vadjustment = gtk_scrolled_window_get_vadjustment(
    handle->chat_scrolled_window
  );

  double upper = gtk_adjustment_get_upper(vadjustment);
  double page_size = gtk_adjustment_get_page_size(vadjustment);

  _connect_handle_scroll_signal(handle, FALSE);
  gtk_adjustment_set_value(vadjustment, upper - page_size);
  _connect_handle_scroll_signal(handle, TRUE);

  return FALSE;
}

static void
_auto_scroll(UI_CHAT_Handle *handle,
             gboolean quick_scroll)
{
  g_assert(handle);

  if (handle->scroll_timer)
    util_source_remove(handle->scroll_timer);

  handle->scroll_timer = util_timeout_add(
    quick_scroll? 10 : 100,
    _auto_scroll_func,
    handle
  );
}

void
ui_chat_add_message(UI_CHAT_Handle *handle,
                    MESSENGER_Application *app,
                    UI_MESSAGE_Handle *message)
{
  g_assert((handle) && (message) && (message->message_box));

  gtk_list_box_append(
    handle->messages_listbox,
    message->message_box
  );

  GtkWidget *row = gtk_widget_get_parent(message->message_box);
  g_object_set_qdata(G_OBJECT(row), app->quarks.ui, message);

  gtk_list_box_invalidate_sort(handle->messages_listbox);

  if (handle->auto_scrolling)
    _auto_scroll(handle, FALSE);
}

void
ui_chat_remove_message(UI_CHAT_Handle *handle,
                       MESSENGER_Application *app,
                       UI_MESSAGE_Handle *message)
{
  g_assert((handle) && (message) && (message->message_box));

  GtkWidget *row = gtk_widget_get_parent(message->message_box);
  g_object_set_qdata(G_OBJECT(row), app->quarks.ui, NULL);

  GtkWidget *parent = gtk_widget_get_parent(row);

  if (parent == GTK_WIDGET(handle->messages_listbox))
    gtk_list_box_remove(handle->messages_listbox, row);

  ui_message_delete(message, app);
}

static gboolean
_chat_details_overlay_reveal_switch(gpointer user_data)
{
  g_assert(user_data);

  UI_CHAT_Handle *handle = (UI_CHAT_Handle*) user_data;
  AdwOverlaySplitView* overlay = handle->chat_details_overlay;

  gboolean revealed = adw_overlay_split_view_get_show_sidebar(overlay);

  adw_overlay_split_view_set_show_sidebar(overlay, !revealed);

  gtk_widget_set_sensitive(GTK_WIDGET(handle->messages_listbox), TRUE);
  return FALSE;
}

void
ui_chat_switch_overlay(UI_CHAT_Handle *handle)
{
  g_assert(handle);

  gtk_widget_set_sensitive(GTK_WIDGET(handle->messages_listbox), FALSE);
  util_idle_add(
    G_SOURCE_FUNC(_chat_details_overlay_reveal_switch),
    handle
  );
}

void
ui_chat_set_overlay_revealed(UI_CHAT_Handle *handle,
                             gboolean revealed)
{
  g_assert(handle);

  if (revealed != ui_chat_is_overlay_revealed(handle))
    ui_chat_switch_overlay(handle);
}

gboolean
ui_chat_is_overlay_revealed(UI_CHAT_Handle *handle)
{
  g_assert(handle);

  AdwOverlaySplitView* overlay = handle->chat_details_overlay;

  return adw_overlay_split_view_get_show_sidebar(overlay);
}

void
ui_chat_focus(UI_CHAT_Handle *handle)
{
  g_assert(handle);

  if (handle->auto_scrolling)
    _auto_scroll(handle, TRUE);
}
