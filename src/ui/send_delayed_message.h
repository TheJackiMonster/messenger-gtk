/*
   This file is part of GNUnet.
   Copyright (C) 2026 GNUnet e.V.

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
 * @file ui/send_delayed_message.h
 */

#ifndef UI_SEND_DELAYED_MESSAGE_H_
#define UI_SEND_DELAYED_MESSAGE_H_

#include "glib.h"
#include "messenger.h"

typedef void
(*UI_SEND_DELAYED_MESSAGE_Callback) (
  MESSENGER_Application *app,
  gulong delay,
  gpointer user_data
);

typedef struct UI_SEND_DELAYED_MESSAGE_Handle
{
  gpointer user_data;

  UI_SEND_DELAYED_MESSAGE_Callback callback;

  GtkBuilder *builder;
  AdwAlertDialog *dialog;

  GListStore *delay_store;

  GtkDropDown *delay_dropdown;
} UI_SEND_DELAYED_MESSAGE_Handle;

/**
 * Initializes a handle for the send delayed message
 * dialog of a given messenger application.
 *
 * @param app Messenger application
 * @param handle Send delayed message dialog handle
 */
void
ui_send_delayed_message_dialog_init(MESSENGER_Application *app,
                                    UI_SEND_DELAYED_MESSAGE_Handle *handle);

/**
 * Links a custom list and a callback to a
 * given send delayed message dialog which will be
 * used to handle the event of sending a message delayed.
 *
 * @param handle Send delayed message dialog handle
 * @param callback Send delayed message callback
 * @param user_data User data for callback
 */
void
ui_send_delayed_message_dialog_link(UI_SEND_DELAYED_MESSAGE_Handle *handle,
                                    UI_SEND_DELAYED_MESSAGE_Callback callback,
                                    gpointer user_data);

/**
 * Cleans up the allocated resources and resets the
 * state of a given send delayed message dialog handle.
 *
 * @param handle Send delayed message dialog handle
 */
void
ui_send_delayed_message_dialog_cleanup(UI_SEND_DELAYED_MESSAGE_Handle *handle);

void
ui_send_delayed_message_dialog_open(UI_SEND_DELAYED_MESSAGE_Handle *handle,
                                    GtkWindow *parent);

void
ui_send_delayed_message_dialog_close(UI_SEND_DELAYED_MESSAGE_Handle *handle);

#endif /* UI_SEND_DELAYED_MESSAGE_H_ */
