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
 * @file ui/picker.c
 */

#include "picker.h"

#include <emoji.h>
#include <glib-2.0/glib.h>
#include <uniname.h>

#include "../application.h"
#include "../ui.h"
#include "../util.h"

static void
handle_emoji_button_click(GtkButton *button,
			                    gpointer user_data)
{
  g_assert((button) && (user_data));

  GtkTextView *text_view = GTK_TEXT_VIEW(user_data);
  GtkTextBuffer *text_buffer = gtk_text_view_get_buffer(text_view);

  const gchar *label = gtk_button_get_label(button);

  if (label)
    gtk_text_buffer_insert_at_cursor(text_buffer, label, strlen(label));
}

static void
_add_emoji_buttons(GtkFlowBox *flow_box,
		               GtkTextView *text_view,
		               size_t characters_count,
		               const uint32_t *characters)
{
  g_assert((flow_box) && (text_view) && (characters));

  glong items_written;
  GError *error;
  gchar *utf8;

  for (size_t i = 0; i < characters_count; i++) {
    utf8 = g_ucs4_to_utf8(characters + i, 1, NULL, &items_written, &error);

    if (!utf8)
    {
      util_print_error(error);
      g_error_free(error);
      continue;
    }

    GtkButton *emoji_button = GTK_BUTTON(
      gtk_button_new_with_label(utf8)
    );

    g_free(utf8);

    gtk_button_set_has_frame(emoji_button, false);

    g_signal_connect(
      emoji_button,
      "clicked",
      G_CALLBACK(handle_emoji_button_click),
      text_view
    );

    gtk_flow_box_insert(flow_box, GTK_WIDGET(emoji_button), -1);
    gtk_widget_set_visible(GTK_WIDGET(emoji_button), true);
  }
}

static void
_filter_emoji_buttons(GtkWidget* widget,
                      gpointer user_data)
{
  g_assert((widget) && (user_data));

  GtkSearchEntry *entry = GTK_SEARCH_ENTRY(user_data);

  const gchar *filter = gtk_editable_get_text(
    GTK_EDITABLE(entry)
  );

  GtkWidget *child = gtk_flow_box_child_get_child(
    GTK_FLOW_BOX_CHILD(widget)
  );

  if (!child)
    return;

  GtkButton *emoji_button = GTK_BUTTON(child);
  child = gtk_button_get_child(emoji_button);

  if (!child)
    return;

  GtkLabel *label = GTK_LABEL(child);

  const gchar *text = gtk_label_get_text(label);

  if (!text)
    return;

  gunichar *characters;
  glong items_written;
  GError *error;

  characters = g_utf8_to_ucs4 (
    text,
    strlen(text),
    NULL,
    &items_written,
    &error
  );

  if (!characters)
  {
    util_print_error(error);
    g_error_free(error);
    return;
  }

  GString *search = g_string_new(filter);
  g_string_ascii_up(search);

  gchar buffer [UNINAME_MAX];
  if (!unicode_character_name(*characters, buffer))
    goto skip_emoji;

  gtk_widget_set_visible(
    widget,
    g_strrstr(buffer, search->str)? TRUE : FALSE
  );

skip_emoji:
  g_string_free(search, TRUE);
  g_free(characters);
}

static void
handle_emoji_search_entry_search_changed(GtkSearchEntry *entry,
                                         gpointer user_data)
{
  g_assert((entry) && (user_data));

  UI_PICKER_Handle *handle = (UI_PICKER_Handle*) user_data;

  ui_foreach_children_of_widget(
    GTK_WIDGET(handle->recent_flow_box),
    (GFunc) _filter_emoji_buttons,
    entry
  );

  ui_foreach_children_of_widget(
    GTK_WIDGET(handle->people_flow_box),
    (GFunc) _filter_emoji_buttons,
    entry
  );

  ui_foreach_children_of_widget(
    GTK_WIDGET(handle->nature_flow_box),
    (GFunc) _filter_emoji_buttons,
    entry
  );

  ui_foreach_children_of_widget(
    GTK_WIDGET(handle->food_flow_box),
    (GFunc) _filter_emoji_buttons,
    entry
  );

  ui_foreach_children_of_widget(
    GTK_WIDGET(handle->activities_flow_box),
    (GFunc) _filter_emoji_buttons,
    entry
  );

  ui_foreach_children_of_widget(
    GTK_WIDGET(handle->travel_flow_box),
    (GFunc) _filter_emoji_buttons,
    entry
  );

  ui_foreach_children_of_widget(
    GTK_WIDGET(handle->objects_flow_box),
    (GFunc) _filter_emoji_buttons,
    entry
  );

  ui_foreach_children_of_widget(
    GTK_WIDGET(handle->symbols_flow_box),
    (GFunc) _filter_emoji_buttons,
    entry
  );

  ui_foreach_children_of_widget(
    GTK_WIDGET(handle->flags_flow_box),
    (GFunc) _filter_emoji_buttons,
    entry
  );
}

static void
handle_search_button_click(GtkButton *button,
			                     gpointer user_data)
{
  g_assert(user_data);

  UI_PICKER_Handle *handle = (UI_PICKER_Handle*) user_data;

  GtkToggleButton *toggle_button = GTK_TOGGLE_BUTTON(button);
  const gchar* picked = adw_view_stack_get_visible_child_name(handle->picker_stack);

  GtkSearchBar *search_bar = NULL;

  if (0 == g_strcmp0(picked, "emoji_page"))
    search_bar = handle->emoji_search_bar;

  if (!search_bar)
    return;

  gboolean mode = gtk_search_bar_get_search_mode(search_bar);

  gtk_search_bar_set_search_mode(search_bar, !mode);
  gtk_toggle_button_set_active(toggle_button, !mode);
}

