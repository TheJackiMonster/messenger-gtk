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
 * @file ui/contact_info.c
 */

#include "contact_info.h"

#include "chat_entry.h"

#include "../data/attribute.h"

#include "../account.h"
#include "../application.h"
#include "../contact.h"
#include "../file.h"
#include "../ui.h"

#include <glib-2.0/glib-object.h>
#include <glib-2.0/glib.h>
#include <gnunet/gnunet_chat_lib.h>
#include <gnunet/gnunet_common.h>
#include <string.h>

static void
handle_contact_edit_button_click(UNUSED GtkButton *button,
                                 gpointer user_data)
{
  g_assert(user_data);

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  gboolean editable = gtk_widget_is_sensitive(
    GTK_WIDGET(handle->contact_name_entry)
  );

  if (!editable)
    goto skip_change_name;

  const gboolean change_own_name = (
    (!(handle->contact)) ||
    (GNUNET_YES == GNUNET_CHAT_contact_is_owned(handle->contact))
  );

  const gchar *name = gtk_editable_get_text(
    GTK_EDITABLE(handle->contact_name_entry)
  );

  if ((name) && (0 == g_utf8_strlen(name, 1)))
    name = NULL;

  application_chat_lock(handle->app);

  if (change_own_name)
  {
    if (GNUNET_YES != GNUNET_CHAT_set_name(handle->app->chat.messenger.handle, name))
      gtk_editable_set_text(
	      GTK_EDITABLE(handle->contact_name_entry),
	      GNUNET_CHAT_get_name(handle->app->chat.messenger.handle)
      );
  }
  else
    GNUNET_CHAT_contact_set_name(handle->contact, name);

  application_chat_unlock(handle->app);

skip_change_name:
  gtk_button_set_icon_name(
    handle->contact_edit_button,
    editable?
    "document-edit-symbolic" :
    "object-select-symbolic"
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->contact_name_entry),
    !editable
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

  if (completed < size)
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

static void
handle_contact_avatar_dialog_selected(GObject* source,
                                      GAsyncResult* result,
                                      gpointer user_data)
{
  g_assert((source) && (result) && (user_data));

  GtkFileDialog *file_dialog = GTK_FILE_DIALOG(source);
  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  GFile *file = gtk_file_dialog_open_finish(file_dialog, result, NULL);

  if (!file)
    return;

  GdkTexture *texture = gdk_texture_new_from_file(file, NULL);

  if (!texture)
    goto cleanup_file;

  char *filename = g_file_get_path(file);

  if (filename)
  {
    MESSENGER_Application *app = handle->app;

    application_chat_lock(app);
    GNUNET_CHAT_upload_file(
      app->chat.messenger.handle,
      filename,
      _cb_file_upload,
      app
    );
    application_chat_unlock(app);

    g_free(filename);
  }

  adw_avatar_set_custom_image(handle->contact_avatar, GDK_PAINTABLE(texture));
  g_object_unref(G_OBJECT(texture));

cleanup_file:
  g_object_unref(file);
}

static void
handle_contact_avatar_button_click(UNUSED GtkButton *button,
                                   gpointer user_data)
{
  g_assert(user_data);

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  GtkFileDialog *file_dialog = gtk_file_dialog_new();

  if (!file_dialog)
    return;

  gtk_file_dialog_open(
    file_dialog,
    NULL,
    NULL,
    handle_contact_avatar_dialog_selected,
    handle
  );
}

static void
handle_contact_name_entry_activate(UNUSED GtkEntry *entry,
                                   gpointer user_data)
{
  g_assert(user_data);

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  handle_contact_edit_button_click(handle->contact_edit_button, handle);
}

static void
handle_contact_name_entry_changed(GtkEditable *editable,
                                  gpointer user_data)
{
  g_assert((editable) && (user_data));

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  const struct GNUNET_CHAT_Contact *contact = (const struct GNUNET_CHAT_Contact*) (
    g_object_get_qdata(
      G_OBJECT(editable),
      handle->app->quarks.data
    )
  );

  const char *name = NULL;

  if (contact)
    name = GNUNET_CHAT_contact_get_name(contact);
  else
    name = GNUNET_CHAT_get_name(handle->app->chat.messenger.handle);

  if (!name)
    return;

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->contact_edit_button),
    0 != g_strcmp0(name, gtk_editable_get_text(editable))
  );
}

static void
_contact_info_switch_stack_to(UI_CONTACT_INFO_Handle *handle,
                              const char *page_name)
{
  g_assert((handle) && (page_name));

  gtk_widget_set_visible(GTK_WIDGET(handle->back_button), TRUE);

  gtk_stack_set_visible_child_name(
    handle->contact_info_stack,
    page_name
  );
}

static void
handle_reveal_identity_button_click(UNUSED GtkButton *button,
                                    gpointer user_data)
{
  g_assert(user_data);

  struct UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  _contact_info_switch_stack_to(handle, "identity_page");
}

