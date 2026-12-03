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
 * @file ui/new_group.c
 */

#include "new_group.h"

#include "contact_entry.h"
#include "../application.h"
#include "../ui.h"
#include "../util.h"

static void
_open_new_group(GtkEntry *entry,
                GtkListBox *listbox,
                MESSENGER_Application *app)
{
  g_assert((entry) && (listbox) && (app));

  const gchar *name = gtk_editable_get_text(GTK_EDITABLE(entry));

  application_chat_lock(app);

  struct GNUNET_CHAT_Group *group = GNUNET_CHAT_group_create(
      app->chat.messenger.handle,
      NULL
  );

  if ((name) && (strlen(name) > 0))
    GNUNET_CHAT_group_set_name(group, name);

  GList *selected = gtk_list_box_get_selected_rows(listbox);

  GList *item = selected;
  while (item)
  {
    if (item->data)
    {
      GtkListBoxRow *row = GTK_LIST_BOX_ROW(item->data);

      struct GNUNET_CHAT_Contact *contact = (struct GNUNET_CHAT_Contact*) (
	      g_object_get_qdata(G_OBJECT(row), app->quarks.data)
      );

      GNUNET_CHAT_group_invite_contact(group, contact);
    }

    item = item->next;
  }

  application_chat_unlock(app);

  if (selected)
    g_list_free(selected);
}

static void
handle_group_entry_changed(GtkEditable *editable,
                           gpointer user_data)
{
  g_assert((editable) && (user_data));

  UI_NEW_GROUP_Handle *handle = (UI_NEW_GROUP_Handle*) user_data;

  GtkEntry *entry = GTK_ENTRY(editable);

  const gchar *text = gtk_editable_get_text(GTK_EDITABLE(entry));

  adw_avatar_set_text(handle->group_avatar, text);
  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->select_contacts_button),
    strlen(text) > 0
  );
}

static void
handle_group_entry_activate(GtkEntry *entry,
                            gpointer user_data)
{
  g_assert(user_data);

  UI_NEW_GROUP_Handle *handle = (UI_NEW_GROUP_Handle*) user_data;

  const char *text = gtk_editable_get_text(GTK_EDITABLE(entry));

  if (strlen(text) <= 0)
    return;

  gtk_stack_set_visible_child_name(handle->group_stack, "contacts_page");
  gtk_widget_set_visible(GTK_WIDGET(handle->back_button), true);
}

static void
handle_back_button_click(UNUSED GtkButton *button,
                         gpointer user_data)
{
  g_assert(user_data);

  UI_NEW_GROUP_Handle *handle = (UI_NEW_GROUP_Handle*) user_data;

  gtk_stack_set_visible_child_name(handle->group_stack, "group_page");
  gtk_widget_set_visible(GTK_WIDGET(handle->back_button), false);
}

static void
handle_select_contacts_button_click(UNUSED GtkButton *button,
                                    gpointer user_data)
{
  g_assert(user_data);

  UI_NEW_GROUP_Handle *handle = (UI_NEW_GROUP_Handle*) user_data;

  gtk_stack_set_visible_child_name(handle->group_stack, "contacts_page");
  gtk_widget_set_visible(GTK_WIDGET(handle->back_button), true);
}

static void
handle_contacts_listbox_selected_changed(GtkListBox *listbox,
                                         gpointer user_data)
{
  g_assert((listbox) && (user_data));

  GtkButton *button = GTK_BUTTON(user_data);

  GList *selected = gtk_list_box_get_selected_rows(listbox);

  gtk_widget_set_sensitive(
    GTK_WIDGET(button),
    selected? true : false
  );

  if (selected)
    g_list_free(selected);
}

static void
handle_create_button_click(UNUSED GtkButton *button,
                           gpointer user_data)
{
  g_assert(user_data);

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  _open_new_group(
      app->ui.new_group.group_entry,
      app->ui.new_group.contacts_listbox,
      app
  );

  ui_new_group_dialog_close(&(app->ui.new_group));
}

static void
handle_dialog_close(UNUSED AdwDialog *dialog,
                    gpointer user_data)
{
  g_assert(user_data);

  ui_new_group_dialog_cleanup((UI_NEW_GROUP_Handle*) user_data);
}

