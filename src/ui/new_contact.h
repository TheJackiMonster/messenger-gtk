/*
   This file is part of GNUnet.
   Copyright (C) 2021--2025 GNUnet e.V.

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
 * @file ui/new_contact.h
 */

#ifndef UI_NEW_CONTACT_H_
#define UI_NEW_CONTACT_H_

#include "messenger.h"

#include <cairo/cairo.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <gstreamer-1.0/gst/gst.h>
#include <pthread.h>

typedef struct UI_NEW_CONTACT_Handle
{
  guint camera_count;

  GstElement *pipeline;
  GstElement *source;
  GstElement *scanner;
  GstElement *sink;

  GtkBuilder *builder;
  AdwDialog *dialog;

  GtkRevealer *camera_revealer;
  GtkDropDown *camera_dropdown;
  GListStore *camera_list_store;

  GtkStack *preview_stack;

  GtkPicture *camera_picture;
  GtkLabel *id_label;

  GtkButton *accept_button;

  pthread_t video_tid;
} UI_NEW_CONTACT_Handle;

/**
 * Initializes a handle for the new contact dialog
 * of a given messenger application.
 *
 * @param app Messenger application
 * @param handle New contact dialog handle
 */
void
ui_new_contact_dialog_init(MESSENGER_Application *app,
                           UI_NEW_CONTACT_Handle *handle);

/**
 * Cleans up the allocated resources and resets the
 * state of a given new contact dialog handle.
 *
 * @param handle New contact dialog handle
 */
void
ui_new_contact_dialog_cleanup(UI_NEW_CONTACT_Handle *handle);

void
ui_new_contact_dialog_open(UI_NEW_CONTACT_Handle *handle,
                           GtkWindow *parent);

void
ui_new_contact_dialog_close(UI_NEW_CONTACT_Handle *handle);

#endif /* UI_NEW_CONTACT_H_ */