static void
handle_list_attributes_button_click(UNUSED GtkButton *button,
                                    gpointer user_data)
{
  g_assert(user_data);

  struct UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  _contact_info_switch_stack_to(handle, "attributes_page");
}

static void
handle_share_attributes_button_click(UNUSED GtkButton *button,
                                     gpointer user_data)
{
  g_assert(user_data);

  struct UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  _contact_info_switch_stack_to(handle, "sharing_page");
}

static void
handle_list_tags_button_click(UNUSED GtkButton *button,
                              gpointer user_data)
{
  g_assert(user_data);

  struct UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  _contact_info_switch_stack_to(handle, "tags_page");
}

static void
handle_block_button_click(UNUSED GtkButton *button,
                          gpointer user_data)
{
  g_assert(user_data);

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  if (!(handle->contact))
    return;

  application_chat_lock(handle->app);
  GNUNET_CHAT_contact_set_blocked(handle->contact, GNUNET_YES);
  application_chat_unlock(handle->app);

  gtk_stack_set_visible_child_name(
    handle->block_stack,
    "unblock_page"
  );
}

static void
handle_unblock_button_click(UNUSED GtkButton *button,
                            gpointer user_data)
{
  g_assert(user_data);

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  if (!(handle->contact))
    return;

  application_chat_lock(handle->app);
  GNUNET_CHAT_contact_set_blocked(handle->contact, GNUNET_NO);
  application_chat_unlock(handle->app);

  gtk_stack_set_visible_child_name(
    handle->block_stack,
    "block_page"
  );
}

static void*
_open_direct_chat(MESSENGER_Application *app,
                  struct GNUNET_CHAT_Contact *contact)
{
  g_assert((app) && (contact));

  application_chat_lock(app);

  struct GNUNET_CHAT_Context *context = GNUNET_CHAT_contact_get_context(
    contact
  );

  if (!context)
    return GNUNET_NO;

  void *user_pointer = NULL;;
  enum GNUNET_GenericReturnValue status = GNUNET_CHAT_context_get_status(
    context
  );

  if (GNUNET_SYSERR != status)
    user_pointer = GNUNET_CHAT_context_get_user_pointer(
      context
    );
  else
    GNUNET_CHAT_context_request(context);

  application_chat_unlock(app);

  return user_pointer;
}

static void
handle_open_chat_button_click(UNUSED GtkButton *button,
                              gpointer user_data)
{
  g_assert(user_data);

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  if (!(handle->contact))
    return;

  UI_CHAT_ENTRY_Handle *entry = _open_direct_chat(
    handle->app, handle->contact
  );

  if ((!entry) || (!(entry->entry_box)))
    goto close_dialog;

  GtkListBoxRow *row = GTK_LIST_BOX_ROW(
    gtk_widget_get_parent(entry->entry_box)
  );

  if (!row)
    goto close_dialog;

  gtk_list_box_select_row(handle->app->ui.messenger.chats_listbox, row);
  gtk_list_box_invalidate_filter(handle->app->ui.messenger.chats_listbox);

  gtk_widget_activate(GTK_WIDGET(row));

close_dialog:
  ui_contact_info_dialog_close(handle);
}

static void
handle_copy_id_button_click(UNUSED GtkButton *button,
                            gpointer user_data)
{
  g_assert(user_data);

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  const char *id_text = ui_entry_get_text(handle->id_entry);

  GdkDisplay *display = gdk_display_get_default();
  GdkClipboard *clipboard = gdk_display_get_clipboard(display);

  if ((clipboard) && (strlen(id_text) > 0))
    gdk_clipboard_set_text(clipboard, id_text);
}

static void
handle_back_button_click(GtkButton *button,
                         gpointer user_data)
{
  g_assert(user_data);

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  gtk_widget_set_visible(GTK_WIDGET(button), FALSE);

  gtk_stack_set_visible_child_name(
    handle->contact_info_stack,
    "details_page"
  );
}

static void
handle_dialog_close(UNUSED AdwDialog *dialog,
                    gpointer user_data)
{
  g_assert(user_data);

  ui_contact_info_dialog_cleanup((UI_CONTACT_INFO_Handle*) user_data);
}

