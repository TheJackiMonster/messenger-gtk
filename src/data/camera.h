/*
   This file is part of GNUnet.
   Copyright (C) 2025 GNUnet e.V.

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
 * @file data/camera.h
 */

#ifndef DATA_CAMERA_H_
#define DATA_CAMERA_H_

#include <glib-2.0/glib-object.h>
#include <glib-2.0/glib.h>

#define TYPE_MSG_CAMERA (msg_camera_get_type())

G_DECLARE_FINAL_TYPE(MsgCamera, msg_camera, MSG, CAMERA, GObject)

/**
 * Create a new camera object with a given name and description.
 *
 * @param name Camera name
 * @param description Camera description
 * @return Camera object
 */
MsgCamera *msg_camera_new(const gchar *name, const gchar *description);

/**
 * Return the name of a camera object.
 *
 * @param self Camera object
 * @return Camera name 
 */
const gchar *msg_camera_get_name(const MsgCamera *self);

/**
 * Return the description of a camera object.
 *
 * @param self Camera object
 * @return Camera description 
 */
const gchar *msg_camera_get_description(const MsgCamera *self);

#endif /* DATA_CAMERA_H_ */
