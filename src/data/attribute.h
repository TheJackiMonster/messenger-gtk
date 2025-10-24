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
 * @file data/attribute.h
 */

#ifndef DATA_ATTRIBUTE_H_
#define DATA_ATTRIBUTE_H_

#include <glib-2.0/glib-object.h>
#include <glib-2.0/glib.h>

#define TYPE_MSG_ATTRIBUTE (msg_attribute_get_type())

G_DECLARE_FINAL_TYPE(MsgAttribute, msg_attribute, MSG, ATTRIBUTE, GObject)

/**
 * Create a new attribute object with a given name, value
 * and status of whether it is shared.
 *
 * @param name Attribute name
 * @param value Attribute value
 * @param shared Attribute shared status
 * @return Attribute object
 */
MsgAttribute *msg_attribute_new(const char *name,
                                const char *value,
                                gboolean shared);

/**
 * Return the name of an attribute object.
 *
 * @param self Attribute object
 * @return Attribute name 
 */
const char *msg_attribute_get_name(const MsgAttribute *self);

/**
 * Return the value of an attribute object.
 *
 * @param self Attribute object
 * @return Attribute value 
 */
const char *msg_attribute_get_value(const MsgAttribute *self);

/**
 * Sets the value of an attribute object to a given value.
 *
 * @param self Attribute object
 * @param value Attribute value
 */
void
msg_attribute_set_value(MsgAttribute *self,
                        const char *value);

/**
 * Return whether the attribute object has been shared.
 *
 * @param self Attribute object
 * @return Attribute shared status
 */
gboolean
msg_attribute_is_shared(const MsgAttribute *self);

/**
 * Sets the shared satus of an attribute object to a given
 * value.
 *
 * @param self Attribute object
 * @param shared Attribute shared status
 */
void
msg_attribute_set_shared(MsgAttribute *self,
                         gboolean shared);

#endif /* DATA_ATTRIBUTE_H_ */