static void
handle_id_drawing_area_draw(GtkDrawingArea* drawing_area,
                            cairo_t* cairo,
                            int width,
                            int height,
                            gpointer user_data)
{
  g_assert((drawing_area) && (cairo) && (user_data));

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  GtkStyleContext* context = gtk_widget_get_style_context(GTK_WIDGET(drawing_area));

  if (!context)
    return;

  gtk_render_background(context, cairo, 0, 0, width, height);

  if ((!(handle->qr)) || (handle->qr->width <= 0))
    return;

  const guint m = 3;
  const guint w = handle->qr->width;
  const guint w2 = w + m * 2;

  guchar *pixels = (guchar*) g_malloc(sizeof(guchar) * w2 * w2 * 3);

  guint x, y, z;
  for (y = 0; y < w2; y++)
    for (x = 0; x < w2; x++)
    {
      guchar value;

      if ((x >= m) && (y >= m) && (x - m < w) && (y - m < w))
	      value  = ((handle->qr->data[(y - m) * w + x - m]) & 1);
      else
	      value = 0;

      for (z = 0; z < 3; z++)
	      pixels[(y * w2 + x) * 3 + z] = value? 0x00 : 0xff;
    }

  GdkPixbuf *image = gdk_pixbuf_new_from_data(
    pixels,
    GDK_COLORSPACE_RGB,
    FALSE,
    8,
    w2,
    w2,
    w2 * 3,
    NULL,
    NULL
  );

  if (!image)
    return;

  int dwidth = gdk_pixbuf_get_width(image);
  int dheight = gdk_pixbuf_get_height(image);

  double ratio_width = 1.0 * width / dwidth;
  double ratio_height = 1.0 * height / dheight;

  const double ratio = ratio_width < ratio_height? ratio_width : ratio_height;

  dwidth = (int) (dwidth * ratio);
  dheight = (int) (dheight * ratio);

  double dx = (width - dwidth) * 0.5;
  double dy = (height - dheight) * 0.5;

  const int interp_type = (ratio >= 1.0?
    GDK_INTERP_NEAREST :
    GDK_INTERP_BILINEAR
  );

  GdkPixbuf* scaled = gdk_pixbuf_scale_simple(
    image,
    dwidth,
    dheight,
    interp_type
  );

  GdkTexture *texture = gdk_texture_new_for_pixbuf(scaled);

  gtk_render_icon(context, cairo, texture, dx, dy);

  cairo_fill(cairo);

  g_object_unref(texture);
  g_object_unref(scaled);
  g_object_unref(image);

  g_free(pixels);
}

static void
_update_list_store_attribute(GListStore *list_store,
                             const char *name,
                             const char *value,
                             gboolean shared)
{
  g_assert((list_store) && (name) && (value));

  const guint n_items = g_list_model_get_n_items(
    G_LIST_MODEL(list_store)
  );

  for (guint i = 0; i < n_items; i++)
  {
    MsgAttribute *attribute = MSG_ATTRIBUTE(
      g_list_model_get_item(G_LIST_MODEL(list_store), i)
    );

    if (0 == strcmp(msg_attribute_get_name(attribute), name))
    {
      msg_attribute_set_value(attribute, value);
      msg_attribute_set_shared(attribute, shared);
      return;
    }
  }

  g_list_store_append(
    list_store,
    msg_attribute_new(name, value, shared)
  );
}

static enum GNUNET_GenericReturnValue
cb_contact_info_attributes(void *cls,
                           struct GNUNET_CHAT_Handle *chat,
                           const char *name,
                           const char *value)
{
  g_assert((cls) && (chat) && (name) && (value));

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) cls;

  application_ui_lock(handle->app);

  _update_list_store_attribute(
    handle->attributes_list,
    name,
    value,
    false
  );

  application_ui_unlock(handle->app);
  return GNUNET_YES;
}

static enum GNUNET_GenericReturnValue
cb_contact_info_contact_attributes(void *cls,
                                   struct GNUNET_CHAT_Contact *contact,
                                   const char *name,
                                   const char *value)
{
  g_assert((cls) && (contact) && (name) && (value));

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) cls;

  application_ui_lock(handle->app);

  _update_list_store_attribute(
    handle->attributes_list,
    name,
    value,
    true
  );

  application_ui_unlock(handle->app);
  return GNUNET_YES;
}

static enum GNUNET_GenericReturnValue
cb_contact_info_unshared_attributes(void *cls,
                                    struct GNUNET_CHAT_Handle *chat,
                                    const char *name,
                                    const char *value)
{
  g_assert((cls) && (chat) && (name) && (value));

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) cls;

  application_ui_lock(handle->app);

  _update_list_store_attribute(
    handle->sharing_list,
    name,
    value,
    false
  );

  application_ui_unlock(handle->app);
  return GNUNET_YES;
}

static enum GNUNET_GenericReturnValue
cb_contact_info_shared_attributes(void *cls,
                                  struct GNUNET_CHAT_Contact *contact,
                                  const char *name,
                                  const char *value)
{
  g_assert((cls) && (contact) && (name) && (value));

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) cls;

  handle->active_chat_thread = TRUE;
  application_ui_lock(handle->app);

  _update_list_store_attribute(
    handle->sharing_list,
    name,
    value,
    true
  );

  application_ui_unlock(handle->app);
  handle->active_chat_thread = FALSE;
  return GNUNET_YES;
}

static enum GNUNET_GenericReturnValue
cb_contact_info_contact_tags(void *cls,
                             struct GNUNET_CHAT_Contact *contact,
                             const char *tag)
{
  g_assert((cls) && (contact) && (tag));

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) cls;

  if (G_MAXUINT == gtk_string_list_find(handle->tags_list, tag))
    gtk_string_list_append(handle->tags_list, tag);

  return GNUNET_YES;
}

static void
handle_attribute_entry_changed(GtkEditable *editable,
                               gpointer user_data)
{
  g_assert((editable) && (user_data));

  GtkWidget *target = GTK_WIDGET(user_data);

  const gchar *text = gtk_editable_get_text(editable);

  gtk_widget_set_sensitive(target, (text) && (strlen(text)));
}

