/*
   This file is part of GNUnet.
   Copyright (C) 2022--2025 GNUnet e.V.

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
 * @file ui/new_lobby.c
 */

#include "new_lobby.h"

#include "../data/delay.h"

#include "../application.h"
#include "../ui.h"

static void
handle_warning_button_click(GtkButton *button,
                            UNUSED gpointer user_data)
{
  g_assert((button) && (user_data));

  GtkRevealer *revealer = GTK_REVEALER(user_data);

  gtk_revealer_set_reveal_child(revealer, false);
}

void
handle_lobby_opened_and_uri_generated(void *cls,
                                      const struct GNUNET_CHAT_Uri *uri)
{
  g_assert(cls);

  MESSENGER_Application *app = (MESSENGER_Application*) cls;

  if (app->ui.new_lobby.qr)
    QRcode_free(app->ui.new_lobby.qr);

  if (!uri)
  {
    gtk_stack_set_visible_child_name(
      app->ui.new_lobby.lobby_stack,
      "error_page"
    );

    app->ui.new_lobby.qr = NULL;
    return;
  }

  gchar *uri_string = GNUNET_CHAT_uri_to_string(uri);

  if (!uri_string)
    return;

  app->ui.new_lobby.qr = QRcode_encodeString(
    uri_string,
    0,
    QR_ECLEVEL_L,
    QR_MODE_8,
    0
  );

  if (app->ui.new_lobby.id_drawing_area)
    gtk_widget_queue_draw(GTK_WIDGET(app->ui.new_lobby.id_drawing_area));

  gtk_stack_set_visible_child_name(app->ui.new_lobby.lobby_stack, "copy_page");
  gtk_label_set_text(app->ui.new_lobby.id_label, uri_string);

  const int id_length = strlen(uri_string);

  GNUNET_free(uri_string);

  gtk_widget_set_sensitive(
    GTK_WIDGET(app->ui.new_lobby.copy_button),
    id_length > 0? TRUE : FALSE
  );
}

static void
handle_generate_button_click(UNUSED GtkButton *button,
                             gpointer user_data)
{
  g_assert(user_data);

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  MsgDelay *expiration = gtk_drop_down_get_selected_item(
    app->ui.new_lobby.expiration_dropdown
  );

  if (!expiration)
    return;

  gulong delay = msg_delay_get_duration(expiration);

  gtk_stack_set_visible_child_name(app->ui.new_lobby.lobby_stack, "loading_page");
  gtk_widget_set_sensitive(GTK_WIDGET(app->ui.new_lobby.copy_button), FALSE);

  gtk_widget_set_visible(GTK_WIDGET(app->ui.new_lobby.generate_button), FALSE);
  gtk_widget_set_visible(GTK_WIDGET(app->ui.new_lobby.copy_button), TRUE);

  application_chat_lock(app);
  GNUNET_CHAT_lobby_open(
    app->chat.messenger.handle,
    delay,
    handle_lobby_opened_and_uri_generated,
    app
  );
  application_chat_unlock(app);
}

static void
handle_copy_button_click(UNUSED GtkButton *button,
                         gpointer user_data)
{
  g_assert(user_data);

  MESSENGER_Application *app = (MESSENGER_Application*) user_data;

  const char *id_text = gtk_label_get_text(app->ui.new_lobby.id_label);

  GdkDisplay *display = gdk_display_get_default();
  GdkClipboard *clipboard = gdk_display_get_clipboard(display);

  if ((clipboard) && (strlen(id_text) > 0))
    gdk_clipboard_set_text(clipboard, id_text);

  ui_new_lobby_dialog_close(&(app->ui.new_lobby));
}

static void
handle_dialog_close(UNUSED AdwDialog *dialog,
                    gpointer user_data)
{
  g_assert(user_data);

  ui_new_lobby_dialog_cleanup((UI_NEW_LOBBY_Handle*) user_data);
}

