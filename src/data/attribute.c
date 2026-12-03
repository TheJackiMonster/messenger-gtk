/*
   This file is part of GNUnet.
   Copyright (C) 2025--2026 GNUnet e.V.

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
 * @file data/attribute.c
 */

#include "attribute.h"

#include <glib-2.0/glib-object.h>

struct _MsgAttribute
{
  GObject parent_instance;

  char *name;
  char *value;
  gboolean shared;
};

G_DEFINE_TYPE(MsgAttribute, msg_attribute, G_TYPE_OBJECT)

enum
{
  PROP_0,
  PROP_NAME,
  PROP_VALUE,
  PROP_SHARED,
  N_PROPS
};

static GParamSpec *props [N_PROPS];

static void
msg_attribute_get_property(GObject *object,
                           guint prop_id,
                           GValue *value,
                           GParamSpec *pspec)
{
  g_assert((object) && (value) && (pspec));

  MsgAttribute *self = MSG_ATTRIBUTE(object);

  switch (prop_id)
  {
    case PROP_NAME:
      g_value_set_string(value, msg_attribute_get_name(self));
      break;
    case PROP_VALUE:
      g_value_set_string(value, msg_attribute_get_value(self));
      break;
    case PROP_SHARED:
      g_value_set_boolean(value, msg_attribute_is_shared(self));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
  }
}

static void
msg_attribute_set_property(GObject *object,
                           guint prop_id,
                           const GValue *value,
                           GParamSpec *pspec)
{
  g_assert((object) && (value) && (pspec));

  MsgAttribute *self = MSG_ATTRIBUTE(object);

  switch (prop_id)
  {
    case PROP_VALUE:
      msg_attribute_set_value(self, g_value_get_string(value));
      break;
    case PROP_SHARED:
      msg_attribute_set_shared(self, g_value_get_boolean(value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
  }
}

static void
msg_attribute_finalize(GObject *object)
{
  g_assert(object);

  MsgAttribute *self = MSG_ATTRIBUTE(object);

  g_free(self->name);

  G_OBJECT_CLASS(msg_attribute_parent_class)->finalize(object);
}

static void
msg_attribute_class_init(MsgAttributeClass *klass)
{
  g_assert(klass);

  GObjectClass *oclass = G_OBJECT_CLASS(klass);

  oclass->get_property = msg_attribute_get_property;
  oclass->set_property = msg_attribute_set_property;
  oclass->finalize = msg_attribute_finalize;

  props[PROP_NAME] = g_param_spec_string(
    "name", "Name", "Attribute name", NULL, G_PARAM_READABLE
  );

  props[PROP_VALUE] = g_param_spec_string(
    "value", "Value", "Attribute value", NULL, G_PARAM_READWRITE
  );

  props[PROP_SHARED] = g_param_spec_boolean(
    "shared", "Shared", "Attribute shared status", FALSE, G_PARAM_READWRITE
  );

  g_object_class_install_properties(oclass, N_PROPS, props);
}

static void
msg_attribute_init(MsgAttribute *self)
{
  g_assert(self);
}

MsgAttribute*
msg_attribute_new(const char *name,
                  const char *value,
                  gboolean shared)
{
  g_assert((name) && (value));

  MsgAttribute *self = g_object_new(TYPE_MSG_ATTRIBUTE, NULL);

  self->name = g_strdup(name);
  self->value = g_strdup(value);
  self->shared = shared;

  return self;
}

const char*
msg_attribute_get_name(const MsgAttribute *self)
{
  g_assert(self);

  return self->name;
}

const char*
msg_attribute_get_value(const MsgAttribute *self)
{
  g_assert(self);

  return self->value;
}

void
msg_attribute_set_value(MsgAttribute *self,
                        const char *value)
{
  g_assert((self) && (value));

  g_free(self->value);
  self->value = g_strdup(value);

  g_object_notify_by_pspec(
    G_OBJECT(self),
    props[PROP_VALUE]
  );
}

gboolean
msg_attribute_is_shared(const MsgAttribute *self)
{
  g_assert(self);

  return self->shared;
}

void
msg_attribute_set_shared(MsgAttribute *self,
                         gboolean shared)
{
  g_assert(self);

  self->shared = shared;

  g_object_notify_by_pspec(
    G_OBJECT(self),
    props[PROP_SHARED]
  );
}