static int
_iterate_contacts(void *cls,
                  UNUSED struct GNUNET_CHAT_Handle *handle,
                  struct GNUNET_CHAT_Contact *contact)
{
  g_assert((cls) && (contact));

  if (GNUNET_YES == GNUNET_CHAT_contact_is_owned(contact))
    return GNUNET_YES;

  MESSENGER_Application *app = (MESSENGER_Application*) cls;

  UI_CONTACT_ENTRY_Handle *entry = ui_contact_entry_new(app);
  ui_contact_entry_set_contact(entry, contact);

  gtk_list_box_prepend(
    app->ui.new_group.contacts_listbox,
    entry->entry_box
  );

  GtkWidget *row = gtk_widget_get_parent(entry->entry_box);
  g_object_set_qdata(G_OBJECT(row), app->quarks.data, contact);

  app->ui.new_group.contact_entries = g_list_append(
    app->ui.new_group.contact_entries,
    entry
  );

  return GNUNET_YES;
}

void
ui_new_group_dialog_init(MESSENGER_Application *app,
                         UI_NEW_GROUP_Handle *handle)
{
  g_assert((app) && (handle));

  handle->contact_entries = NULL;

  handle->builder = ui_builder_from_resource(
    application_get_resource_path(app, "ui/new_group.ui")
  );

  handle->dialog = ADW_DIALOG(
    ui_builder_get_widget(handle->builder, "new_group_dialog")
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

  handle->group_stack = GTK_STACK(
    ui_builder_get_widget(handle->builder, "group_stack")
  );

  handle->group_avatar = ADW_AVATAR(
    ui_builder_get_widget(handle->builder, "group_avatar")
  );

  handle->group_entry = GTK_ENTRY(
    ui_builder_get_widget(handle->builder, "group_entry")
  );

  handle->group_avatar_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "group_avatar_button")
  );

  g_signal_connect(
    handle->group_entry,
    "changed",
    G_CALLBACK(handle_group_entry_changed),
    handle
  );

  g_signal_connect(
    handle->group_entry,
    "activate",
    G_CALLBACK(handle_group_entry_activate),
    handle
  );

  handle->select_contacts_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "select_contacts_button")
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->select_contacts_button),
    false
  );

  g_signal_connect(
    handle->select_contacts_button,
    "clicked",
    G_CALLBACK(handle_select_contacts_button_click),
    handle
  );

  handle->contact_search_entry = GTK_SEARCH_ENTRY(
    ui_builder_get_widget(handle->builder, "contact_search_entry")
  );

  handle->contacts_listbox = GTK_LIST_BOX(
    ui_builder_get_widget(handle->builder, "contacts_listbox")
  );

  handle->create_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "create_button")
  );

  gtk_widget_set_sensitive(
    GTK_WIDGET(handle->create_button),
    false
  );

  g_signal_connect(
    handle->contacts_listbox,
    "selected-rows-changed",
    G_CALLBACK(handle_contacts_listbox_selected_changed),
    handle->create_button
  );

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
    handle
  );

  GNUNET_CHAT_iterate_contacts(
    app->chat.messenger.handle,
    _iterate_contacts,
    app
  );
}

void
ui_new_group_dialog_cleanup(UI_NEW_GROUP_Handle *handle)
{
  g_assert(handle);

  g_object_unref(handle->builder);

  for (GList *list = handle->contact_entries; list; list = list->next)
    ui_contact_entry_delete((UI_CONTACT_ENTRY_Handle*) list->data);

  if (handle->contact_entries)
    g_list_free(handle->contact_entries);

  memset(handle, 0, sizeof(*handle));
}

void
ui_new_group_dialog_open(UI_NEW_GROUP_Handle *handle,
                         GtkWindow *parent)
{
  g_assert(handle);

  adw_dialog_present(handle->dialog, GTK_WIDGET(parent));
}

void
ui_new_group_dialog_close(UI_NEW_GROUP_Handle *handle)
{
  g_assert(handle);

  adw_dialog_close(handle->dialog);
}