static void
handle_id_drawing_area_draw(GtkDrawingArea* drawing_area,
                            cairo_t* cairo,
                            int width,
                            int height,
                            gpointer user_data)
{
  g_assert((drawing_area) && (cairo) && (user_data));

  UI_NEW_LOBBY_Handle *handle = (UI_NEW_LOBBY_Handle*) user_data;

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

void
ui_new_lobby_dialog_init(MESSENGER_Application *app,
                         UI_NEW_LOBBY_Handle *handle)
{
  g_assert((app) && (handle));

  handle->builder = ui_builder_from_resource(
    application_get_resource_path(app, "ui/new_lobby.ui")
  );

  handle->dialog = ADW_DIALOG(
    ui_builder_get_widget(handle->builder, "new_lobby_dialog")
  );

  handle->warning_revealer = GTK_REVEALER(
    ui_builder_get_widget(handle->builder, "warning_revealer")
  );

  handle->warning_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "warning_button")
  );

  g_signal_connect(
    handle->warning_button,
    "clicked",
    G_CALLBACK(handle_warning_button_click),
    handle->warning_revealer
  );

  handle->lobby_stack = GTK_STACK(
    ui_builder_get_widget(handle->builder, "new_lobby_stack")
  );

  handle->expiration_dropdown = GTK_DROP_DOWN(
    ui_builder_get_widget(handle->builder, "expiration_dropdown")
  );

  gtk_drop_down_set_expression(
    handle->expiration_dropdown,
    gtk_property_expression_new(
      TYPE_MSG_DELAY,
      NULL,
      "name"
    )
  );

  handle->expiration_store = G_LIST_STORE(
    ui_builder_get_object(handle->builder, "expiration_store")
  );

  {
    g_list_store_append(handle->expiration_store, msg_delay_new(_("Off"), 0));
    g_list_store_append(handle->expiration_store, msg_delay_new(_("4 weeks"), 28*24*60*60));
    g_list_store_append(handle->expiration_store, msg_delay_new(_("1 week"), 7*24*60*60));
    g_list_store_append(handle->expiration_store, msg_delay_new(_("1 day"), 24*60*60));
    g_list_store_append(handle->expiration_store, msg_delay_new(_("8 hours"), 8*60*60));
    g_list_store_append(handle->expiration_store, msg_delay_new(_("1 hour"), 60*60));
    g_list_store_append(handle->expiration_store, msg_delay_new(_("5 minutes"), 5*60));
    g_list_store_append(handle->expiration_store, msg_delay_new(_("30 seconds"), 30));
  }

  gtk_drop_down_set_selected(handle->expiration_dropdown, 0);

  handle->id_drawing_area = GTK_DRAWING_AREA(
    ui_builder_get_widget(handle->builder, "id_drawing_area")
  );

  gtk_drawing_area_set_draw_func(
    handle->id_drawing_area,
    handle_id_drawing_area_draw,
    handle,
    NULL
  );

  handle->id_label = GTK_LABEL(
    ui_builder_get_widget(handle->builder, "id_label")
  );

  handle->generate_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "generate_button")
  );

  g_signal_connect(
    handle->generate_button,
    "clicked",
    G_CALLBACK(handle_generate_button_click),
    app
  );

  handle->copy_button = GTK_BUTTON(
    ui_builder_get_widget(handle->builder, "copy_button")
  );

  g_signal_connect(
    handle->copy_button,
    "clicked",
    G_CALLBACK(handle_copy_button_click),
    app
  );

  g_signal_connect(
    handle->dialog,
    "closed",
    G_CALLBACK(handle_dialog_close),
    handle
  );
}

void
ui_new_lobby_dialog_cleanup(UI_NEW_LOBBY_Handle *handle)
{
  g_assert(handle);

  g_object_unref(handle->builder);

  if (handle->qr)
    QRcode_free(handle->qr);

  memset(handle, 0, sizeof(*handle));
}

void
ui_new_lobby_dialog_open(UI_NEW_LOBBY_Handle *handle,
                         GtkWindow *parent)
{
  g_assert(handle);

  adw_dialog_present(
    handle->dialog,
    GTK_WIDGET(parent)
  );
}

void
ui_new_lobby_dialog_close(UI_NEW_LOBBY_Handle *handle)
{
  g_assert(handle);

  adw_dialog_close(handle->dialog);
}
