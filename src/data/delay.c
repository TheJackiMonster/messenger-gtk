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
 * @file data/delay.c
 */

#include "delay.h"

struct _MsgDelay
{
  GObject parent_instance;

  gchar *name;
  gulong duration;
};

G_DEFINE_TYPE(MsgDelay, msg_delay, G_TYPE_OBJECT)

enum
{
  PROP_0,
  PROP_NAME,
  PROP_DURATION,
  N_PROPS
};

static void
msg_delay_get_property(GObject *object,
                       guint prop_id,
                       GValue *value,
                       GParamSpec *pspec)
{
  g_assert((object) && (value) && (pspec));

  MsgDelay *self = MSG_DELAY(object);
  
  switch (prop_id)
  {
    case PROP_NAME:
      g_value_set_string(value, msg_delay_get_name(self));
      break;
    case PROP_DURATION:
      g_value_set_ulong(value, msg_delay_get_duration(self));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
  }
}

static void
msg_delay_finalize(GObject *object)
{
  g_assert(object);

  MsgDelay *self = MSG_DELAY(object);

  g_free(self->name);

  G_OBJECT_CLASS(msg_delay_parent_class)->finalize(object);
}

static void
msg_delay_class_init(MsgDelayClass *klass)
{
  static GParamSpec *props [N_PROPS];

  g_assert(klass);

  GObjectClass *oclass = G_OBJECT_CLASS(klass);

  oclass->get_property = msg_delay_get_property;
  oclass->finalize = msg_delay_finalize;

  props[PROP_NAME] = g_param_spec_string(
    "name", "Name", "Delay name", NULL, G_PARAM_READABLE
  );

  props[PROP_DURATION] = g_param_spec_string(
    "duration", "Duration", "Delay duration", NULL, G_PARAM_READABLE
  );

  g_object_class_install_properties(oclass, N_PROPS, props);
}

static void
msg_delay_init(MsgDelay *self)
{
  g_assert(self);
}

MsgDelay*
msg_delay_new(const gchar *name,
              gulong duration)
{
  g_assert(name);

  MsgDelay *self = g_object_new(TYPE_MSG_DELAY, NULL);

  self->name = g_strdup(name);
  self->duration = duration;

  return self;
}

const gchar*
msg_delay_get_name(const MsgDelay *self)
{
  g_assert(self);

  return self->name;
}

gulong
msg_delay_get_duration(const MsgDelay *self)
{
  g_assert(self);

  return self->duration;
}
