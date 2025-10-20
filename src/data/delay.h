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
 * @file data/delay.h
 */

#ifndef DATA_DELAY_H_
#define DATA_DELAY_H_

#include <glib-2.0/glib-object.h>
#include <glib-2.0/glib.h>

#define TYPE_MSG_DELAY (msg_delay_get_type())

G_DECLARE_FINAL_TYPE(MsgDelay, msg_delay, MSG, DELAY, GObject)

/**
 * Create a new delay object with a given name and duration.
 *
 * @param name Delay name
 * @param description Delay duration (in seconds)
 * @return Delay object
 */
MsgDelay *msg_delay_new(const gchar *name,
                        gulong duration);

/**
 * Return the name of a delay object.
 *
 * @param self Delay object
 * @return Delay name 
 */
const gchar *msg_delay_get_name(const MsgDelay *self);

/**
 * Return the duration of a delay object.
 *
 * @param self Delay object
 * @return Delay duration 
 */
gulong msg_delay_get_duration(const MsgDelay *self);

#endif /* DATA_DELAY_H_ */
