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
 * @file ui.h
 */

#ifndef UI_H_
#define UI_H_

#include <gtk-4.0/gtk/gtk.h>
#include <libadwaita-1/adwaita.h>
#include <qrencode.h>
#include <stdint.h>

/**
 * Returns a new builder instance using the UI
 * definitions from a given resource path.
 *
 * @param resource_path Resource path
 * @return New builder
 */
GtkBuilder*
ui_builder_from_resource(const char *resource_path);

GObject*
ui_builder_get_object(GtkBuilder *builder, const char *object_id);

GtkWidget*
ui_builder_get_widget(GtkBuilder *builder, const char *object_id);

/**
 * Sets the text of a GtkLabel applying automatic utf8
 * conversion.
 *
 * @param label Label
 * @param text Non-utf8 text
 */
void
ui_label_set_text(GtkLabel *label,
                  const char *text);

/**
 * Sets the text of a GtkLabel applying automatic utf8
 * conversion and replaces supported syntax with proper
 * markup.
 *
 * @param label Label
 * @param text Non-utf8 text
 */
void
ui_label_set_markup_text(GtkLabel *label,
                         const char *text);

/**
 * Sets the text of a GtkLabel applying conversion from
 * file size to string representation.
 *
 * @param label Label
 * @param size File size
 */
void
ui_label_set_size(GtkLabel *label,
                  uint64_t size);

/**
 * Sets the text of a GtkEntry applying automatic utf8
 * conversion.
 *
 * @param entry Entry
 * @param text Non-utf8 text
 */
void
ui_entry_set_text(GtkEntry *entry,
                  const char *text);

/**
 * Returns the text from a GtkEntry applying automatic
 * inverse utf8 conversion.
 *
 * @param entry Entry
 */
char*
ui_entry_get_text(GtkEntry *entry);

/**
 * Sets the text of a AdwAvatar applying automatic utf8
 * conversion.
 *
 * @param avatar Avatar
 * @param text Non-utf8 text
 */
void
ui_avatar_set_text(AdwAvatar *avatar,
                   const char *text);

/**
 * Sets the custom texture of a AdwAvatar.
 *
 * @param avatar Avatar
 * @param texture Texture
 */
void
ui_avatar_set_texture(AdwAvatar *avatar,
                      GdkTexture *texture);

/**
 * Sets the paintable of a GtkPicture as
 * representation of a QR code.
 *
 * @param picture Picture
 * @param qr QR Code
 */
void
ui_picture_set_qr_code(GtkPicture *picture,
                       const QRcode *qr);

/**
 * Searches for a specific data set as qdata inside
 * all children from a widget.
 *
 * @param widget Widget
 * @param quark Quark
 * @param data Data
 */
gboolean
ui_find_qdata_in_children_of_widget(GtkWidget *widget,
                                    GQuark quark,
                                    const gpointer data);

/**
 * Iterates over all children from a widget to call
 * a specified clear function when data from a list is set
 * as qdata inside the child.
 *
 * @param widget Widget
 * @param clear_func Clear function
 * @param quark Quark
 * @param list List of data
 */
void
ui_clear_missing_qdata_in_children_of_widget(GtkWidget *widget,
                                             GFunc clear_func,
                                             GQuark quark,
                                             const GList *list);

/**
 * Iterates over all children from a widget to call
 * a specified function filtered by optional qdata
 * and limited by a max cap.
 *
 * @param widget Widget
 * @param func Function
 * @param user_data User data
 * @param quark Quark
 * @param filter_list List of data
 * @param max Max cap
 */
uint32_t
ui_foreach_children_of_widget_advanced(GtkWidget *widget,
                                       GFunc func,
                                       gpointer user_data,
                                       GQuark quark,
                                       const GList *filter_list,
                                       uint32_t max);

/**
 * Iterates over all children from a widget to call
 * a specified function.
 *
 * @param widget Widget
 * @param func Function
 * @param user_data User data
 */
void
ui_foreach_children_of_widget(GtkWidget *widget,
                              GFunc func,
                              gpointer user_data);

#endif /* UI_H_ */
