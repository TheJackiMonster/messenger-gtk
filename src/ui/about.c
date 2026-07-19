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
 * @file about.c
 */

#include "about.h"

#include "../application.h"
#include "../ui.h"
#include "../util.h"

static void
handle_dialog_close(UNUSED AdwDialog *dialog,
                    gpointer user_data)
{
  g_assert(user_data);

  ui_about_dialog_cleanup((UI_ABOUT_Handle*) user_data);
}

void
ui_about_dialog_init(MESSENGER_Application *app,
                     UI_ABOUT_Handle *handle)
{
  g_assert((app) && (handle));

  handle->builder = ui_builder_from_resource(
    application_get_resource_path(app, "ui/about.ui")
  );

  handle->dialog = ADW_ABOUT_DIALOG(
    ui_builder_get_widget(handle->builder, "about_dialog")
  );

  adw_about_dialog_set_application_name(
    handle->dialog,
    MESSENGER_APPLICATION_APPNAME
  );

  adw_about_dialog_set_version(
    handle->dialog,
    MESSENGER_APPLICATION_VERSION
  );

  adw_about_dialog_set_application_icon(
    handle->dialog,
    MESSENGER_APPLICATION_ID
  );

  adw_about_dialog_set_translator_credits(
    handle->dialog,
    _(adw_about_dialog_get_translator_credits(handle->dialog))
  );

  g_signal_connect(
    handle->dialog,
    "closed",
    G_CALLBACK(handle_dialog_close),
    handle
  );
}

void
ui_about_dialog_cleanup(UI_ABOUT_Handle *handle)
{
  g_assert(handle);

  g_object_unref(handle->builder);

  memset(handle, 0, sizeof(*handle));
}

void
ui_about_dialog_open(UI_ABOUT_Handle *handle,
                     GtkWindow *parent)
{
  g_assert(handle);

  adw_dialog_present(ADW_DIALOG(handle->dialog), GTK_WIDGET(parent));
}

void
ui_about_dialog_close(UI_ABOUT_Handle *handle)
{
  g_assert(handle);

  adw_dialog_close(ADW_DIALOG(handle->dialog));
}