static void
handle_add_attribute_button_click(UNUSED GtkButton *button,
                                  gpointer user_data)
{
  g_assert(user_data);

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  struct GNUNET_CHAT_Handle *chat = handle->app->chat.messenger.handle;

  if (!chat)
    return;

  const char *name = gtk_editable_get_text(GTK_EDITABLE(handle->attribute_name_entry));
  const char *value = gtk_editable_get_text(GTK_EDITABLE(handle->attribute_value_entry));

  if ((name) && (value))
  {
    application_chat_lock(handle->app);
    GNUNET_CHAT_set_attribute(chat, name, value);
    application_chat_unlock(handle->app);

    _update_list_store_attribute(handle->attributes_list, name, value, FALSE);
  }

  gtk_editable_set_text(GTK_EDITABLE(handle->attribute_name_entry), "");
  gtk_editable_set_text(GTK_EDITABLE(handle->attribute_value_entry), "");
}

static void
handle_attribute_entry_activate(UNUSED GtkEntry *entry,
                                gpointer user_data)
{
  g_assert(user_data);

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  handle_add_attribute_button_click(handle->add_attribute_button, handle);
}

static void
handle_tags_selection_changed(GtkSelectionModel *model,
                              guint position,
                              guint n_items,
                              gpointer user_data)
{
  g_assert((model) && (user_data));

  GtkSingleSelection *selection = GTK_SINGLE_SELECTION(model);
  GtkWidget *widget = GTK_WIDGET(user_data);

  const gboolean selected = (
    GTK_INVALID_LIST_POSITION != gtk_single_selection_get_selected(selection)
  );

  gtk_widget_set_sensitive(widget, selected);
}

static void
handle_tag_entry_changed(GtkEditable *editable,
                         gpointer user_data)
{
  g_assert((editable) && (user_data));

  GtkEntry *entry = GTK_ENTRY(editable);
  GtkWidget *target = GTK_WIDGET(user_data);

  const gchar *text = gtk_editable_get_text(GTK_EDITABLE(entry));

  gtk_widget_set_sensitive(target, (text) && (strlen(text)));
}

static void
handle_add_tag_button_click(UNUSED GtkButton *button,
                            gpointer user_data)
{
  g_assert(user_data);

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  struct GNUNET_CHAT_Handle *chat = handle->app->chat.messenger.handle;

  if (!chat)
    return;

  const gchar *tag = gtk_editable_get_text(
    GTK_EDITABLE(handle->tag_name_entry)
  );

  if ((tag) && (G_MAXUINT == gtk_string_list_find(handle->tags_list, tag)))
  {
    application_chat_lock(handle->app);
    GNUNET_CHAT_contact_tag(handle->contact, tag);
    application_chat_unlock(handle->app);

    gtk_string_list_append(handle->tags_list, tag);
  }

  gtk_editable_set_text(GTK_EDITABLE(handle->tag_name_entry), "");
}

static void
handle_remove_tag_button_click(UNUSED GtkButton *button,
                               gpointer user_data)
{
  g_assert(user_data);

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  guint selected = gtk_single_selection_get_selected(handle->tags_selection);

  if (GTK_INVALID_LIST_POSITION == selected)
    return;

  struct GNUNET_CHAT_Handle *chat = handle->app->chat.messenger.handle;

  if (!chat)
    return;

  const char *tag = gtk_string_list_get_string(handle->tags_list, selected);

  if (tag)
  {
    application_chat_lock(handle->app);
    GNUNET_CHAT_contact_untag(handle->contact, tag);
    application_chat_unlock(handle->app);

    gtk_string_list_remove(handle->tags_list, selected);
  }
}

static void
handle_tag_entry_activate(UNUSED GtkEntry *entry,
                          gpointer user_data)
{
  g_assert(user_data);

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  handle_add_tag_button_click(handle->add_tag_button, handle);
}

static void
setup_name_column_view(UNUSED GtkSignalListItemFactory *factory,
                       GObject *object,
                       UNUSED gpointer user_data)
{
  g_assert(object);

  GtkListItem *item = GTK_LIST_ITEM(object);

  GtkWidget *label = gtk_label_new(NULL);
  gtk_list_item_set_child(item, label);
}

static void
bind_name_column_view(UNUSED GtkSignalListItemFactory *factory,
                      GtkListItem *item,
                      UNUSED gpointer user_data)
{
  g_assert(item);

  GtkLabel *label = GTK_LABEL(gtk_list_item_get_child(item));

  MsgAttribute *attribute = MSG_ATTRIBUTE(gtk_list_item_get_item(item));

  g_object_bind_property(
    attribute, "name",
    label, "label",
    G_BINDING_SYNC_CREATE
  );
}

