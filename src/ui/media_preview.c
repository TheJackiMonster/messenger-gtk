/*
   This file is part of GNUnet.
   Copyright (C) 2024--2026 GNUnet e.V.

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
 * @file ui/media_preview.c
 */

#include "media_preview.h"

#include "../application.h"
#include "../file.h"
#include "../ui.h"

UI_MEDIA_PREVIEW_Handle*
ui_media_preview_new(MESSENGER_Application *app)
{
  g_assert(app);

  UI_MEDIA_PREVIEW_Handle* handle = g_malloc(sizeof(UI_MEDIA_PREVIEW_Handle));

  handle->file = NULL;

  handle->builder = ui_builder_from_resource(
    application_get_resource_path(app, "ui/media_preview.ui")
  );

  handle->media_box = GTK_WIDGET(
    ui_builder_get_widget(handle->builder, "media_box")
  );

  handle->preview_picture = GTK_PICTURE(
    ui_builder_get_widget(handle->builder, "preview_picture")
  );

  handle->preview_video = GTK_VIDEO(
    ui_builder_get_widget(handle->builder, "preview_video")
  );

  handle->app = app;

  return handle;
}

void
ui_media_preview_update(UI_MEDIA_PREVIEW_Handle *handle,
                        struct GNUNET_CHAT_File *file)
{
  g_assert(handle);

  if (handle->file)
    file_remove_widget_from_preview(handle->file, GTK_WIDGET(handle->preview_picture));

  if (file)
  {
    file_load_preview_image(file);
    file_add_widget_to_preview(file, GTK_WIDGET(handle->preview_picture));
  }

  handle->file = file;
}

void
ui_media_preview_delete(UI_MEDIA_PREVIEW_Handle *handle)
{
  g_assert(handle);

  ui_media_preview_update(handle, NULL);

  g_object_unref(handle->builder);

  g_free(handle);
}