static void
handle_settings_button_click(UNUSED GtkButton *button,
			                       UNUSED gpointer user_data)
{
  // g_assert(user_data);

  // MESSENGER_Application *app = (MESSENGER_Application*) user_data;
  // TODO
}

UI_PICKER_Handle*
ui_picker_new(MESSENGER_Application *app,
              UI_CHAT_Handle *chat)
{
  g_assert((app) && (chat));

  UI_PICKER_Handle *handle = g_malloc(sizeof(UI_PICKER_Handle));

  handle->builder = ui_builder_from_resource(
    application_get_resource_path(app, "ui/picker.ui")
  );

  handle->picker_box = GTK_WIDGET(
    ui_builder_get_widget(handle->builder, "picker_box")
  );

  handle->picker_stack = ADW_VIEW_STACK(
    ui_builder_get_widget(handle->builder, "picker_stack")
  );

  handle->emoji_stack = ADW_VIEW_STACK(
    ui_builder_get_widget(handle->builder, "emoji_stack")
  );

  handle->recent_emoji_page = ADW_VIEW_STACK_PAGE(
    ui_builder_get_object(handle->builder, "recent_emoji_page")
  );

  adw_view_stack_set_visible_child_name(
    handle->emoji_stack,
    "people_page"
  );

  handle->picker_switcher_bar = ADW_VIEW_SWITCHER_BAR(
    ui_builder_get_widget(handle->builder, "picker_switcher_bar")
  );

  handle->emoji_switcher_bar = ADW_VIEW_SWITCHER_BAR(
    ui_builder_get_widget(handle->builder, "emoji_switcher_bar")
  );

  handle->recent_flow_box = GTK_FLOW_BOX(
    ui_builder_get_widget(handle->builder, "recent_flow_box")
  );

  handle->people_flow_box = GTK_FLOW_BOX(
    ui_builder_get_widget(handle->builder, "people_flow_box")
  );

  _add_emoji_buttons(
    handle->people_flow_box,
    chat->send_text_view,
    EMOJI_SMILEYS_CHARACTER_COUNT,
    emoji_smileys_characters
  );

  handle->nature_flow_box = GTK_FLOW_BOX(
    ui_builder_get_widget(handle->builder, "nature_flow_box")
  );

  _add_emoji_buttons(
    handle->nature_flow_box,
    chat->send_text_view,
    EMOJI_ANIMALS_CHARACTER_COUNT,
    emoji_animals_characters
  );

  handle->food_flow_box = GTK_FLOW_BOX(
    ui_builder_get_widget(handle->builder, "food_flow_box")
  );

  _add_emoji_buttons(
    handle->food_flow_box,
    chat->send_text_view,
    EMOJI_FOOD_CHARACTER_COUNT,
    emoji_food_characters
  );

  handle->activities_flow_box = GTK_FLOW_BOX(
    ui_builder_get_widget(handle->builder, "activities_flow_box")
  );

  _add_emoji_buttons(
    handle->activities_flow_box,
    chat->send_text_view,
    EMOJI_ACTIVITIES_CHARACTER_COUNT,
    emoji_activities_characters
  );

  handle->travel_flow_box = GTK_FLOW_BOX(
    ui_builder_get_widget(handle->builder, "travel_flow_box")
  );

  _add_emoji_buttons(
    handle->travel_flow_box,
    chat->send_text_view,
    EMOJI_TRAVEL_CHARACTER_COUNT,
    emoji_travel_characters
  );

  handle->objects_flow_box = GTK_FLOW_BOX(
    ui_builder_get_widget(handle->builder, "objects_flow_box")
  );

  _add_emoji_buttons(
    handle->objects_flow_box,
    chat->send_text_view,
    EMOJI_OBJECTS_CHARACTER_COUNT,
    emoji_objects_characters
  );

  handle->symbols_flow_box = GTK_FLOW_BOX(
    ui_builder_get_widget(handle->builder, "symbols_flow_box")
  );

  _add_emoji_buttons(
    handle->symbols_flow_box,
    chat->send_text_view,
    EMOJI_SYMBOLS_CHARACTER_COUNT,
    emoji_symbols_characters
  );

  handle->flags_flow_box = GTK_FLOW_BOX(
    ui_builder_get_widget(handle->builder, "flags_flow_box")
  );

  _add_emoji_buttons(
    handle->flags_flow_box,
    chat->send_text_view,
    EMOJI_FLAGS_CHARACTER_COUNT,
    emoji_flags_characters
  );

  handle->emoji_search_bar = GTK_SEARCH_BAR(
    ui_builder_get_widget(handle->builder, "emoji_search_bar")
  );

  handle->emoji_search_entry = GTK_SEARCH_ENTRY(
    ui_builder_get_widget(handle->builder, "emoji_search_entry")
  );

  g_signal_connect(
    handle->emoji_search_entry,
    "search-changed",
    G_CALLBACK(handle_emoji_search_entry_search_changed),
    handle
  );

  handle->search_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "search_button")
  );

  g_signal_connect(
    handle->search_button,
    "clicked",
    G_CALLBACK(handle_search_button_click),
    handle
  );

  handle->settings_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "settings_button")
  );

  g_signal_connect(
    handle->settings_button,
    "clicked",
    G_CALLBACK(handle_settings_button_click),
    app
  );

  return handle;
}

void
ui_picker_delete(UI_PICKER_Handle *handle)
{
  g_assert(handle);

  adw_view_switcher_bar_set_stack(handle->picker_switcher_bar, NULL);
  adw_view_switcher_bar_set_stack(handle->emoji_switcher_bar, NULL);

  g_object_unref(handle->builder);

  g_free(handle);
}