static void
handle_value_column_entry_activate(GtkEntry *entry,
                                   gpointer user_data)
{
  g_assert((entry) && (user_data));

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  struct GNUNET_CHAT_Handle *chat = handle->app->chat.messenger.handle;

  if (!chat)
    return;

  GtkListItem *item = GTK_LIST_ITEM(g_object_get_qdata(
    G_OBJECT(entry),
    handle->app->quarks.data
  ));

  if (!item)
    return;

  MsgAttribute *attribute = MSG_ATTRIBUTE(gtk_list_item_get_item(item));
  const char *attribute_name = msg_attribute_get_name(attribute);

  const char *text = gtk_editable_get_text(GTK_EDITABLE(entry));

  if ((text) && (strlen(text)))
  {
    application_chat_lock(handle->app);
    GNUNET_CHAT_set_attribute(chat, attribute_name, text);
    application_chat_unlock(handle->app);

    msg_attribute_set_value(attribute, text);
  }
  else
  {
    application_chat_lock(handle->app);
    GNUNET_CHAT_delete_attribute(chat, attribute_name);
    application_chat_unlock(handle->app);

    guint index;
    if (g_list_store_find(handle->attributes_list, attribute, &index))
      g_list_store_remove(handle->attributes_list, index);
  }
}

static void
setup_value_column_view(UNUSED GtkSignalListItemFactory *factory,
                        GObject *object,
                        UNUSED gpointer user_data)
{
  g_assert(object);

  GtkListItem *item = GTK_LIST_ITEM(object);

  GtkEntryBuffer *buffer = gtk_entry_buffer_new(NULL, -1);
  GtkWidget *entry = gtk_entry_new_with_buffer(buffer);
  gtk_list_item_set_child(item, entry);
}

static void
bind_value_column_view(UNUSED GtkSignalListItemFactory *factory,
                       GtkListItem *item,
                       gpointer user_data)
{
  g_assert((item) && (user_data));

  GtkEntry *entry = GTK_ENTRY(gtk_list_item_get_child(item));
  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  MsgAttribute *attribute = MSG_ATTRIBUTE(gtk_list_item_get_item(item));

  gtk_editable_set_editable(
    GTK_EDITABLE(entry),
    !msg_attribute_is_shared(attribute)
  );

  if (!msg_attribute_is_shared(attribute))
  {
    g_object_set_qdata(
      G_OBJECT(entry),
      handle->app->quarks.data,
      item
    );

    g_signal_connect(
      entry,
      "activate",
      G_CALLBACK(handle_value_column_entry_activate),
      handle
    );
  }

  GtkEntryBuffer *buffer = gtk_entry_get_buffer(entry);

  g_object_bind_property(
    attribute, "value",
    buffer, "text",
    G_BINDING_SYNC_CREATE
  );
}

static void
handle_shared_column_switch_state_set(GtkSwitch *switch_widget,
                                      gboolean state,
                                      gpointer user_data)
{
  g_assert((switch_widget) && (user_data));

  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  struct GNUNET_CHAT_Handle *chat = handle->app->chat.messenger.handle;

  if (!chat)
    return;

  GtkListItem *item = GTK_LIST_ITEM(g_object_get_qdata(
    G_OBJECT(switch_widget),
    handle->app->quarks.data
  ));

  if (!item)
    return;

  MsgAttribute *attribute = MSG_ATTRIBUTE(gtk_list_item_get_item(item));
  const char *attribute_name = msg_attribute_get_name(attribute);

  if (!(handle->active_chat_thread))
    application_chat_lock(handle->app);

  if (state)
    GNUNET_CHAT_share_attribute_with(chat, handle->contact, attribute_name);
  else
    GNUNET_CHAT_unshare_attribute_from(chat, handle->contact, attribute_name);

  if (!(handle->active_chat_thread))
    application_chat_unlock(handle->app);

  msg_attribute_set_shared(attribute, state);
}

static void
setup_shared_column_view(UNUSED GtkSignalListItemFactory *factory,
                         GObject *object,
                         UNUSED gpointer user_data)
{
  g_assert(object);

  GtkListItem *item = GTK_LIST_ITEM(object);

  GtkWidget *switch_widget = gtk_switch_new();
  gtk_list_item_set_child(item, switch_widget);
}

static void
bind_shared_column_view(UNUSED GtkSignalListItemFactory *factory,
                        GtkListItem *item,
                        gpointer user_data)
{
  g_assert((item) && (user_data));

  GtkSwitch *switch_widget = GTK_SWITCH(gtk_list_item_get_child(item));
  UI_CONTACT_INFO_Handle *handle = (UI_CONTACT_INFO_Handle*) user_data;

  MsgAttribute *attribute = MSG_ATTRIBUTE(gtk_list_item_get_item(item));

  g_object_set_qdata(
    G_OBJECT(switch_widget),
    handle->app->quarks.data,
    item
  );

  g_object_bind_property(
    attribute, "shared",
    switch_widget, "active",
    G_BINDING_SYNC_CREATE
  );

  g_signal_connect(
    switch_widget,
    "state-set",
    G_CALLBACK(handle_shared_column_switch_state_set),
    handle
  );
}

