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
 * @file data/camera.c
 */

#include "camera.h"

struct _MessengerCamera
{
  GObject parent_instance;

  char *name;
  char *description;
};

G_DEFINE_TYPE(MessengerCamera, messenger_camera, G_TYPE_OBJECT)

enum
{
  PROP_0,
  PROP_NAME,
  PROP_DESCRIPTION,
  N_PROPS
};

static void
messenger_camera_set_property(GObject *object,
                              guint prop_id,
                              const GValue *value,
                              GParamSpec *pspec)
{
  g_assert((object) && (value) && (pspec));

  MessengerCamera *self = MESSENGER_CAMERA(object);

  switch (prop_id)
  {
    case PROP_NAME:
      g_free(self->name);
      self->name = g_value_dup_string(value);
      break;
    case PROP_DESCRIPTION:
      g_free(self->description);
      self->description = g_value_dup_string(value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
  }
}

static void
messenger_camera_get_property(GObject *object,
                              guint prop_id,
                              GValue *value,
                              GParamSpec *pspec)
{
  g_assert((object) && (value) && (pspec));

  MessengerCamera *self = MESSENGER_CAMERA(object);
  
  switch (prop_id)
  {
    case PROP_NAME:
      g_value_set_string(value, self->name);
      break;
    case PROP_DESCRIPTION:
      g_value_set_string(value, self->description);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
  }
}

static void
messenger_camera_finalize(GObject *object)
{
  g_assert(object);

  MessengerCamera *self = MESSENGER_CAMERA(object);

  g_free(self->name);
  g_free(self->description);

  G_OBJECT_CLASS(messenger_camera_parent_class)->finalize(object);
}

static void
messenger_camera_class_init(MessengerCameraClass *klass)
{
  static GParamSpec *props [N_PROPS];

  g_assert(klass);

  GObjectClass *oclass = G_OBJECT_CLASS(klass);

  oclass->set_property = messenger_camera_set_property;
  oclass->get_property = messenger_camera_get_property;
  oclass->finalize = messenger_camera_finalize;

  props[PROP_NAME] = g_param_spec_string(
    "name", "Name", "Camera name", NULL, G_PARAM_READWRITE
  );

  props[PROP_DESCRIPTION] = g_param_spec_string(
    "description", "Description", "Camera description", NULL, G_PARAM_READWRITE
  );

  g_object_class_install_properties(oclass, N_PROPS, props);
}

static void messenger_camera_init(MessengerCamera *self)
{
  g_assert(self);
}

MessengerCamera *messenger_camera_new(const char *name, const char *description)
{
  g_assert((name) && (description));

  MessengerCamera *self = g_object_new(TYPE_MESSENGER_CAMERA, NULL);

  self->name = g_strdup(name);
  self->description = g_strdup(description);

  return self;
}

const char *messenger_camera_get_name(const MessengerCamera *self)
{
  g_assert(self);

  return self->name;
}

const char *messenger_camera_get_description(const MessengerCamera *self)
{
  g_assert(self);

  return self->description;
}
