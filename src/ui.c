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
 * @file ui.c
 */

#include "ui.h"

#include <glib-2.0/glib.h>
#include <gnunet/gnunet_common.h>
#include <libadwaita-1/adwaita.h>

GtkBuilder*
ui_builder_from_resource(const char *resource_path)
{
  g_assert(resource_path);

  GtkBuilder *builder = gtk_builder_new();
  GError *error = NULL;

  if (!builder)
    return NULL;

  gtk_builder_set_translation_domain(builder, MESSENGER_APPLICATION_DOMAIN);

  if (!gtk_builder_add_from_resource(builder, resource_path, &error))
  {
    g_object_unref(builder);

    g_assert_no_error(error);
    return NULL;
  }

  return builder;
}

GObject*
ui_builder_get_object(GtkBuilder *builder, const char *object_id)
{
  g_assert((builder) && (object_id));

  GObject *object = gtk_builder_get_object(builder, object_id);

  g_assert(object);

  return object;
}

GtkWidget*
ui_builder_get_widget(GtkBuilder *builder, const char *object_id)
{
  g_assert((builder) && (object_id));

  GObject *object = ui_builder_get_object(builder, object_id);
  gboolean is_widget = GTK_IS_WIDGET(object);

  g_assert(is_widget);

  return GTK_WIDGET(object);
}

void
ui_label_set_text(GtkLabel *label, const char *text)
{
  g_assert(label);

  if (!text)
  {
    gtk_label_set_text(label, "");
    return;
  }

  gchar *_text = g_locale_to_utf8(text, -1, NULL, NULL, NULL);
  gtk_label_set_text(label, _text);
  g_free(_text);
}

void
ui_label_set_markup_text(GtkLabel *label,
                         const char *text)
{
  g_assert(label);

  if (!text)
  {
    gtk_label_set_markup(label, "");
    return;
  }

  gchar *_text = g_locale_to_utf8(text, -1, NULL, NULL, NULL);
  gchar *_escaped = g_markup_escape_text(_text, -1);

  if (_escaped)
  {
    g_free(_text);
    _text = _escaped;
  }

  GError *error = NULL;
  GRegex *regex = g_regex_new(
    "https?://(www.)?[-a-z0-9@:%._\\+~#=/&?]+",
    G_REGEX_MULTILINE | G_REGEX_OPTIMIZE,
    G_REGEX_MATCH_DEFAULT,
    &error
  );

  if (error)
  {
    fprintf (stderr, "ERROR: %s (%d)\n", error->message, error->code);
    g_error_free(error);
    goto skip_regex;
  }

  if (!regex)
    goto skip_regex;

  gchar *_replaced = g_regex_replace(
    regex,
    _text,
    -1,
    0,
    "<a href=\"\\0\">\\0</a>",
    G_REGEX_MATCH_DEFAULT,
    &error
  );

  if (error)
  {
    fprintf (stderr, "ERROR: %s\n", error->message);
    g_error_free(error);
  }

  if (_replaced)
  {
    g_free(_text);
    _text = _replaced;
  }

skip_regex:
  if (regex)
    g_regex_unref(regex);

  gtk_label_set_markup(label, _text);
  g_free(_text);
}

void
ui_label_set_size(GtkLabel *label,
                  uint64_t size)
{
  g_assert(label);

  GString* string = g_string_new(NULL);

  if (size < 100)
    g_string_printf(string, "%lu B", size);
  else
  {
    char dim = 'K';
    size = (size + 50) / 100;

    while (size >= 1000)
    {
      size = (size + 500) / 1000;
      switch (dim)
      {
        case 'K':
          dim = 'M';
          break;
        case 'M':
          dim = 'G';
          break;
        case 'G':
          dim = 'T';
          break;
        case 'T':
          dim = 'P';
          break;
        default:
          break;
      }
    }

    g_string_printf(
      string,
      "%lu.%lu %cB",
      size / 10,
      size % 10,
      dim
    );
  }

  gtk_label_set_text(label, string->str);
  g_string_free(string, TRUE);
}

void
ui_entry_set_text(GtkEntry *entry, const char *text)
{
  g_assert(entry);

  if (!text)
  {
    gtk_editable_set_text(GTK_EDITABLE(entry), "");
    return;
  }

  gchar *_text = g_locale_to_utf8(text, -1, NULL, NULL, NULL);
  gtk_editable_set_text(GTK_EDITABLE(entry), _text);
  g_free(_text);
}

char*
ui_entry_get_text(GtkEntry *entry)
{
  g_assert(entry);

  const gchar *text = gtk_editable_get_text(GTK_EDITABLE(entry));

  if (!text)
    return NULL;

  gchar *_text = g_locale_from_utf8(text, -1, NULL, NULL, NULL);
  char *result = GNUNET_strdup(_text);
  g_free(_text);

  return result;
}

void
ui_avatar_set_text(AdwAvatar *avatar, const char *text)
{
  g_assert(avatar);

  if (!text)
  {
    const gchar *state = adw_avatar_get_text(avatar);

    if ((!state) || (!g_utf8_strlen(state, 1)))
      return;

    adw_avatar_set_text(avatar, "");
    return;
  }

  gchar *_text = g_locale_to_utf8(text, -1, NULL, NULL, NULL);
  adw_avatar_set_text(avatar, _text);
  g_free(_text);
}