void
ui_contact_info_dialog_init(MESSENGER_Application *app,
                            UI_CONTACT_INFO_Handle *handle)
{
  g_assert((app) && (handle));

  handle->app = app;

  handle->account = NULL;
  handle->contact = NULL;

  handle->builder = ui_builder_from_resource(
    application_get_resource_path(app, "ui/contact_info.ui")
  );

  handle->dialog = ADW_DIALOG(
    ui_builder_get_widget(handle->builder, "contact_info_dialog")
  );

  handle->contact_info_stack = GTK_STACK(
    ui_builder_get_widget(handle->builder, "contact_info_stack")
  );

  handle->contact_avatar = ADW_AVATAR(
    ui_builder_get_widget(handle->builder, "contact_avatar")
  );

  handle->contact_name_entry = GTK_ENTRY(
    ui_builder_get_widget(handle->builder, "contact_name")
  );

  handle->contact_edit_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "contact_edit_button")
  );

  handle->contact_avatar_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "contact_avatar_button")
  );

  g_signal_connect(
    handle->contact_name_entry,
    "activate",
    G_CALLBACK(handle_contact_name_entry_activate),
    handle
  );

  g_signal_connect(
    handle->contact_name_entry,
    "changed",
    G_CALLBACK(handle_contact_name_entry_changed),
    handle
  );

  g_signal_connect(
    handle->contact_edit_button,
    "clicked",
    G_CALLBACK(handle_contact_edit_button_click),
    handle
  );

  g_signal_connect(
    handle->contact_avatar_button,
    "clicked",
    G_CALLBACK(handle_contact_avatar_button_click),
    handle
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

  handle->list_attributes_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "list_attributes_button")
  );

  handle->share_attributes_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "share_attributes_button")
  );

  g_signal_connect(
    handle->list_attributes_button,
    "clicked",
    G_CALLBACK(handle_list_attributes_button_click),
    handle
  );

  g_signal_connect(
    handle->share_attributes_button,
    "clicked",
    G_CALLBACK(handle_share_attributes_button_click),
    handle
  );

  handle->list_tags_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "list_tags_button")
  );

  g_signal_connect(
    handle->list_tags_button,
    "clicked",
    G_CALLBACK(handle_list_tags_button_click),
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

  handle->open_chat_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "open_chat_button")
  );

  g_signal_connect(
    handle->open_chat_button,
    "clicked",
    G_CALLBACK(handle_open_chat_button_click),
    handle
  );

  handle->name_label = GTK_LABEL(
    ui_builder_get_widget(handle->builder, "name_label")
  );

  handle->id_drawing_area = GTK_DRAWING_AREA(
    ui_builder_get_widget(handle->builder, "id_drawing_area")
  );

  gtk_drawing_area_set_draw_func(
    handle->id_drawing_area,
    handle_id_drawing_area_draw,
    handle,
    NULL
  );

  handle->id_entry = GTK_ENTRY(
    ui_builder_get_widget(handle->builder, "id_entry")
  );

  handle->copy_id_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "copy_id_button")
  );

  g_signal_connect(
    handle->copy_id_button,
    "clicked",
    G_CALLBACK(handle_copy_id_button_click),
    handle
  );

  handle->attributes_view = GTK_COLUMN_VIEW(
    ui_builder_get_widget(handle->builder, "attributes_view")
  );

  GtkListItemFactory *factory;
  GtkColumnViewColumn *column;

  factory = gtk_signal_list_item_factory_new();
  g_signal_connect(factory, "setup", G_CALLBACK(setup_name_column_view), handle);
  g_signal_connect(factory, "bind", G_CALLBACK(bind_name_column_view), handle);

  column = gtk_column_view_column_new(
    _("Name"),
    factory
  );

  gtk_column_view_column_set_expand(column, false);
  gtk_column_view_append_column(handle->attributes_view, column);
  g_object_unref(G_OBJECT(column));

  factory = gtk_signal_list_item_factory_new();
  g_signal_connect(factory, "setup", G_CALLBACK(setup_value_column_view), handle);
  g_signal_connect(factory, "bind", G_CALLBACK(bind_value_column_view), handle);

  column = gtk_column_view_column_new(
    _("Value"),
    factory
  );

  gtk_column_view_column_set_expand(column, true);
  gtk_column_view_append_column(handle->attributes_view, column);
  g_object_unref(G_OBJECT(column));

  handle->attributes_list = G_LIST_STORE(
    ui_builder_get_object(handle->builder, "attributes_list")
  );

  handle->new_attribute_box = GTK_WIDGET(
    ui_builder_get_widget(handle->builder, "new_attribute_box")
  );

  handle->attribute_name_entry = GTK_ENTRY(
    ui_builder_get_widget(handle->builder, "attribute_name_entry")
  );

  handle->attribute_value_entry = GTK_ENTRY(
    ui_builder_get_widget(handle->builder, "attribute_value_entry")
  );

  handle->add_attribute_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "add_attribute_button")
  );

  g_signal_connect(
    handle->attribute_name_entry,
    "changed",
    G_CALLBACK(handle_attribute_entry_changed),
    handle->attribute_value_entry
  );

  g_signal_connect(
    handle->attribute_value_entry,
    "changed",
    G_CALLBACK(handle_attribute_entry_changed),
    handle->add_attribute_button
  );

  g_signal_connect(
    handle->attribute_value_entry,
    "activate",
    G_CALLBACK(handle_attribute_entry_activate),
    handle
  );

  g_signal_connect(
    handle->add_attribute_button,
    "clicked",
    G_CALLBACK(handle_add_attribute_button_click),
    handle
  );

  handle->sharing_view = GTK_COLUMN_VIEW(
    ui_builder_get_widget(handle->builder, "sharing_view")
  );

  factory = gtk_signal_list_item_factory_new();
  g_signal_connect(factory, "setup", G_CALLBACK(setup_name_column_view), handle);
  g_signal_connect(factory, "bind", G_CALLBACK(bind_name_column_view), handle);

  column = gtk_column_view_column_new(
    _("Name"),
    factory
  );

  gtk_column_view_column_set_expand(column, true);
  gtk_column_view_append_column(handle->sharing_view, column);
  g_object_unref(G_OBJECT(column));

  factory = gtk_signal_list_item_factory_new();
  g_signal_connect(factory, "setup", G_CALLBACK(setup_shared_column_view), handle);
  g_signal_connect(factory, "bind", G_CALLBACK(bind_shared_column_view), handle);

  column = gtk_column_view_column_new(
    _("Shared"),
    factory
  );

  gtk_column_view_column_set_expand(column, false);
  gtk_column_view_append_column(handle->sharing_view, column);
  g_object_unref(G_OBJECT(column));

  handle->sharing_list = G_LIST_STORE(
    ui_builder_get_object(handle->builder, "sharing_list")
  );

  handle->tags_view = GTK_LIST_VIEW(
    ui_builder_get_widget(handle->builder, "tags_view")
  );

  handle->tags_selection = GTK_SINGLE_SELECTION(
    ui_builder_get_object(handle->builder, "tags_selection")
  );

  handle->tags_list = GTK_STRING_LIST(
    ui_builder_get_object(handle->builder, "tags_list")
  );

  handle->new_tag_box = GTK_WIDGET(
    ui_builder_get_widget(handle->builder, "new_tag_box")
  );

  handle->tag_name_entry = GTK_ENTRY(
    ui_builder_get_widget(handle->builder, "tag_name_entry")
  );

  handle->add_tag_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "add_tag_button")
  );

  handle->remove_tag_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "remove_tag_button")
  );

  g_signal_connect(
    handle->tags_selection,
    "selection-changed",
    G_CALLBACK(handle_tags_selection_changed),
    handle->remove_tag_button
  );

  g_signal_connect(
    handle->tag_name_entry,
    "changed",
    G_CALLBACK(handle_tag_entry_changed),
    handle->add_tag_button
  );

  g_signal_connect(
    handle->tag_name_entry,
    "activate",
    G_CALLBACK(handle_tag_entry_activate),
    handle
  );

  g_signal_connect(
    handle->add_tag_button,
    "clicked",
    G_CALLBACK(handle_add_tag_button_click),
    handle
  );

  g_signal_connect(
    handle->remove_tag_button,
    "clicked",
    G_CALLBACK(handle_remove_tag_button_click),
    handle
  );

  handle->open_chat_stack = GTK_STACK(
    ui_builder_get_widget(handle->builder, "open_chat_stack")
  );

  handle->back_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "back_button")
  );

  g_signal_connect(
    handle->back_button,
    "clicked",
    G_CALLBACK(handle_back_button_click),
    handle
  );

  g_signal_connect(
    handle->dialog,
    "closed",
    G_CALLBACK(handle_dialog_close),
    handle
  );
}

static void
_contact_info_update(UI_CONTACT_INFO_Handle *handle,
                     struct GNUNET_CHAT_Contact *contact)
{
  g_assert(handle);

  if (handle->contact)
    contact_remove_name_avatar_from_info(handle->contact, handle->contact_avatar);
  if (contact)
    contact_add_name_avatar_to_info(contact, handle->contact_avatar);

  handle->contact = contact;
}

static void
_account_info_update(UI_CONTACT_INFO_Handle *handle,
                     struct GNUNET_CHAT_Account *account)
{
  g_assert(handle);

  if (handle->account)
    account_remove_name_avatar_from_info(handle->account, handle->contact_avatar);
  if (account)
    account_add_name_avatar_to_info(account, handle->contact_avatar);

  handle->account = account;
}

void
ui_contact_info_dialog_update(UI_CONTACT_INFO_Handle *handle,
                              struct GNUNET_CHAT_Contact *contact,
                              gboolean reveal)
{
  g_assert(handle);

  application_chat_lock(handle->app);

  if (!contact)
    contact = GNUNET_CHAT_get_own_contact(handle->app->chat.messenger.handle);

  const char *name = NULL;
  const char *key = NULL;

  if (contact)
    name = GNUNET_CHAT_contact_get_name(contact);
  else
    name = GNUNET_CHAT_get_name(handle->app->chat.messenger.handle);

  if (contact)
    _contact_info_update(handle, contact);
  else
  {
    struct GNUNET_CHAT_Account *account = GNUNET_CHAT_get_connected(
      handle->app->chat.messenger.handle
    );

    _account_info_update(handle, account);
  }

  application_chat_unlock(handle->app);

  ui_entry_set_text(handle->contact_name_entry, name);

  g_object_set_qdata(
    G_OBJECT(handle->contact_name_entry),
    handle->app->quarks.data,
    contact
  );

  const gboolean editable = (
    (!contact) ||
    (GNUNET_YES == GNUNET_CHAT_contact_is_owned(contact))
  );

  gtk_widget_set_visible(
    handle->new_attribute_box,
    editable
  );

  if (contact)
    key = GNUNET_CHAT_contact_get_key(contact);
  else
    key = GNUNET_CHAT_get_key(handle->app->chat.messenger.handle);

  if (handle->qr)
    QRcode_free(handle->qr);

  if (key)
    handle->qr = QRcode_encodeString(
      key,
      0,
      QR_ECLEVEL_L,
      QR_MODE_8,
      0
    );
  else
    handle->qr = NULL;

  ui_label_set_text(handle->name_label, name);

  if (handle->id_drawing_area)
    gtk_widget_queue_draw(GTK_WIDGET(handle->id_drawing_area));

  ui_entry_set_text(handle->id_entry, key);

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->contact_avatar_button),
    editable
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->reveal_identity_button),
    key? TRUE : FALSE
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->share_attributes_button),
    !editable
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->list_tags_button),
    !editable
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->tag_name_entry),
    !editable
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->block_button),
    !editable
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->unblock_button),
    !editable
  );

  gtk_widget_set_visible(
    GTK_WIDGET(handle->contact_avatar_button),
    editable
  );

  gtk_widget_set_visible(
    GTK_WIDGET(handle->share_attributes_button),
    !editable
  );

  gtk_widget_set_visible(
    GTK_WIDGET(handle->list_tags_button),
    !editable
  );

  gtk_widget_set_visible(
    GTK_WIDGET(handle->new_tag_box),
    !editable
  );

  gtk_stack_set_visible_child_name(
    handle->block_stack,
    GNUNET_YES == GNUNET_CHAT_contact_is_blocked(contact)?
    "unblock_page" : "block_page"
  );

  gtk_widget_set_visible(
    GTK_WIDGET(handle->block_stack),
    !editable
  );

  g_list_store_remove_all(handle->attributes_list);
  g_list_store_remove_all(handle->sharing_list);

  guint n_tags = g_list_model_get_n_items(G_LIST_MODEL(handle->tags_list));
  while (n_tags > 0)
  {
    gtk_string_list_remove(handle->tags_list, 0);
    n_tags--;
  }

  application_chat_lock(handle->app);

  if (editable)
    GNUNET_CHAT_get_attributes(
      handle->app->chat.messenger.handle,
      cb_contact_info_attributes,
      handle
    );
  else
  {
    GNUNET_CHAT_contact_get_attributes(
      contact,
      cb_contact_info_contact_attributes,
      handle
    );

    GNUNET_CHAT_get_attributes(
      handle->app->chat.messenger.handle,
      cb_contact_info_unshared_attributes,
      handle
    );

    GNUNET_CHAT_get_shared_attributes(
      handle->app->chat.messenger.handle,
      contact,
      cb_contact_info_shared_attributes,
      handle
    );

    GNUNET_CHAT_contact_iterate_tags(
      contact,
      cb_contact_info_contact_tags,
      handle
    );
  }

  struct GNUNET_CHAT_Context *context = GNUNET_CHAT_contact_get_context(
    contact
  );

  application_chat_unlock(handle->app);

  gtk_stack_set_visible_child_name(
    handle->open_chat_stack,
    editable? "open_notes_page" : "open_private_chat_page"
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->open_chat_button),
    context? TRUE : FALSE
  );

  gtk_widget_set_visible(
    GTK_WIDGET(handle->open_chat_button),
    context? TRUE : FALSE
  );

  if (reveal)
    _contact_info_switch_stack_to(handle, "identity_page");
}

void
ui_contact_info_dialog_cleanup(UI_CONTACT_INFO_Handle *handle)
{
  g_assert(handle);

  _account_info_update(handle, NULL);
  _contact_info_update(handle, NULL);

  g_object_unref(handle->builder);

  if (handle->qr)
    QRcode_free(handle->qr);

  memset(handle, 0, sizeof(*handle));
}

void
ui_contact_info_dialog_open(UI_CONTACT_INFO_Handle *handle,
                            GtkWindow *parent)
{
  g_assert(handle);

  adw_dialog_present(
    handle->dialog,
    GTK_WIDGET(parent)
  );
}

void
ui_contact_info_dialog_close(UI_CONTACT_INFO_Handle *handle)
{
  g_assert(handle);

  adw_dialog_close(handle->dialog);
}