void
ui_avatar_set_texture(AdwAvatar *avatar,
                      GdkTexture *texture)
{
  g_assert(avatar);

  if (!texture)
    adw_avatar_set_custom_image(avatar, NULL);
  else
    adw_avatar_set_custom_image(avatar, GDK_PAINTABLE(texture));
}

void
ui_picture_set_qr_code(GtkPicture *picture,
                       const QRcode *qr)
{
  g_assert(picture);

  if ((!qr) || (qr->width <= 0))
  {
    gtk_picture_set_paintable(picture, NULL);
    return;
  }

  const guint m = 3;
  const guint w = qr->width;
  const guint w2 = w + m * 2;

  guchar *pixels = (guchar*) g_malloc(sizeof(guchar) * w2 * w2 * 3);

  guint x, y, z;
  for (y = 0; y < w2; y++)
    for (x = 0; x < w2; x++)
    {
      guchar value;

      if ((x >= m) && (y >= m) && (x - m < w) && (y - m < w))
	      value  = ((qr->data[(y - m) * w + x - m]) & 1);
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
    goto free_pixels;

  gchar* buffer = NULL;
  gsize buffer_size = 0;
  GError *error = NULL;

  if (!gdk_pixbuf_save_to_buffer(image, &buffer, &buffer_size, "png", &error, NULL))
  {
    if (error)
    {
      fprintf(stderr, "error: %d %s\n", error->code, error->message);
      g_error_free(error);
    }

    goto unref_image;
  }

  GBytes *bytes = g_bytes_new_take(buffer, buffer_size);

  if (!bytes)
  {
    g_free(buffer);
    goto unref_image;
  }

  GdkTexture *texture = gdk_texture_new_from_bytes(bytes, NULL);

  if (texture)
  {
    int width;
    int height;

    gtk_widget_get_size_request(GTK_WIDGET(picture), &width, &height);

    if ((width <= 0) || ((height > 0) && (height < width)))
      width = height;
    if ((height <= 0) || ((width > 0) && (width < height)))
      height = width;

    graphene_rect_t rect;

    rect.origin.x = 0;
    rect.origin.y = 0;
    rect.size.width = width;
    rect.size.height = height;

    GtkSnapshot* snapshot = gtk_snapshot_new();

    if (snapshot)
    {
      gtk_snapshot_append_scaled_texture(
        snapshot,
        texture,
        GSK_SCALING_FILTER_NEAREST,
        &rect
      );

      GdkPaintable *paintable = gtk_snapshot_free_to_paintable(snapshot, NULL);
      gtk_picture_set_paintable(picture, paintable);
      g_object_unref(paintable);
    }
    else
      gtk_picture_set_paintable(picture, GDK_PAINTABLE(texture));

    g_object_unref(texture);
  }
  else
    gtk_picture_set_paintable(picture, NULL);

  g_bytes_unref(bytes);

unref_image:
  g_object_unref(image);

free_pixels:
  g_free(pixels);
}

gboolean
ui_find_qdata_in_children_of_widget(GtkWidget *widget,
                                    GQuark quark,
                                    const gpointer data)
{
  g_assert((widget) && (data));

  GList list;
  list.data = data;
  list.next = NULL;

  return 0 < ui_foreach_children_of_widget_advanced(
    widget,
    NULL,
    NULL,
    quark,
    &list,
    1
  );
}

void
ui_clear_missing_qdata_in_children_of_widget(GtkWidget *widget,
                                             GFunc clear_func,
                                             GQuark quark,
                                             const GList *list)
{
  g_assert((widget) && (clear_func));

  ui_foreach_children_of_widget_advanced(
    widget,
    clear_func,
    widget,
    quark,
    list,
    0
  );
}

uint32_t
ui_foreach_children_of_widget_advanced(GtkWidget *widget,
                                       GFunc func,
                                       gpointer user_data,
                                       GQuark quark,
                                       const GList *filter_list,
                                       uint32_t max)
{
  g_assert(widget);

  const GList *filter_data;
  GtkWidget *next;
  gboolean match;
  uint32_t count;

  widget = gtk_widget_get_first_child(widget);
  count = 0;

  while (widget)
  {
    match = filter_list? false : true;
    filter_data = filter_list;

    while (filter_data)
    {
      if (filter_data->data == g_object_get_qdata(G_OBJECT(widget), quark))
      {
        match = true;
        break;
      }

      filter_data = filter_data->next;
    }

    next = gtk_widget_get_next_sibling(widget);

    if (match)
    {
      if (func)
        func(widget, user_data);

      count++;
    }

    if ((max > 0) && (count >= max))
      break;

    widget = next;
  }

  return count;
}

void
ui_foreach_children_of_widget(GtkWidget *widget,
                              GFunc func,
                              gpointer user_data)
{
  g_assert((widget) && (func));

  ui_foreach_children_of_widget_advanced(
    widget,
    func,
    user_data,
    0,
    NULL,
    0
  );
}
